import QtQuick
import QtQuick.Layouts

// Plasma: exact copy of stock KDE PlasmaShell panel look — flush
// full-width dark surface, tight 4px corners on hover only, kickoff
// icon, left vitals text, icon tasks with underline centered on
// screen, right cluster media/tray/status/stacked clock. No
// keyboard-layout widget: LiteShell has no layout backend
// (PlasmaShell shows "US" there).
Rectangle {
    id: root

    function tint(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    readonly property color hoverBg: root.tint(theme.hover, 0.7)

    anchors.fill: parent
    // PlasmaShell panel is near-opaque; floor it so wallpaper and
    // desktop widgets never bleed through (low panelOpacity config).
    color: root.tint(theme.window, Math.max(0.92, appConfig.panelOpacity))

    Rectangle {
        visible: appConfig.panelPosition !== "top"
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.tint(theme.border, 0.6)
    }
    Rectangle {
        visible: appConfig.panelPosition === "top"
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.tint(theme.border, 0.6)
    }

    // Left cluster, anchored to left edge.
    RowLayout {
        anchors.left: parent.left
        anchors.leftMargin: 4
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        spacing: 2

        BarButton {
            visible: appConfig.showLauncher
            icon: "start-here-kde"
            iconSize: 22
            horizontalPadding: 6
            Layout.fillHeight: true
            Layout.preferredWidth: 36
            radius: 4
            fg: theme.windowText
            bgHover: root.hoverBg
            onClicked: shell.launchKrunner()
        }

        BarVitals {
            Layout.fillHeight: true
            showIcon: false
            showTemps: true
            shortLabels: false
            showDisk: true
            memLabel: "RAM"
            colorize: false
            showCpu: appConfig.showVitalsCpu
            showGpu: appConfig.showVitalsGpu
            showMem: appConfig.showVitalsMem
            showCpuTemp: appConfig.showVitalsCpuTemp
            showGpuTemp: appConfig.showVitalsGpuTemp
            fontSize: appConfig.dataFontSize
            horizontalPadding: 6
            radius: 4
            fg: theme.windowText
            bg: "transparent"
            bgHover: root.hoverBg
        }
    }

    // Tasks anchored to SCREEN center, independent of cluster widths.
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
        accent: theme.highlight
        itemRadius: 4
        indicatorMode: 0
        boxedActive: false
        iconSize: 20
        fontSize: 12
        horizontalPadding: 6
        titleWidth: 112
        minimizedOpacity: 0.45
        // PlasmaShell task manager is icon-only regardless of
        // the LiteShell taskLabels setting.
        showTitles: false
    }

    // Right cluster, anchored to right edge.
    RowLayout {
        anchors.right: parent.right
        anchors.rightMargin: 4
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
            buttonRadius: 4
            iconSize: 16
            buttonPadding: 5
            showTitle: true
            showArtist: false
        }

        BarTray {
            Layout.fillHeight: true
            iconSize: 17
            buttonSize: 26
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
            activeBg: root.tint(theme.highlight, 0.25)
        }

        BarClock {
            Layout.fillHeight: true
            inlineDate: false
            timeSize: 12
            dateSize: 9
            timeWeight: Font.Normal
            horizontalPadding: 8
            radius: 4
            fg: theme.windowText
            muted: theme.inactiveText
            bg: "transparent"
            hoverBg: root.hoverBg
        }

        BarButton {
            visible: appConfig.showControls
            icon: "preferences-system"
            iconSize: 18
            horizontalPadding: 6
            Layout.fillHeight: true
            Layout.preferredWidth: 32
            radius: 4
            fg: theme.windowText
            bgHover: root.hoverBg
            onClicked: shell.togglePopup("control", Screen.name)
        }
    }
}
