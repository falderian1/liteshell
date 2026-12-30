import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root

    property color fg: theme.windowText
    property color checkedFg: root.fg
    property color hoverBg: theme.hover
    property color activeBg: theme.pressed
    property color accent: theme.highlight
    property int itemRadius: 8
    property int indicatorMode: 0 // 0 underline, 1 dot, 2 left bar, 3 none, 4 Win11 pill
    property int iconSize: 19
    property int fontSize: 12
    property string fontFamily: ""
    property int fontWeight: Font.Medium
    property int horizontalPadding: 8
    property int activeWidth: 0
    property int titleWidth: 116
    property bool showTitles: appConfig.taskLabels
    property bool boxedActive: true
    property real minimizedOpacity: 0.5

    visible: appConfig.showTasks
    spacing: 2

    Repeater {
        model: taskModel
        delegate: Item {
            id: taskItem
            required property int index
            required property string title
            required property string iconName
            required property bool active
            required property bool minimized
            required property bool demandsAttention
            property real lastDragX: 0
            property real dragX: 0
            property real dragY: 0
            property real dragStartX: 0

            z: taskDrag.active ? 10 : 0
            transform: Translate {
                x: taskItem.dragX
                y: taskItem.dragY
            }

            DragHandler {
                id: taskDrag
                target: null
                yAxis.enabled: false
                grabPermissions: PointerHandler.CanTakeOverFromAnything
                onActiveChanged: {
                    if (taskDrag.active) {
                        taskItem.dragStartX =
                            taskItem.mapToItem(null, 0, 0).x
                        return
                    }
                    taskItem.dragX = 0
                    taskItem.dragY = 0
                    if (taskItem.lastDragX !== 0) {
                        const step = Math.max(1, taskItem.width)
                        taskModel.move(taskItem.index, taskItem.index
                            + Math.round(taskItem.lastDragX / step))
                        taskItem.lastDragX = 0
                    }
                }
                onTranslationChanged: {
                    if (!taskDrag.active)
                        return
                    let tx = translation.x
                    const win = taskItem.window
                    if (win) {
                        const minX = -taskItem.dragStartX
                        const maxX = win.width - taskItem.width
                            - taskItem.dragStartX
                        tx = Math.max(minX, Math.min(maxX, tx))
                    }
                    taskItem.dragX = tx
                    taskItem.dragY = 0
                    taskItem.lastDragX = tx
                }
            }

            Layout.fillHeight: true
            Layout.preferredWidth: root.showTitles
                ? (root.activeWidth > 0 ? root.activeWidth : 164)
                : (root.activeWidth > 0 ? root.activeWidth
                                        : root.iconSize + root.horizontalPadding * 2 + 2)

            BarButton {
                anchors.fill: parent
                anchors.topMargin: 1
                anchors.bottomMargin: 1
                icon: taskItem.iconName
                iconSize: root.showTitles ? root.iconSize - 1 : root.iconSize
                fontSize: root.fontSize
                fontFamily: root.fontFamily
                fontWeight: taskItem.active ? Font.DemiBold
                                            : root.fontWeight
                horizontalPadding: root.horizontalPadding
                contentSpacing: 5
                radius: root.itemRadius
                text: root.showTitles ? taskItem.title : ""
                textMaxWidth: root.showTitles ? root.titleWidth : 0
                checked: taskItem.active
                fg: root.fg
                checkedFg: root.checkedFg
                bg: "transparent"
                bgHover: root.hoverBg
                bgChecked: root.boxedActive ? root.activeBg : "transparent"
                dimOpacity: taskItem.minimized ? root.minimizedOpacity : 1.0
                onClicked: taskModel.activate(taskItem.index)
            }

            Rectangle {
                visible: taskItem.active && root.indicatorMode === 0
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                width: Math.min(16, parent.width - 8)
                height: 2
                radius: 1
                color: root.accent
            }
            Rectangle {
                visible: taskItem.active && root.indicatorMode === 1
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 1
                width: 4
                height: 4
                radius: 2
                color: root.accent
            }
            Rectangle {
                visible: taskItem.active && root.indicatorMode === 2
                anchors.left: parent.left
                anchors.leftMargin: 0
                anchors.verticalCenter: parent.verticalCenter
                width: 7
                height: Math.min(22, parent.height - 6)
                radius: 3.5
                color: Qt.rgba(root.accent.r, root.accent.g,
                               root.accent.b, 0.22)
            }
            Rectangle {
                visible: taskItem.active && root.indicatorMode === 2
                anchors.left: parent.left
                anchors.leftMargin: 2
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: Math.min(18, parent.height - 6)
                radius: 1.5
                color: root.accent
            }
            // Mode 4 (Windows 11): pill under icon, wide when
            // active, narrow when merely running, orange when
            // the window demands attention.
            Rectangle {
                visible: root.indicatorMode === 4
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                width: taskItem.active ? 18 : 6
                height: 3
                radius: 1.5
                color: taskItem.demandsAttention ? "#f7630b"
                    : Qt.rgba(root.accent.r, root.accent.g, root.accent.b,
                              taskItem.active ? 1.0 : 0.55)
            }
        }
    }
}
