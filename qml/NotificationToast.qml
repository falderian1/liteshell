import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Window

Rectangle {
    id: root
    anchors.fill: parent
    visible: notifications.hasToast
    color: "#101216"
    radius: 8
    border.color: "#262932"
    border.width: 1

    property var toastData: notifications.hasToast ? notifications.toast : ({})

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        Image {
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            Layout.alignment: Qt.AlignTop
            sourceSize.width: 28
            sourceSize.height: 28
            fillMode: Image.PreserveAspectFit
            smooth: true
            source: {
                const icon = root.toastData.icon || "application-x-executable"
                return icon.startsWith("/") ? "file://" + icon
                                            : "image://appicon/" + icon
                                              + "?v=" + theme.iconRevision
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: root.toastData.summary || ""
                textFormat: Text.StyledText
                color: root.toastData.urgency >= 2 ? theme.highlight
                                                   : "#c6cbd4"
                font.pixelSize: 12
                font.weight: Font.DemiBold
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
            Text {
                visible: (root.toastData.body || "").length > 0
                Layout.fillWidth: true
                text: root.toastData.body || ""
                textFormat: Text.StyledText
                color: "#aeb6c2"
                font.pixelSize: 11
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
            RowLayout {
                visible: (root.toastData.actions || []).length > 0
                Layout.fillWidth: true
                spacing: 6

                Repeater {
                    model: root.toastData.actions || []
                    delegate: PillButton {
                        Layout.preferredHeight: 26
                        pill: true
                        horizontalPadding: 8
                        iconSize: 12
                        text: modelData.label
                        onClicked: notifications.invokeAction(
                            root.toastData.id, modelData.key)
                    }
                }
            }
        }

        PillButton {
            Layout.preferredWidth: 26
            Layout.preferredHeight: 26
            Layout.alignment: Qt.AlignTop
            pill: true
            horizontalPadding: 0
            icon: "window-close"
            iconSize: 12
            onClicked: notifications.dismissToast()
        }
    }
}
