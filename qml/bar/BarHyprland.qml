import QtQuick
import QtQuick.Layouts

// Hyprland / Waybar: flush edge-to-edge bar, monospace data, centered
// icon-only workspace chips, vitals on the left, tray/status on the right.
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
        color: root.tint(theme.border, 0.8)
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: 2
        anchors.bottomMargin: 2
        spacing: 6

        // Left zone: vitals then app launcher.
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 0

            RowLayout {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                BarVitals {
                    Layout.fillHeight: true
                    showIcon: true
                    showTemps: true
                    shortLabels: false
                    iconSize: 14
                    fontSize: 10
                    fontFamily: "monospace"
                    horizontalPadding: 6
                    radius: 6
                    fg: theme.windowText
                    bg: "transparent"
                    bgHover: root.tint(theme.hover, 0.55)
                }

                Rectangle {
                    visible: appConfig.showVitals && appConfig.showLauncher
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 16
                    Layout.alignment: Qt.AlignVCenter
                    color: root.tint(theme.border, 0.8)
                }

                BarButton {
                    visible: appConfig.showLauncher
                    icon: "start-here-kde"
                    iconSize: 19
                    horizontalPadding: 7
                    Layout.fillHeight: true
                    Layout.preferredWidth: 34
                    radius: 6
                    fg: theme.windowText
                    fontFamily: "monospace"
                    bgHover: root.tint(theme.hover, 0.55)
                    onClicked: shell.togglePopup("launcher", Screen.name)
                }
            }
        }

        // Center zone: icon-only task buttons, centered on the output.
        Item {
            Layout.fillHeight: true
            Layout.preferredWidth: appConfig.showTasks ? centeredTasks.implicitWidth : 0

            BarTasks {
                id: centeredTasks
                anchors.centerIn: parent
                height: parent.height
                showTitles: false
                fg: theme.windowText
                checkedFg: theme.windowText
                hoverBg: root.tint(theme.hover, 0.55)
                activeBg: root.tint(theme.highlight, 0.22)
                accent: theme.highlight
                itemRadius: 6
                indicatorMode: 0
                iconSize: 18
                fontSize: 11
                fontFamily: "monospace"
                horizontalPadding: 8
                titleWidth: 0
                minimizedOpacity: 0.45
            }
        }

        // Right zone: tray, status cluster, media, clock, controls.
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 0

            RowLayout {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                BarTray {
                    Layout.fillHeight: true
                    iconSize: 17
                    buttonSize: 28
                    buttonRadius: 6
                    hoverBg: root.tint(theme.hover, 0.55)
                }

                BarStatus {
                    Layout.fillHeight: true
                    iconSize: 17
                    buttonPadding: 6
                    buttonRadius: 6
                    fg: theme.windowText
                    muted: theme.inactiveText
                    hoverBg: root.tint(theme.hover, 0.55)
                    activeBg: root.tint(theme.highlight, 0.22)
                    spacing: 2
                }

                BarMedia {
                    Layout.fillHeight: true
                    fg: theme.windowText
                    muted: theme.inactiveText
                    hoverBg: root.tint(theme.hover, 0.55)
                    playBg: root.tint(theme.highlight, 0.24)
                    playHoverBg: root.tint(theme.highlight, 0.4)
                    buttonRadius: 6
                    iconSize: 15
                    buttonPadding: 6
                    fontFamily: "monospace"
                    showTitle: true
                    showArtist: true
                }

                Rectangle {
                    visible: ((appConfig.showTray && tray.count > 0)
                        || appConfig.showStatus
                        || (appConfig.showMedia && media.hasPlayer))
                        && (appConfig.showClock || appConfig.showControls)
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 16
                    Layout.alignment: Qt.AlignVCenter
                    color: root.tint(theme.border, 0.8)
                }

                BarClock {
                    Layout.fillHeight: true
                    inlineDate: true
                    timeSize: 12
                    dateSize: 11
                    timeWeight: Font.Medium
                    fontFamily: "monospace"
                    letterSpacing: 0.3
                    horizontalPadding: 8
                    radius: 6
                    fg: theme.windowText
                    muted: theme.inactiveText
                    hoverBg: root.tint(theme.hover, 0.55)
                }

                BarButton {
                    visible: appConfig.showControls
                    icon: "preferences-system"
                    iconSize: 18
                    horizontalPadding: 7
                    Layout.fillHeight: true
                    Layout.preferredWidth: 32
                    radius: 6
                    fg: theme.windowText
                    bgHover: root.tint(theme.hover, 0.55)
                    onClicked: shell.togglePopup("control", Screen.name)
                }
            }
        }
    }
}
