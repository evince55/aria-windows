// Ported from Aria's Tests/M3UPlaylistTests.swift (the parse and write cases).
// The resolve cases come over with M3U resolve itself; see docs/ROADMAP.md.

#include "aria/core/m3u.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <ranges>

using aria::m3u::Entry;
using aria::m3u::ParseError;
using aria::m3u::WriteItem;

namespace {

std::vector<std::string_view> file_names(const std::vector<Entry>& entries) {
    std::vector<std::string_view> names;
    std::ranges::transform(entries, std::back_inserter(names), &Entry::file_name);
    return names;
}

}  // namespace

// MARK: - Parse

TEST_CASE("parse: extended M3U with metadata", "[m3u]") {
    const auto entries = aria::m3u::parse(
        "#EXTM3U\n"
        "#EXTINF:213,Prince - Purple Rain\n"
        "/Users/me/Music/purple.flac\n"
        "#EXTINF:180,Jay-Z - 4:44\n"
        "444.m4a\n");

    REQUIRE(entries);
    REQUIRE(entries->size() == 2);
    CHECK((*entries)[0].artist == "Prince");
    CHECK((*entries)[0].title == "Purple Rain");
    CHECK((*entries)[0].duration_seconds == 213.0);
    CHECK((*entries)[0].file_name() == "purple.flac");
    CHECK((*entries)[1].file_name() == "444.m4a");
}

TEST_CASE("parse: simple M3U, paths only", "[m3u]") {
    const auto entries = aria::m3u::parse("a.mp3\nb.flac\n");

    REQUIRE(entries);
    CHECK(file_names(*entries) == std::vector<std::string_view>{"a.mp3", "b.flac"});
    CHECK_FALSE((*entries)[0].title.has_value());
}

TEST_CASE("parse: CRLF, blank lines and unknown directives", "[m3u]") {
    const auto entries =
        aria::m3u::parse("#EXTM3U\r\n\r\n#PLAYLIST:Mine\r\n#EXTINF:-1,No Duration\r\nx.mp3\r\n");

    REQUIRE(entries);
    REQUIRE(entries->size() == 1);
    CHECK((*entries)[0].file_name() == "x.mp3");
    CHECK_FALSE((*entries)[0].duration_seconds.has_value());  // -1 means unknown
    CHECK((*entries)[0].title == "No Duration");
}

TEST_CASE("parse: metadata does not leak to later entries", "[m3u]") {
    const auto entries = aria::m3u::parse(
        "#EXTINF:100,A - One\n"
        "one.mp3\n"
        "two.mp3\n");

    REQUIRE(entries);
    CHECK((*entries)[0].title == "One");
    CHECK_FALSE((*entries)[1].title.has_value());  // #EXTINF applies only to the next path
    CHECK_FALSE((*entries)[1].duration_seconds.has_value());
}

TEST_CASE("parse: empty or comments only is an error", "[m3u]") {
    const auto entries = aria::m3u::parse("#EXTM3U\n\n");

    REQUIRE_FALSE(entries);
    CHECK(entries.error() == ParseError::no_entries);
}

// New for Windows: not in the Swift tests.

TEST_CASE("parse: Windows paths and a UTF-8 byte-order mark", "[m3u][windows]") {
    // Notepad and many Windows players save M3U8 with a BOM and backslashes.
    const auto entries = aria::m3u::parse(
        "\xEF\xBB\xBF#EXTM3U\r\n"
        "#EXTINF:90,Artist - Title\r\n"
        "C:\\Users\\me\\Music\\song.flac\r\n");

    REQUIRE(entries);
    REQUIRE(entries->size() == 1);
    CHECK((*entries)[0].file_name() == "song.flac");
    CHECK((*entries)[0].title == "Title");
}

// MARK: - Write

TEST_CASE("write: extended M3U with bare file names", "[m3u]") {
    const auto text = aria::m3u::write({
        WriteItem{.title = "Purple Rain", .artist = "Prince", .duration_seconds = 213, .path = "purple.flac"},
    });

    CHECK(text.starts_with("#EXTM3U\n"));
    CHECK(text.contains("#EXTINF:213,Prince - Purple Rain"));
    CHECK(text.contains("\npurple.flac\n"));
}

TEST_CASE("write: unknown duration is written as -1", "[m3u]") {
    const auto text = aria::m3u::write({
        WriteItem{.title = "T", .artist = "A", .duration_seconds = std::nullopt, .path = "vid00000001"},
    });

    CHECK(text.contains("#EXTINF:-1,A - T"));
    CHECK(text.contains("\nvid00000001\n"));
}

TEST_CASE("write then parse round-trips", "[m3u]") {
    const std::vector<WriteItem> items{
        {.title = "One", .artist = "A", .duration_seconds = 200, .path = "one.flac"},
        {.title = "Two", .artist = "B", .duration_seconds = 199.6, .path = "two.mp3"},
    };

    const auto entries = aria::m3u::parse(aria::m3u::write(items));

    REQUIRE(entries);
    REQUIRE(entries->size() == 2);
    CHECK((*entries)[0] == Entry{.path = "one.flac", .title = "One", .artist = "A", .duration_seconds = 200});
    CHECK((*entries)[1].duration_seconds == 200.0);  // 199.6 rounds to 200 on write
}
