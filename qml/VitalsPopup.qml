import QtQuick
import QtQuick.Layouts
import QtQuick.Window

Rectangle {
    id: root
    color: "#101216"
    radius: 8
    border.color: "#262932"
    border.width: 1

    function tint(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a)
    }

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
            GradientStop { position: 0.0; color: root.tint(theme.highlight, 0.55) }
            GradientStop { position: 0.5; color: theme.highlight }
            GradientStop { position: 1.0; color: Qt.lighter(theme.highlight, 1.35) }
        }
    }
    focus: true

    function takeFocus() {
        root.forceActiveFocus()
    }

    function pct(value) {
        return Math.round(value) + "%"
    }

    function temp(value) {
        return value >= 0 ? Math.round(value) + " °C" : "n/a"
    }

    function levelColor(value) {
        if (value >= 90)
            return "#da4453"
        if (value >= 70)
            return "#f67400"
        return theme.highlight
    }

    function usageTextColor(value) {
        if (value >= 90)
            return "#da4453"
        if (value >= 70)
            return "#f67400"
        return "#c6cbd4"
    }

    function tempTextColor(value) {
        if (value >= 85)
            return "#da4453"
        if (value >= 70)
            return "#f67400"
        return "#c6cbd4"
    }

    Keys.onEscapePressed: shell.closePopup(Screen.name)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: "system vitals"
            color: "#c6cbd4"
            font.pixelSize: 15
            font.family: "monospace"
            font.weight: Font.DemiBold
        }

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "CPU"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                Layout.fillWidth: true
            }
            Text {
                text: "Usage " + pct(vitals.cpuUsage)
                color: root.usageTextColor(vitals.cpuUsage)
                font.pixelSize: 12
                font.family: "monospace"
            }
            Text {
                text: "Temp " + temp(vitals.cpuTemp)
                color: root.tempTextColor(vitals.cpuTemp)
                font.pixelSize: 12
                font.family: "monospace"
                Layout.preferredWidth: 92
                horizontalAlignment: Text.AlignRight
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 4
            radius: 2
            color: theme.border
            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, vitals.cpuUsage / 100))
                height: parent.height
                radius: 2
                color: root.levelColor(vitals.cpuUsage)
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: theme.border }

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: vitals.hasGpu ? "GPU · " + vitals.gpuName : "GPU"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            Text {
                text: vitals.hasGpu ? "Usage " + pct(vitals.gpuUsage) : "Not detected"
                color: vitals.hasGpu
                    ? root.usageTextColor(vitals.gpuUsage) : "#c6cbd4"
                font.pixelSize: 12
                font.family: "monospace"
            }
            Text {
                visible: vitals.hasGpu
                text: "Temp " + temp(vitals.gpuTemp)
                color: root.tempTextColor(vitals.gpuTemp)
                font.pixelSize: 12
                font.family: "monospace"
                Layout.preferredWidth: 92
                horizontalAlignment: Text.AlignRight
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 4
            radius: 2
            color: theme.border
            Rectangle {
                width: vitals.hasGpu
                    ? parent.width * Math.max(0, Math.min(1, vitals.gpuUsage / 100))
                    : 0
                height: parent.height
                radius: 2
                color: root.levelColor(vitals.gpuUsage)
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: theme.border }

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "MEM"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                Layout.fillWidth: true
            }
            Text {
                text: "Usage " + pct(vitals.memUsage)
                color: root.usageTextColor(vitals.memUsage)
                font.pixelSize: 12
                font.family: "monospace"
            }
            Text {
                text: vitals.memUsedGb.toFixed(1) + " / "
                    + vitals.memTotalGb.toFixed(1) + " GiB"
                color: "#aeb6c2"
                font.pixelSize: 11
                font.family: "monospace"
                Layout.preferredWidth: 120
                horizontalAlignment: Text.AlignRight
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 4
            radius: 2
            color: theme.border
            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, vitals.memUsage / 100))
                height: parent.height
                radius: 2
                color: root.levelColor(vitals.memUsage)
            }
        }

        Item { Layout.fillHeight: true }
    }
}
