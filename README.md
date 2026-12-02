# HEY! Don't ever use this to publish a skin on gamebanna unless you add something this tool can't do! People have to spend time looking at what you post, and anybody could come and use this tool!

Q: Why did you make this when we have the smash-minecraft-skins plugin, and people could use this to spam?

A: I didn't like have my whole group of 4 people having to wait for 15 seconds every time somebody wanted to play steve, and I figured other people didn't either. Also, this now has cape support, and it shows textures and names on the CSS.

# AI DISCLOSURE

I assume we are all responsible adults capable of making our own moral descisions, and I don't need to convince you why, but the code in this project is partial generated using LLMs. This information is provided to you for assistance in your judgement and discernment in the use of this tool, and for the sake of transparency

# SteveModMaker

Current release: `v1.2.4`

Generate Steve mods for Super Smash Bros. Ultimate from Minecraft skins.

This project provides two executables:

- `SteveModMaker`: CLI generator
- `SteveModMakerGUI`: desktop GUI that runs the CLI

Windows baseline target: Windows 11 x64.

## Project Layout

- `src/core/`: shared skin, cape, texture, lighting, and mod-generation code
- `src/cli/`: command-line entry point
- `src/gui/`: Qt desktop application and bundled cape resources
- `src/generated/`: embedded asset and template sources used by the build
- `Resources/`, `Chara_Masks/`, and `Templates/`: source assets and model templates

## Quick Start (No Build)

Download prebuilt files from Releases:

- https://github.com/Common-Leap/SteveModMakerGUI/releases

### Windows 11 (Prebuilt)

1. Open the Releases page and download the latest Windows archive (`.zip`).
2. Extract it to a normal folder (your downloads folder or something).
3. Run `SteveModMakerGUI.exe`.
4. Keep all `.exe` and `.dll` files together in the same folder.

Enable **Add Minecraft Cape** to choose any bundled official cape, use the cape
equipped by a Minecraft username, or browse for a custom cape PNG.

CLI usage example:

```powershell
.\SteveModMaker.exe Steve 1
```

### Linux (Prebuilt)

1. Open the Releases page and download the latest Linux artifact.
2. If it is an AppImage:

```bash
chmod +x SteveModMaker-*.AppImage
./SteveModMaker-*.AppImage
```

3. If it is a tar/zip archive, extract and run `SteveModMakerGUI`.

CLI usage example:

```bash
./SteveModMaker Steve 1
```

## CLI Usage

```text
SteveModMaker <minecraft_username> [options] <slot_number> [arm_type]
SteveModMaker --skin-file <skin_png_path> [options] <slot_number> [arm_type]
```

- `slot_number`: `1` through `8`
- `arm_type` (optional): `small` or `big`
- `--skin-file` / `-f`: read skin from a local PNG instead of downloading by username
- `--player-name` / `-n`: output/display name override (valid with `--skin-file`)
- `--patch-subdir` / `-p`: write output under `./<folder_name>/...` instead of `./...`
- `--special-message` / `-m` (optional): Boxing Ring message text; if omitted, username is used
- `--cape`: add the username's current Minecraft cape using a separate cape-enabled model template
- `--cape-official <id>`: add one of the bundled official Minecraft capes
- `--cape-file <cape_png_path>`: add a local Minecraft cape texture: 64x32, 46x22 (OptiFine), 22x17, or a whole-number multiple of one of these
- `--render-png <png_path>`: write the same cape-aware Character Select Screen render used for `chara_3` as a PNG
- `--list-capes`: print the IDs accepted by `--cape-official`
- `player_name` and `special_message` must use printable ASCII only
- Option flags must appear before `<slot_number>`. After `<slot_number>`, only optional `[arm_type]` is accepted.

Examples:

```bash
./SteveModMaker Steve 1
./SteveModMaker Steve -p "(Skin) Steve - slot1" 1
./SteveModMaker Steve -p "(Skin) Steve - slot1" -m "The Builder" 1 big
./SteveModMaker --skin-file ./my_skin.png 2
./SteveModMaker --skin-file ./my_skin.png 3 small
./SteveModMaker --skin-file ./my_skin.png --player-name Steve 1
./SteveModMaker --skin-file ./my_skin.png --player-name Steve --patch-subdir "(Skin) Steve - slot1" --special-message "The Builder" 1
./SteveModMaker Steve -m "The Builder" 1
./SteveModMaker Steve --cape 1
./SteveModMaker --skin-file ./my_skin.png --player-name Steve --cape-official migrator 1
./SteveModMaker --skin-file ./my_skin.png --player-name Steve --cape-file ./my_cape.png 1
```

