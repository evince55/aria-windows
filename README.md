# Aria for Windows

A Windows desktop rebuild of [Aria](https://github.com/evince55/Aria), the iPhone music player for music you already own,
written in modern C++ with Qt Quick.

It's also a C++ learning project: the iPhone app's Swift code and tests are the spec, and this repository rebuilds
it step by step. See **[docs/ROADMAP.md](docs/ROADMAP.md)** for the steps and a Swift → C++ cheat sheet.

**Status:** skeleton. It plays a WAV, FLAC or MP3 file dropped onto the window or passed on the command line.

## Layout

| Folder | What it is | Depends on |
|---|---|---|
| `core/` | Aria's pure logic: playlists, parsers, library rules. Standard C++ only. | nothing |
| `audio/` | Playback through miniaudio; later the EQ. | miniaudio |
| `cli/` | `aria-cli`: plays a file from the terminal. | `audio` |
| `app/` | The desktop app: QML screens + thin C++ glue. | Qt 6, `core`, `audio` |
| `tests/` | Catch2 unit tests. | Catch2, `core` |
| `third_party/` | The one file that compiles miniaudio's implementation. | |

Rule of thumb: if it can be tested without a window or a sound card, it belongs in `core/`.

## Set up a Windows PC (once)

1. **Visual Studio 2022 or later** (Community is free) with the **Desktop development with C++** workload.
   That includes the MSVC compiler, CMake and Ninja.
2. **vcpkg**, the package manager that fetches miniaudio and Catch2:
   ```powershell
   git clone https://github.com/microsoft/vcpkg C:\dev\vcpkg
   C:\dev\vcpkg\bootstrap-vcpkg.bat -disableMetrics
   [Environment]::SetEnvironmentVariable("VCPKG_ROOT", "C:\dev\vcpkg", "User")
   ```
3. **Qt 6.8 LTS** from the [Qt Online Installer](https://www.qt.io/download-open-source) (free Qt account needed).
   Under your Qt version, tick **MSVC 2022 64-bit**. Then tell CMake where it is (use your real version number):
   ```powershell
   [Environment]::SetEnvironmentVariable("CMAKE_PREFIX_PATH", "C:\Qt\6.8.3\msvc2022_64", "User")
   ```
   Restart Visual Studio and any terminals so they see the new variables.

Without Qt, everything except the app still builds (CMake prints a warning and skips `app/`).

## Build and run

**In Visual Studio:** *File → Open → Folder…*, pick this folder, choose **Windows Debug** in the toolbar's
configuration list, then *Build → Build All*. Pick `Aria.exe`, `aria-cli.exe` or the tests as the startup item.

**From a terminal:** open **Developer PowerShell for VS** (it puts the compiler on `PATH`), then:

```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug
ctest --preset windows-debug
```

Run them:

```powershell
.\build\windows-debug\cli\aria-cli.exe "C:\Music\Some Song.flac"
.\build\windows-debug\app\Aria.exe
```

If `Aria.exe` complains about missing `Qt6*.dll` files, put Qt on `PATH` for that terminal
(`$env:PATH = "C:\Qt\6.8.3\msvc2022_64\bin;" + $env:PATH`) or copy the DLLs next to the exe with
`C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe .\build\windows-debug\app\Aria.exe`.

### Presets

| Preset | Use it for |
|---|---|
| `windows-debug` | Everyday development |
| `windows-asan` | Hunting memory bugs: Debug + AddressSanitizer |
| `windows-release` | Optimised build with debug info, for checking performance |
| `linux` | GCC + AddressSanitizer + UBSan; what CI runs on Linux |

## Rules the build enforces

- **C++23**, warnings as errors (`/W4 /WX` on MSVC; `-Wall -Wextra -Wconversion …` on GCC).
  Fix warnings; don't silence them.
- **Every change keeps CI green** on Windows and Linux (`.github/workflows/ci.yml`).
- **Strings are UTF-8** inside the program. Convert at the edges: `std::filesystem::path` and the `…W` Win32
  functions for file names, `QString` in the app.

## License

MIT, like Aria. See [LICENSE](LICENSE).
