# Building and testing

Build the desktop application with the repository's native dependencies and packaging frontends. The root `BUILD.md` is the detailed command reference; this page explains the supported paths and their prerequisites.

## Source preparation

Use a complete checkout and initialize the pinned AdvancedKeyboard dependency:

```sh
git submodule update --init --recursive
python Integrations/AdvancedKeyboard/dependency.py --check
```

Do not replace bundled LVGL, SDL3, or other native dependencies with arbitrary system releases. Maintain separate build trees for each compiler/architecture. CMake **3.24+** is required; release workflows use **CMake/CTest/CPack 4.5.1** together.

Initial preparation needs internet access for pinned tool downloads and language runtimes. Generated/downloaded build inputs do not become additional maintained copies of AdvancedKeyboard.

## Desktop build targets

| Target application | Installer | Build host/path |
| --- | --- | --- |
| Windows x64 | `windows-x64-setup.exe` | Windows x64 MSVC environment. |
| Windows x86 | `windows-x86-setup.exe` | Windows MSVC x86 environment; `x32` is an architecture alias. |
| Linux x86_64 | `Linux-x86_64.deb` | Prepared Ubuntu x86_64 environment. |
| Linux ARM64 | `Linux-arm64.deb` | Cross-built on Ubuntu x86_64; suitable target ABI required. |
| macOS Intel | `macOS-x86_64.pkg` | OSXCross on Linux, then native disposable Mac installer validation. |
| macOS Apple Silicon | `macOS-arm64.pkg` | OSXCross on Linux, then native disposable Mac installer validation. |

Full filenames also contain the product name and version. Linux can additionally produce portable archives. Installer architecture is independent of the device firmware target chosen in the editor.

## Windows prerequisites

- Windows 10/11 x64 development host.
- Visual Studio 2022/2026 or Build Tools with **Desktop development with C++**, x86/x64 MSVC tools, and a Windows SDK for CMake builds.
- CMake 4.5.1, Ninja, Python 3.10+ with pip/venv, and Rust/Cargo.
- Rust Windows targets `x86_64-pc-windows-msvc` and `i686-pc-windows-msvc`.
- NSIS 3.12 for the tested CPack setup workflow.

The checked-in `UICreator.sln` specifically uses **v145** and therefore needs Visual Studio 2026/Build Tools with that toolset. The solution's `x86` configuration maps to `Win32` in native projects.

Font/image conversion is native C++17. Node.js, npm, Pillow, and external Python conversion processes are not prerequisites for those converters. Rust builds linked imagequant/resvg libraries. A separate packaged Python helper supports firmware project creation; the build prepares it automatically.

### Build and stage the applications

From ordinary PowerShell at the repository root:

```powershell
./Packaging/BuildWindows.ps1 -Architecture both
```

Use `-Architecture x64` or `x86` for one architecture. The frontend loads the matching compiler environment, builds the tools and Windows SDK, stages the payload, and checks native architecture consistency.

Default locations:

| Content | Directory |
| --- | --- |
| Build caches | `build/windows-architectures/x64` and `x86` |
| Verified payloads | `build/windows-installer/payload/x64` and `x86` |
| Release SDK inputs | `build/professional/packages` |
| Setup outputs | `build/windows-installer/packages` |

For direct CMake development, use an x64 Visual Studio developer shell:

```sh
cmake -S . -B build/manual-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DUICREATOR_WINDOWS_ARCH=x64 -DBUILD_TESTING=ON
cmake --build build/manual-x64 --parallel 6
ctest --test-dir build/manual-x64 -C Release --output-on-failure
```

Use a separate x86 developer environment/build directory and `UICREATOR_WINDOWS_ARCH=x86` for 32-bit output. CMake rejects a compiler/option architecture mismatch.

### Windows installers

Packaging uses **CPack with NSIS**. It does not use Inno Setup. Release installers need current SDK archives/checksum sidecars and matching Corpus Workbench setup files with their producer records.

After preparing those inputs and staging both payloads:

```powershell
./Packaging/BuildInstaller.ps1 -Architecture both -CorpusWorkbenchInstaller 'C:/release/CorpusWorkbench-1.0.2-windows-x64-setup.exe' -CorpusWorkbenchInstallerX86 'C:/release/CorpusWorkbench-1.0.2-windows-x86-setup.exe' -TestInstaller -SmokeApplications
```

Replace the example Workbench paths/version with the matching release's actual inputs. `-TestInstaller` verifies isolated installation, payload hashes, and uninstall behavior. Normal installation shares Corpus Workbench with ESP-OS and leaves it installed when Creator is uninstalled.

Configured CMake orchestration also exposes `UICreatorWindowsBoth` followed by `UICreatorWindowsInstaller`. The plain `package` target creates the configured architecture's ZIP, not the full pair of setup installers.

## Linux and Raspberry Pi ARM64

