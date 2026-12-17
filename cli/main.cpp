// aria-cli: plays one audio file from the terminal.
//
//   aria-cli "C:\Music\Some Song.flac"
//
// Roadmap step 1. It's the quickest way to hear changes to the audio layer
// (and later the EQ) without the UI in the way. Press Ctrl+C to stop.

#include "aria/audio/player.hpp"

#include <chrono>
#include <filesystem>
#include <format>
#include <iostream>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

std::string format_time(double seconds) {
    const auto total = static_cast<long>(seconds);
    return std::format("{}:{:02}", total / 60, total % 60);
}

}  // namespace

// On Windows, main()'s argv is in the legacy code page and mangles file names
// with characters outside it. wmain() receives UTF-16, which always works.
#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    // Our strings are UTF-8 (/utf-8); tell the console to display them so.
    SetConsoleOutputCP(CP_UTF8);
#else
int main(int argc, char* argv[]) {
#endif
    if (argc != 2) {
        std::cerr << "usage: aria-cli <audio file>\n";
        return 2;
    }
    const std::filesystem::path file{argv[1]};

    auto player = aria::audio::Player::create();
    if (!player) {
        std::cerr << player.error() << '\n';
        return 1;
    }
    if (auto loaded = player->load(file); !loaded) {
        std::cerr << loaded.error() << '\n';
        return 1;
    }

    const std::u8string name = file.filename().u8string();
    std::cout << "Playing " << std::string(name.begin(), name.end()) << '\n';

    const std::string duration = format_time(player->duration_seconds());
    player->play();
    while (!player->at_end()) {
        std::cout << std::format("\r  {} / {}", format_time(player->position_seconds()), duration)
                  << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    std::cout << "\n";
    return 0;
}
