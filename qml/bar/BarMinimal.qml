import QtQuick
import QtQuick.Layouts

// Minimal: bare flat strip. No outer margins or rounding; only a subtle
// active dot and low-contrast compact telemetry.
Rectangle {
    id: root

    function tint(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    color: root.tint(theme.window, appConfig.panelOpacity)

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.tint(theme.border, 0.35)
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        spacing: 3

        BarButton {
            visible: appConfig.showLauncher
            icon: "start-here-kde"
            iconSize: 18
            horizontalPadding: 6
            Layout.fillHeight: true
            Layout.preferredWidth: 30
            radius: 5
            fg: theme.windowText
            bg: "transparent"
            bgHover: root.tint(theme.hover, 0.45)
            onClicked: shell.togglePopup("launcher", Screen.name)
        }

        BarTasks {
            Layout.fillHeight: true
            fg: theme.windowText
            checkedFg: theme.windowText
            hoverBg: root.tint(theme.hover, 0.45)
            activeBg: "transparent"
            accent: theme.highlight
            itemRadius: 5
            indicatorMode: 1
            boxedActive: false
            iconSize: 18
            fontSize: 11
            horizontalPadding: 7
            titleWidth: 112
            minimizedOpacity: 0.4
        }

        Item { Layout.fillWidth: true }

        BarMedia {
            Layout.fillHeight: true
            compact: true
            showTitle: true
            showArtist: false
            fg: theme.inactiveText
            muted: theme.inactiveText
            hoverBg: root.tint(theme.hover, 0.35)
            playBg: "transparent"
            playHoverBg: root.tint(theme.hover, 0.35)
            buttonRadius: 4
            iconSize: 15
            buttonPadding: 5
        }

        BarVitals {
            Layout.fillHeight: true
            showIcon: false
            showTemps: false
            shortLabels: true
            fontSize: 10
            fontFamily: "monospace"
            letterSpacing: 0.4
            horizontalPadding: 5
            radius: 4
            fg: theme.inactiveText
            bg: "transparent"
            bgHover: root.tint(theme.hover, 0.35)
        }

        BarTray {
            Layout.fillHeight: true
            iconSize: 16
            buttonSize: 26
            buttonRadius: 4
            hoverBg: root.tint(theme.hover, 0.35)
            iconOpacity: 0.8
        }

        BarStatus {
            Layout.fillHeight: true
            iconSize: 16
            buttonPadding: 5
            buttonRadius: 4
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.tint(theme.hover, 0.35)
            activeBg: root.tint(theme.hover, 0.5)
            spacing: 1
        }

        BarClock {
            Layout.fillHeight: true
            inlineDate: true
            timeSize: 12
            dateSize: 10
            timeWeight: Font.Normal
            horizontalPadding: 7
            radius: 4
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.tint(theme.hover, 0.35)
        }

        BarButton {
            visible: appConfig.showControls
            icon: "preferences-system"
            iconSize: 17
            horizontalPadding: 6
            Layout.fillHeight: true
            Layout.preferredWidth: 30
            radius: 5
            fg: theme.windowText
            bg: "transparent"
            bgHover: root.tint(theme.hover, 0.45)
            onClicked: shell.togglePopup("control", Screen.name)
        }
    }
}
