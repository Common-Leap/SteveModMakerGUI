#include <vector>
#include <iostream>
#include <filesystem>
#include <curl/curl.h>
#include <rapidjson/document.h>

#include "Base64.hpp"
#include "CapeCatalog.hpp"
#include "CapeLayout.hpp"
#include "EmbeddedAssets.hpp"
#include "ImageUtils.hpp"
#include "MinecraftSkinUtil.hpp"
#include "Utf8Path.hpp"

namespace {

constexpr long kCurlConnectTimeoutSec = 15L;
constexpr long kCurlTotalTimeoutSec = 60L;
constexpr const char* kCurlUserAgent = "SteveModMaker/1.0";

bool TryConvertToBGRA(const cv::Mat& raw_input, cv::Mat& output) {
	if (raw_input.empty()) {
		return false;
	}

	// 16-bit PNGs are valid skins; reduce them to 8 bits per channel first.
	cv::Mat input = raw_input;
	if (input.depth() == CV_16U) {
		input.convertTo(input, CV_8U, 1.0 / 257.0);
	}
	else if (input.depth() != CV_8U) {
		return false;
	}

	switch (input.channels()) {
	case 4:
		output = input.clone();
		return true;
	case 3:
		cv::cvtColor(input, output, cv::COLOR_BGR2BGRA);
		return true;
	case 2: {
		// Gray + alpha.
		std::vector<cv::Mat> planes;
		cv::split(input, planes);
		output.create(input.size(), CV_8UC4);
		const cv::Mat merged[] = { planes[0], planes[0], planes[0], planes[1] };
		cv::merge(merged, 4, output);
		return true;
	}
	case 1:
		cv::cvtColor(input, output, cv::COLOR_GRAY2BGRA);
		return true;
	default:
		return false;
	}
}

// Returns the integer scale when `image` is exactly `base_width` x
// `base_height` multiplied by a whole number, or 0 otherwise.
int IntegerScaleOf(const cv::Mat& image, int base_width, int base_height) {
	if (image.cols < base_width || image.cols % base_width != 0) {
		return 0;
	}
	const int scale = image.cols / base_width;
	return image.rows == base_height * scale ? scale : 0;
}

cv::Mat NormalizeSkinForTool(const cv::Mat& raw_skin, const std::string& source_label) {
	cv::Mat skin_bgra;
	if (!TryConvertToBGRA(raw_skin, skin_bgra)) {
		std::cerr << "Error: Unsupported skin image format from " << source_label << std::endl;
		return cv::Mat();
	}

	if (skin_bgra.cols == 64 && (skin_bgra.rows == 32 || skin_bgra.rows == 64)) {
		return skin_bgra;
	}

	// Support HD skins by reducing to the canonical Minecraft skin dimensions.
	if (skin_bgra.cols == skin_bgra.rows && (skin_bgra.cols % 64 == 0)) {
		cv::Mat resized;
		cv::resize(skin_bgra, resized, cv::Size(64, 64), 0, 0, cv::INTER_NEAREST);
		return resized;
	}
	if (skin_bgra.cols == skin_bgra.rows * 2 && (skin_bgra.cols % 64 == 0)) {
		cv::Mat resized;
		cv::resize(skin_bgra, resized, cv::Size(64, 32), 0, 0, cv::INTER_NEAREST);
		return resized;
	}

	std::cerr << "Error: Unsupported skin dimensions from " << source_label
		<< ": " << skin_bgra.cols << "x" << skin_bgra.rows
		<< ". Expected 64x64, 64x32, or HD multiples." << std::endl;
	return cv::Mat();
}

cv::Mat NormalizeCapeForTool(const cv::Mat& raw_cape, const std::string& source_label) {
	cv::Mat cape_bgra;
	if (!TryConvertToBGRA(raw_cape, cape_bgra)) {
		std::cerr << "Error: Unsupported cape image format from " << source_label << std::endl;
		return cv::Mat();
	}

	// Minecraft cape files use a 64x32 atlas; see CapeLayout.hpp. Older cape files store only
	// the cape (22x17) or the cape plus Elytra (46x22) in the atlas's top-left
	// corner; integer-scaled copies of all three layouts are common too.
	struct CapeFileLayout {
		int width;
		int height;
	};
	constexpr CapeFileLayout layouts[] = {
		{ CapeLayout::kAtlasWidth, CapeLayout::kAtlasHeight },
		{ 46, 22 },
		{ 22, 17 },
	};
	for (const CapeFileLayout& layout : layouts) {
		const int scale = IntegerScaleOf(cape_bgra, layout.width, layout.height);
		if (scale == 0) {
			continue;
		}

		cv::Mat unscaled = cape_bgra;
		if (scale > 1) {
			// Preserve pixel-art edges.
			cv::resize(cape_bgra, unscaled, cv::Size(layout.width, layout.height), 0, 0, cv::INTER_NEAREST);
		}
		if (layout.width == CapeLayout::kAtlasWidth) {
			return unscaled;
		}

		cv::Mat atlas(CapeLayout::kAtlasHeight, CapeLayout::kAtlasWidth, CV_8UC4, cv::Scalar(0, 0, 0, 0));
		unscaled.copyTo(atlas(cv::Rect(0, 0, layout.width, layout.height)));
		return atlas;
	}

	std::cerr << "Error: Unsupported cape dimensions from " << source_label
		<< ": " << cape_bgra.cols << "x" << cape_bgra.rows
		<< ". Expected a Minecraft cape atlas (64x32, 46x22, or 22x17) or an integer-scaled equivalent." << std::endl;
	return cv::Mat();
}

bool ConfigureCurlCommonOptions(CURL* handle, const std::string& url) {
	if (handle == nullptr) {
		return false;
	}

	curl_easy_setopt(handle, CURLOPT_URL, url.c_str());
	curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT, kCurlConnectTimeoutSec);
	curl_easy_setopt(handle, CURLOPT_TIMEOUT, kCurlTotalTimeoutSec);
	curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
	curl_easy_setopt(handle, CURLOPT_USERAGENT, kCurlUserAgent);
	return true;
}