Minecraft capes use a 64x32 texture atlas. The generated cape keeps Minecraft's 10x16x1 model proportions and uses the standard atlas layout: the decorated face at `(1,1)` faces backward, and the face at `(12,1)` rests against Steve's back. Cape mode can use the username's equipped cape, any bundled official texture, or a custom PNG. It writes the cape model, swappable `cape.nutexb` texture, swing-motion files, and the ARCropolis configuration required to register the added files. In Character Select Screen artwork, the cape hangs from the upper back with Minecraft's 6-degree tilt, drawn with the same perspective as the body, so only the part that extends past the character's silhouette shows. Steve's Elytra uses the same atlas during recovery; the back cape is hidden while the Elytra is attached and returns when recovery ends. A 22x17 cape file has no Elytra part, so Steve keeps the standard Elytra. Without a cape option, the original output layout and model template are unchanged.

Skins can be 64x64, legacy 64x32, or HD multiples of either, in 8-bit or 16-bit PNG. Legacy skins are converted the way Minecraft converts them, including hiding a hat layer that has no transparent pixels. When the skin comes from a username, the arm model follows the player's choice in Minecraft.

Model-bound skin, cape, and Elytra textures receive the same anti-glare color treatment before sRGB encoding. Original colors remain unchanged in the cape selector and Character Select Screen artwork.

Output is written under `./...` relative to the current working directory.
With `--patch-subdir`, output is written under `./<folder_name>/...`.
`--render-png` accepts a `.png` path and creates its parent folder when needed.
This includes `./ui/message/msg_name.xmsbt` (or `./<folder_name>/ui/message/msg_name.xmsbt`), generated from bundled templates:
- slot 1 uses `Resources/msg_name_slot1_template.xmsbt`
- slots 2-8 use `Resources/msg_name_other_slots_template.xmsbt`
It also writes `./ui/param/database/ui_chara_db.prcx` from bundled slot templates in source code for the selected slot.

## Build From Fresh Install (Linux)

### 1) Install dependencies

Ubuntu/Debian:

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential cmake ninja-build pkg-config \
  libopencv-dev libcurl4-openssl-dev rapidjson-dev qt6-base-dev git
```

Fedora:

```bash
sudo dnf install -y \
  gcc-c++ cmake ninja-build pkgconf-pkg-config \
  opencv-devel curl-devel rapidjson-devel qt6-qtbase-devel git
```

Arch:

```bash
sudo pacman -S --needed \
  base-devel cmake ninja pkgconf \
  opencv curl rapidjson qt6-base git
```

### 2) Build

```bash
git clone https://github.com/Common-Leap/SteveModMakerGUI.git
cd SteveModMakerGUI
cmake --preset release
cmake --build --preset release
```

Artifacts:

- `release/SteveModMaker`
- `release/SteveModMakerGUI`

On Linux x86_64, AppImage packaging is enabled by default in this preset (when GUI is enabled).
This runs `scripts/build-appimage.sh` and writes an AppImage in `release/`.
Disable it if needed:

```bash
cmake --preset release -DSTEVE_MOD_MAKER_AUTO_APPIMAGE=OFF
cmake --build --preset release
```

CLI-only build (no Qt/GUI):

```bash
cmake -S . -B build-cli -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DSTEVE_MOD_MAKER_BUILD_GUI=OFF \
  -DSTEVE_MOD_MAKER_AUTO_APPIMAGE=OFF
cmake --build build-cli --parallel
```

## Build From Fresh Install (Windows 11, Native)

### 1) Install tools

- Visual Studio 2022 with `Desktop development with C++` (MSVC + Windows SDK)
- CMake 3.21+
- Git

### 2) Open a Visual Studio developer shell

Use `x64 Native Tools Command Prompt for VS 2022` or `Developer PowerShell for VS 2022`.

### 3) Clone repos

```powershell
git clone https://github.com/microsoft/vcpkg C:\vcpkg
git clone https://github.com/Common-Leap/SteveModMakerGUI.git C:\src\SteveModMakerGUI
cd C:\src\SteveModMakerGUI
```

### 4) Bootstrap vcpkg and set env vars (first time only)

```powershell
C:\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT="C:\vcpkg"
$tripletOverlay = (Resolve-Path .\cmake\vcpkg-triplets).Path
```

### 5) Install dependencies once (CLI + GUI)

Recommended (one triplet, supports both Release + Debug):

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install --overlay-triplets="$tripletOverlay" `
  opencv4:x64-windows-dbg curl:x64-windows-dbg rapidjson:x64-windows-dbg qtbase:x64-windows-dbg
