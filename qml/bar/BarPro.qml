import QtQuick
import QtQuick.Layouts

// Professional: the only shell design. Structured workstation bar with
// Plasma colors, tinted translucent surface, squared corners, accent task
// edges, and fully configurable module order on top.
Rectangle {
    id: root

    function tint(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

    readonly property color hoverBg: root.tint(theme.hover, 0.5)
    readonly property color activeBg: root.tint(theme.button, 0.85)
    readonly property int controlRadius: Math.max(2, Math.min(6, appConfig.panelRadius))
    readonly property real densityScale: appConfig.barSize === "compact" ? 0.88
        : (appConfig.barSize === "large" ? 1.12 : 1.0)
    readonly property int itemPad: Math.max(5, Math.round(7 * densityScale))

    anchors.fill: parent
    anchors.margins: appConfig.panelMargin
    radius: Math.min(8, appConfig.panelRadius)
    clip: true
    // Layered surface: lit top edge fading to the base
    // tone, instead of one flat tint.
    gradient: Gradient {
        GradientStop {
            position: 0.0
            color: root.tint(Qt.lighter(theme.proSurface, 1.09),
                             Math.min(1.0, appConfig.panelOpacity * 0.97))
        }
        GradientStop {
            position: 0.45
            color: root.tint(theme.proSurface, appConfig.panelOpacity)
        }
        GradientStop {
            position: 1.0
            color: root.tint(Qt.darker(theme.proSurface, 1.04),
                             appConfig.panelOpacity)
        }
    }
    border.width: 1
    border.color: root.tint(theme.border, 0.9)

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.tint(theme.windowText, 0.10)
    }

    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: root.tint(theme.border, 0.45)
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.topMargin: 3
        anchors.bottomMargin: 3
        spacing: 6

        Repeater {
            model: appConfig.moduleOrder.split(",")
            delegate: Loader {
                id: moduleLoader
                required property string modelData
                required property int index

                Layout.fillHeight: true
                Layout.fillWidth: modelData === "spacer"
                Layout.preferredWidth: modelData === "spacer" ? 0
                    : (item && item.visible ? item.implicitWidth : 0)
                visible: modelData === "spacer" ? true : (item ? item.visible : true)
                sourceComponent: {
                    switch (modelData) {
                    case "launcher": return launcherComp
                    case "tasks": return tasksComp
                    case "spacer": return spacerComp
                    case "media": return mediaComp
                    case "vitals": return vitalsComp
                    case "tray": return trayComp
                    case "status": return statusComp
                    case "clock": return clockComp
                    case "controls": return controlsComp
                    default: return null
                    }
                }
            }
        }
    }

    Component {
        id: spacerComp
        Item { implicitWidth: 0; implicitHeight: 0 }
    }

    Component {
        id: launcherComp
        BarButton {
            visible: appConfig.showLauncher
            icon: "system-search"
            iconSize: appConfig.barIconSize + 3
            horizontalPadding: root.itemPad + 1
            radius: 8
            fg: theme.windowText
            // Accent chip: the one focal button on the bar.
            bg: root.tint(theme.highlight, 0.20)
            bgHover: root.tint(theme.highlight, 0.36)
            bgChecked: root.tint(theme.highlight, 0.36)
            onClicked: shell.launchKrunner()
        }
    }

    Component {
        id: tasksComp
        BarTasks {
            visible: appConfig.showTasks
            fg: theme.windowText
            checkedFg: theme.windowText
            hoverBg: root.hoverBg
            activeBg: root.activeBg
            accent: theme.highlight
            itemRadius: root.controlRadius
            indicatorMode: 2
            boxedActive: true
            iconSize: appConfig.barIconSize
            fontSize: appConfig.barFontSize
            horizontalPadding: Math.max(5, Math.round(8 * root.densityScale))
            titleWidth: 108
            minimizedOpacity: 0.45
            showTitles: appConfig.taskLabels
        }
    }

    Component {
        id: mediaComp
        BarMedia {
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.hoverBg
            playBg: root.tint(theme.highlight, 0.18)
            playHoverBg: root.tint(theme.highlight, 0.32)
            buttonRadius: root.controlRadius
            iconSize: Math.max(13, appConfig.barIconSize - 3)
            buttonPadding: 5
            showTitle: true
            showArtist: true
        }
    }

    Component {
        id: vitalsComp
        BarVitals {
            visible: appConfig.showVitals && hasMetrics
            showIcon: false
            showTemps: true
            shortLabels: false
            showCpu: appConfig.showVitalsCpu
            showGpu: appConfig.showVitalsGpu
            showMem: appConfig.showVitalsMem
            showCpuTemp: appConfig.showVitalsCpuTemp
            showGpuTemp: appConfig.showVitalsGpuTemp
            fontSize: appConfig.dataFontSize
            fontFamily: ""
            horizontalPadding: root.itemPad
            radius: 8
            fg: theme.windowText
            bg: root.tint(theme.windowText, 0.05)
            bgHover: root.hoverBg
        }
    }

    Component {
        id: trayComp
        BarTray {
            iconSize: appConfig.barIconSize + 1
            buttonSize: Math.max(26, Math.round(30 * root.densityScale))
            buttonRadius: root.controlRadius
            hoverBg: root.hoverBg
        }
    }

    Component {
        id: statusComp
        BarStatus {
            iconSize: appConfig.barIconSize + 1
            buttonPadding: 7
            buttonRadius: root.controlRadius
            fg: theme.windowText
            muted: theme.inactiveText
            hoverBg: root.hoverBg
            activeBg: root.activeBg
        }
    }

    Component {
        id: clockComp
        Item {
            visible: appConfig.showClock
            implicitWidth: clockRow.implicitWidth
            implicitHeight: clockRow.implicitHeight

            RowLayout {
                id: clockRow
                anchors.fill: parent
                spacing: 8

                // Hairline separator before the clock group.
                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 18
                    Layout.alignment: Qt.AlignVCenter
                    color: root.tint(theme.border, 0.65)
                }

                BarClock {
                    inlineDate: appConfig.clockInlineDate
                    timeSize: appConfig.barFontSize + 2
                    dateSize: Math.max(8, appConfig.barFontSize - 2)
                    timeWeight: Font.DemiBold
                    horizontalPadding: root.itemPad + 1
                    radius: 8
                    fg: theme.windowText
                    muted: theme.inactiveText
                    bg: root.tint(theme.windowText, 0.05)
                    hoverBg: root.hoverBg
                }
            }
        }
    }

    Component {
        id: controlsComp
        BarButton {
            visible: appConfig.showControls
            icon: "preferences-system"
            iconSize: appConfig.barIconSize + 1
            horizontalPadding: root.itemPad
            radius: 8
            fg: theme.windowText
            bg: root.tint(theme.windowText, 0.05)
            bgHover: root.hoverBg
            onClicked: shell.togglePopup("control", Screen.name)
        }
    }
}
