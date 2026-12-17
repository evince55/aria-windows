#include "PlayerController.hpp"

#include <QFileInfo>

#include <filesystem>

namespace {

// QString is UTF-16 on every platform; std::filesystem::path accepts UTF-16
// directly, so no characters are lost converting a Windows path.
std::filesystem::path toPath(const QString& localFile) {
    return std::filesystem::path(localFile.toStdU16String());
}

}  // namespace

PlayerController::PlayerController(QObject* parent) : QObject(parent) {
    if (auto player = aria::audio::Player::create()) {
        player_.emplace(std::move(*player));
    } else {
        setError(QString::fromStdString(player.error()));
    }

    // The audio runs on its own thread; the UI checks on it 10 times a second.
    pollTimer_.setInterval(100);
    connect(&pollTimer_, &QTimer::timeout, this, &PlayerController::poll);
    pollTimer_.start();
}

void PlayerController::open(const QUrl& file) {
    if (!player_) {
        return;
    }
    if (!file.isLocalFile()) {
        setError(tr("Only files on this PC can be played for now."));
        return;
    }

    const QString localFile = file.toLocalFile();
    if (auto loaded = player_->load(toPath(localFile)); !loaded) {
        setError(QString::fromStdString(loaded.error()));
        return;
    }

    // Until tags are read (roadmap step 3), the file name stands in as title.
    title_ = QFileInfo(localFile).completeBaseName();
    setError({});
    emit trackChanged();

    player_->play();
    poll();
}

void PlayerController::togglePlay() {
    if (!player_ || !player_->has_track()) {
        return;
    }
    if (player_->is_playing()) {
        player_->pause();
    } else {
        if (player_->at_end()) {
            player_->seek(0);  // play again from the top
        }
        player_->play();
    }
    poll();
}

void PlayerController::seek(double seconds) {
    if (player_) {
        player_->seek(seconds);
        poll();
    }
}

double PlayerController::duration() const {
    return player_ ? player_->duration_seconds() : 0.0;
}

void PlayerController::poll() {
    if (!player_) {
        return;
    }
    if (const double position = player_->position_seconds(); position != position_) {
        position_ = position;
        emit positionChanged();
    }
    if (const bool playing = player_->is_playing(); playing != playing_) {
        playing_ = playing;
        emit playingChanged();
    }
}

void PlayerController::setError(const QString& message) {
    if (message != errorMessage_) {
        errorMessage_ = message;
        emit errorMessageChanged();
    }
}