The release frontend uses Ubuntu **x86_64**, including WSL2. It prepares pinned compilers, CMake, Rust, Python, and Ubuntu 22.04 target sysroots in a private cache. It cross-compiles ARM64; it is not a native ARM-host bootstrap.

Install host packages as described in `BUILD.md`, including build tools, Ninja, Python, binutils, QEMU/binfmt for ARM execution checks, and desktop packaging dependencies. The build's source mirror/cache defaults to `/var/tmp/lvgl-ui-desktop`.

A development build without bundled release SDK archives:

```sh
sh Packaging/BuildLinux.sh --prepare --architecture x86_64 --without-sdks --jobs 6
python3 Packaging/BuildLinuxCheck.py --architecture x86_64
```

Complete release builds require the flat SDK input directory documented in `BUILD.md`:

```sh
SDK_DIR=/absolute/path/to/sdk-inputs
sh Packaging/BuildLinux.sh --prepare --architecture x86_64 --jobs 6 --sdk-directory "$SDK_DIR"
sh Packaging/BuildLinux.sh --prepare --architecture aarch64 --jobs 6 --skip-sync --sdk-directory "$SDK_DIR"
python3 Packaging/BuildLinuxCheck.py --architecture x86_64
python3 Packaging/BuildLinuxCheck.py --architecture aarch64
```

Run these sequentially when sharing the default source mirror. `--skip-sync` is appropriate only for an unchanged source snapshot. Omit it after edits.

Package the prepared x64 build:

```sh
BASE=/var/tmp/lvgl-ui-desktop
CMAKE_TOOL="$BASE/tools/cmake-4.5.1-linux-x86_64/bin/cmake"
python3 Packaging/PackageLinux.py --build-directory "$BASE/build-x86_64-gcc11" --architecture x86_64 --cmake "$CMAKE_TOOL" --output "$PWD/build/linux-desktop/packages"
```

For ARM64, use `build-aarch64-gcc11`, `--architecture aarch64`, and add `--emulator qemu-aarch64 --sysroot "$BASE/sysroots/arm64"`. Package verification audits ELF architecture, permissions, runtime dependencies, resources, and application smoke runs. QEMU execution is useful coverage but does not validate Raspberry Pi display hardware.

## macOS cross-builds

On Linux x86_64/Ubuntu WSL2, the preparation frontend downloads its pinned SDK/OSXCross tools. Python 3.12+ and Git are host prerequisites. The application deployment target is macOS **13.5+**.

```sh
sh Packaging/BuildMacOS.sh --prepare --install-dependencies --architecture both --jobs 6 --package --output "$PWD/build/macos-desktop/packages"
```

The command prepares prerequisites and may require administrative access for host package installation. Use `--architecture x86_64` or `arm64` for a single target; omit `--prepare` after the cache is ready. Normal builds refresh the source mirror.

The cross-build produces verified application transfer archives. A separate **macOS native installers** workflow runs CPack/productbuild and installation tests on disposable matching-architecture Mac runners to create `.pkg` installers. Linux cannot execute the Mac binaries. Current package signatures are ad-hoc/unsigned; Developer ID signing and notarization are separate release work.

## Test coverage

Enable `BUILD_TESTING=ON`, build the test executables, then run CTest with the selected build directory/configuration. Staging only the release applications does not build every test.

```sh
ctest --test-dir build/manual-x64 -C Release -N
ctest --test-dir build/manual-x64 -C Release --output-on-failure --parallel 4
ctest --test-dir build/manual-x64 -C Release -L micropython --output-on-failure
ctest --test-dir build/manual-x64 -C Release -L xml --output-on-failure
```

The suite includes serialization, exports, runtimes, editor input, events, variables, themes, assets, and device-profile checks. Additional coverage has explicit prerequisites:

| Coverage | Prerequisite |
| --- | --- |
| Six-version LVGL generator/runtime matrix | Run `python Tests/Integration/CodeGeneration/Versions/DownloadSources.py`, then configure `UICREATOR_TEST_LVGL_VERSIONS=ON`. |
| Real MicroPython binding execution | Configure `UICREATOR_MICROPYTHON_EXECUTABLE` with a compatible LVGL-enabled interpreter; Windows can use the documented WSL setting. |
| Device firmware builds | Install the matching ESP-IDF, Arduino, or Pico SDK/toolchain. |
| Visual comparisons | Use explicitly reviewed baselines with the same fonts, renderer, and LVGL configuration. |

Check `ctest -N` to see what is registered. Missing optional sources/interpreters can leave coverage unregistered; a passing smaller suite does not prove the complete matrix ran.

## Release and developer references

The source repository's `BUILD.md` covers all SDK archive inputs, installer-only collection, manifests/checksums, and troubleshooting. `Docs/CI.md`, `Tests/README.md`, and `Packaging/MACOS.md` document CI and specialist checks. Publishing a release is a separate action after successful builds and verification.

- [Runtime libraries](Runtime-Libraries)
- [Exporting projects](Exporting-Projects)
- [Troubleshooting](Troubleshooting)