bool CurlRequestSucceeded(CURL* handle, CURLcode result, std::string& error_out) {
	if (result != CURLE_OK) {
		error_out = curl_easy_strerror(result);
		return false;
	}

	long response_code = 0;
	if (curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &response_code) != CURLE_OK) {
		error_out = "failed to read HTTP response code";
		return false;
	}
	if (response_code < 200 || response_code >= 300) {
		error_out = "HTTP " + std::to_string(response_code);
		return false;
	}
	return true;
}

} // namespace

static size_t CurlWriteCallbackVectorBuffer(void* contents, size_t _size, size_t nmemb, void* userp) {
	size_t size = _size * nmemb;

	std::vector<uint8_t>& vec = *(std::vector<uint8_t>*)userp;

	size_t old_size = vec.size();

	vec.resize(vec.size() + size);

	memcpy(&vec[old_size], contents, size);

	return size;
}

static size_t CurlWriteCallbackString(void* contents, size_t size, size_t nmemb, void* userp)
{
	((std::string*)userp)->append((char*)contents, size * nmemb);
	return size * nmemb;
}

static size_t CurlWriteCallbackOSTREAM(void* buf, size_t size, size_t nmemb, void* userp)
{
	std::ostream& os = *static_cast<std::ostream*>(userp);
	std::streamsize len = size * nmemb;
	if (os.write(static_cast<char*>(buf), len))
		return len;

	return 0;
}

void CurlDownloadToOSTREAM(const std::string& url, std::ostream& os)
{
	CURL* easyhandle = curl_easy_init();
	if (!ConfigureCurlCommonOptions(easyhandle, url)) {
		std::cerr << "Error: Failed to initialize CURL handle for " << url << std::endl;
		return;
	}

	curl_easy_setopt(easyhandle, CURLOPT_WRITEFUNCTION, &CurlWriteCallbackOSTREAM);
	curl_easy_setopt(easyhandle, CURLOPT_WRITEDATA, &os);
	std::string error;
	const CURLcode result = curl_easy_perform(easyhandle);
	if (!CurlRequestSucceeded(easyhandle, result, error)) {
		std::cerr << "Error: Download failed for " << url << ": " << error << std::endl;
	}

	curl_easy_cleanup(easyhandle);
}

