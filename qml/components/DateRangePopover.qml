import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PersonalDiary

Popup {
    id: root
    property string dateFrom: ""
    property string dateTo: ""

    signal rangeChanged(string fromIso, string toIso)

    property int viewYear: new Date().getFullYear()
    property int viewMonth: new Date().getMonth() + 1 // 1..12

    readonly property var monthNames: [
        "", "Январь", "Февраль", "Март", "Апрель", "Май", "Июнь",
        "Июль", "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"
    ]
    readonly property var monthShort: [
        "", "янв", "фев", "мар", "апр", "май", "июн",
        "июл", "авг", "сен", "окт", "ноя", "дек"
    ]

    width: 300
    padding: 14
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: 140; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: 100 }
    }

    background: Rectangle {
        radius: 14
        color: Theme.bgSurface
        border.width: 1
        border.color: Theme.borderSubtle
    }

    function pad2(n) { return n < 10 ? ("0" + n) : ("" + n) }

    function toIso(y, m, d) {
        return y + "-" + pad2(m) + "-" + pad2(d)
    }

    function formatShortIso(iso) {
        if (!iso || iso.length < 10) return ""
        var parts = iso.split("-")
        var m = parseInt(parts[1], 10)
        var d = parseInt(parts[2], 10)
        return d + " " + monthShort[m]
    }

    function buildCells(y, m) {
        var first = new Date(y, m - 1, 1)
        var startDow = (first.getDay() + 6) % 7 // Mon=0..Sun=6
        var startDate = new Date(y, m - 1, 1 - startDow)
        var today = new Date()
        var todayIso = toIso(today.getFullYear(), today.getMonth() + 1, today.getDate())
        var list = []
        for (var i = 0; i < 42; ++i) {
            var cur = new Date(startDate.getFullYear(), startDate.getMonth(), startDate.getDate() + i)
            var cy = cur.getFullYear()
            var cm = cur.getMonth() + 1
            var cd = cur.getDate()
            var iso = toIso(cy, cm, cd)
            list.push({
                day: cd,
                iso: iso,
                inMonth: (cy === y && cm === m),
                isToday: (iso === todayIso)
            })
        }
        return list
    }

    function handleDayClick(iso) {
        if (dateFrom === "" || (dateFrom !== "" && dateTo !== "")) {
            dateFrom = iso
            dateTo = ""
        } else {
            if (iso < dateFrom) {
                dateTo = dateFrom
                dateFrom = iso
            } else if (iso === dateFrom) {
                dateTo = iso
            } else {
                dateTo = iso
            }
        }
        root.rangeChanged(dateFrom, dateTo)
    }

    function prevMonth() {
        if (viewMonth === 1) { viewMonth = 12; viewYear -= 1 }
        else { viewMonth -= 1 }
    }

    function nextMonth() {
        if (viewMonth === 12) { viewMonth = 1; viewYear += 1 }
        else { viewMonth += 1 }
    }

    readonly property var cells: buildCells(viewYear, viewMonth)

    contentItem: Column {
        spacing: 10

        // Month Header
        RowLayout {
            width: parent.width

            ScribbleButton {
                variant: "icon"
                iconName: "chevron-left"
                iconSize: 14
                width: 28; height: 28
                onClicked: root.prevMonth()
            }

            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.monthNames[root.viewMonth] + " " + root.viewYear
                font.family: Theme.fontSans
                font.pixelSize: 13
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            ScribbleButton {
                variant: "icon"
                iconName: "chevron-right"
                iconSize: 14
                width: 28; height: 28
                onClicked: root.nextMonth()
            }
        }

        // Weekday overlines
        Row {
            width: parent.width
            spacing: 2
            Repeater {
                model: ["ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ", "ВС"]
                delegate: Text {
                    width: 37
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    font.family: Theme.fontSans
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    color: Theme.textMuted
                }
            }
        }

        // 6x7 Day Grid with Range Highlight
        Grid {
            columns: 7
            columnSpacing: 2
            rowSpacing: 2

            Repeater {
                model: root.cells
                delegate: Rectangle {
                    readonly property string iso: modelData.iso
                    readonly property bool isStart: root.dateFrom !== "" && iso === root.dateFrom
                    readonly property bool isEnd: root.dateTo !== "" && iso === root.dateTo
                    readonly property bool isEndpoint: isStart || isEnd
                    readonly property bool inRange: root.dateFrom !== "" && root.dateTo !== "" && iso > root.dateFrom && iso < root.dateTo

                    width: 37
                    height: 34
                    radius: isEndpoint ? 8 : (inRange ? 4 : 8)
                    color: {
                        if (isEndpoint) return Theme.accentWarm
                        if (inRange) return Theme.accentWarmSoft
                        if (dayMa.containsMouse) return Theme.bgSubtle
                        return Theme.bgSubtleTransparent
                    }
                    border.width: (modelData.isToday && !isEndpoint) ? 1.5 : 0
                    border.color: Theme.accentWarm
                    opacity: modelData.inMonth ? 1.0 : 0.38

                    Text {
                        anchors.centerIn: parent
                        text: modelData.day
                        font.family: Theme.fontSans
                        font.pixelSize: 12
                        font.weight: (isEndpoint || modelData.isToday) ? Font.DemiBold : Font.Normal
                        color: isEndpoint ? "#FFFFFF" : (inRange ? Theme.accentWarm : Theme.textPrimary)
                    }

                    MouseArea {
                        id: dayMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.handleDayClick(iso)
                    }
                }
            }
        }

        Rectangle { width: parent.width; height: 1; color: Theme.borderDivider }

        // Footer: selected interval label + Reset / Done
        RowLayout {
            width: parent.width
            spacing: 8

            Text {
                Layout.fillWidth: true
                text: {
                    if (root.dateFrom !== "" && root.dateTo !== "" && root.dateFrom !== root.dateTo) {
                        return root.formatShortIso(root.dateFrom) + " – " + root.formatShortIso(root.dateTo)
                    }
                    if (root.dateFrom !== "") {
                        return root.formatShortIso(root.dateFrom) + " (выберите 2-ю дату)"
                    }
                    return "Выберите дату или период"
                }
                font.family: Theme.fontSans
                font.pixelSize: 11
                color: Theme.textSecondary
                elide: Text.ElideRight
            }

            Text {
                visible: root.dateFrom !== "" || root.dateTo !== ""
                text: "Сбросить"
                font.family: Theme.fontSans
                font.pixelSize: 11
                font.weight: Font.Medium
                color: Theme.accentWarm
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.dateFrom = ""
                        root.dateTo = ""
                        root.rangeChanged("", "")
                    }
                }
            }
        }
    }
}
