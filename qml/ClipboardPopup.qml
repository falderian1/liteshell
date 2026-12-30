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
                text: "Clipboard"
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
                enabled: clipboard.count > 0
                onClicked: clipboard.clear()
            }
        }

        Text {
            visible: clipboard.count === 0
            Layout.fillWidth: true
            Layout.topMargin: 8
            text: clipboard.available
                ? "Clipboard history is empty.\nCopy some text and it will appear here."
                : "Clipboard needs a Wayland session and wl-clipboard (wl-paste, wl-copy)."
            color: "#aeb6c2"
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }

        ListView {
            id: list
            visible: clipboard.count > 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: clipboard.history

            delegate: Rectangle {
                width: list.width
                height: 66
                radius: 8
                color: theme.button
                border.width: 1
                border.color: itemMouse.containsMouse ? theme.highlight : theme.border

                MouseArea {
                    id: itemMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        clipboard.copyAt(index)
                        shell.closePopup(Screen.name)
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 6

                    Text {
                        Layout.fillWidth: true
                        text: modelData
                        color: "#c6cbd4"
                        font.pixelSize: 11
                        wrapMode: Text.WrapAnywhere
                        maximumLineCount: 3
                        elide: Text.ElideRight
                    }
                    PillButton {
                        Layout.preferredWidth: 26
                        Layout.preferredHeight: 26
                        Layout.alignment: Qt.AlignTop
                        pill: true
                        horizontalPadding: 0
                        icon: "window-close"
                        iconSize: 12
                        onClicked: clipboard.removeAt(index)
                    }
                }
            }
        }
    }
}