cv::Mat CurlDownloadToMat(const std::string& url)
{
	CURL* easyhandle = curl_easy_init();
	if (!ConfigureCurlCommonOptions(easyhandle, url)) {
		std::cerr << "Error: Failed to initialize CURL handle for " << url << std::endl;
		return cv::Mat();
	}

	std::vector<unsigned char> vec;
	curl_easy_setopt(easyhandle, CURLOPT_WRITEFUNCTION, &CurlWriteCallbackVectorBuffer);
	curl_easy_setopt(easyhandle, CURLOPT_WRITEDATA, &vec);
	std::string error;
	const CURLcode result = curl_easy_perform(easyhandle);
	if (!CurlRequestSucceeded(easyhandle, result, error)) {
		std::cerr << "Error: Download failed for " << url << ": " << error << std::endl;
		curl_easy_cleanup(easyhandle);
		return cv::Mat();
	}

	curl_easy_cleanup(easyhandle);
	if (vec.empty()) {
		std::cerr << "Error: Empty response body for " << url << std::endl;
		return cv::Mat();
	}
	return cv::imdecode(vec, cv::IMREAD_UNCHANGED);
}

std::string CurlDownloadToString(const std::string& url, long* http_status) {

	std::string ret;
	if (http_status != nullptr) {
		*http_status = 0;
	}

	CURL* easyhandle = curl_easy_init();
	if (!ConfigureCurlCommonOptions(easyhandle, url)) {
		std::cerr << "Error: Failed to initialize CURL handle for " << url << std::endl;
		return {};
	}

	curl_easy_setopt(easyhandle, CURLOPT_WRITEFUNCTION, CurlWriteCallbackString);

	curl_easy_setopt(easyhandle, CURLOPT_WRITEDATA, &ret);
	std::string error;
	const CURLcode result = curl_easy_perform(easyhandle);
	if (http_status != nullptr && result == CURLE_OK) {
		curl_easy_getinfo(easyhandle, CURLINFO_RESPONSE_CODE, http_status);
	}
	if (!CurlRequestSucceeded(easyhandle, result, error)) {
		if (http_status == nullptr) {
			std::cerr << "Error: Download failed for " << url << ": " << error << std::endl;
		}
		curl_easy_cleanup(easyhandle);
		return {};
	}

	curl_easy_cleanup(easyhandle);

	return ret;
}

namespace {

// The skin and the cape come from the same profile; fetch it once per run.
std::string g_cached_profile_username;
std::string g_cached_texture_json;

bool ReportProfileLookupFailure(const std::string& username, long http_status) {
	if (http_status == 404 || http_status == 204) {
		std::cerr << "Error: No Minecraft Java Edition account is named " << username << std::endl;
	}
	else if (http_status == 429) {
		std::cerr << "Error: Mojang is limiting requests right now. Wait a minute, then try again." << std::endl;
	}
	else if (http_status == 0) {
		std::cerr << "Error: Could not reach Mojang's servers. Check your internet connection." << std::endl;
	}
	else {
		std::cerr << "Error: Mojang's servers returned HTTP " << http_status
			<< " for " << username << ". Try again later." << std::endl;
	}
	return false;
}

} // namespace

bool LoadTextureProfileDocument(const std::string& username, rapidjson::Document& texture_document) {
	if (!g_cached_texture_json.empty() && g_cached_profile_username == username) {
		texture_document.Parse(g_cached_texture_json.c_str());
		return !texture_document.HasParseError();
	}

	long http_status = 0;
	std::string res = CurlDownloadToString("https://api.mojang.com/users/profiles/minecraft/" + username, &http_status);
	if (res.empty() || http_status != 200) {
		return ReportProfileLookupFailure(username, http_status);
	}

	rapidjson::Document profile_document;
	profile_document.Parse(res.c_str());
	if (profile_document.HasParseError()) {
		std::cerr << "Error: Failed to parse player profile response: " << res << std::endl;
		return false;
	}
	if (!profile_document.IsObject() || !profile_document.HasMember("id") || !profile_document["id"].IsString()) {
		std::cerr << "Error: Invalid player profile response for " << username << std::endl;
		return false;
	}

	const std::string uuid = profile_document["id"].GetString();
	res = CurlDownloadToString("https://sessionserver.mojang.com/session/minecraft/profile/" + uuid, &http_status);
	if (res.empty() || http_status != 200) {
		return ReportProfileLookupFailure(username, http_status);
	}
	profile_document.Parse(res.c_str());
	if (profile_document.HasParseError()) {
		std::cerr << "Error: Failed to parse session response" << std::endl;
		return false;
	}
	if (!profile_document.IsObject() || !profile_document.HasMember("properties") ||
		!profile_document["properties"].IsArray() || profile_document["properties"].Size() == 0) {
		std::cerr << "Error: Invalid session response or no properties found" << std::endl;
		return false;
	}
	if (!profile_document["properties"][0].IsObject() || !profile_document["properties"][0].HasMember("value") ||
		!profile_document["properties"][0]["value"].IsString()) {
		std::cerr << "Error: Invalid property data" << std::endl;
		return false;
	}

	const std::string decoded = base64_decode(profile_document["properties"][0]["value"].GetString());
	texture_document.Parse(decoded.c_str());
	if (texture_document.HasParseError()) {
		std::cerr << "Error: Failed to parse decoded texture data" << std::endl;
		return false;
	}
	if (!texture_document.IsObject() || !texture_document.HasMember("textures") || !texture_document["textures"].IsObject()) {
		std::cerr << "Error: No textures found in profile" << std::endl;
		return false;
	}

	g_cached_profile_username = username;
	g_cached_texture_json = decoded;
	return true;
}

