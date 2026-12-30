import QtQuick
import QtQuick.Layouts

// Configurable status cluster. Each icon can be toggled in Settings.
// Children are direct layout items (no Loader/Repeater layer) so the
// RowLayout always allocates them their implicit width. The old
// Loader-based version collapsed to zero width in some hosts.
RowLayout {
    id: root

    property color fg: theme.windowText
    property color muted: theme.inactiveText
    property color hoverBg: theme.hover
    property color activeBg: theme.pressed
    property int iconSize: 17
    property int buttonPadding: 6
    property int buttonRadius: 6

    spacing: 2

    function volumeIcon() {
        if (!control.volumeAvailable || control.muted || control.volume <= 0)
            return "audio-volume-muted"
        if (control.volume < 34)
            return "audio-volume-low"
        if (control.volume < 67)
            return "audio-volume-medium"
        return "audio-volume-high"
    }

    BarButton {
        visible: appConfig.showStatusVolume
        enabled: control.volumeAvailable
        icon: root.volumeIcon()
        iconSize: root.iconSize
        horizontalPadding: root.buttonPadding
        radius: root.buttonRadius
        fg: control.muted ? root.muted : root.fg
        bg: "transparent"
        bgHover: root.hoverBg
        onClicked: control.toggleMute()
    }

    Item {
        visible: appConfig.showStatusNotifications
        implicitWidth: notifButton.implicitWidth
        implicitHeight: notifButton.implicitHeight
        Layout.fillHeight: true
        Layout.preferredWidth: visible ? implicitWidth : 0

        BarButton {
            id: notifButton
            anchors.fill: parent
            icon: notifications.doNotDisturb
                ? "notifications-disabled-symbolic"
                : (notifications.count > 0
                   ? "notification-active-symbolic"
                   : "notification-inactive-symbolic")
            iconSize: root.iconSize
            horizontalPadding: root.buttonPadding
            radius: root.buttonRadius
            checked: notifications.count > 0 && !notifications.doNotDisturb
            fg: notifications.doNotDisturb ? root.muted : root.fg
            checkedFg: theme.highlightedText
            bg: "transparent"
            bgHover: root.hoverBg
            bgChecked: root.activeBg
            onClicked: shell.togglePopup("notifications", Screen.name)
        }

        Rectangle {
            visible: notifications.count > 0 || notifications.doNotDisturb
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.topMargin: 1
            anchors.rightMargin: 1
            width: Math.max(13, badgeText.implicitWidth + 5)
            height: 13
            radius: 6.5
            color: notifications.doNotDisturb ? theme.inactiveText : "#da4453"
            border.width: 1
            border.color: theme.window

            Text {
                id: badgeText
                anchors.centerIn: parent
                text: notifications.doNotDisturb
                    ? "z"
                    : (notifications.count > 99 ? "99+" : notifications.count)
                color: "white"
                font.pixelSize: 8
                font.weight: Font.Bold
            }
        }
    }

    BarButton {
        visible: appConfig.showStatusBluetooth
        enabled: control.bluetoothAvailable
        icon: "network-bluetooth"
        iconSize: root.iconSize
        horizontalPadding: root.buttonPadding
        radius: root.buttonRadius
        checked: control.bluetoothAvailable && control.bluetoothEnabled
        dimOpacity: control.bluetoothEnabled ? 1.0 : 0.55
        fg: root.fg
        bg: "transparent"
        bgHover: root.hoverBg
        bgChecked: root.activeBg
        onClicked: control.setBluetoothEnabled(!control.bluetoothEnabled)
    }

    BarButton {
        visible: appConfig.showStatusDisplay
        icon: "preferences-desktop-display"
        iconSize: root.iconSize
        horizontalPadding: root.buttonPadding
        radius: root.buttonRadius
        fg: root.fg
        bg: "transparent"
        bgHover: root.hoverBg
        onClicked: shell.togglePopup("control", Screen.name)
    }

    BarButton {
        visible: appConfig.showStatusClipboard
        icon: "edit-paste"
        iconSize: root.iconSize
        horizontalPadding: root.buttonPadding
        radius: root.buttonRadius
        fg: root.fg
        bg: "transparent"
        bgHover: root.hoverBg
        onClicked: shell.togglePopup("clipboard", Screen.name)
    }
}
