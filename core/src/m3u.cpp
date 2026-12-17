#include "aria/core/m3u.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <system_error>

namespace aria::m3u {
namespace {

constexpr std::string_view kExtInf = "#EXTINF:";
constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";

// Spaces and tabs only, like Swift's CharacterSet.whitespaces.
std::string_view trim(std::string_view s) noexcept {
    const auto first = s.find_first_not_of(" \t");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = s.find_last_not_of(" \t");
    return s.substr(first, last - first + 1);
}

bool starts_with_ignoring_case(std::string_view s, std::string_view prefix) noexcept {
    if (s.size() < prefix.size()) {
        return false;
    }
    return std::equal(prefix.begin(), prefix.end(), s.begin(), [](char a, char b) {
        // ASCII-only folding is enough for directive names like "#EXTINF:".
        const auto lower = [](char c) {
            return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        };
        return lower(a) == lower(b);
    });
}

// The whole string must be a number, as with Swift's Double(String).
std::optional<double> parse_double(std::string_view s) noexcept {
    double value = 0.0;
    const auto* end = s.data() + s.size();
    const auto [ptr, ec] = std::from_chars(s.data(), end, value);
    if (ec != std::errc{} || ptr != end) {
        return std::nullopt;
    }
    return value;
}

// Calls `fn(line)` for every line, splitting on '\n' and '\r'. A CRLF pair
// produces an empty line in between, which the caller skips like any blank.
template <typename Fn>
void for_each_line(std::string_view text, Fn&& fn) {
    while (!text.empty()) {
        const auto end = text.find_first_of("\r\n");
        fn(text.substr(0, end));
        if (end == std::string_view::npos) {
            break;
        }
        text.remove_prefix(end + 1);
    }
}

}  // namespace

std::string_view Entry::file_name() const noexcept {
    const std::string_view p = path;
    const auto slash = p.find_last_of("/\\");
    return slash == std::string_view::npos ? p : p.substr(slash + 1);
}

std::string_view describe(ParseError error) noexcept {
    switch (error) {
        case ParseError::no_entries:
            return "No playable entries found in that playlist file.";
    }
    return "Unknown playlist error.";
}

std::expected<std::vector<Entry>, ParseError> parse(std::string_view text) {
    if (text.starts_with(kUtf8Bom)) {
        text.remove_prefix(kUtf8Bom.size());
    }

    std::vector<Entry> entries;
    // Metadata from the latest #EXTINF line, waiting for its path line.
    Entry pending;

    for_each_line(text, [&](std::string_view raw_line) {
        const auto line = trim(raw_line);
        if (line.empty()) {
            return;
        }

        if (line.starts_with('#')) {
            if (!starts_with_ignoring_case(line, kExtInf)) {
                return;  // #EXTM3U, #PLAYLIST:, and other directives
            }
            // "#EXTINF:213,Artist - Title". The duration may be -1 or absent.
            const auto payload = line.substr(kExtInf.size());
            const auto comma = payload.find(',');

            if (const auto secs = parse_double(trim(payload.substr(0, comma))); secs && *secs > 0) {
                pending.duration_seconds = secs;
            }
            if (comma != std::string_view::npos) {
                const auto label = trim(payload.substr(comma + 1));
                if (const auto dash = label.find(" - "); dash != std::string_view::npos) {
                    pending.artist = std::string(label.substr(0, dash));
                    pending.title = std::string(label.substr(dash + 3));
                } else if (!label.empty()) {
                    pending.title = std::string(label);
                }
            }
            return;
        }

        pending.path = std::string(line);
        entries.push_back(std::move(pending));
        pending = Entry{};  // #EXTINF applies only to the next path
    });

    if (entries.empty()) {
        return std::unexpected(ParseError::no_entries);
    }
    return entries;
}

std::string write(const std::vector<WriteItem>& items) {
    std::string out = "#EXTM3U\n";
    for (const auto& item : items) {
        // Swift's rounded() rounds halves away from zero; so does std::lround.
        const long secs = item.duration_seconds ? std::lround(*item.duration_seconds) : -1;
        out += std::format("#EXTINF:{},{} - {}\n{}\n", secs, item.artist, item.title, item.path);
    }
    return out;
}

}  // namespace aria::m3u