// Returns true if the skin uses the Alex playermodel, and false if the skin uses the Steve playermodel.
bool GetModel(const std::string& username) {
	rapidjson::Document document;
	if (!LoadTextureProfileDocument(username, document)) {
		return false;
	}

	if (document["textures"].HasMember("SKIN") && document["textures"]["SKIN"].IsObject() &&
		document["textures"]["SKIN"].HasMember("metadata") && document["textures"]["SKIN"]["metadata"].IsObject() &&
		document["textures"]["SKIN"]["metadata"].HasMember("model") && document["textures"]["SKIN"]["metadata"]["model"].IsString())
		return (std::string)document["textures"]["SKIN"]["metadata"]["model"].GetString() == "slim";
	else
		return false;
}

bool DetectSlimModelFromSkin(const cv::Mat& skin) {
	if (skin.empty() || skin.cols < 64 || skin.rows < 32) {
		return false;
	}

	auto alpha_at = [&](int x, int y) -> uint8_t {
		if (x < 0 || y < 0 || x >= skin.cols || y >= skin.rows) {
			return 255;
		}
		if (skin.channels() < 4) {
			return 255;
		}
		return skin.ptr<uint8_t>(y)[x * skin.channels() + 3];
	};

	// Common slim markers in modern skin layout.
	const bool marker_right_arm = (alpha_at(54, 20) == 0);
	const bool marker_left_arm = (alpha_at(46, 52) == 0);

	return marker_right_arm || marker_left_arm;
}

cv::Mat DownloadSkin(const std::string& username, bool* slim_model) {
	rapidjson::Document document;
	if (!LoadTextureProfileDocument(username, document)) {
		return cv::Mat();
	}

	if (!document["textures"].HasMember("SKIN") || !document["textures"]["SKIN"].IsObject() ||
		!document["textures"]["SKIN"].HasMember("url") || !document["textures"]["SKIN"]["url"].IsString()) {
		std::cerr << "Error: " << username << " uses a default skin, which has no downloadable texture."
			<< " Save the skin as a PNG and use it as a local skin file instead." << std::endl;
		return cv::Mat();
	}

	// The profile records which arm model the player chose in Minecraft.
	if (slim_model != nullptr) {
		const rapidjson::Value& skin = document["textures"]["SKIN"];
		*slim_model = skin.HasMember("metadata") && skin["metadata"].IsObject() &&
			skin["metadata"].HasMember("model") && skin["metadata"]["model"].IsString() &&
			std::string(skin["metadata"]["model"].GetString()) == "slim";
	}

	const std::string URL = document["textures"]["SKIN"]["url"].GetString();

	cv::Mat result = NormalizeSkinForTool(CurlDownloadToMat(URL), "downloaded skin");
	if (result.empty()) {
		std::cerr << "Error: Failed to download skin texture" << std::endl;
	}
	return result;
}

cv::Mat LoadSkinFromFile(const std::string& file_path) {
	const std::filesystem::path path = PathFromUtf8(file_path);
	std::error_code error;
	if (!std::filesystem::is_regular_file(path, error)) {
		std::cerr << "Error: Skin file does not exist: " << file_path << std::endl;
		return cv::Mat();
	}

	// cv::imread cannot open non-ASCII paths on Windows, so read the bytes here.
	std::vector<unsigned char> bytes;
	cv::Mat raw;
	if (ReadFileBytes(path, bytes) && !bytes.empty()) {
		raw = cv::imdecode(bytes, cv::IMREAD_UNCHANGED);
	}
	if (raw.empty()) {
		std::cerr << "Error: Failed to read skin file (is it a PNG image?): " << file_path << std::endl;
		return cv::Mat();
	}

	return NormalizeSkinForTool(raw, "file '" + file_path + "'");
}

