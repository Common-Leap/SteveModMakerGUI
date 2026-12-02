#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

// Command-line arguments are UTF-8 on every platform (the Windows entry point
// converts its wide command line), so user-supplied paths must be built with
// these helpers rather than std::filesystem::path(std::string), which uses the
// ANSI code page on Windows.
inline std::filesystem::path PathFromUtf8(const std::string& utf8) {
	return std::filesystem::u8path(utf8);
}

inline std::string PathToUtf8(const std::filesystem::path& path) {
	return path.u8string();
}

inline bool ReadFileBytes(const std::filesystem::path& path, std::vector<unsigned char>& bytes) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	return !in.bad();
}

inline bool WriteFileBytes(const std::filesystem::path& path, const std::vector<unsigned char>& bytes) {
	std::ofstream out(path, std::ios::binary);
	if (!out) {
		return false;
	}
	out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	return static_cast<bool>(out);
}
