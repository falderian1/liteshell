import QtQuick
import QtQuick.Layouts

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

    Keys.onEscapePressed: {
        tray.closeMenu()
        shell.closePopup(Screen.name)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 4

        RowLayout {
            visible: tray.menuCanGoBack
            Layout.fillWidth: true
            spacing: 6

            PillButton {
                Layout.preferredHeight: 28
                pill: true
                horizontalPadding: 8
                icon: "go-previous"
                iconSize: 13
                text: "Back"
                onClicked: tray.menuBack()
            }
        }

        ListView {
            id: menuList
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 1
            model: tray.menuItems

            delegate: Rectangle {
                id: entry
                property var menuEntry: modelData
                width: menuList.width
                height: menuEntry.separator ? 9 : 30
                radius: 5
                color: menuEntry.separator ? "transparent"
                    : (menuEntry.enabled && entryMouse.containsMouse
                        ? theme.hover : "transparent")

                Rectangle {
                    visible: entry.menuEntry.separator
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    height: 1
                    color: theme.border
                }

                RowLayout {
                    visible: !entry.menuEntry.separator
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 6

                    Text {
                        visible: entry.menuEntry.checkable
                        Layout.preferredWidth: 12
                        text: entry.menuEntry.checked ? "✓" : ""
                        color: "#c6cbd4"
                        font.pixelSize: 12
                    }
                    Text {
                        Layout.fillWidth: true
                        text: entry.menuEntry.label
                        color: entry.menuEntry.enabled
                            ? "#c6cbd4" : "#aeb6c2"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                    Text {
                        visible: entry.menuEntry.hasSubmenu
                        text: "▸"
                        color: "#aeb6c2"
                        font.pixelSize: 12
                    }
                }

                MouseArea {
                    id: entryMouse
                    visible: !entry.menuEntry.separator
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: entry.menuEntry.enabled
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (entry.menuEntry.hasSubmenu) {
                            tray.enterSubmenu(index)
                        } else {
                            tray.activateMenuItem(index)
                            shell.closePopup(Screen.name)
                        }
                    }
                }
            }
        }
    }
}
