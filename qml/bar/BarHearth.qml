import QtQuick
import QtQuick.Layouts

// Polished comfort ("Hearth"): soft light bar, weather at the
// left, launcher + search pill, calm task tiles with state
// underlines, quick-settings pill, stacked clock, bell.
// Tokens: bar #f1f3fa, surface #ffffff, text #1d2433,
// muted #596072, accent #2f6fed, attention #c2600a.
Rectangle {
    id: root

    readonly property color barBg: "#f1f3fa"
    readonly property color surface: "#ffffff"
    readonly property color ink: "#1d2433"
    readonly property color muted: "#596072"
    readonly property color accent: "#2f6fed"
    readonly property color attention: "#c2600a"
    readonly property color pillBg: "#dfe6fb"
    readonly property color openDot: "#8a92a6"

    readonly property int itemH: Math.min(44, Math.max(30, height - 12))
    readonly property int tileIcon: itemH >= 42 ? 30 : (itemH >= 36 ? 26 : 22)
    readonly property int baseFont: height >= 60 ? 14 : (height >= 48 ? 13 : 12)

    function tint(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    function volumeIcon() {
        if (!control.volumeAvailable || control.muted || control.volume <= 0)
            return "audio-volume-muted"
        if (control.volume < 34)
            return "audio-volume-low"
        if (control.volume < 67)
            return "audio-volume-medium"
        return "audio-volume-high"
    }

    color: root.tint(root.barBg, appConfig.panelOpacity)

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.surface
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 10
        spacing: 8

        // Weather readout (hidden until data arrives or on failure).
        Item {
            id: weather
            property string temp: ""
            property string cond: ""
            property string iconName: "weather-clear"

            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: visible ? wRow.implicitWidth : 0
            Layout.preferredHeight: root.itemH
            visible: temp.length > 0
            clip: true

            function iconFor(text) {
                const t = text.toLowerCase()
                if (t.indexOf("thunder") >= 0)
                    return "weather-storm"
                if (t.indexOf("snow") >= 0 || t.indexOf("sleet") >= 0
                        || t.indexOf("ice") >= 0)
                    return "weather-snow"
                if (t.indexOf("rain") >= 0 || t.indexOf("drizzle") >= 0
                        || t.indexOf("shower") >= 0)
                    return "weather-showers"
                if (t.indexOf("fog") >= 0 || t.indexOf("mist") >= 0)
                    return "weather-fog"
                if (t.indexOf("cloud") >= 0 || t.indexOf("overcast") >= 0)
                    return t.indexOf("partly") >= 0
                        ? "weather-few-clouds" : "weather-clouds"
                return "weather-clear"
            }

            function refresh() {
                const xhr = new XMLHttpRequest()
                xhr.onreadystatechange = function() {
                    if (xhr.readyState !== XMLHttpRequest.DONE
                            || xhr.status !== 200)
                        return
                    try {
                        const data = JSON.parse(xhr.responseText)
                        const c = data.current_condition[0]
                        weather.temp = c.temp_C + "\u00b0"
                        weather.cond = c.weatherDesc[0].value
                        weather.iconName = weather.iconFor(weather.cond)
                    } catch (e) {
                        weather.temp = ""
                    }
                }
                xhr.open("GET", "https://wttr.in/?format=j1")
                xhr.send()
            }

            Component.onCompleted: refresh()

            Timer {
                interval: 1800000
                running: true
                repeat: true
                onTriggered: weather.refresh()
            }

            RowLayout {
                id: wRow
                anchors.centerIn: parent
                spacing: 8

                Image {
                    source: "image://appicon/" + weather.iconName
                    sourceSize.width: 26
                    sourceSize.height: 26
                    Layout.preferredWidth: 26
                    Layout.preferredHeight: 26
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }

                ColumnLayout {
                    spacing: 0

                    Text {
                        text: weather.temp
                        color: root.ink
                        font.pixelSize: root.baseFont
                        font.weight: Font.Bold
                    }
                    Text {
                        text: weather.cond
                        color: root.ink
                        font.pixelSize: root.baseFont
                    }
                }
            }
        }

        BarButton {
            visible: appConfig.showLauncher
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: root.itemH
            Layout.preferredHeight: root.itemH
            icon: "start-here-kde"
            iconSize: root.itemH >= 42 ? 26 : 20
            radius: 9
            fg: root.accent
            bgHover: root.surface
            onClicked: shell.togglePopup("launcher", Screen.name)
        }

        BarButton {
            visible: appConfig.showLauncher
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 200
            Layout.preferredHeight: Math.min(38, root.itemH)
            icon: "edit-find"
            iconSize: 17
            text: "Search apps and files"
            textMaxWidth: 140
            fontSize: root.baseFont
            radius: 19
            fg: root.muted
            bg: root.surface
            bgHover: root.surface
            borderColor: "#d8dce8"
            borderWidth: 1
            horizontalPadding: 12
            onClicked: shell.togglePopup("launcher", Screen.name)
        }

        // Running tasks: white tile when active or hovered,
        // underline 18px accent when active, 22px attention
        // when the app demands attention, small dot when open,
        // tiny dot and dimmed when minimized.
        RowLayout {
            visible: appConfig.showTasks
            Layout.alignment: Qt.AlignVCenter
            spacing: 2

            Repeater {
                model: taskModel
                delegate: Item {
                    id: taskItem
                    required property int index
                    required property string title
                    required property string iconName
                    required property bool active
                    required property bool minimized
                    required property bool demandsAttention
                    property real lastDragX: 0

                    z: taskDrag.active ? 10 : 0
                    transform: Translate {
                        x: taskDrag.translation.x
                        y: taskDrag.translation.y
                    }

                    DragHandler {
                        id: taskDrag
                        grabPermissions: PointerHandler.CanTakeOverFromAnything
                        onTranslationChanged: {
                            if (active)
                                taskItem.lastDragX = translation.x
                        }
                        onActiveChanged: {
                            if (!active && taskItem.lastDragX !== 0) {
                                const step = Math.max(1, taskItem.width)
                                taskModel.move(taskItem.index, taskItem.index
                                    + Math.round(taskItem.lastDragX / step))
                                taskItem.lastDragX = 0
                            }
                        }
                    }

                    Layout.preferredWidth: root.itemH + 2
                    Layout.preferredHeight: root.itemH

                    BarButton {
                        anchors.fill: parent
                        anchors.topMargin: 1
                        anchors.bottomMargin: 1
                        icon: taskItem.iconName
                        iconSize: root.tileIcon
                        radius: 9
                        checked: taskItem.active
                        fg: root.ink
                        checkedFg: root.ink
                        bg: "transparent"
                        bgHover: root.surface
                        bgChecked: root.surface
                        dimOpacity: taskItem.minimized ? 0.55 : 1.0
                        onClicked: taskModel.activate(taskItem.index)
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 1
                        height: 3
                        radius: 1.5
                        width: taskItem.demandsAttention && !taskItem.active
                            ? 22
                            : (taskItem.active ? 18
                                : (taskItem.minimized ? 3 : 6))
                        color: taskItem.demandsAttention && !taskItem.active
                            ? root.attention
                            : (taskItem.active ? root.accent
                                : (taskItem.minimized
                                    ? root.muted : root.openDot))
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
        }

        BarMedia {
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredHeight: root.itemH
            fg: root.ink
            muted: root.muted
            hoverBg: root.surface
            playBg: root.pillBg
            playHoverBg: root.tint(root.accent, 0.28)
            buttonRadius: 9
            iconSize: 16
            buttonPadding: 6
            showTitle: true
            showArtist: true
        }

        BarTray {
            Layout.alignment: Qt.AlignVCenter
            iconSize: 20
            buttonSize: Math.min(38, root.itemH)
            buttonRadius: 9
            hoverBg: root.surface
        }

        // Quick-settings pill: Wi-Fi, volume, battery.
        Rectangle {
            visible: appConfig.showStatus
            Layout.alignment: Qt.AlignVCenter
            implicitWidth: pillRow.implicitWidth + 28
            implicitHeight: Math.min(42, root.itemH)
            radius: 10
            color: pillMouse.containsMouse
                ? root.tint(root.accent, 0.28) : root.pillBg

            RowLayout {
                id: pillRow
                anchors.centerIn: parent
                spacing: 14

                Image {
                    source: "image://appicon/"
                        + (control.wifiEnabled
                            ? "network-wireless"
                            : "network-wireless-offline")
                    sourceSize.width: 18
                    sourceSize.height: 18
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    opacity: control.wifiAvailable ? 1.0 : 0.45
                }

                Image {
                    source: "image://appicon/" + root.volumeIcon()
                    sourceSize.width: 18
                    sourceSize.height: 18
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    opacity: control.volumeAvailable ? 1.0 : 0.45
                }

                Image {
                    visible: power.batteryAvailable
                    source: "image://appicon/"
                        + (power.charging
                            ? "battery-charging" : "battery-full")
                    sourceSize.width: 22
                    sourceSize.height: 22
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }

            MouseArea {
                id: pillMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: shell.togglePopup("control", Screen.name)
            }
        }

        BarClock {
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredHeight: root.itemH
            inlineDate: false
            timeSize: root.baseFont
            dateSize: root.baseFont - 2
            timeWeight: Font.Bold
            horizontalPadding: 6
            radius: 9
            fg: root.ink
            muted: root.muted
            hoverBg: root.surface
        }

        Item {
            visible: appConfig.showStatus
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: bell.implicitWidth
            Layout.preferredHeight: root.itemH

            BarButton {
                id: bell
                anchors.fill: parent
                icon: notifications.doNotDisturb
                    ? "notifications-disabled"
                    : "preferences-desktop-notification"
                iconSize: 19
                radius: 9
                fg: notifications.doNotDisturb ? root.muted : root.ink
                bgHover: root.surface
                horizontalPadding: 8
                onClicked: shell.togglePopup("notifications", Screen.name)
            }

            Rectangle {
                visible: notifications.count > 0
                    || notifications.doNotDisturb
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.topMargin: 2
                anchors.rightMargin: 2
                width: Math.max(14, bellBadge.implicitWidth + 6)
                height: 14
                radius: 7
                color: notifications.doNotDisturb
                    ? root.muted : root.attention
                border.width: 1
                border.color: root.surface

                Text {
                    id: bellBadge
                    anchors.centerIn: parent
                    text: notifications.doNotDisturb
                        ? "z"
                        : (notifications.count > 99
                            ? "99+" : notifications.count)
                    color: "white"
                    font.pixelSize: 9
                    font.weight: Font.Bold
                }
            }
        }
    }
}
