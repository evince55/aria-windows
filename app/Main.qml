import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import AriaDesktop

// The main window: sidebar on the left, the selected page in the middle,
// and the now-playing bar along the bottom, like Aria's tab bar + mini player.
ApplicationWindow {
    id: window

    width: 1100
    height: 700
    minimumWidth: 720
    minimumHeight: 480
    visible: true
    title: player.title.length > 0 ? player.title + " – Aria" : "Aria"

    // Aria's default "Aria Blue" theme (Models/Theme.swift).
    readonly property color accentColor: "#59a6f2"
    readonly property color backgroundColor: "#121214"
    readonly property color surfaceColor: "#1c1c1f"
    readonly property color textPrimaryColor: "#f2f2f5"
    readonly property color textSecondaryColor: "#9a9aa3"

    color: backgroundColor

    // Set from the command line by main.cpp.
    property url initialFile

    PlayerController {
        id: player
    }

    Component.onCompleted: {
        if (initialFile.toString().length > 0)
            player.open(initialFile)
    }

    function formatTime(seconds) {
        const total = Math.floor(seconds)
        const secs = total % 60
        return Math.floor(total / 60) + ":" + (secs < 10 ? "0" : "") + secs
    }

    // Drop an audio file anywhere on the window to play it.
    DropArea {
        anchors.fill: parent
        onDropped: (drop) => {
            if (drop.hasUrls)
                player.open(drop.urls[0])
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // MARK: Sidebar
            Rectangle {
                Layout.preferredWidth: 220
                Layout.fillHeight: true
                color: window.surfaceColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 4

                    Label {
                        text: "Aria"
                        color: window.textPrimaryColor
                        font.pixelSize: 26
                        font.bold: true
                        Layout.bottomMargin: 16
                    }

                    Repeater {
                        id: nav
                        model: ["Library", "Playlists", "Equalizer", "Settings"]

                        delegate: ItemDelegate {
                            required property string modelData
                            required property int index

                            Layout.fillWidth: true
                            text: modelData
                            highlighted: pages.currentIndex === index
                            onClicked: pages.currentIndex = index

                            contentItem: Label {
                                text: parent.text
                                color: parent.highlighted ? window.accentColor : window.textPrimaryColor
                                font.pixelSize: 15
                            }
                            background: Rectangle {
                                radius: 8
                                color: parent.highlighted ? Qt.rgba(0.35, 0.65, 0.95, 0.15) : "transparent"
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }

            // MARK: Pages
            // Placeholders until each roadmap step replaces one with a real page.
            StackLayout {
                id: pages
                Layout.fillWidth: true
                Layout.fillHeight: true

                Repeater {
                    model: [
                        { title: "Library", note: "Drop an audio file (WAV, FLAC or MP3) anywhere on this window to play it.\nThe real library arrives in roadmap step 3." },
                        { title: "Playlists", note: "Playlists, smart playlists and M3U import arrive in roadmap step 6." },
                        { title: "Equalizer", note: "The 10-band EQ and AutoEQ profiles arrive in roadmap steps 2 and 5." },
                        { title: "Settings", note: "Nothing to set yet." }
                    ]

                    delegate: Item {
                        required property var modelData

                        ColumnLayout {
                            anchors.centerIn: parent
                            spacing: 12

                            Label {
                                text: modelData.title
                                color: window.textPrimaryColor
                                font.pixelSize: 28
                                font.bold: true
                                Layout.alignment: Qt.AlignHCenter
                            }
                            Label {
                                text: modelData.note
                                color: window.textSecondaryColor
                                font.pixelSize: 15
                                horizontalAlignment: Text.AlignHCenter
                                Layout.alignment: Qt.AlignHCenter
                            }
                        }
                    }
                }
            }
        }

        // MARK: Now-playing bar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 84
            color: window.surfaceColor

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                spacing: 16

                ColumnLayout {
                    Layout.preferredWidth: 240
                    spacing: 2

                    Label {
                        Layout.fillWidth: true
                        text: player.title.length > 0 ? player.title : "Nothing playing"
                        color: window.textPrimaryColor
                        font.pixelSize: 15
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        text: player.errorMessage
                        visible: player.errorMessage.length > 0
                        color: "#ff6b6b"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }

                RoundButton {
                    text: player.playing ? "❚❚" : "▶"
                    enabled: player.title.length > 0
                    implicitWidth: 48
                    implicitHeight: 48
                    onClicked: player.togglePlay()

                    palette.button: window.accentColor
                    palette.buttonText: window.backgroundColor
                }

                Label {
                    text: window.formatTime(player.position)
                    color: window.textSecondaryColor
                    font.pixelSize: 12
                }

                Slider {
                    id: scrubber
                    Layout.fillWidth: true
                    from: 0
                    to: Math.max(player.duration, 1)
                    enabled: player.duration > 0

                    // Follow playback, except while the user is dragging.
                    Binding on value {
                        when: !scrubber.pressed
                        value: player.position
                    }
                    // Seek once, on release, rather than on every pixel moved.
                    onPressedChanged: if (!pressed) player.seek(value)
                }

                Label {
                    text: window.formatTime(player.duration)
                    color: window.textSecondaryColor
                    font.pixelSize: 12
                }
            }
        }
    }
}
