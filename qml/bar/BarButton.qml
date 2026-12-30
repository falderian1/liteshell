import QtQuick
import QtQuick.Layouts

// Themeable bar button used by all bar style presets.
Rectangle {
    id: root

    property string text: ""
    property string richText: ""
    property string icon: ""
    property bool checked: false
    property int iconSize: 18
    property int fontSize: 12
    property int fontWeight: Font.Medium
    property string fontFamily: ""
    property real letterSpacing: 0
    property int horizontalPadding: 10
    property int contentSpacing: 6
    property int textMaxWidth: 100000

    property color fg: theme.windowText
    property color checkedFg: root.fg
    property color bg: "transparent"
    property color bgHover: theme.hover
    property color bgChecked: theme.pressed
    property color borderColor: "transparent"
    property int borderWidth: 0
    property real dimOpacity: 1.0

    signal clicked()

    implicitWidth: row.implicitWidth + horizontalPadding * 2
    implicitHeight: 32
    radius: 7
    color: !enabled ? "transparent"
        : (checked ? bgChecked
           : (mouse.pressed ? bgChecked
              : (mouse.containsMouse ? bgHover : bg)))
    border.width: borderWidth
    border.color: borderColor
    opacity: enabled ? dimOpacity : 0.4

    Behavior on color {
        ColorAnimation { duration: 120 }
    }

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: root.contentSpacing

        Image {
            visible: root.icon.length > 0
            source: root.icon.length === 0
                ? ""
                : (root.icon.startsWith("/") ? "file://" + root.icon
                                             : "image://appicon/" + root.icon
                                               + "?v=" + theme.iconRevision)
            sourceSize.width: root.iconSize
            sourceSize.height: root.iconSize
            Layout.preferredWidth: root.iconSize
            Layout.preferredHeight: root.iconSize
            fillMode: Image.PreserveAspectFit
            smooth: true
        }

        Text {
            visible: root.text.length > 0 || root.richText.length > 0
            text: root.richText.length > 0 ? root.richText : root.text
            textFormat: root.richText.length > 0
                ? Text.StyledText : Text.PlainText
            color: root.checked ? root.checkedFg : root.fg
            font.pixelSize: root.fontSize
            font.weight: root.fontWeight
            font.family: root.fontFamily.length > 0
                ? root.fontFamily : Qt.application.font.family
            font.letterSpacing: root.letterSpacing
            Layout.maximumWidth: root.textMaxWidth
            elide: Text.ElideRight
            maximumLineCount: 1
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: {
            if (root.enabled)
                root.clicked()
        }
    }
}