cv::Mat DownloadCape(const std::string& username) {
	rapidjson::Document document;
	if (!LoadTextureProfileDocument(username, document)) {
		return cv::Mat();
	}

	if (!document["textures"].HasMember("CAPE") || !document["textures"]["CAPE"].IsObject() ||
		!document["textures"]["CAPE"].HasMember("url") || !document["textures"]["CAPE"]["url"].IsString()) {
		std::cerr << "Error: No Minecraft cape is associated with " << username << std::endl;
		return cv::Mat();
	}

	const std::string URL = document["textures"]["CAPE"]["url"].GetString();
	cv::Mat result = NormalizeCapeForTool(CurlDownloadToMat(URL), "downloaded Minecraft cape");
	if (result.empty()) {
		std::cerr << "Error: Failed to download cape texture" << std::endl;
	}
	return result;
}

cv::Mat LoadCapeFromFile(const std::string& file_path) {
	const std::filesystem::path path = PathFromUtf8(file_path);
	std::error_code error;
	if (!std::filesystem::is_regular_file(path, error)) {
		std::cerr << "Error: Cape file does not exist: " << file_path << std::endl;
		return cv::Mat();
	}

	// cv::imread cannot open non-ASCII paths on Windows, so read the bytes here.
	std::vector<unsigned char> bytes;
	cv::Mat raw;
	if (ReadFileBytes(path, bytes) && !bytes.empty()) {
		raw = cv::imdecode(bytes, cv::IMREAD_UNCHANGED);
	}
	if (raw.empty()) {
		std::cerr << "Error: Failed to read cape file (is it a PNG image?): " << file_path << std::endl;
		return cv::Mat();
	}

	return NormalizeCapeForTool(raw, "file '" + file_path + "'");
}

cv::Mat LoadOfficialCape(const std::string& cape_id) {
	const CapeCatalogEntry* entry = FindOfficialCape(cape_id);
	if (entry == nullptr) {
		std::cerr << "Error: Unknown official cape: " << cape_id << std::endl;
		return cv::Mat();
	}

	const cv::Mat raw = EmbeddedAssets::LoadPng(OfficialCapeResourceKey(*entry));
	if (raw.empty()) {
		std::cerr << "Error: Missing embedded cape texture: " << entry->name << std::endl;
		return cv::Mat();
	}
	return NormalizeCapeForTool(raw, "embedded official cape '" + std::string(entry->name) + "'");
}

namespace {

// Minecraft draws a legacy skin's hat layer only when it contains transparency.
// Many old skins, Notch's included, fill that area with an opaque color that
// the game never shows.
void ApplyLegacyHatTransparency(cv::Mat& skin, const cv::Rect& area) {
	for (int y = area.y; y < area.y + area.height; ++y) {
		const cv::Vec4b* row = skin.ptr<cv::Vec4b>(y);
		for (int x = area.x; x < area.x + area.width; ++x) {
			if (row[x][3] < 128) {
				return;
			}
		}
	}
	for (int y = area.y; y < area.y + area.height; ++y) {
		cv::Vec4b* row = skin.ptr<cv::Vec4b>(y);
		for (int x = area.x; x < area.x + area.width; ++x) {
			row[x][3] = 0;
		}
	}
}

// Minecraft always draws the base (inner) layer fully opaque.
void SetOpaque(cv::Mat& skin, const cv::Rect& area) {
	for (int y = area.y; y < area.y + area.height; ++y) {
		cv::Vec4b* row = skin.ptr<cv::Vec4b>(y);
		for (int x = area.x; x < area.x + area.width; ++x) {
			row[x][3] = 255;
		}
	}
}

} // namespace

