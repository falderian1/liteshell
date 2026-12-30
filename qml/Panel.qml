import QtQuick

// Bar host: Command Center pro bar (BarCommandCenter.qml).
Item {
    id: root

    Loader {
        anchors.fill: parent
        source: "bar/BarCommandCenter.qml"
    }
}
