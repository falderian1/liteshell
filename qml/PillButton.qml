import QtQuick
import QtQuick.Layouts

// Flat, Breeze-like tool button driven by the live Plasma palette.
Rectangle {
    id: root

    property string text: ""
    property string icon: ""
    property bool checked: false
    property int iconSize: 18
    property int horizontalPadding: 10
    property int contentSpacing: 6
    property int textMaxWidth: 100000
    property color foregroundColor: theme.windowText
    property color checkedColor: theme.pressed
    property color checkedFgColor: theme.windowText
    property color bgColor: "transparent"
    property color hoverColor: theme.hover
    property color borderColor: "transparent"
    property color checkedBorderColor: "transparent"
    property int borderWidth: 0
    property int cornerRadius: -1
    property bool mono: false
    property bool pill: false

    signal clicked()

    implicitWidth: row.implicitWidth + horizontalPadding * 2
    implicitHeight: pill ? 30 : 32
    radius: cornerRadius >= 0 ? cornerRadius : (pill ? height / 2 : 7)
    border.width: borderWidth
    border.color: checked ? checkedBorderColor : borderColor
    color: !enabled ? "transparent"
        : (checked ? checkedColor
                   : (mouse.containsMouse ? root.hoverColor : bgColor))
    opacity: enabled ? 1.0 : 0.4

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
            visible: root.text.length > 0
            text: root.text
            color: root.checked ? root.checkedFgColor : root.foregroundColor
            font.pixelSize: 12
            font.family: root.mono ? "monospace" : Qt.application.font.family
            font.weight: Font.Medium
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
