#pragma once

// Reading and writing M3U / M3U8 playlists.
//
// Ported from Aria's Services/M3UPlaylist.swift. Matching parsed entries
// against the library (M3UPlaylist.resolve) is not ported yet: it needs the
// library's track model first. See docs/ROADMAP.md.

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace aria::m3u {

// One parsed entry: the path as written, plus #EXTINF metadata when present.
struct Entry {
    std::string path;
    std::optional<std::string> title;
    std::optional<std::string> artist;
    std::optional<double> duration_seconds;

    // Last component of `path`, split on '/' or '\\' (Windows playlists use
    // backslashes). This is the key Aria matches library tracks on.
    [[nodiscard]] std::string_view file_name() const noexcept;

    bool operator==(const Entry&) const = default;
};

enum class ParseError {
    no_entries,  // nothing playable: empty, or only comments and directives
};

[[nodiscard]] std::string_view describe(ParseError error) noexcept;

// Parses M3U/M3U8 text (UTF-8). Understands `#EXTINF:<secs>,<artist> - <title>`,
// skips other comments and directives, accepts LF and CRLF line endings, and
// ignores a leading UTF-8 byte-order mark.
[[nodiscard]] std::expected<std::vector<Entry>, ParseError> parse(std::string_view text);

// What `write` needs to know about one track.
struct WriteItem {
    std::string title;
    std::string artist;
    std::optional<double> duration_seconds;  // unknown -> written as -1
    std::string path;                        // usually a bare file name
};

// Serializes tracks as extended M3U, one #EXTINF line plus one path line each,
// with a trailing newline.
[[nodiscard]] std::string write(const std::vector<WriteItem>& items);

}  // namespace aria::m3u
