import QtQuick
import QtQuick.Layouts
import QtQuick.Window

Rectangle {
    id: root
    color: "#101216"
    radius: 8
    border.color: "#262932"
    border.width: 1
    focus: true

    property int viewYear: new Date().getFullYear()
    property int viewMonth: new Date().getMonth()
    property var cells: buildCells(viewYear, viewMonth)

    function takeFocus() {
        root.forceActiveFocus()
    }

    function resetCalendar() {
        const now = new Date()
        viewYear = now.getFullYear()
        viewMonth = now.getMonth()
    }

    function shiftMonth(delta) {
        let month = viewMonth + delta
        let year = viewYear
        if (month < 0) {
            month += 12
            year -= 1
        } else if (month > 11) {
            month -= 12
            year += 1
        }
        viewMonth = month
        viewYear = year
    }

    function buildCells(year, month) {
        const first = new Date(year, month, 1)
        const offset = (first.getDay() + 6) % 7 // Monday first
        const daysInMonth = new Date(year, month + 1, 0).getDate()
        const prevDays = new Date(year, month, 0).getDate()
        const today = new Date()
        const todayKey = today.getFullYear() + "-" + today.getMonth() + "-" + today.getDate()
        const out = []
        for (let i = 0; i < 42; ++i) {
            let day = 0
            let cellMonth = month
            let cellYear = year
            let inMonth = true
            if (i < offset) {
                day = prevDays - offset + i + 1
                cellMonth = month - 1
                inMonth = false
            } else if (i >= offset + daysInMonth) {
                day = i - offset - daysInMonth + 1
                cellMonth = month + 1
                inMonth = false
            } else {
                day = i - offset + 1
            }
            const date = new Date(cellYear, cellMonth, day)
            const key = date.getFullYear() + "-" + date.getMonth() + "-" + date.getDate()
            out.push({ day: day, inMonth: inMonth, today: key === todayKey })
        }
        return out
    }

    Keys.onEscapePressed: shell.closePopup(Screen.name)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            PillButton {
                icon: "go-previous"
                iconSize: 16
                horizontalPadding: 7
                Layout.alignment: Qt.AlignVCenter
                onClicked: root.shiftMonth(-1)
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                color: "#c6cbd4"
                font.pixelSize: 16
                font.weight: Font.DemiBold
                text: Qt.formatDateTime(
                    new Date(root.viewYear, root.viewMonth, 1), "MMMM yyyy")
            }
            PillButton {
                icon: "go-next"
                iconSize: 16
                horizontalPadding: 7
                Layout.alignment: Qt.AlignVCenter
                onClicked: root.shiftMonth(1)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 2
            Repeater {
                model: ["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"]
                delegate: Text {
                    required property string modelData
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    color: "#aeb6c2"
                    font.pixelSize: 11
                    font.weight: Font.Medium
                    text: modelData
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 7
            columnSpacing: 2
            rowSpacing: 2

            Repeater {
                model: root.cells
                delegate: Rectangle {
                    id: dayCell
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 6
                    color: modelData.today ? theme.highlight : "transparent"
                    opacity: modelData.inMonth ? 1.0 : 0.4

                    Text {
                        anchors.centerIn: parent
                        text: dayCell.modelData.day
                        color: dayCell.modelData.today
                            ? theme.highlightedText : "#c6cbd4"
                        font.pixelSize: 12
                        font.weight: dayCell.modelData.today
                            ? Font.DemiBold : Font.Normal
                    }
                }
            }
        }
    }
}
