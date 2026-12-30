import QtQuick
import QtQuick.Layouts

// StatusNotifier system tray icons. Left click activates; right click opens
// the DBusMenu popup. Overflow is configurable: menu, hide, or show all.
RowLayout {
    id: root

    property int iconSize: 18
    property int buttonSize: 28
    property color hoverBg: theme.hover
    property int buttonRadius: 6
    property real iconOpacity: 0.92

    readonly property int visibleLimit: appConfig.trayOverflow === "all"
        ? 0 : appConfig.trayMaxIcons
    readonly property bool overflow: appConfig.trayOverflow === "menu"
        && visibleLimit > 0 && tray.count > visibleLimit

    visible: appConfig.showTray && tray.count > 0
    spacing: 2

    Repeater {
        model: tray.items
        delegate: Item {
            id: trayButton
            Layout.fillHeight: true
            Layout.preferredWidth: visible ? root.buttonSize : 0
            Layout.preferredHeight: root.buttonSize
            Layout.alignment: Qt.AlignVCenter
            visible: root.visibleLimit <= 0 || index < root.visibleLimit

            Rectangle {
                anchors.fill: parent
                radius: root.buttonRadius
                color: trayMouse.containsMouse ? root.hoverBg : "transparent"

                Image {
                    anchors.centerIn: parent
                    width: root.iconSize
                    height: root.iconSize
                    sourceSize.width: root.iconSize
                    sourceSize.height: root.iconSize
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    opacity: root.iconOpacity
                    source: modelData.iconKey.length > 0
                        ? "image://tray/" + modelData.iconKey
                        : "image://appicon/" + (modelData.iconName.length > 0
                            ? modelData.iconName : "application-x-executable")
                            + "?v=" + theme.iconRevision
                }

                Rectangle {
                    visible: modelData.attention === true
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.rightMargin: 2
                    anchors.bottomMargin: 2
                    width: 5
                    height: 5
                    radius: 2.5
                    color: theme.highlight
                }
            }

            MouseArea {
                id: trayMouse
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                cursorShape: Qt.PointingHandCursor
                onClicked: function(mouse) {
                    if (mouse.button === Qt.RightButton)
                        tray.openMenu(index)
                    else
                        tray.activate(index)
                }
            }
        }
    }

    Item {
        visible: root.overflow
        Layout.fillHeight: true
        Layout.preferredWidth: visible ? root.buttonSize : 0
        Layout.preferredHeight: root.buttonSize
        Layout.alignment: Qt.AlignVCenter

        Rectangle {
            anchors.fill: parent
            radius: root.buttonRadius
            color: overflowMouse.containsMouse ? root.hoverBg : "transparent"

            Image {
                anchors.centerIn: parent
                width: root.iconSize - 2
                height: root.iconSize - 2
                sourceSize.width: root.iconSize - 2
                sourceSize.height: root.iconSize - 2
                fillMode: Image.PreserveAspectFit
                smooth: true
                source: "image://appicon/go-next?v=" + theme.iconRevision
            }
        }

        MouseArea {
            id: overflowMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: tray.openOverflow(root.visibleLimit)
        }
    }
}
