# SteveModMaker

**Please don't publish mods made with this tool on GameBanana** unless you add something the tool can't make, like custom voice lines or renders. Anyone can generate the same skin in a few seconds, and every extra post is one more thing people have to scroll past.

SteveModMaker turns a Minecraft skin into a Steve skin mod for Super Smash Bros. Ultimate. It supports outer layers, slim and classic arms, Minecraft capes and Elytra, custom names, and character select artwork rendered from the skin. You can generate a mod for any of Steve's 8 slots and use several generated mods at once.

Current release: `v1.2.4`

## Why not use smash-minecraft-skins?

[smash-minecraft-skins](https://github.com/jam1garner/smash-minecraft-skins) is great if you want to drop something on your Switch and start playing. It builds the skin when you pick Steve, though, and in my group of 4 that meant a 15 second wait every time somebody wanted to play him. Mods from this tool are prebuilt, so Steve loads like any other fighter. This tool can also add capes, and it puts the skin and player name on the character select screen.

There are no custom voice lines. I don't know how to make them sound good without AI, and I don't want to use AI for voices. Steve keeps his normal voice. If enough people want an option to turn it off or use their own clip, I may add one, and pull requests are welcome.

## AI disclosure

Parts of the code in this project were written with LLMs. I'm telling you so you can decide for yourself whether to use it.

## Requirements

To play with the generated mods:

- Super Smash Bros. Ultimate with the Steve DLC, on a modded Switch or an emulator. Tested on game versions 13.0.4 and 13.0.5.
- [ARCropolis](https://github.com/Raytwo/ARCropolis/releases). Its release zip includes Skyline, which it needs. Tested with ARCropolis 4.0.8 and 4.1.1.

To run the tool:

- Windows 11 x64. Everything it needs is in the zip.
- Or Linux x86_64 with an X11 or XWayland session, for the AppImage.
- An internet connection if you load a skin or cape by Minecraft username. Skin files and the bundled capes work offline.

## Download and run

Get the latest build from [Releases](https://github.com/Common-Leap/SteveModMakerGUI/releases) or from [GameBanana](https://gamebanana.com/tools/21999).

The download has two programs. `SteveModMakerGUI` is the one to open. `SteveModMaker` is the command line generator it runs in the background.

### Windows

1. Download `Windows.zip` and extract it to a normal folder, like Downloads.
2. Run `SteveModMakerGUI.exe`.

Keep all the `.exe` and `.dll` files together in that folder.

### Linux

```bash
chmod +x SteveModMaker-*.AppImage
./SteveModMaker-*.AppImage
```

### Installing a generated mod

Copy the generated folder into `ultimate/mods/` on your SD card or emulator SD folder. It has to sit directly in `mods`, not inside another folder. Only enable one Steve mod per slot.

### Capes

Turn on **Add Minecraft Cape**, then pick a bundled official cape, use the cape a Minecraft username has equipped, or browse for a cape PNG.

### Problems

If something breaks, open an issue on [GitHub](https://github.com/Common-Leap/SteveModMakerGUI/issues) with as much detail as you can. I check GitHub, not GameBanana comments.

## CLI usage

```text
SteveModMaker <minecraft_username> [options] <slot_number> [arm_type]
SteveModMaker --skin-file <skin_png_path> [options] <slot_number> [arm_type]
```

- `slot_number`: `1` through `8`
- `arm_type` (optional): `small` or `big`
- `--skin-file` / `-f`: read the skin from a local PNG instead of downloading it by username
- `--player-name` / `-n`: name to show in game (use with `--skin-file`)
- `--patch-subdir` / `-p`: write output under `./<folder_name>/...` instead of `./...`
- `--special-message` / `-m` (optional): Boxing Ring message. Defaults to the username.
- `--cape`: add the username's current Minecraft cape, using a separate cape model template
- `--cape-official <id>`: add one of the bundled official Minecraft capes
- `--cape-file <cape_png_path>`: add a local cape texture: 64x32, 46x22 (OptiFine), 22x17, or a whole-number multiple of one of these
- `--render-png <png_path>`: also save the character select render used for `chara_3` as a PNG
- `--list-capes`: print the IDs `--cape-official` accepts

The player name and special message must be printable ASCII. Options go before `<slot_number>`; only `[arm_type]` may follow it.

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

On Windows, run `.\SteveModMaker.exe` with the same arguments.

### Skins

Skins can be 64x64, legacy 64x32, or HD multiples of either, as 8-bit or 16-bit PNGs. Legacy skins are converted the way Minecraft converts them, which includes hiding a hat layer that has no transparent pixels. When the skin comes from a username, the arm model follows the player's setting in Minecraft.

### Capes

Minecraft capes use a 64x32 texture atlas. The generated cape keeps Minecraft's 10x16x1 proportions and the standard layout: the decorated face at `(1,1)` faces backward, and the face at `(12,1)` rests against Steve's back. Cape mode writes the cape model, a swappable `cape.nutexb` texture, swing motion files, and the ARCropolis config that registers the added files.

In the character select art, the cape hangs from the upper back at Minecraft's 6 degree tilt and uses the same perspective as the body, so only the part past the character's outline shows.

Steve's Elytra uses the same atlas. The back cape hides while the Elytra is out and comes back when recovery ends. A 22x17 cape file has no Elytra part, so Steve keeps the standard Elytra. Without a cape option, the output and model template are the same as before cape support existed.

Skin, cape, and Elytra textures on the model get the same anti-glare color adjustment before sRGB encoding. The cape selector and character select art use the original colors.

### Output

Output goes under `./...` in the current folder, or `./<folder_name>/...` with `--patch-subdir`. `--render-png` takes a `.png` path and creates its folder if needed.

The output includes `ui/message/msg_name.xmsbt`, built from bundled templates (`Resources/msg_name_slot1_template.xmsbt` for slot 1 and `Resources/msg_name_other_slots_template.xmsbt` for slots 2 to 8), and `ui/param/database/ui_chara_db.prcx` for the selected slot.

## Troubleshooting

### The character select screen still says "Steve"

The name and Boxing Ring message come from `ui/message/msg_name.xmsbt` and `ui/param/database/ui_chara_db.prcx`, and both need a current ARCropolis. Check that the generated folder sits directly in `ultimate/mods/` and that no other mod for the same Steve slot is enabled. The Boxing Ring message shows on the stage screen during a match intro, which Training mode skips.

### The GUI can't find the CLI

`SteveModMakerGUI` looks for `SteveModMaker` (or `SteveModMaker.exe`) in its own folder.

## Building from source

### Project layout

- `src/core/`: skin, cape, texture, lighting, and mod generation code shared by both programs
- `src/cli/`: command line entry point
- `src/gui/`: Qt desktop app and bundled cape resources
- `src/generated/`: embedded assets and templates used by the build
- `Resources/`, `Chara_Masks/`, `Templates/`: source assets and model templates

Build dependencies: a C++17 compiler, CMake 3.21+, Ninja, OpenCV, libcurl, RapidJSON, and Qt 6 Widgets for the GUI.

### Linux

Install dependencies.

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

Build:

```bash
git clone https://github.com/Common-Leap/SteveModMakerGUI.git
cd SteveModMakerGUI
cmake --preset release
cmake --build --preset release
```

This writes `release/SteveModMaker` and `release/SteveModMakerGUI`. On Linux x86_64 with the GUI enabled, the preset also runs `scripts/build-appimage.sh` and puts an AppImage in `release/`. To skip it:

```bash
cmake --preset release -DSTEVE_MOD_MAKER_AUTO_APPIMAGE=OFF
cmake --build --preset release
```

CLI only, without Qt:

```bash
cmake -S . -B build-cli -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DSTEVE_MOD_MAKER_BUILD_GUI=OFF \
  -DSTEVE_MOD_MAKER_AUTO_APPIMAGE=OFF
cmake --build build-cli --parallel
```

### Windows 11 (native)

1. Install Visual Studio 2022 with **Desktop development with C++** (MSVC and the Windows SDK), CMake 3.21+, and Git.
2. Open `x64 Native Tools Command Prompt for VS 2022` or `Developer PowerShell for VS 2022`.
3. Clone vcpkg and this repo:

```powershell
git clone https://github.com/microsoft/vcpkg C:\vcpkg
git clone https://github.com/Common-Leap/SteveModMakerGUI.git C:\src\SteveModMakerGUI
cd C:\src\SteveModMakerGUI
```

4. Bootstrap vcpkg and set the environment (first time only):

```powershell
C:\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT="C:\vcpkg"
$tripletOverlay = (Resolve-Path .\cmake\vcpkg-triplets).Path
```

5. Install dependencies once. This triplet covers both Release and Debug, so nothing gets built twice:

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install --overlay-triplets="$tripletOverlay" `
  opencv4:x64-windows-dbg curl:x64-windows-dbg rapidjson:x64-windows-dbg qtbase:x64-windows-dbg
```

For Release builds only, use the release triplet instead:

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install --overlay-triplets="$tripletOverlay" `
  opencv4:x64-windows-rel curl:x64-windows-rel rapidjson:x64-windows-rel qtbase:x64-windows-rel
```

6. Configure and build:

```powershell
cmake --preset msvc-unified
cmake --build --preset release-msvc-unified --parallel
cmake --build --preset debug-msvc-unified --parallel
```

Release only:

```powershell
cmake --preset release-msvc
cmake --build --preset release-msvc --parallel
```

For later builds, rerun just the `cmake --build` lines. Rerun `cmake --preset msvc-unified` first if you changed `CMakeLists.txt` or CMake or vcpkg settings, and set `$env:VCPKG_ROOT="C:\vcpkg"` again in each new shell. `vcpkg install` only needs rerunning when the dependencies, triplet, or overlay triplets change.

Output:

- `release-msvc-unified/Release/SteveModMaker.exe` and `SteveModMakerGUI.exe`
- `release-msvc-unified/Debug/SteveModMaker.exe` and `SteveModMakerGUI.exe`
- `release-msvc/Release/SteveModMaker.exe` and `SteveModMakerGUI.exe` (release only preset)

CLI only, the fastest first install:

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install --overlay-triplets="$tripletOverlay" `
  opencv4:x64-windows-rel curl:x64-windows-rel rapidjson:x64-windows-rel

cmake --preset release-msvc-cli
cmake --build --preset release-msvc-cli --parallel
```

This writes `release-msvc-cli/Release/SteveModMaker.exe`.

### Linux and Windows builds from Linux

This builds the Linux and Windows CLI and GUI in one run.

Install the cross toolchain.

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

Set up vcpkg:

```bash
git clone https://github.com/microsoft/vcpkg.git "$HOME/vcpkg"
"$HOME/vcpkg/bootstrap-vcpkg.sh"
test -x "$HOME/vcpkg/vcpkg" && echo "vcpkg OK"
```

Build:

```bash
cd SteveModMakerGUI
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg"
```

Add `--skip-linux` for Windows builds only. The script writes `release/SteveModMaker`, `release/SteveModMakerGUI`, `release/SteveModMaker.exe`, and `release/SteveModMakerGUI.exe`, and copies the MinGW runtime DLLs next to the `.exe` files:

```bash
ls -lh release/SteveModMaker release/SteveModMakerGUI release/SteveModMaker.exe release/SteveModMakerGUI.exe release/*.dll
```

The Windows dependency install is recorded in `release/.build-windows/.windows-vcpkg-deps.stamp`, so later runs skip `vcpkg install` when the vcpkg root, triplet, and overlay triplets haven't changed. To force a reinstall:

```bash
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg" --force-windows-deps
```

### AppImage

Preset builds on Linux x86_64 with the GUI make an AppImage automatically. To package by hand (defaults to `release/`):

```bash
./scripts/build-appimage.sh
./scripts/build-appimage.sh --build-dir build-appimage
APPIMAGE_RUNTIME_FILE=/path/to/runtime-x86_64 ./scripts/build-appimage.sh
```

### External `tegra_swizzle`

The project has a built-in implementation and doesn't need `tegra_swizzle`. To use the external library instead, build it and point CMake at `TEGRA_SWIZZLE_ROOT`.

### Build troubleshooting

#### `Qt Widgets was not found` during Windows cross-configure

You are probably using a different vcpkg root from the one `qtbase` was installed into. Pass the root explicitly:

```bash
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg"
```

If you recently changed the vcpkg root or triplet, clear the Windows cache and rerun:

```bash
rm -rf release/.build-windows
./scripts/build-linux-and-windows.sh --vcpkg-root "$HOME/vcpkg"
```

#### `Unable to find vcpkg. Set VCPKG_ROOT to your vcpkg root or executable path.`

Set `VCPKG_ROOT` or pass `--vcpkg-root` with a real path:

```bash
export VCPKG_ROOT="$HOME/vcpkg"
./scripts/build-linux-and-windows.sh --vcpkg-root "$VCPKG_ROOT"
```

#### `pwsh: Permission denied` in vcpkg

```bash
chmod +x "$HOME"/vcpkg/downloads/tools/powershell-core-*/pwsh
```

If vcpkg is on a `noexec` mount, move it somewhere executable, such as `~/vcpkg`.

#### `gperf ... requires autoconf/autoconf-archive/automake/libtool`

Install those tools from your distro's package manager and rerun the build.

#### A Windows `.exe` built from source doesn't start

Reconfigure and rebuild so CMake copies the runtime DLLs next to the `.exe` files:

```powershell
cmake --preset msvc-unified
cmake --build --preset release-msvc-unified --parallel
```

Run `release-msvc-unified/Release/SteveModMakerGUI.exe`. After a good build, `release-msvc-unified/Release/platforms/qwindows.dll` exists (`qwindowsd.dll` in Debug). If a DLL or plugin error still shows up, open an issue with the exact popup text.

#### `qt.qpa.plugin: Could not find the Qt platform plugin "windows"`

The Qt platform plugins weren't copied next to `SteveModMakerGUI.exe`. Rebuild with the unified preset as above. If `platforms/qwindows.dll` is still missing, deploy the plugins by hand:

```powershell
$gui = ".\release-msvc-unified\Release\SteveModMakerGUI.exe"
$windeploy = "$env:VCPKG_ROOT\installed\x64-windows-dbg\tools\Qt6\bin\windeployqt.exe"
if (!(Test-Path $windeploy)) { $windeploy = "$env:VCPKG_ROOT\installed\x64-windows-rel\tools\Qt6\bin\windeployqt.exe" }
& $windeploy $gui
.\release-msvc-unified\Release\SteveModMakerGUI.exe
```

## Credits

- itsmeft24: the original Windows CLI project and most of the code
- jam1garner: nutexb, bntx, the outer layer models, and other code
- nanobuds: help in the Smash Ultimate modding Discord
- ScanMountGoat: tegra_swizzle
