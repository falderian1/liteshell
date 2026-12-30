import QtQuick
import QtQuick.Layouts

// Dux: three glossy floating glass islands (left tasks, center media/clock,
// right telemetry) with accent-filled active tasks.
Item {
    id: root

    function tint(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }
    function mix(a, b, t) {
        return Qt.rgba(a.r + (b.r - a.r) * t,
                       a.g + (b.g - a.g) * t,
                       a.b + (b.b - a.b) * t, 1)
    }
    function glassTop() {
        return root.tint(Qt.lighter(theme.window, 1.3),
                         Math.min(1.0, appConfig.panelOpacity * 0.95))
    }
    function glassBottom() {
        return root.tint(Qt.darker(theme.window, 1.02), appConfig.panelOpacity)
    }
    function glassBorder() {
        return root.tint(root.mix(theme.border, theme.highlight, 0.35), 0.7)
    }

    Rectangle {
        id: leftIsland
        visible: appConfig.showLauncher || appConfig.showTasks
        anchors.left: parent.left
        anchors.leftMargin: Math.max(10, appConfig.panelMargin + 6)
        anchors.verticalCenter: parent.verticalCenter
        height: Math.max(28, parent.height - appConfig.panelMargin * 2)
        width: leftRow.implicitWidth + 12
        radius: height / 2
        gradient: Gradient {
            GradientStop { position: 0.0; color: root.glassTop() }
            GradientStop { position: 1.0; color: root.glassBottom() }
        }
        border.width: 1
        border.color: root.glassBorder()

        RowLayout {
            id: leftRow
            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 4
            anchors.topMargin: 2
            anchors.bottomMargin: 2
            spacing: 2

            BarButton {
                visible: appConfig.showLauncher
                icon: "start-here-kde"
                iconSize: 20
                horizontalPadding: 8
                Layout.fillHeight: true
                Layout.preferredWidth: 34
                radius: height / 2
                fg: theme.windowText
                bg: root.tint(theme.highlight, 0.16)
                bgHover: root.tint(theme.highlight, 0.3)
                onClicked: shell.togglePopup("launcher", Screen.name)
            }
            BarTasks {
                Layout.fillHeight: true
                fg: theme.windowText
                checkedFg: theme.highlightedText
                hoverBg: root.tint(theme.hover, 0.65)
                activeBg: root.tint(theme.highlight, 0.86)
                accent: theme.highlight
                itemRadius: 14
                indicatorMode: 3
                iconSize: 18
                fontSize: 11
                horizontalPadding: appConfig.taskLabels ? 8 : 7
                titleWidth: 108
                boxedActive: true
                minimizedOpacity: 0.45
            }
        }
    }

    Rectangle {
        id: centerIsland
        visible: appConfig.showClock || (appConfig.showMedia && media.hasPlayer)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        height: Math.max(28, parent.height - appConfig.panelMargin * 2)
        width: centerRow.implicitWidth + 16
        radius: height / 2
        gradient: Gradient {
            GradientStop { position: 0.0; color: root.glassTop() }
            GradientStop { position: 1.0; color: root.glassBottom() }
        }
        border.width: 1
        border.color: root.glassBorder()

        RowLayout {
            id: centerRow
            anchors.fill: parent
            anchors.leftMargin: 7
            anchors.rightMargin: 7
            anchors.topMargin: 2
            anchors.bottomMargin: 2
            spacing: 2

            BarMedia {
                Layout.fillHeight: true
                fg: theme.windowText
                muted: theme.inactiveText
                hoverBg: root.tint(theme.hover, 0.65)
                playBg: root.tint(theme.highlight, 0.24)
                playHoverBg: root.tint(theme.highlight, 0.4)
                buttonRadius: height / 2
                iconSize: 15
                buttonPadding: 6
                showTitle: true
                showArtist: false
            }
            BarClock {
                Layout.fillHeight: true
                inlineDate: false
                timeSize: 14
                dateSize: 9
                horizontalPadding: 8
                radius: height / 2
                fg: theme.windowText
                muted: theme.inactiveText
                hoverBg: root.tint(theme.hover, 0.65)
            }
        }
    }

    Rectangle {
        id: rightIsland
        visible: appConfig.showVitals || appConfig.showControls
            || appConfig.showStatus || (appConfig.showTray && tray.count > 0)
        anchors.right: parent.right
        anchors.rightMargin: Math.max(10, appConfig.panelMargin + 6)
        anchors.verticalCenter: parent.verticalCenter
        height: Math.max(28, parent.height - appConfig.panelMargin * 2)
        width: rightRow.implicitWidth + 12
        radius: height / 2
        gradient: Gradient {
            GradientStop { position: 0.0; color: root.glassTop() }
            GradientStop { position: 1.0; color: root.glassBottom() }
        }
        border.width: 1
        border.color: root.glassBorder()

        RowLayout {
            id: rightRow
            anchors.fill: parent
            anchors.leftMargin: 5
            anchors.rightMargin: 4
            anchors.topMargin: 2
            anchors.bottomMargin: 2
            spacing: 3

            BarTray {
                Layout.fillHeight: true
                iconSize: 17
                buttonSize: 28
                buttonRadius: height / 2
                hoverBg: root.tint(theme.hover, 0.65)
            }
            BarStatus {
                Layout.fillHeight: true
                iconSize: 17
                buttonPadding: 6
                buttonRadius: height / 2
                fg: theme.windowText
                muted: theme.inactiveText
                hoverBg: root.tint(theme.hover, 0.65)
                activeBg: root.tint(theme.highlight, 0.22)
                spacing: 2
            }
            BarVitals {
                Layout.fillHeight: true
                showIcon: true
                showTemps: false
                shortLabels: false
                iconSize: 14
                fontSize: 11
                horizontalPadding: 7
                radius: height / 2
                fg: theme.windowText
                bg: "transparent"
                bgHover: root.tint(theme.hover, 0.65)
            }
            BarButton {
                visible: appConfig.showControls
                icon: "preferences-system"
                iconSize: 18
                horizontalPadding: 8
                Layout.fillHeight: true
                Layout.preferredWidth: 34
                radius: height / 2
                fg: theme.windowText
                bg: root.tint(theme.highlight, 0.2)
                bgHover: root.tint(theme.highlight, 0.36)
                onClicked: shell.togglePopup("control", Screen.name)
            }
        }
    }
}
