import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQml

ColumnLayout {
    id: root

    property string label: ""
    property string valueText: ""
    property real from: 0
    property real to: 100
    property real stepSize: 1
    property real initialValue: 0

    signal moved(real value)

    spacing: 2

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Text {
            Layout.fillWidth: true
            text: root.label
            color: theme.inactiveText
            font.pixelSize: 11
        }
        Text {
            text: root.valueText
            color: theme.windowText
            font.pixelSize: 12
        }
    }

    Slider {
        id: slider
        Layout.fillWidth: true
        Layout.preferredHeight: 26
        from: root.from
        to: root.to
        stepSize: root.stepSize
        live: false
        value: root.initialValue

        onMoved: root.moved(slider.value)

        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            implicitWidth: 200
            implicitHeight: 4
            width: slider.availableWidth
            height: implicitHeight
            radius: 2
            color: theme.button
            Rectangle {
                width: slider.visualPosition * parent.width
                height: parent.height
                radius: 2
                color: theme.highlight
            }
        }
        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition
                * (slider.availableWidth - width)
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            implicitWidth: 16
            implicitHeight: 16
            radius: 8
            color: slider.pressed
                ? Qt.lighter(theme.highlight, 1.2) : theme.highlight
            border.width: 2
            border.color: theme.window
        }
    }
}
