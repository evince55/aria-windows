# Roadmap

Aria for Windows is a rebuild of [Aria](https://github.com/evince55/Aria), the iPhone app, not a line-by-line translation.
The Swift code and its tests are the **spec**: read what a Swift file does and why, then write the C++ your own way.
Port its tests first so you know when you're done.

Each step builds on the one before. A step is done when its tests pass in CI on Windows.

## Already in the skeleton

- [x] CMake + vcpkg + presets, strict warnings, sanitizers, CI on Windows and Linux
- [x] `aria::core`: the M3U parser and writer (`Services/M3UPlaylist.swift`), with its tests ported
- [x] `aria::audio`: a `Player` that plays one file through miniaudio
- [x] `aria-cli`: plays a file from the terminal
- [x] `app/`: a Qt Quick window with a sidebar, placeholder pages and a working now-playing bar

## 1. Command-line player

Swift reference: `Managers/PlayerManager.swift` (the playback half), `Managers/PlaybackClock.swift`

- [ ] Read `cli/main.cpp` and `audio/src/player.cpp` until every line makes sense
- [ ] Add keyboard controls to `aria-cli`: space to pause, arrows to seek, q to quit
      (Windows: `_kbhit()` / `_getch()` from `<conio.h>`)
- [ ] Play a list of files one after another: the start of a queue

You'll learn: the build tools, RAII, `std::expected`, the gap between the UI thread and the audio thread.

## 2. Equalizer in the command-line player

Swift reference: `Services/AudioEQ.swift`, `Services/AudioEQTap.swift`, `Models/ParametricEQPreset.swift`,
`Services/AutoEQParser.swift`, `Managers/EqualizerState.swift`; tests `AudioEQTests`, `ParametricEQTests`,
`AutoEQParserTests`, `EQPresetTests`

- [ ] Port `AutoEQParser` to `aria::core` with its tests (text parsing, like M3U)
- [ ] Write a custom miniaudio node that runs N biquad filters; insert it between the sound and the output
      (start with miniaudio's `ma_peak2` / `ma_loshelf2` / `ma_hishelf2`, which change settings without clicks via `reinit`)
- [ ] `aria-cli song.flac --eq "Sennheiser HD 600.txt"`: hear it
- [ ] Later: write the biquad maths yourself (the "Audio EQ Cookbook" formulas) and test it against known responses

You'll learn: real-time rules (no allocation, locks or I/O on the audio thread), passing settings across threads
with `std::atomic`, floating-point details such as denormals.

## 3. Library core

Swift reference: `Managers/LocalLibraryManager.swift`, `Services/FolderImporter.swift`, `Models/LocalTrack.swift`,
`Services/VersionedStore.swift`, `Services/AtomicFileWriter.swift`; tests `LocalLibraryManagerTests`,
`FolderImporterTests`, `SchemaStoreTests`

- [ ] Add `taglib` and `sqlite3` to `vcpkg.json`
- [ ] Scan a folder with `std::filesystem::recursive_directory_iterator`; read tags and cover art with TagLib
- [ ] Store tracks in SQLite behind a small RAII wrapper (`Database`, `Statement`) with a schema version
- [ ] Port M3U `resolve` now that a track model exists (the remaining cases in `M3UPlaylistTests.swift`)

You'll learn: wrapping a C API safely, ownership, error handling, schema migrations.

## 4. Real library page in the app

Swift reference: `Views/` (library screens), `Managers/LibrarySearchManager.swift`

- [ ] A `QAbstractListModel` over the library, shown in a QML `ListView`
- [ ] Search box filtering the model; double-click to play
- [ ] "Add folder…" with `FolderDialog` (QtQuick.Dialogs)

You'll learn: Qt's model/view system, signals and slots, keeping the UI thread responsive (scan on a worker thread).

## 5. Equalizer page

Swift reference: the EQ views in `Views/`, `Services/AutoEQCatalog.swift`, `Managers/SavedEQProfilesManager.swift`

- [ ] Sliders for the 10 bands, wired to the audio thread without locks
- [ ] A frequency-response curve drawn from the same biquad maths (QML `Shape` or a `QQuickPaintedItem`)
- [ ] AutoEQ profile search; saved profiles

## 6. Playlists

Swift reference: `Managers/PlaylistsManager.swift`, `Managers/SmartPlaylistsManager.swift`,
`Services/SmartPlaylistEngine.swift`, `Models/SmartPlaylist.swift`; tests `SmartPlaylistEngineTests`,
`PlaylistsManagerTests`, `M3UPlaylistTests`

- [ ] Port `SmartPlaylistEngine` to `aria::core` with its tests
- [ ] Playlists stored in SQLite; M3U import and export in the app

## 7. Servers and Windows integration

Swift reference: `Services/SubsonicClient.swift`, `Models/SubsonicModels.swift`, `Services/StreamResolver.swift`,
`Services/KeychainStore.swift`, `Services/NowPlayingService.swift`

- [ ] Subsonic / Navidrome client (Qt Network or libcurl + a JSON library), with tests against recorded responses
- [ ] Stream into miniaudio through a custom data source
- [ ] Store server passwords in Windows Credential Manager (`CredWriteW` / `CredReadW`)
- [ ] Media keys and the Windows media overlay (`SystemMediaTransportControls`, via C++/WinRT)
- [ ] AAC and ALAC playback through Media Foundation (miniaudio decodes WAV, FLAC and MP3 only)

## Swift → C++ cheat sheet

| Swift | C++ in this project |
|---|---|
| `String?`, `Double?` | `std::optional<std::string>`, `std::optional<double>` |
| `throws` / `Result<T, E>` | `std::expected<T, E>` (`std::unexpected(e)` to fail) |
| `struct` (value type) | `struct` / class with value semantics; copying is cheap or deleted on purpose |
| `final class` + ARC | a class owned by `std::unique_ptr`; `std::shared_ptr` only when ownership is truly shared |
| `deinit` | the destructor (RAII): release resources there and nowhere else |
| `protocol` | an abstract base class, or a C++20 `concept` for templates |
| `enum` with cases | `enum class`; with associated values, `std::variant` |
| `[T]`, `[K: V]`, `Set<T>` | `std::vector<T>`, `std::unordered_map<K, V>`, `std::unordered_set<T>` |
| `@Published var` / `ObservableObject` | `Q_PROPERTY(... NOTIFY changed)` on a `QObject` |
| SwiftUI `View` | a QML file |
| `async` / `await`, `Task { }` | a worker thread (`std::jthread`) or `QtConcurrent::run` + `QFuture` |
| `XCTAssertEqual(a, b)` | `CHECK(a == b)`; `REQUIRE` stops the test on failure |
