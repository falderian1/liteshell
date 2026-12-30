import QtQuick
import QtQuick.Layouts

// Command Center style OSD (volume / brightness). Shown briefly by Shell.
Item {
    id: root

    property string kind: "volume"
    property int value: 0
    property bool muted: false

    function iconName() {
        if (root.kind === "brightness")
            return "brightness-high"
        if (!root.muted && root.value > 0) {
            if (root.value < 34)
                return "audio-volume-low"
            if (root.value < 67)
                return "audio-volume-medium"
            return "audio-volume-high"
        }
        return "audio-volume-muted"
    }

    function label() {
        return root.kind === "brightness" ? "brightness" : "volume"
    }

    Rectangle {
        id: card
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        width: 330
        height: 86
        radius: 8
        color: "#101216"
        border.width: 1
        border.color: "#262932"

        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 1
            anchors.leftMargin: 1
            anchors.rightMargin: 1
            height: 2
            radius: 1
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0.0
                    color: Qt.rgba(theme.highlight.r, theme.highlight.g,
                                   theme.highlight.b, 0.55)
                }
                GradientStop { position: 0.5; color: theme.highlight }
                GradientStop {
                    position: 1.0
                    color: Qt.lighter(theme.highlight, 1.35)
                }
            }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            anchors.topMargin: 14
            anchors.bottomMargin: 14
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Image {
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    sourceSize.width: 22
                    sourceSize.height: 22
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    source: "image://appicon/" + root.iconName()
                        + "?v=" + theme.iconRevision
                }

                Text {
                    Layout.fillWidth: true
                    text: root.label()
                    color: "#8f98a6"
                    font.pixelSize: 11
                    font.family: "monospace"
                    font.weight: Font.DemiBold
                }

                Text {
                    text: root.muted && root.kind === "volume"
                        ? "muted" : root.value + "%"
                    color: root.muted && root.kind === "volume"
                        ? "#8f98a6" : "#c6cbd4"
                    font.pixelSize: 15
                    font.family: "monospace"
                    font.weight: Font.DemiBold
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 8
                radius: 4
                color: "#15171d"
                border.width: 1
                border.color: "#23262f"

                Rectangle {
                    anchors.left: parent.left
                    anchors.leftMargin: 1
                    anchors.verticalCenter: parent.verticalCenter
                    height: 4
                    radius: 2
                    width: Math.max(0, (parent.width - 2) * (root.muted
                        && root.kind === "volume" ? 0 : root.value) / 100)
                    color: theme.highlight
                }
            }
        }
    }
}