```

This avoids duplicate dependency builds and is the fastest way to support both Release and Debug.

If you only need Release binaries, you can use the release-only triplet instead:

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install --overlay-triplets="$tripletOverlay" `
  opencv4:x64-windows-rel curl:x64-windows-rel rapidjson:x64-windows-rel qtbase:x64-windows-rel
```

### 6) Configure + build (CLI + GUI)

Recommended (one configure, both configs):

```powershell
cmake --preset msvc-unified
cmake --build --preset release-msvc-unified --parallel
```

Debug from the same build tree:

```powershell
cmake --build --preset debug-msvc-unified --parallel
```

Release-only path (optional):

```powershell
cmake --preset release-msvc
cmake --build --preset release-msvc --parallel
```

### 7) Fast repeat builds

```powershell
cd C:\src\SteveModMakerGUI
cmake --build --preset release-msvc-unified --parallel
cmake --build --preset debug-msvc-unified --parallel
```

If you changed `CMakeLists.txt` or CMake/vcpkg settings, rerun configure first:

```powershell
cmake --preset msvc-unified
cmake --build --preset release-msvc-unified --parallel
cmake --build --preset debug-msvc-unified --parallel
```

If starting a new shell, set `VCPKG_ROOT` again before re-configuring:

```powershell
$env:VCPKG_ROOT="C:\vcpkg"
```

`vcpkg install ...` only needs to be rerun when dependency/triplet/overlay-triplet inputs change.

Artifacts:

- unified Release: `release-msvc-unified/Release/SteveModMaker.exe`
- unified Release: `release-msvc-unified/Release/SteveModMakerGUI.exe`
- unified Debug: `release-msvc-unified/Debug/SteveModMaker.exe`
- unified Debug: `release-msvc-unified/Debug/SteveModMakerGUI.exe`
- release-only: `release-msvc/Release/SteveModMaker.exe`
- release-only: `release-msvc/Release/SteveModMakerGUI.exe`

Optional (fastest first install if you only need CLI, no GUI):

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install --overlay-triplets="$tripletOverlay" `
  opencv4:x64-windows-rel curl:x64-windows-rel rapidjson:x64-windows-rel

cmake --preset release-msvc-cli
cmake --build --preset release-msvc-cli --parallel
```

CLI-only artifact:

- `release-msvc-cli/Release/SteveModMaker.exe`

## Build Linux + Windows Artifacts From Linux (All Artifacts)

This path builds all four binaries in one run (Linux CLI+GUI and Windows CLI+GUI).

### 1) Install cross-toolchain prerequisites

Ubuntu/Debian:

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential cmake ninja-build pkg-config git \
  libopencv-dev libcurl4-openssl-dev rapidjson-dev qt6-base-dev \
  mingw-w64 \
  autoconf autoconf-archive automake libtool
```

Fedora:

```bash
sudo dnf install -y \
  gcc-c++ cmake ninja-build pkgconf-pkg-config git \
  opencv-devel curl-devel rapidjson-devel qt6-qtbase-devel \
  mingw64-gcc mingw64-gcc-c++ \
  autoconf autoconf-archive automake libtool
```

Arch:

```bash
sudo pacman -S --needed \
  base-devel cmake ninja git pkgconf \
  opencv curl rapidjson qt6-base \
  mingw-w64-gcc \
  autoconf autoconf-archive automake libtool
```

If you only need Windows artifacts, you can skip the Linux stage:

```bash
./scripts/build-linux-and-windows.sh --skip-linux --vcpkg-root "$HOME/vcpkg"
```

### 2) Prepare vcpkg

```bash
git clone https://github.com/microsoft/vcpkg.git "$HOME/vcpkg"
"$HOME/vcpkg/bootstrap-vcpkg.sh"
```

Verify it exists:

```bash
test -x "$HOME/vcpkg/vcpkg" && echo "vcpkg OK"
```

### 3) Build everything

```bash
cd SteveModMakerGUI
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg"
```

Windows dependency installs are cached in `release/.build-windows/.windows-vcpkg-deps.stamp`.
If vcpkg root, triplet, and overlay triplets are unchanged, repeat runs skip the `vcpkg install` step automatically.
Force a reinstall when needed:

```bash
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg" --force-windows-deps
```

Artifacts are written to `release/`:

