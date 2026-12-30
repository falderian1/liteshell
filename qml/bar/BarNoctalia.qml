import QtQuick
import QtQuick.Layouts

// Noctalia: floating glass capsule with accent-filled active tasks and
// grouped modules in soft translucent pills.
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
    function capsuleAlpha() {
        return Math.max(0.18, Math.min(0.5, 0.55 - appConfig.panelOpacity * 0.25))
    }

    Rectangle {
        id: bar
        anchors.fill: parent
        anchors.topMargin: appConfig.panelMargin
        anchors.bottomMargin: appConfig.panelMargin
        anchors.leftMargin: Math.max(10, appConfig.panelMargin + 4)
        anchors.rightMargin: Math.max(10, appConfig.panelMargin + 4)
        radius: Math.min(height / 2, appConfig.panelRadius + 2)
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: root.tint(Qt.lighter(theme.window, 1.18),
                                 Math.min(1.0, appConfig.panelOpacity * 0.96))
            }
            GradientStop {
                position: 1.0
                color: root.tint(Qt.darker(theme.window, 1.06),
                                 appConfig.panelOpacity)
            }
        }
        border.width: 1
        border.color: root.tint(root.mix(theme.border, theme.highlight, 0.3), 0.6)

        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            height: 1
            color: root.tint(theme.highlight, 0.28)
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 6
            anchors.rightMargin: 6
            anchors.topMargin: 3
            anchors.bottomMargin: 3
            spacing: 6

            Rectangle {
                visible: appConfig.showLauncher || appConfig.showTasks
                Layout.fillHeight: true
                Layout.preferredWidth: leftRow.implicitWidth + 8
                radius: height / 2
                color: root.tint(theme.button, root.capsuleAlpha())
                border.width: 1
                border.color: root.tint(theme.border, 0.35)

                RowLayout {
                    id: leftRow
                    anchors.fill: parent
                    anchors.margins: 2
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
                        bg: "transparent"
                        bgHover: root.tint(theme.hover, 0.65)
                        onClicked: shell.togglePopup("launcher", Screen.name)
                    }
                    BarTasks {
                        Layout.fillHeight: true
                        fg: theme.windowText
                        checkedFg: theme.highlightedText
                        hoverBg: root.tint(theme.hover, 0.65)
                        activeBg: root.tint(theme.highlight, 0.9)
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

            Item { Layout.fillWidth: true }

            Rectangle {
                visible: appConfig.showMedia && media.hasPlayer
                Layout.fillHeight: true
                Layout.preferredWidth: mediaRow.implicitWidth + 12
                radius: height / 2
                color: root.tint(theme.button, root.capsuleAlpha())
                border.width: 1
                border.color: root.tint(theme.border, 0.35)

                RowLayout {
                    id: mediaRow
                    anchors.fill: parent
                    anchors.leftMargin: 4
                    anchors.rightMargin: 7
                    anchors.topMargin: 2
                    anchors.bottomMargin: 2
                    spacing: 2

                    BarMedia {
                        Layout.fillHeight: true
                        fg: theme.windowText
                        muted: theme.inactiveText
                        hoverBg: root.tint(theme.hover, 0.65)
                        playBg: root.tint(theme.highlight, 0.22)
                        playHoverBg: root.tint(theme.highlight, 0.38)
                        buttonRadius: height / 2
                        iconSize: 15
                        buttonPadding: 6
                        showTitle: true
                        showArtist: false
                    }
                }
            }

            Item { Layout.fillWidth: true }

            RowLayout {
                Layout.fillHeight: true
                spacing: 4

                Rectangle {
                    visible: (appConfig.showTray && tray.count > 0) || appConfig.showStatus
                    Layout.fillHeight: true
                    Layout.preferredWidth: statusRow.implicitWidth + 8
                    radius: height / 2
                    color: root.tint(theme.button, root.capsuleAlpha())
                    border.width: 1
                    border.color: root.tint(theme.border, 0.35)

                    RowLayout {
                        id: statusRow
                        anchors.fill: parent
                        anchors.margins: 2
                        spacing: 1

                        BarTray {
                            Layout.fillHeight: true
                            iconSize: 17
                            buttonSize: 26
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
                            spacing: 1
                        }
                    }
                }

                Rectangle {
                    visible: appConfig.showVitals || appConfig.showClock
                    Layout.fillHeight: true
                    Layout.preferredWidth: rightInfo.implicitWidth + 8
                    radius: height / 2
                    color: root.tint(theme.button, root.capsuleAlpha())
                    border.width: 1
                    border.color: root.tint(theme.border, 0.35)

                    RowLayout {
                        id: rightInfo
                        anchors.fill: parent
                        anchors.margins: 2
                        spacing: 2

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
}
