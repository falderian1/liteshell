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
        searchField.forceActiveFocus()
    }

    function resetSearch() {
        searchField.text = ""
        searchField.forceActiveFocus()
    }

    Keys.onEscapePressed: shell.closePopup(Screen.name)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        TextField {
            id: searchField
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            placeholderText: "Type to search applications"
            color: theme.viewText
            placeholderTextColor: "#aeb6c2"
            selectionColor: theme.highlight
            selectedTextColor: theme.highlightedText
            font.pixelSize: 14
            leftPadding: 12
            rightPadding: 12
            focus: true
            background: Rectangle {
                color: theme.view
                radius: 8
                border.width: 1
                border.color: searchField.activeFocus ? theme.highlight : theme.border
            }
            onTextChanged: launcherModel.setFilter(text)
            Keys.onEscapePressed: shell.closePopup(Screen.name)
        }

        GridView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            cellWidth: 116
            cellHeight: 104
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: launcherModel

            delegate: Item {
                id: appItem
                required property int index
                required property string name
                required property string icon

                width: 116
                height: 104

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 4
                    radius: 8
                    color: appMouse.containsMouse ? theme.hover : "transparent"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 4
                        Image {
                            Layout.alignment: Qt.AlignHCenter
                            source: appItem.icon.length === 0
                                ? ""
                                : (appItem.icon.startsWith("/")
                                    ? "file://" + appItem.icon
                                    : "image://appicon/" + appItem.icon
                                      + "?v=" + theme.iconRevision)
                            sourceSize.width: 44
                            sourceSize.height: 44
                            Layout.preferredWidth: 44
                            Layout.preferredHeight: 44
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                        }
                        Text {
                            Layout.fillWidth: true
                            text: appItem.name
                            color: "#c6cbd4"
                            font.pixelSize: 11
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            wrapMode: Text.Wrap
                            maximumLineCount: 2
                        }
                    }
                }

                MouseArea {
                    id: appMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        launcherModel.launch(appItem.index)
                        shell.closePopup(Screen.name)
                    }
                }
            }
        }
    }
}
