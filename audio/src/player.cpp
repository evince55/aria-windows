#include "aria/audio/player.hpp"

#include <miniaudio.h>

#include <format>
#include <utility>

namespace aria::audio {
namespace {

std::string describe(ma_result result, std::string_view what) {
    return std::format("{}: {}", what, ma_result_description(result));
}

// path::string() converts to the Windows "ANSI" code page and throws on
// characters it can't represent (Japanese titles on an English system, say).
// u8string() always works, so error messages use that.
std::string to_utf8(const std::filesystem::path& path) {
    const std::u8string utf8 = path.u8string();
    return {utf8.begin(), utf8.end()};
}

}  // namespace

void Player::EngineDeleter::operator()(ma_engine* engine) const noexcept {
    ma_engine_uninit(engine);
    delete engine;
}

void Player::SoundDeleter::operator()(ma_sound* sound) const noexcept {
    ma_sound_uninit(sound);
    delete sound;
}

std::expected<Player, std::string> Player::create() {
    auto engine = std::make_unique<ma_engine>();
    if (const ma_result result = ma_engine_init(nullptr, engine.get()); result != MA_SUCCESS) {
        // Not initialised, so release the memory without calling uninit.
        return std::unexpected(describe(result, "Couldn't open the audio device"));
    }
    return Player(std::unique_ptr<ma_engine, EngineDeleter>(engine.release()));
}

Player::Player(std::unique_ptr<ma_engine, EngineDeleter> engine) noexcept : engine_(std::move(engine)) {}

Player::Player(Player&&) noexcept = default;
Player& Player::operator=(Player&&) noexcept = default;
Player::~Player() = default;

std::expected<void, std::string> Player::load(const std::filesystem::path& file) {
    sound_.reset();  // stop and free the previous track first

    auto sound = std::make_unique<ma_sound>();
    // STREAM decodes from disk as it plays instead of loading the whole file
    // into memory first: the right choice for songs.
    constexpr ma_uint32 flags = MA_SOUND_FLAG_STREAM;

#ifdef _WIN32
    // Windows paths are UTF-16. The wide (_w) API opens any file name,
    // including ones with characters outside the current code page.
    const ma_result result =
        ma_sound_init_from_file_w(engine_.get(), file.c_str(), flags, nullptr, nullptr, sound.get());
#else
    const ma_result result =
        ma_sound_init_from_file(engine_.get(), file.c_str(), flags, nullptr, nullptr, sound.get());
#endif

    if (result != MA_SUCCESS) {
        return std::unexpected(describe(result, "Couldn't open " + to_utf8(file.filename())));
    }
    sound_.reset(sound.release());
    return {};
}

void Player::play() {
    if (sound_) {
        ma_sound_start(sound_.get());
    }
}

void Player::pause() {
    if (sound_) {
        ma_sound_stop(sound_.get());  // stop keeps the position; start resumes
    }
}

void Player::seek(double seconds) {
    if (sound_) {
        ma_sound_seek_to_second(sound_.get(), static_cast<float>(seconds));
    }
}

bool Player::has_track() const noexcept {
    return sound_ != nullptr;
}

bool Player::is_playing() const noexcept {
    return sound_ && ma_sound_is_playing(sound_.get());
}

bool Player::at_end() const noexcept {
    return sound_ && ma_sound_at_end(sound_.get());
}

double Player::position_seconds() const noexcept {
    float seconds = 0.0f;
    if (sound_) {
        ma_sound_get_cursor_in_seconds(sound_.get(), &seconds);
    }
    return seconds;
}

double Player::duration_seconds() const noexcept {
    float seconds = 0.0f;
    if (sound_) {
        ma_sound_get_length_in_seconds(sound_.get(), &seconds);
    }
    return seconds;
}

}  // namespace aria::audio