- `release/SteveModMaker`
- `release/SteveModMakerGUI`
- `release/SteveModMaker.exe`
- `release/SteveModMakerGUI.exe`

The script also bundles required MinGW runtime DLLs next to the Windows `.exe` files.

Quick artifact check:

```bash
ls -lh release/SteveModMaker release/SteveModMakerGUI release/SteveModMaker.exe release/SteveModMakerGUI.exe release/*.dll
```

## AppImage Packaging (Manual)

Automatic AppImage packaging is enabled for Linux x86_64 preset builds when GUI is enabled.
You can also run packaging directly (defaults to `release/`):

```bash
./scripts/build-appimage.sh
```

Optional runtime override:

```bash
APPIMAGE_RUNTIME_FILE=/path/to/runtime-x86_64 ./scripts/build-appimage.sh
```

Optional build-dir override:

```bash
./scripts/build-appimage.sh --build-dir build-appimage
```

## Optional: External `tegra_swizzle`

The project includes a built-in compatibility implementation and works without external `tegra_swizzle`.

If you want to use external `tegra_swizzle`, build it and point CMake at `TEGRA_SWIZZLE_ROOT`.

## Troubleshooting

### `Qt Widgets was not found` during Windows cross-configure

You are likely using a different vcpkg root than the one where `qtbase` was installed.
Use an explicit root:

```bash
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg"
```

If you changed vcpkg root/triplet recently, clear stale Windows cache and rerun:

```bash
rm -rf release/.build-windows
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg"
```

### `Unable to find vcpkg. Set VCPKG_ROOT to your vcpkg root or executable path.`

Set `VCPKG_ROOT` or pass `--vcpkg-root` to the build script with a real path.

Correct example:

```bash
export VCPKG_ROOT="$HOME/vcpkg"
./scripts/build-linux-and-windows.sh --vcpkg-root "$VCPKG_ROOT"
```

### `pwsh: Permission denied` in vcpkg

Fix execute permissions, then retry the vcpkg install/build:

```bash
chmod +x "$HOME"/vcpkg/downloads/tools/powershell-core-*/pwsh
```

If your vcpkg directory is on a `noexec` mount, move it to a normal executable location (for example `~/vcpkg`).

### `gperf ... requires autoconf/autoconf-archive/automake/libtool`

Install those host tools from your distro package manager, then rerun the build.

### Windows `.exe` does not start

Reconfigure + rebuild so CMake copies runtime DLL dependencies next to the `.exe` files:

```powershell
cmake --preset msvc-unified
cmake --build --preset release-msvc-unified --parallel
```

Then run from:

- `release-msvc-unified/Release/SteveModMakerGUI.exe`

Expected after a successful build:

- `release-msvc-unified/Release/platforms/qwindows.dll` (or `qwindowsd.dll` in Debug)

If a DLL/plugin error still appears, share the exact popup text.

### `qt.qpa.plugin: Could not find the Qt platform plugin "windows"`

This means Qt platform plugins were not deployed beside `SteveModMakerGUI.exe`.

First, rebuild with the unified preset:

```powershell
cmake --preset msvc-unified
cmake --build --preset release-msvc-unified --parallel
```

If `release-msvc-unified/Release/platforms/qwindows.dll` is still missing, deploy Qt plugins manually:

```powershell
$gui = ".\release-msvc-unified\Release\SteveModMakerGUI.exe"
$windeploy = "$env:VCPKG_ROOT\installed\x64-windows-dbg\tools\Qt6\bin\windeployqt.exe"
if (!(Test-Path $windeploy)) { $windeploy = "$env:VCPKG_ROOT\installed\x64-windows-rel\tools\Qt6\bin\windeployqt.exe" }
& $windeploy $gui
```

Then run:

```powershell
.\release-msvc-unified\Release\SteveModMakerGUI.exe
```

### The character select screen still says "Steve"

The names and Boxing Ring message come from `ui/message/msg_name.xmsbt` and `ui/param/database/ui_chara_db.prcx`. Both need a current ARCropolis. Check that the generated folder sits directly in `ultimate/mods/` (not one folder deeper) and that no other mod for the same Steve slot is enabled. The Boxing Ring message appears on the stage's screen during a match intro, which Training mode skips.

### GUI cannot find CLI

`SteveModMakerGUI` expects the CLI binary beside it (`SteveModMaker` or `SteveModMaker.exe`).

## Credits

- jam1garner: nutexb, bntx, and some code/models
- itsmeft24: original project and most of the code
- ScanMountGoat: tegra_swizzle
