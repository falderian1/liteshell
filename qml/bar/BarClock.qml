import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property color fg: theme.windowText
    property color muted: theme.inactiveText
    property color bg: "transparent"
    property color hoverBg: theme.hover
    property color borderColor: "transparent"
    property int borderWidth: 0
    property int horizontalPadding: 10
    property int timeSize: 15
    property int dateSize: 10
    property int timeWeight: Font.DemiBold
    property string fontFamily: ""
    property real letterSpacing: 0
    property bool inlineDate: false

    property string currentTime: ""
    property string currentDate: ""

    function timePattern() {
        let pattern = appConfig.clock24h ? "HH:mm" : "hh:mm"
        if (appConfig.clockSeconds)
            pattern += ":ss"
        if (!appConfig.clock24h)
            pattern += " AP"
        return pattern
    }

    function refresh() {
        const now = new Date()
        root.currentTime = Qt.formatDateTime(now, root.timePattern())
        root.currentDate = Qt.formatDateTime(now, appConfig.dateFormat)
    }

    visible: appConfig.showClock
    implicitWidth: (root.inlineDate ? inlineRow.implicitWidth
                                    : stacked.implicitWidth)
        + root.horizontalPadding * 2
    implicitHeight: 30
    radius: 7
    color: clockMouse.containsMouse ? root.hoverBg : root.bg
    border.width: root.borderWidth
    border.color: root.borderColor
    opacity: enabled ? 1.0 : 0.4
    Component.onCompleted: root.refresh()

    ColumnLayout {
        id: stacked
        visible: !root.inlineDate
        anchors.centerIn: parent
        spacing: 0

        Text {
            text: root.currentTime.length > 0 ? root.currentTime : "--:--"
            color: root.fg
            font.pixelSize: root.timeSize
            font.weight: root.timeWeight
            font.family: root.fontFamily.length > 0
                ? root.fontFamily : Qt.application.font.family
            font.letterSpacing: root.letterSpacing
            Layout.alignment: Qt.AlignHCenter
        }
        Text {
            visible: appConfig.showDate
            text: root.currentDate
            color: root.muted
            font.pixelSize: root.dateSize
            font.family: root.fontFamily.length > 0
                ? root.fontFamily : Qt.application.font.family
            Layout.alignment: Qt.AlignHCenter
        }
    }

    RowLayout {
        id: inlineRow
        visible: root.inlineDate
        anchors.centerIn: parent
        spacing: 6

        Text {
            text: root.currentTime.length > 0 ? root.currentTime : "--:--"
            color: root.fg
            font.pixelSize: root.timeSize
            font.weight: root.timeWeight
            font.family: root.fontFamily.length > 0
                ? root.fontFamily : Qt.application.font.family
            font.letterSpacing: root.letterSpacing
        }
        Text {
            visible: appConfig.showDate
            text: root.currentDate
            color: root.muted
            font.pixelSize: root.dateSize
            font.family: root.fontFamily.length > 0
                ? root.fontFamily : Qt.application.font.family
        }
    }

    MouseArea {
        id: clockMouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: shell.togglePopup("calendar", Screen.name)
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: root.refresh()
    }
}
