#pragma once

// Connects the QML UI to aria::audio::Player.
//
// This is the only layer that knows about both Qt and Aria's own libraries.
// It converts between Qt types (QString, QUrl) and standard ones, and turns
// the player's state into properties QML can bind to. Keep logic out of it:
// anything worth unit-testing belongs in core/ or audio/.

#include "aria/audio/player.hpp"

#include <QtQml/qqmlregistration.h>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <optional>

class PlayerController : public QObject {
    Q_OBJECT
    QML_ELEMENT  // usable from QML as `PlayerController { }`

    Q_PROPERTY(QString title READ title NOTIFY trackChanged)
    Q_PROPERTY(double duration READ duration NOTIFY trackChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    explicit PlayerController(QObject* parent = nullptr);

    // `file` is a file:// URL, which is what drag-and-drop and file dialogs give.
    Q_INVOKABLE void open(const QUrl& file);
    Q_INVOKABLE void togglePlay();
    Q_INVOKABLE void seek(double seconds);

    [[nodiscard]] QString title() const { return title_; }
    [[nodiscard]] double duration() const;
    [[nodiscard]] double position() const { return position_; }
    [[nodiscard]] bool playing() const { return playing_; }
    [[nodiscard]] QString errorMessage() const { return errorMessage_; }

signals:
    void trackChanged();
    void positionChanged();
    void playingChanged();
    void errorMessageChanged();

private:
    void poll();  // reads position and playing state from the audio engine
    void setError(const QString& message);

    // Empty when no audio device could be opened; the UI shows why.
    std::optional<aria::audio::Player> player_;
    QTimer pollTimer_;

    QString title_;
    QString errorMessage_;
    double position_ = 0.0;
    bool playing_ = false;
};
