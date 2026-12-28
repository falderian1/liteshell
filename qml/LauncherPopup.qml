import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Window

Rectangle {
    id: root
    color: "#e61b1e24"
    radius: 8
    border.color: "#3a3f4a"
    border.width: 1

    function resetSearch() {
        searchField.text = ""
        searchField.forceActiveFocus()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        TextField {
            id: searchField
            Layout.fillWidth: true
            placeholderText: "Type to search applications"
            focus: true
            onTextChanged: launcherModel.setFilter(text)
            Keys.onEscapePressed: shell.closeLauncher(Screen.name)
        }

        GridView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            cellWidth: 110
            cellHeight: 96
            clip: true
            model: launcherModel

            delegate: Item {
                required property int index
                required property string name
                required property string icon

                width: 110
                height: 96

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 6
                    spacing: 4
                    Image {
                        Layout.alignment: Qt.AlignHCenter
                        source: icon.length === 0
                            ? ""
                            : (icon.startsWith("/") ? "file://" + icon
                                                     : "image://appicon/" + icon)
                        sourceSize.width: 40
                        sourceSize.height: 40
                        width: 40
                        height: 40
                        fillMode: Image.PreserveAspectFit
                    }
                    Text {
                        Layout.fillWidth: true
                        text: name
                        color: "white"
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.ElideRight
                        maximumLineCount: 2
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        launcherModel.launch(index)
                        shell.closeLauncher(Screen.name)
                    }
                }
            }
        }
    }
}
