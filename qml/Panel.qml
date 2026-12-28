import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Window

Rectangle {
    id: root
    color: "#cc1b1e24"
    implicitHeight: 44
    palette.buttonText: "white"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        Button {
            text: "Apps"
            Layout.fillHeight: true
            onClicked: shell.toggleLauncher(Screen.name)
        }

        Repeater {
            model: taskModel
            delegate: Button {
                required property int index
                required property string title
                required property string iconName
                required property bool active
                required property bool minimized

                Layout.fillHeight: true
                Layout.maximumWidth: 220
                flat: !active
                text: title
                icon.source: iconName.length === 0
                    ? ""
                    : (iconName.startsWith("/") ? "file://" + iconName
                                                : "image://appicon/" + iconName)
                opacity: minimized ? 0.55 : 1.0
                onClicked: taskModel.activate(index)
            }
        }

        Item { Layout.fillWidth: true }

        ColumnLayout {
            Layout.fillHeight: true
            spacing: 0
            Text {
                id: clockText
                color: "white"
                font.pixelSize: 16
                Layout.alignment: Qt.AlignRight
            }
            Text {
                id: dateText
                color: "#b8bcc4"
                font.pixelSize: 10
                Layout.alignment: Qt.AlignRight
            }
            Timer {
                interval: 1000
                running: true
                repeat: true
                triggeredOnStart: true
                onTriggered: {
                    const now = new Date()
                    clockText.text = Qt.formatDateTime(now, "hh:mm")
                    dateText.text = Qt.formatDateTime(now, "ddd dd MMM")
                }
            }
        }
    }
}
