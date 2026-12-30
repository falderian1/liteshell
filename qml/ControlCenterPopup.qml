import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Window
import QtQml

Rectangle {
    id: root
    color: "#101216"
    radius: 8
    border.color: "#262932"
    border.width: 1
    focus: true
    clip: true

    component CcButton: PillButton {
        foregroundColor: "#aeb6c2"
        hoverColor: "#1c1f27"
        pill: false
        cornerRadius: 7
        bgColor: "#15171d"
        borderColor: "#23262f"
        borderWidth: 1
        checkedBorderColor: theme.highlight
        checkedColor: Qt.rgba(theme.highlight.r, theme.highlight.g,
                              theme.highlight.b, 0.22)
        checkedFgColor: Qt.lighter(theme.highlight, 1.4)
        mono: true
    }

    component SectionLabel: RowLayout {
        property string label: ""
        spacing: 6
        Rectangle {
            Layout.preferredWidth: 3
            Layout.preferredHeight: 10
            radius: 1
            color: theme.highlight
        }
        Text {
            text: parent.label
            color: "#8f98a6"
            font.pixelSize: 10
            font.family: "monospace"
            font.weight: Font.DemiBold
        }
    }

    function takeFocus() {
        root.forceActiveFocus()
    }

    function profileLabel(id) {
        if (id === "power-saver")
            return "saver"
        if (id === "balanced")
            return "balanced"
        if (id === "performance")
            return "performance"
        return id
    }

    Keys.onEscapePressed: shell.closePopup(Screen.name)

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 1
        anchors.leftMargin: 1
        anchors.rightMargin: 1
        height: 2
        radius: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(theme.highlight.r, theme.highlight.g, theme.highlight.b, 0.55) }
            GradientStop { position: 0.5; color: theme.highlight }
            GradientStop { position: 1.0; color: Qt.lighter(theme.highlight, 1.35) }
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.topMargin: 18
        anchors.bottomMargin: 20
        clip: true
        contentWidth: width
        contentHeight: content.implicitHeight
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            contentItem: Rectangle {
                implicitWidth: 4
                radius: 2
                color: "#3a3f4b"
            }
            background: Item {}
        }

        ColumnLayout {
            id: content
            width: flick.width - 10
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: "control center"
                    color: "#c6cbd4"
                    font.pixelSize: 15
                    font.family: "monospace"
                    font.weight: Font.DemiBold
                }
                Text {
                    text: "esc"
                    color: "#6f7682"
                    font.pixelSize: 9
                    font.family: "monospace"
                }
            }

            Rectangle {
                visible: appConfig.showTrayMedia && media.hasPlayer
                Layout.fillWidth: true
                Layout.preferredHeight: mediaRow.implicitHeight + 24
                radius: 8
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                RowLayout {
                    id: mediaRow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    CcButton {
                        Layout.preferredWidth: 36
                        Layout.preferredHeight: 36
                        horizontalPadding: 0
                        icon: media.playing ? "media-playback-pause"
                                            : "media-playback-start"
                        iconSize: 18
                        onClicked: media.playPause()
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1

                        Text {
                            text: "now playing"
                            color: "#8f98a6"
                            font.pixelSize: 9
                            font.family: "monospace"
                        }
                        Text {
                            Layout.fillWidth: true
                            text: media.title.length > 0 ? media.title
                                                         : "Unknown title"
                            color: "#c6cbd4"
                            font.pixelSize: 12
                            font.family: "monospace"
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                            maximumLineCount: 1
                        }
                        Text {
                            Layout.fillWidth: true
                            visible: media.artist.length > 0
                            text: media.artist
                            color: "#aeb6c2"
                            font.pixelSize: 10
                            font.family: "monospace"
                            elide: Text.ElideRight
                            maximumLineCount: 1
                        }
                    }

                    CcButton {
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 34
                        horizontalPadding: 0
                        icon: "media-skip-backward"
                        iconSize: 16
                        enabled: media.canGoPrevious
                        onClicked: media.previous()
                    }
                    CcButton {
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 34
                        horizontalPadding: 0
                        icon: "media-skip-forward"
                        iconSize: 16
                        enabled: media.canGoNext
                        onClicked: media.next()
                    }
                }
            }

            Rectangle {
                visible: power.batteryAvailable || power.profilesAvailable
                Layout.fillWidth: true
                Layout.preferredHeight: powerCard.implicitHeight + 24
                radius: 8
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                ColumnLayout {
                    id: powerCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    RowLayout {
                        visible: power.batteryAvailable
                        Layout.fillWidth: true
                        spacing: 8

                        Image {
                            Layout.preferredWidth: 22
                            Layout.preferredHeight: 22
                            sourceSize.width: 22
                            sourceSize.height: 22
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            source: "image://appicon/"
                                + (power.charging ? "battery-charging"
                                                  : "battery")
                                + "?v=" + theme.iconRevision
                        }
                        Text {
                            Layout.fillWidth: true
                            text: power.batteryPercent + "%"
                            color: "#c6cbd4"
                            font.pixelSize: 13
                            font.family: "monospace"
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: power.charging ? "charging"
                                : (power.onBattery ? "on battery" : "ac power")
                            color: "#aeb6c2"
                            font.pixelSize: 11
                            font.family: "monospace"
                        }
                    }

                    RowLayout {
                        visible: power.profilesAvailable
                        Layout.fillWidth: true
                        spacing: 8

                        Repeater {
                            model: power.profiles
                            delegate: CcButton {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 30
                                horizontalPadding: 4
                                iconSize: 13
                                checked: power.profile === modelData
                                text: root.profileLabel(modelData)
                                onClicked: power.setProfile(modelData)
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: quickCard.implicitHeight + 24
                radius: 8
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                ColumnLayout {
                    id: quickCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    SectionLabel { label: "quick actions" }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 8
                        rowSpacing: 8

                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 112
                            icon: "configure"
                            iconSize: 15
                            text: "liteshell settings"
                            onClicked: shell.togglePopup("settings", Screen.name)
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 112
                            icon: "preferences-system"
                            iconSize: 15
                            text: "kde settings"
                            onClicked: {
                                control.openSettings()
                                shell.closePopup(Screen.name)
                            }
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 112
                            icon: "notification-inactive-symbolic"
                            iconSize: 15
                            text: notifications.count > 0
                                ? "notifications (" + notifications.count + ")"
                                : "notifications"
                            onClicked: shell.togglePopup("notifications",
                                                          Screen.name)
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 112
                            icon: "edit-paste"
                            iconSize: 15
                            text: "clipboard"
                            onClicked: shell.togglePopup("clipboard", Screen.name)
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 112
                            icon: "network-wireless"
                            iconSize: 15
                            enabled: control.wifiAvailable
                            checked: control.wifiAvailable
                                && control.wifiEnabled
                            text: control.wifiAvailable
                                ? (control.wifiEnabled ? "wi-fi: on"
                                                       : "wi-fi: off")
                                : "wi-fi: n/a"
                            onClicked:
                                control.setWifiEnabled(!control.wifiEnabled)
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 112
                            icon: "network-bluetooth"
                            iconSize: 15
                            enabled: control.bluetoothAvailable
                            checked: control.bluetoothAvailable
                                && control.bluetoothEnabled
                            text: control.bluetoothAvailable
                                ? (control.bluetoothEnabled
                                   ? "bluetooth: on" : "bluetooth: off")
                                : "bluetooth: n/a"
                            onClicked:
                                control.setBluetoothEnabled(
                                    !control.bluetoothEnabled)
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: audioCard.implicitHeight + 24
                radius: 8
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                ColumnLayout {
                    id: audioCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    SectionLabel { label: "audio" }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Text {
                            Layout.fillWidth: true
                            text: "output volume"
                            color: "#aeb6c2"
                            font.pixelSize: 11
                            font.family: "monospace"
                        }
                        Text {
                            text: control.volumeAvailable
                                ? control.volume + "%" : "n/a"
                            color: "#c6cbd4"
                            font.pixelSize: 12
                            font.family: "monospace"
                        }
                        CcButton {
                            Layout.preferredWidth: 30
                            Layout.preferredHeight: 28
                            horizontalPadding: 0
                            iconSize: 14
                            icon: control.muted ? "audio-volume-muted"
                                                : "audio-volume-high"
                            enabled: control.volumeAvailable
                            onClicked: control.toggleMute()
                        }
                    }

                    Slider {
                        id: volumeSlider
                        Layout.fillWidth: true
                        Layout.preferredHeight: 24
                        from: 0
                        to: 100
                        stepSize: 1
                        live: false
                        value: control.volume
                        enabled: control.volumeAvailable
                        opacity: enabled ? 1.0 : 0.4
                        background: Rectangle {
                            x: volumeSlider.leftPadding
                            y: volumeSlider.topPadding
                                + volumeSlider.availableHeight / 2
                                - height / 2
                            implicitWidth: 200
                            implicitHeight: 3
                            width: volumeSlider.availableWidth
                            height: implicitHeight
                            radius: 1
                            color: "#2a2e38"
                            Rectangle {
                                width: volumeSlider.visualPosition * parent.width
                                height: parent.height
                                radius: 1
                                color: theme.highlight
                            }
                        }
                        handle: Rectangle {
                            x: volumeSlider.leftPadding
                                + volumeSlider.visualPosition
                                * (volumeSlider.availableWidth - width)
                            y: volumeSlider.topPadding
                                + volumeSlider.availableHeight / 2
                                - height / 2
                            implicitWidth: 12
                            implicitHeight: 12
                            radius: 3
                            color: volumeSlider.pressed
                                ? Qt.lighter(theme.highlight, 1.2)
                                : theme.highlight
                            border.width: 2
                            border.color: "#101216"
                        }
                        onMoved: control.setVolume(Math.round(volumeSlider.value))
                    }

                    CcButton {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 34
                        horizontalPadding: 8
                        icon: "audio-volume-high"
                        iconSize: 15
                        text: "sound settings (output / input)"
                        onClicked: {
                            shell.closePopup(Screen.name)
                            control.openSettingsSection("kcm_pulseaudio")
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: displayCard.implicitHeight + 24
                radius: 8
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                ColumnLayout {
                    id: displayCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    SectionLabel { label: "display & color" }

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: "brightness"
                            color: "#aeb6c2"
                            font.pixelSize: 11
                            font.family: "monospace"
                        }
                        Text {
                            text: control.brightnessAvailable
                                ? control.brightness + "%" : "n/a"
                            color: "#c6cbd4"
                            font.pixelSize: 12
                            font.family: "monospace"
                        }
                    }

                    Slider {
                        id: brightnessSlider
                        Layout.fillWidth: true
                        Layout.preferredHeight: 24
                        from: 0
                        to: 100
                        stepSize: 1
                        live: false
                        value: control.brightness
                        enabled: control.brightnessAvailable
                        opacity: enabled ? 1.0 : 0.4
                        background: Rectangle {
                            x: brightnessSlider.leftPadding
                            y: brightnessSlider.topPadding
                                + brightnessSlider.availableHeight / 2
                                - height / 2
                            implicitWidth: 200
                            implicitHeight: 3
                            width: brightnessSlider.availableWidth
                            height: implicitHeight
                            radius: 1
                            color: "#2a2e38"
                            Rectangle {
                                width: brightnessSlider.visualPosition
                                    * parent.width
                                height: parent.height
                                radius: 1
                                color: theme.highlight
                            }
                        }
                        handle: Rectangle {
                            x: brightnessSlider.leftPadding
                                + brightnessSlider.visualPosition
                                * (brightnessSlider.availableWidth - width)
                            y: brightnessSlider.topPadding
                                + brightnessSlider.availableHeight / 2
                                - height / 2
                            implicitWidth: 12
                            implicitHeight: 12
                            radius: 3
                            color: brightnessSlider.pressed
                                ? Qt.lighter(theme.highlight, 1.2)
                                : theme.highlight
                            border.width: 2
                            border.color: "#101216"
                        }
                        onMoved:
                            control.setBrightness(Math.round(brightnessSlider.value))
                    }

                    CcButton {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 34
                        horizontalPadding: 8
                        icon: "preferences-desktop-theme"
                        iconSize: 15
                        enabled: control.colorSchemeAvailable
                        checked: control.darkMode
                        text: control.colorSchemeAvailable
                            ? (control.darkMode ? "system color mode: dark"
                                                : "system color mode: light")
                            : "system color mode: n/a"
                        onClicked: control.toggleDarkMode()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: kdeCard.implicitHeight + 24
                radius: 8
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                ColumnLayout {
                    id: kdeCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    SectionLabel { label: "kde settings" }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 8
                        rowSpacing: 8

                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            horizontalPadding: 6
                            textMaxWidth: 104
                            contentSpacing: 5
                            icon: "preferences-desktop-display"
                            iconSize: 14
                            text: "display"
                            onClicked: {
                                shell.closePopup(Screen.name)
                                control.openSettingsSection("kcm_kscreen")
                            }
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            horizontalPadding: 6
                            textMaxWidth: 104
                            contentSpacing: 5
                            icon: "preferences-desktop-color"
                            iconSize: 14
                            text: "colors"
                            onClicked: {
                                shell.closePopup(Screen.name)
                                control.openSettingsSection("kcm_colors")
                            }
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            horizontalPadding: 6
                            textMaxWidth: 104
                            contentSpacing: 5
                            icon: "network-bluetooth"
                            iconSize: 14
                            text: "bluetooth"
                            onClicked: {
                                shell.closePopup(Screen.name)
                                control.openSettingsSection("kcm_bluetooth")
                            }
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            horizontalPadding: 6
                            textMaxWidth: 104
                            contentSpacing: 5
                            icon: "input-mouse"
                            iconSize: 14
                            text: "mouse"
                            onClicked: {
                                shell.closePopup(Screen.name)
                                control.openSettingsSection("kcm_mouse")
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: sessionCard.implicitHeight + 24
                radius: 8
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                ColumnLayout {
                    id: sessionCard
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    SectionLabel { label: "session" }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 76
                            contentSpacing: 5
                            icon: "system-suspend"
                            iconSize: 15
                            text: "suspend"
                            onClicked: {
                                shell.closePopup(Screen.name)
                                control.suspend()
                            }
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 76
                            contentSpacing: 5
                            icon: "system-reboot"
                            iconSize: 15
                            text: "reboot"
                            onClicked: {
                                shell.closePopup(Screen.name)
                                control.reboot()
                            }
                        }
                        CcButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            horizontalPadding: 6
                            textMaxWidth: 76
                            contentSpacing: 5
                            icon: "system-shutdown"
                            iconSize: 15
                            text: "power off"
                            onClicked: {
                                shell.closePopup(Screen.name)
                                control.powerOff()
                            }
                        }
                    }
                }
            }

            Item { Layout.preferredHeight: 2 }
        }
    }
}
