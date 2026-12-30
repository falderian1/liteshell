import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

RowLayout {
    id: root

    property string label: ""
    property int value: 0
    property int minimum: 0
    property int maximum: 100
    property string suffix: ""

    signal edited(int value)

    spacing: 8

    function commit() {
        let parsed = parseInt(field.text, 10)
        if (isNaN(parsed)) {
            field.text = String(root.value)
            return
        }
        parsed = Math.max(root.minimum, Math.min(root.maximum, parsed))
        field.text = String(parsed)
        if (parsed !== root.value)
            root.edited(parsed)
    }

    Text {
        Layout.fillWidth: true
        text: root.label
        color: "#aeb6c2"
        font.pixelSize: 12
        font.family: "monospace"
        elide: Text.ElideRight
    }

    TextField {
        id: field
        Layout.preferredWidth: 92
        Layout.preferredHeight: 32
        text: String(root.value)
        horizontalAlignment: TextInput.AlignRight
        color: "#c6cbd4"
        selectionColor: theme.highlight
        selectedTextColor: Qt.lighter(theme.highlight, 1.4)
        font.pixelSize: 12
        font.family: "monospace"
        leftPadding: 8
        rightPadding: suffixText.visible ? suffixText.width + 16 : 8
        validator: IntValidator {
            bottom: root.minimum
            top: root.maximum
        }
        inputMethodHints: Qt.ImhDigitsOnly
        background: Rectangle {
            color: "#15171d"
            radius: 7
            border.width: 1
            border.color: field.activeFocus ? theme.highlight : "#23262f"
        }
        onEditingFinished: root.commit()

        Text {
            id: suffixText
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            visible: root.suffix.length > 0
            text: root.suffix
            color: theme.highlight
            font.pixelSize: 11
            font.family: "monospace"
        }
    }
}
