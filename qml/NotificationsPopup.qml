import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Window

Rectangle {
    id: root
    color: "#101216"
    radius: 8
    border.color: "#262932"
    border.width: 1
    focus: true

    function takeFocus() {
        root.forceActiveFocus()
    }

    Keys.onEscapePressed: shell.closePopup(Screen.name)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: "Notifications"
                color: "#c6cbd4"
                font.pixelSize: 16
                font.weight: Font.DemiBold
            }
            PillButton {
                Layout.preferredHeight: 28
                pill: true
                icon: "edit-clear"
                iconSize: 14
                horizontalPadding: 8
                text: "Clear"
                enabled: notifications.count > 0
                onClicked: notifications.clearHistory()
            }
        }

        PillButton {
            Layout.fillWidth: true
            Layout.preferredHeight: 30
            pill: true
            checked: notifications.doNotDisturb
            icon: notifications.doNotDisturb
                ? "notifications-disabled-symbolic"
                : "notification-inactive-symbolic"
            iconSize: 14
            horizontalPadding: 8
            text: notifications.doNotDisturb
                ? "Do Not Disturb: On" : "Do Not Disturb: Off"
            onClicked: notifications.doNotDisturb = !notifications.doNotDisturb
        }

        Text {
            visible: notifications.count === 0
            Layout.fillWidth: true
            Layout.topMargin: 8
            text: notifications.available
                ? "No notifications yet."
                : "Notification service name is owned by another daemon (stop plasmashell or another notification daemon)."
            color: "#aeb6c2"
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }

        ListView {
            id: list
            visible: notifications.count > 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: notifications.history

            delegate: Rectangle {
                id: card
                property var entry: modelData
                width: list.width
                height: cardColumn.implicitHeight + 16
                radius: 8
                color: theme.button
                border.width: 1
                border.color: "#262932"

                ColumnLayout {
                    id: cardColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 8
                    spacing: 4

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Image {
                            Layout.preferredWidth: 24
                            Layout.preferredHeight: 24
                            Layout.alignment: Qt.AlignTop
                            sourceSize.width: 24
                            sourceSize.height: 24
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            source: card.entry.icon.startsWith("/")
                                ? "file://" + card.entry.icon
                                : "image://appicon/" + card.entry.icon
                                  + "?v=" + theme.iconRevision
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6

                                Text {
                                    Layout.fillWidth: true
                                    text: card.entry.appName.length > 0
                                        ? card.entry.appName : "System"
                                    color: "#aeb6c2"
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                    maximumLineCount: 1
                                }
                                Text {
                                    text: card.entry.time
                                    color: "#aeb6c2"
                                    font.pixelSize: 10
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: card.entry.summary
                                color: card.entry.urgency >= 2 ? theme.highlight
                                                               : "#c6cbd4"
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                            }
                            Text {
                                visible: card.entry.body.length > 0
                                Layout.fillWidth: true
                                text: card.entry.body
                                textFormat: Text.StyledText
                                color: "#c6cbd4"
                                font.pixelSize: 11
                                wrapMode: Text.Wrap
                                maximumLineCount: 3
                                elide: Text.ElideRight
                            }
                        }

                        PillButton {
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 26
                            Layout.alignment: Qt.AlignTop
                            pill: true
                            horizontalPadding: 0
                            icon: "window-close"
                            iconSize: 12
                            onClicked: notifications.removeNotification(card.entry.id)
                        }
                    }

                    RowLayout {
                        visible: card.entry.actions.length > 0
                        Layout.fillWidth: true
                        spacing: 6

                        Repeater {
                            model: card.entry.actions
                            delegate: PillButton {
                                Layout.preferredHeight: 26
                                pill: true
                                horizontalPadding: 8
                                iconSize: 12
                                text: modelData.label
                                onClicked: notifications.invokeAction(
                                    card.entry.id, modelData.key)
                            }
                        }
                    }
                }
            }
        }
    }
}