cv::Mat ConvertToModernSkin(cv::Mat& skin, bool model) {
	if (skin.empty() || skin.type() != CV_8UC4 || skin.cols != 64 || (skin.rows != 64 && skin.rows != 32)) {
		return skin;
	}

	const bool legacy = skin.rows == 32;
	cv::Mat ret;
	if (!legacy) {
		ret = skin.clone();
	}
	else {
		// Everything a legacy skin lacks (the outer body, arm, and leg layers)
		// must start transparent rather than as uninitialized memory.
		ret = cv::Mat(64, 64, CV_8UC4, cv::Scalar(0, 0, 0, 0));
		skin.copyTo(ret(cv::Rect(0, 0, 64, 32)));

		if (model) { // Alex
			cv::flip(skin(cv::Rect(40, 20, 4, 12)), ret(cv::Rect(39, 52, 4, 12)), 1); // ArmSide1
			cv::flip(skin(cv::Rect(44, 20, 3, 12)), ret(cv::Rect(36, 52, 3, 12)), 1); // ArmSide2
			cv::flip(skin(cv::Rect(47, 20, 4, 12)), ret(cv::Rect(32, 52, 4, 12)), 1); // ArmSide3
			cv::flip(skin(cv::Rect(44, 20, 3, 12)), ret(cv::Rect(43, 52, 3, 12)), 1); // ArmSide4
			cv::flip(skin(cv::Rect(44, 16, 3, 4)), ret(cv::Rect(36, 48, 3, 4)), 1); // ArmBTM
			cv::flip(skin(cv::Rect(47, 16, 3, 4)), ret(cv::Rect(39, 48, 3, 4)), 1); // ArmTOP
		}
		else {
			cv::flip(skin(cv::Rect(40, 20, 4, 12)), ret(cv::Rect(40, 52, 4, 12)), 1); // ArmSide1
			cv::flip(skin(cv::Rect(44, 20, 4, 12)), ret(cv::Rect(36, 52, 4, 12)), 1); // ArmSide2
			cv::flip(skin(cv::Rect(48, 20, 4, 12)), ret(cv::Rect(32, 52, 4, 12)), 1); // ArmSide3
			cv::flip(skin(cv::Rect(52, 20, 4, 12)), ret(cv::Rect(44, 52, 4, 12)), 1); // ArmSide4
			cv::flip(skin(cv::Rect(44, 16, 4, 4)), ret(cv::Rect(36, 48, 4, 4)), 1); // ArmBTM
			cv::flip(skin(cv::Rect(48, 16, 4, 4)), ret(cv::Rect(40, 48, 4, 4)), 1); // ArmTOP
		}

		cv::flip(skin(cv::Rect(0, 20, 4, 12)), ret(cv::Rect(24, 52, 4, 12)), 1); // LegSide1
		cv::flip(skin(cv::Rect(4, 20, 4, 12)), ret(cv::Rect(20, 52, 4, 12)), 1); // LegSide2
		cv::flip(skin(cv::Rect(8, 20, 4, 12)), ret(cv::Rect(16, 52, 4, 12)), 1); // LegSide3
		cv::flip(skin(cv::Rect(12, 20, 4, 12)), ret(cv::Rect(28, 52, 4, 12)), 1); // LegSide4
		cv::flip(skin(cv::Rect(4, 16, 4, 4)), ret(cv::Rect(20, 48, 4, 4)), 1); // LegBTM
		cv::flip(skin(cv::Rect(8, 16, 4, 4)), ret(cv::Rect(24, 48, 4, 4)), 1); // LegTOP

		ApplyLegacyHatTransparency(ret, cv::Rect(32, 0, 32, 16));
	}

	SetOpaque(ret, cv::Rect(0, 0, 32, 16));
	SetOpaque(ret, cv::Rect(0, 16, 64, 16));
	SetOpaque(ret, cv::Rect(16, 48, 32, 16));
	return ret;
}

void ColorCorrectModelTexture(cv::Mat& texture) {
	if (texture.empty() || texture.type() != CV_8UC4) {
		return;
	}

	// Values traditionally used by Minecraft-to-Smash skin converters: gamma
	// 1.2 and a 75% highlight ceiling reduce Ultimate's bloom and glare.
	constexpr double gamma_power = 1.0 / 1.2;
	constexpr double highlight_ceiling = 191.0;

	for (int y = 0; y < texture.rows; ++y) {
		uint8_t* row = texture.ptr<uint8_t>(y);
		for (int x = 0; x < texture.cols; ++x) {
			uint8_t* channels = row + x * 4;

			// OpenCV uses BGRA for CV_8UC4. Apply correction to B,G,R only and preserve alpha.
			for (int i = 0; i < 3; i++) {
				double corrected = std::pow((double)channels[i] / 255.0, gamma_power) * highlight_ceiling;
				channels[i] = static_cast<uint8_t>(corrected);
			}
		}
	}
}
