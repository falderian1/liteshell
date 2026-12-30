import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Window

Rectangle {
    id: root
    color: "#0d0f13"
    radius: 8
    border.color: "#22252d"
    border.width: 1
    focus: true

    component CcButton: PillButton {
        foregroundColor: "#aeb6c2"
        hoverColor: "#1c1f27"
        pill: false
        cornerRadius: 7
        bgColor: "#15171d"
        borderColor: "#23262f"
        borderWidth: 1
        checkedBorderColor: "#8b7cf0"
        checkedColor: "#2e2a4a"
        checkedFgColor: "#cfc6ff"
        mono: true
    }

    function takeFocus() {
        wallpaperField.text = appConfig.wallpaper
        dateFormatField.text = appConfig.dateFormat
        root.forceActiveFocus()
    }

    function commitAll() {
        heightField.commit()
        opacityField.commit()
        radiusField.commit()
        marginField.commit()
        barFontField.commit()
        dataFontField.commit()
        iconSizeField.commit()
        trayMaxField.commit()
        appConfig.dateFormat = dateFormatField.text
        appConfig.wallpaper = wallpaperField.text
    }

    function moveModule(from, delta) {
        let list = appConfig.moduleOrder.split(",")
        const to = from + delta
        if (to < 0 || to >= list.length)
            return
        const item = list.splice(from, 1)[0]
        list.splice(to, 0, item)
        appConfig.moduleOrder = list.join(",")
    }

    function moveStatus(from, delta) {
        let list = appConfig.statusOrder.split(",")
        const to = from + delta
        if (to < 0 || to >= list.length)
            return
        const item = list.splice(from, 1)[0]
        list.splice(to, 0, item)
        appConfig.statusOrder = list.join(",")
    }

    function moduleLabel(id) {
        switch (id) {
        case "launcher": return "launcher button"
        case "tasks": return "task buttons"
        case "spacer": return "flexible space"
        case "media": return "media"
        case "vitals": return "vitals"
        case "tray": return "tray icons"
        case "status": return "status icons"
        case "clock": return "clock"
        case "controls": return "control center button"
        default: return id
        }
    }

    function statusLabel(id) {
        switch (id) {
        case "volume": return "volume"
        case "notifications": return "notifications"
        case "bluetooth": return "bluetooth"
        case "display": return "display"
        case "clipboard": return "clipboard"
        default: return id
        }
    }

    Keys.onEscapePressed: shell.closePopup(Screen.name)

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.margins: 14
        clip: true
        contentWidth: width
        contentHeight: content.implicitHeight
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            contentItem: Rectangle {
                implicitWidth: 4
                radius: 1
                color: "#23262f"
            }
            background: Item {}
        }

        ColumnLayout {
            id: content
            width: flick.width
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: "liteshell settings"
                    color: "#c6cbd4"
                    font.pixelSize: 16
                    font.family: "monospace"
                    font.weight: Font.DemiBold
                }
                CcButton {
                    icon: "window-close"
                    iconSize: 14
                    text: "done"
                    horizontalPadding: 8
                    Layout.alignment: Qt.AlignVCenter
                    onClicked: {
                        root.commitAll()
                        shell.closePopup(Screen.name)
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: "command center · plasma palette"
                color: "#aeb6c2"
                font.pixelSize: 10
                font.family: "monospace"
                wrapMode: Text.Wrap
            }

            Text {
                text: "size preset"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 6

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.barSize === "compact"
                    text: "compact"
                    onClicked: appConfig.applySizePreset("compact")
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.barSize === "normal"
                    text: "normal"
                    onClicked: appConfig.applySizePreset("normal")
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.barSize === "large"
                    text: "large"
                    onClicked: appConfig.applySizePreset("large")
                }
            }

            Text {
                text: "position"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.panelPosition === "bottom"
                    text: "bottom"
                    onClicked: appConfig.panelPosition = "bottom"
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.panelPosition === "top"
                    text: "top"
                    onClicked: appConfig.panelPosition = "top"
                }
            }

            Text {
                text: "panel"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            SettingNumber {
                id: heightField
                Layout.fillWidth: true
                label: "height (40-72)"
                suffix: "px"
                minimum: 40
                maximum: 72
                value: appConfig.panelHeight
                onEdited: function(number) { appConfig.panelHeight = number }
            }
            SettingNumber {
                id: opacityField
                Layout.fillWidth: true
                label: "opacity (20-100)"
                suffix: "%"
                minimum: 20
                maximum: 100
                value: Math.round(appConfig.panelOpacity * 100)
                onEdited: function(number) { appConfig.panelOpacity = number / 100.0 }
            }
            SettingNumber {
                id: radiusField
                Layout.fillWidth: true
                label: "corner radius (0-24)"
                suffix: "px"
                minimum: 0
                maximum: 24
                value: appConfig.panelRadius
                onEdited: function(number) { appConfig.panelRadius = number }
            }
            SettingNumber {
                id: marginField
                Layout.fillWidth: true
                label: "edge margin (0-8)"
                suffix: "px"
                minimum: 0
                maximum: 8
                value: appConfig.panelMargin
                onEdited: function(number) { appConfig.panelMargin = number }
            }

            Text {
                text: "modules & order"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Repeater {
                    model: appConfig.moduleOrder.split(",")
                    delegate: RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Text {
                            Layout.fillWidth: true
                            text: root.moduleLabel(modelData)
                            color: "#c6cbd4"
                            font.pixelSize: 12
                            font.family: "monospace"
                            elide: Text.ElideRight
                        }
                        CcButton {
                            Layout.preferredWidth: 30
                            Layout.preferredHeight: 26
                            horizontalPadding: 0
                            icon: "go-up"
                            iconSize: 12
                            enabled: index > 0
                            onClicked: root.moveModule(index, -1)
                        }
                        CcButton {
                            Layout.preferredWidth: 30
                            Layout.preferredHeight: 26
                            horizontalPadding: 0
                            icon: "go-down"
                            iconSize: 12
                            enabled: index < appConfig.moduleOrder.split(",").length - 1
                            onClicked: root.moveModule(index, 1)
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 6

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showLauncher
                    text: "launcher"
                    onClicked: appConfig.showLauncher = !appConfig.showLauncher
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showTasks
                    text: "tasks"
                    onClicked: appConfig.showTasks = !appConfig.showTasks
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.taskLabels
                    text: "task titles"
                    onClicked: appConfig.taskLabels = !appConfig.taskLabels
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showMedia
                    text: "bar media"
                    onClicked: appConfig.showMedia = !appConfig.showMedia
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showTrayMedia
                    text: "tray media card"
                    onClicked: appConfig.showTrayMedia = !appConfig.showTrayMedia
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showVitals
                    text: "vitals"
                    onClicked: appConfig.showVitals = !appConfig.showVitals
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showTray
                    text: "tray icons"
                    onClicked: appConfig.showTray = !appConfig.showTray
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showStatus
                    text: "status cluster"
                    onClicked: appConfig.showStatus = !appConfig.showStatus
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showClock
                    text: "clock"
                    onClicked: appConfig.showClock = !appConfig.showClock
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showControls
                    text: "control button"
                    onClicked: appConfig.showControls = !appConfig.showControls
                }
            }

            Text {
                text: "vitals metrics"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 6

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showVitalsCpu
                    text: "cpu usage"
                    onClicked: appConfig.showVitalsCpu = !appConfig.showVitalsCpu
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showVitalsGpu
                    text: "gpu usage"
                    onClicked: appConfig.showVitalsGpu = !appConfig.showVitalsGpu
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showVitalsMem
                    text: "memory usage"
                    onClicked: appConfig.showVitalsMem = !appConfig.showVitalsMem
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showVitalsCpuTemp
                    text: "cpu temp"
                    onClicked: appConfig.showVitalsCpuTemp = !appConfig.showVitalsCpuTemp
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showVitalsGpuTemp
                    text: "gpu temp"
                    onClicked: appConfig.showVitalsGpuTemp = !appConfig.showVitalsGpuTemp
                }
            }

            Text {
                text: "tray overflow"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 6

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.trayOverflow === "menu"
                    text: "menu"
                    onClicked: appConfig.trayOverflow = "menu"
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.trayOverflow === "hide"
                    text: "hide extras"
                    onClicked: appConfig.trayOverflow = "hide"
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.trayOverflow === "all"
                    text: "show all"
                    onClicked: appConfig.trayOverflow = "all"
                }
            }

            SettingNumber {
                id: trayMaxField
                Layout.fillWidth: true
                label: "max tray icons (0=all)"
                minimum: 0
                maximum: 12
                value: appConfig.trayMaxIcons
                onEdited: function(number) { appConfig.trayMaxIcons = number }
            }

            Text {
                text: "status icons & order"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Repeater {
                    model: appConfig.statusOrder.split(",")
                    delegate: RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Text {
                            Layout.fillWidth: true
                            text: root.statusLabel(modelData)
                            color: "#c6cbd4"
                            font.pixelSize: 12
                            font.family: "monospace"
                            elide: Text.ElideRight
                        }
                        CcButton {
                            Layout.preferredWidth: 30
                            Layout.preferredHeight: 26
                            horizontalPadding: 0
                            icon: "go-up"
                            iconSize: 12
                            enabled: index > 0
                            onClicked: root.moveStatus(index, -1)
                        }
                        CcButton {
                            Layout.preferredWidth: 30
                            Layout.preferredHeight: 26
                            horizontalPadding: 0
                            icon: "go-down"
                            iconSize: 12
                            enabled: index < appConfig.statusOrder.split(",").length - 1
                            onClicked: root.moveStatus(index, 1)
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 6

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showStatusVolume
                    text: "volume"
                    onClicked: appConfig.showStatusVolume = !appConfig.showStatusVolume
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showStatusNotifications
                    text: "notifications"
                    onClicked: appConfig.showStatusNotifications = !appConfig.showStatusNotifications
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showStatusBluetooth
                    text: "bluetooth"
                    onClicked: appConfig.showStatusBluetooth = !appConfig.showStatusBluetooth
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showStatusDisplay
                    text: "display"
                    onClicked: appConfig.showStatusDisplay = !appConfig.showStatusDisplay
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.showStatusClipboard
                    text: "clipboard"
                    onClicked: appConfig.showStatusClipboard = !appConfig.showStatusClipboard
                }
            }

            Text {
                text: "clock & date"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 6

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.clockInlineDate && appConfig.showDate
                    text: "inline date"
                    onClicked: {
                        appConfig.clockInlineDate = true
                        appConfig.showDate = true
                    }
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: !appConfig.clockInlineDate && appConfig.showDate
                    text: "stacked date"
                    onClicked: {
                        appConfig.clockInlineDate = false
                        appConfig.showDate = true
                    }
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: !appConfig.showDate
                    text: "time only"
                    onClicked: appConfig.showDate = false
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 8
                rowSpacing: 6

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.clock24h
                    text: "24-hour clock"
                    onClicked: appConfig.clock24h = !appConfig.clock24h
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    checked: appConfig.clockSeconds
                    text: "clock seconds"
                    onClicked: appConfig.clockSeconds = !appConfig.clockSeconds
                }
            }

            TextField {
                id: dateFormatField
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                text: appConfig.dateFormat
                placeholderText: "ddd dd MMM"
                color: "#c6cbd4"
                placeholderTextColor: "#aeb6c2"
                selectionColor: "#8b7cf0"
                selectedTextColor: "#cfc6ff"
                font.pixelSize: 12
                font.family: "monospace"
                leftPadding: 10
                rightPadding: 10
                background: Rectangle {
                    color: "#15171d"
                    radius: 7
                    border.width: 1
                    border.color: dateFormatField.activeFocus ? "#8b7cf0" : "#23262f"
                }
                onEditingFinished: appConfig.dateFormat = text
                Keys.onEscapePressed: shell.closePopup(Screen.name)
            }
            Text {
                Layout.fillWidth: true
                text: "date format (qt format string, e.g. ddd dd MMM)"
                color: "#aeb6c2"
                font.pixelSize: 10
                font.family: "monospace"
                wrapMode: Text.Wrap
            }

            Text {
                text: "fonts & sizes"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            SettingNumber {
                id: barFontField
                Layout.fillWidth: true
                label: "ui font size (8-18)"
                suffix: "px"
                minimum: 8
                maximum: 18
                value: appConfig.barFontSize
                onEdited: function(number) { appConfig.barFontSize = number }
            }
            SettingNumber {
                id: dataFontField
                Layout.fillWidth: true
                label: "vitals font size (8-18)"
                suffix: "px"
                minimum: 8
                maximum: 18
                value: appConfig.dataFontSize
                onEdited: function(number) { appConfig.dataFontSize = number }
            }
            SettingNumber {
                id: iconSizeField
                Layout.fillWidth: true
                label: "bar icon size (12-28)"
                suffix: "px"
                minimum: 12
                maximum: 28
                value: appConfig.barIconSize
                onEdited: function(number) { appConfig.barIconSize = number }
            }

            Text {
                text: "wallpaper"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                font.weight: Font.Medium
            }

            TextField {
                id: wallpaperField
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                text: appConfig.wallpaper
                placeholderText: "empty = plasma wallpaper"
                color: "#c6cbd4"
                placeholderTextColor: "#aeb6c2"
                selectionColor: "#8b7cf0"
                selectedTextColor: "#cfc6ff"
                font.pixelSize: 12
                font.family: "monospace"
                leftPadding: 10
                rightPadding: 10
                background: Rectangle {
                    color: "#15171d"
                    radius: 7
                    border.width: 1
                    border.color: wallpaperField.activeFocus ? "#8b7cf0" : "#23262f"
                }
                onAccepted: appConfig.wallpaper = text
                Keys.onEscapePressed: shell.closePopup(Screen.name)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    text: "apply path"
                    onClicked: appConfig.wallpaper = wallpaperField.text
                }
                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    text: "use plasma wallpaper"
                    onClicked: {
                        appConfig.wallpaper = ""
                        wallpaperField.text = ""
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: appConfig.wallpaper.length > 0
                    ? "using custom wallpaper."
                    : "using plasma desktop wallpaper when available."
                color: "#aeb6c2"
                font.pixelSize: 10
                font.family: "monospace"
                wrapMode: Text.Wrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                CcButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32
                    text: "reset to defaults"
                    onClicked: {
                        appConfig.resetDefaults()
                        wallpaperField.text = ""
                        dateFormatField.text = appConfig.dateFormat
                    }
                }
            }

            Item { Layout.preferredHeight: 2 }
        }
    }
}
