import QtQuick
import QtQuick.Layouts

// Windows 11 taskbar, faithful copy within LiteShell's
// data limits: flush mica surface, widgets button left,
// centered Start logo + search pill + icon-only tasks
// (active wide pill, running narrow pill), tray/status/
// stacked clock right, show-overflow chevron up.
// No pinned apps / app grouping / widgets panel /
// show-desktop: the task model and shell API have
// no data or verb for them (per-window tasks only).
Rectangle {
    id: root

    function tint(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }

    readonly property color hoverBg: root.tint(theme.windowText, 0.08)
    readonly property color activeBg: root.tint(theme.windowText, 0.13)
    readonly property real micaOpacity:
        Math.max(0.85, appConfig.panelOpacity)
    readonly property bool onTop: appConfig.panelPosition === "top"

    anchors.fill: parent
    gradient: Gradient {
        GradientStop {
            position: 0.0
            color: root.tint(Qt.lighter(theme.window, 1.07),
                             Math.min(1.0, root.micaOpacity * 0.98))
        }
        GradientStop {
            position: 1.0
            color: root.tint(Qt.darker(theme.window, 1.04),
                             root.micaOpacity)
        }
    }

    // Hairline on the screen-interior edge, like Win11.
    Rectangle {
        visible: !root.onTop
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.tint(theme.windowText, 0.18)
    }
    Rectangle {
        visible: root.onTop
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.tint(theme.windowText, 0.18)
    }

    // Left corner: Widgets button (opens vitals popup,
    // the closest LiteShell equivalent panel).
    RowLayout {
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 4
        anchors.bottomMargin: 4
        spacing: 4

        BarButton {
            visible: appConfig.showVitals
            icon: "weather-few-clouds"
            iconSize: 24
            horizontalPadding: 8
            Layout.fillHeight: true
            Layout.preferredWidth: 40
            radius: 4
            fg: theme.windowText
            bg: "transparent"
            bgHover: root.hoverBg
            onClicked: shell.togglePopup("vitals", Screen.name)
        }
    }

    // Center cluster, absolutely centered like Win11:
    // Start logo, search pill, then running tasks.
    RowLayout {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 4
        anchors.bottomMargin: 4
        spacing: 4

        // Start button with a drawn 4-pane Windows logo
        // (theme's start-here-kde glyph renders tiny).
        Rectangle {
            visible: appConfig.showLauncher
            Layout.fillHeight: true
            Layout.preferredWidth: 44
            radius: 4
            color: startMouse.containsMouse ? root.hoverBg
                    : (startMouse.pressed ? root.activeBg
                                           : "transparent")

            Grid {
                anchors.centerIn: parent
                columns: 2
                spacing: 3

                Rectangle { width: 10; height: 10; radius: 1
                            color: "#00adef" }
                Rectangle { width: 10; height: 10; radius: 1
                            color: "#00adef" }
                Rectangle { width: 10; height: 10; radius: 1
                            color: "#00adef" }
                Rectangle { width: 10; height: 10; radius: 1
                            color: "#00adef" }
            }

            MouseArea {
                id: startMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: shell.launchKrunner()
            }
        }

        // Search pill (hidden on narrow panels).
        BarButton {
            visible: root.width >= 900
            icon: "system-search"
            text: "Search"
            iconSize: 16
            fontSize: 12
            horizontalPadding: 14
            contentSpacing: 8
            Layout.fillHeight: true
            Layout.preferredWidth: 148
            radius: 20
            fg: theme.inactiveText
            bg: root.tint(theme.windowText, 0.10)
            bgHover: root.tint(theme.windowText, 0.16)
            borderColor: root.tint(theme.windowText, 0.22)
            borderWidth: 1
            onClicked: shell.launchKrunner()
        }

        BarTasks {
            Layout.fillHeight: true
            fg: theme.windowText
            checkedFg: theme.windowText
            hoverBg: root.hoverBg
            activeBg: root.activeBg
            accent: theme.highlight
            itemRadius: 4
            indicatorMode: 4
            boxedActive: true
            iconSize: 26
            fontSize: 12
            horizontalPadding: 9
            showTitles: false
            minimizedOpacity: 0.45
        }
    }

    // Right cluster: media, vitals, tray (chevron up),
    // status icons, stacked clock at the edge.
    RowLayout {
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 4
        anchors.bottomMargin: 4
        spacing: 4

        BarMedia {
            Layout.fillHeight: true
            compact: true
            showTitle: false
            showArtist: false
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.hoverBg
            playBg: root.activeBg
            playHoverBg: root.hoverBg
            buttonRadius: 4
            iconSize: 16
            buttonPadding: 6
        }

        BarVitals {
            visible: appConfig.showVitals && hasMetrics
            Layout.fillHeight: true
            showIcon: true
            showTemps: false
            shortLabels: true
            iconSize: 15
            fontSize: appConfig.dataFontSize
            horizontalPadding: 6
            radius: 4
            fg: theme.windowText
            bg: "transparent"
            bgHover: root.hoverBg
        }

        BarTray {
            Layout.fillHeight: true
            iconSize: 17
            buttonSize: 28
            buttonRadius: 4
            hoverBg: root.hoverBg
        }

        BarStatus {
            Layout.fillHeight: true
            iconSize: 17
            buttonPadding: 6
            buttonRadius: 4
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.hoverBg
            activeBg: root.activeBg
            spacing: 1
        }

        BarClock {
            Layout.fillHeight: true
            inlineDate: false
            timeSize: 13
            dateSize: 10
            timeWeight: Font.Normal
            horizontalPadding: 8
            radius: 4
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.hoverBg
        }
    }
}
