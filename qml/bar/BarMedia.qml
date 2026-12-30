import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root

    property color fg: theme.windowText
    property color muted: theme.inactiveText
    property color hoverBg: theme.hover
    property color playBg: "transparent"
    property color playHoverBg: root.hoverBg
    property int buttonRadius: 8
    property int iconSize: 16
    property int buttonPadding: 6
    property int buttonSpacing: 1
    property string fontFamily: ""
    property bool compact: false
    property bool showTitle: true
    property bool showArtist: true

    visible: appConfig.showMedia && media.hasPlayer
    spacing: root.buttonSpacing

    BarButton {
        visible: !root.compact
        icon: "media-skip-backward"
        iconSize: root.iconSize - 1
        horizontalPadding: root.buttonPadding
        radius: root.buttonRadius
        fg: root.fg
        bgHover: root.hoverBg
        enabled: media.canGoPrevious
        Layout.fillHeight: true
        onClicked: media.previous()
    }
    BarButton {
        icon: media.playing ? "media-playback-pause"
                            : "media-playback-start"
        iconSize: root.iconSize
        horizontalPadding: root.buttonPadding
        radius: 999
        fg: root.fg
        bg: root.playBg
        bgHover: root.playHoverBg
        Layout.fillHeight: true
        onClicked: media.playPause()
    }
    BarButton {
        visible: !root.compact
        icon: "media-skip-forward"
        iconSize: root.iconSize - 1
        horizontalPadding: root.buttonPadding
        radius: root.buttonRadius
        fg: root.fg
        bgHover: root.hoverBg
        enabled: media.canGoNext
        Layout.fillHeight: true
        onClicked: media.next()
    }

    ColumnLayout {
        visible: root.showTitle
        Layout.preferredWidth: 132
        Layout.maximumWidth: 150
        Layout.alignment: Qt.AlignVCenter
        spacing: 0

        Text {
            Layout.fillWidth: true
            text: media.title.length > 0 ? media.title : "Unknown title"
            color: root.fg
            font.pixelSize: 11
            font.weight: Font.Medium
            font.family: root.fontFamily.length > 0
                ? root.fontFamily : Qt.application.font.family
            elide: Text.ElideRight
            maximumLineCount: 1
        }
        Text {
            Layout.fillWidth: true
            visible: root.showArtist && !root.compact && text.length > 0
            text: media.artist
            color: root.muted
            font.pixelSize: 9
            font.family: root.fontFamily.length > 0
                ? root.fontFamily : Qt.application.font.family
            elide: Text.ElideRight
            maximumLineCount: 1
        }
    }
}
