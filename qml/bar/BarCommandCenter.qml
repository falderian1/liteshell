import QtQuick
import QtQuick.Layouts

// Command Center: pro-tool dark bar. Mono type, lowercase
// telemetry text left, icon tasks underlined at screen
// center, media/status/clock right, 2px accent
// line on the screen-interior edge driven by the KDE accent color.
Rectangle {
    id: root

    function tint(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    readonly property color accent: theme.highlight
    readonly property color accentSoft: Qt.lighter(theme.highlight, 1.35)
    readonly property color hoverBg: root.tint(theme.windowText, 0.08)
    readonly property bool onTop: appConfig.panelPosition === "top"

    anchors.fill: parent
    gradient: Gradient {
        GradientStop {
            position: 0.0
            color: root.tint(Qt.darker(theme.window, 1.10),
                             Math.max(0.95, appConfig.panelOpacity))
        }
        GradientStop {
            position: 1.0
            color: root.tint(theme.window,
                             Math.max(0.95, appConfig.panelOpacity))
        }
    }

    // Gradient accent line on the interior edge.
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: root.onTop ? undefined : parent.top
        anchors.bottom: root.onTop ? parent.bottom : undefined
        height: 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0.0
                color: root.tint(root.accent, 0.55)
            }
            GradientStop { position: 0.5; color: root.accent }
            GradientStop { position: 1.0; color: root.accentSoft }
        }
    }

    // Left cluster: terminal prompt (krunner) + telemetry.
    RowLayout {
        anchors.left: parent.left
        anchors.leftMargin: 6
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        spacing: 8

        BarButton {
            visible: appConfig.showLauncher
            text: "❯_"
            iconSize: 18
            fontSize: 14
            fontFamily: "monospace"
            horizontalPadding: 6
            Layout.fillHeight: true
            radius: 5
            fg: root.accent
            bgHover: root.hoverBg
            onClicked: shell.launchKrunner()
        }

        BarButton {
            visible: appConfig.showVitals
            text: {
                let parts = []
                if (appConfig.showVitalsCpu)
                    parts.push("cpu " + Math.round(vitals.cpuUsage) + "%")
                if (appConfig.showVitalsMem)
                    parts.push("mem " + Math.round(vitals.memUsage) + "%")
                if (appConfig.showVitalsGpu && vitals.hasGpu)
                    parts.push("gpu " + Math.round(vitals.gpuUsage) + "%")
                parts.push("disk " + Math.round(vitals.diskUsage) + "%")
                return parts.join(" · ")
            }
            fontSize: 12
            fontFamily: "monospace"
            horizontalPadding: 4
            Layout.fillHeight: true
            radius: 5
            fg: theme.windowText
            bg: "transparent"
            bgHover: root.hoverBg
            onClicked: shell.togglePopup("vitals", Screen.name)
        }
    }

    // Tasks anchored to SCREEN center.
    BarTasks {
        width: implicitWidth
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        fg: theme.windowText
        checkedFg: theme.windowText
        hoverBg: root.hoverBg
        activeBg: "transparent"
        accent: root.accent
        itemRadius: 5
        indicatorMode: 0
        boxedActive: false
        iconSize: 20
        fontSize: 12
        fontFamily: "monospace"
        horizontalPadding: 6
        titleWidth: 112
        minimizedOpacity: 0.45
        showTitles: false
    }

    // Right cluster: media, tray, status, clock, gear.
    RowLayout {
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        spacing: 2

        BarMedia {
            Layout.fillHeight: true
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.hoverBg
            playBg: "transparent"
            playHoverBg: root.hoverBg
            buttonRadius: 5
            iconSize: 15
            buttonPadding: 5
            fontFamily: "monospace"
            showTitle: true
            showArtist: false
        }

        BarTray {
            Layout.fillHeight: true
            iconSize: 16
            buttonSize: 26
            buttonRadius: 5
            hoverBg: root.hoverBg
        }

        BarStatus {
            Layout.fillHeight: true
            iconSize: 16
            buttonPadding: 6
            buttonRadius: 5
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.hoverBg
            activeBg: root.tint(root.accent, 0.30)
        }

        BarClock {
            Layout.fillHeight: true
            inlineDate: true
            timeSize: 12
            dateSize: 10
            timeWeight: Font.Normal
            fontFamily: "monospace"
            horizontalPadding: 8
            radius: 5
            fg: theme.windowText
            muted: theme.inactiveText
            bg: "transparent"
            hoverBg: root.hoverBg
        }

        BarButton {
            visible: appConfig.showControls
            icon: "preferences-system"
            iconSize: 17
            horizontalPadding: 6
            Layout.fillHeight: true
            Layout.preferredWidth: 32
            radius: 5
            fg: root.accent
            bgHover: root.hoverBg
            onClicked: shell.togglePopup("control", Screen.name)
        }
    }
}
