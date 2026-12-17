#pragma once

// Plays one audio file at a time through miniaudio.
//
// This is the Windows counterpart of the AVPlayer half of Aria's
// Managers/PlayerManager.swift, kept deliberately small. The queue, the EQ
// and gapless playback are later steps in docs/ROADMAP.md.

#include <expected>
#include <filesystem>
#include <memory>
#include <string>

// miniaudio's types, declared here so this header doesn't pull in all of
// miniaudio.h. Only player.cpp needs the full definitions.
struct ma_engine;
struct ma_sound;

namespace aria::audio {

class Player {
public:
    // Opens the default output device. Fails if there's no usable device.
    [[nodiscard]] static std::expected<Player, std::string> create();

    // Move-only: one Player owns one device. Copying would mean two owners.
    Player(Player&&) noexcept;
    Player& operator=(Player&&) noexcept;
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    ~Player();

    // Replaces the current track with `file`, paused at the start.
    // Supported formats today: WAV, FLAC, MP3 (miniaudio's built-in decoders).
    [[nodiscard]] std::expected<void, std::string> load(const std::filesystem::path& file);

    void play();
    void pause();
    void seek(double seconds);

    [[nodiscard]] bool has_track() const noexcept;
    [[nodiscard]] bool is_playing() const noexcept;
    [[nodiscard]] bool at_end() const noexcept;
    [[nodiscard]] double position_seconds() const noexcept;
    [[nodiscard]] double duration_seconds() const noexcept;

private:
    // Calls ma_engine_uninit / ma_sound_uninit, then frees the memory.
    struct EngineDeleter {
        void operator()(ma_engine*) const noexcept;
    };
    struct SoundDeleter {
        void operator()(ma_sound*) const noexcept;
    };

    explicit Player(std::unique_ptr<ma_engine, EngineDeleter> engine) noexcept;

    // miniaudio objects must stay at a fixed address once initialised (the
    // audio thread holds pointers into them), so they live on the heap and
    // moving a Player moves only these pointers.
    //
    // Declaration order matters: members are destroyed in reverse, so the
    // sound is torn down before the engine it plays through.
    std::unique_ptr<ma_engine, EngineDeleter> engine_;
    std::unique_ptr<ma_sound, SoundDeleter> sound_;
};

}  // namespace aria::audio
