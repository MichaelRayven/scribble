import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PersonalDiary

Item {
    id: root
    property bool sidebarCollapsed: true

    signal toggleSidebarRequested()
    signal openEntryRequested(int entryId)

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Top bar
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 56

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                spacing: 10

                ScribbleButton {
                    visible: root.sidebarCollapsed
                    variant: "icon"
                    iconName: "sidebar-toggle"
                    iconSize: 16
                    onClicked: root.toggleSidebarRequested()
                }
                Item { Layout.fillWidth: true }
            }
        }

        // Main static content container (scrolling happens inside SelectedDayPanel's ListView)
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            ColumnLayout {
                id: actCol
                width: Math.min(parent.width - 64, 860)
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                spacing: 20

                // Header + MonthSwitcher
                RowLayout {
                    Layout.fillWidth: true

                    Text {
                        text: "Ваша активность"
                        font.family: Theme.fontSerif
                        font.pixelSize: 24
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                        Layout.fillWidth: true
                    }

                    // MonthSwitcher (< Декабрь 2026 >)
                    Rectangle {
                        height: 34
                        implicitWidth: switcherRow.implicitWidth + 12
                        radius: 10
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderCard

                        Row {
                            id: switcherRow
                            anchors.centerIn: parent
                            spacing: 6

                            ScribbleButton {
                                variant: "icon"
                                iconName: "chevron-left"
                                iconSize: 14
                                width: 26; height: 26
                                onClicked: diaryController.previousCalendarMonth()
                            }

                            Text {
                                text: diaryController.calendarModel.monthTitle
                                font.family: Theme.fontSans
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                                width: 124
                                horizontalAlignment: Text.AlignHCenter
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            ScribbleButton {
                                variant: "icon"
                                iconName: "chevron-right"
                                iconSize: 14
                                width: 26; height: 26
                                onClicked: diaryController.nextCalendarMonth()
                            }
                        }
                    }
                }

                // 3 StatCards (h=82, r=14, bg/surface, border/card)
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14

                    // StatCard 1: Current Streak (Accent)
                    Rectangle {
                        Layout.fillWidth: true
                        height: 82
                        radius: 14
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderCard

                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 20
                            spacing: 4

                            Text {
                                text: "Текущая серия"
                                font.family: Theme.fontSans
                                font.pixelSize: 12
                                color: Theme.textSecondary
                            }
                            Text {
                                text: diaryController.currentStreakDays + " " + Theme.daysWord(diaryController.currentStreakDays)
                                font.family: Theme.fontSerif
                                font.pixelSize: 22
                                font.weight: Font.DemiBold
                                color: Theme.accentWarm
                            }
                        }
                    }

                    // StatCard 2: Best Streak (Default)
                    Rectangle {
                        Layout.fillWidth: true
                        height: 82
                        radius: 14
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderCard

                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 20
                            spacing: 4

                            Text {
                                text: "Лучшая серия"
                                font.family: Theme.fontSans
                                font.pixelSize: 12
                                color: Theme.textSecondary
                            }
                            Text {
                                text: diaryController.longestStreakDays + " " + Theme.daysWord(diaryController.longestStreakDays)
                                font.family: Theme.fontSerif
                                font.pixelSize: 22
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                        }
                    }

                    // StatCard 3: Entries in current calendar month (Default)
                    Rectangle {
                        Layout.fillWidth: true
                        height: 82
                        radius: 14
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderCard

                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 20
                            spacing: 4

                            Text {
                                text: "Записей в " + diaryController.calendarMonthPrepositional
                                font.family: Theme.fontSans
                                font.pixelSize: 12
                                color: Theme.textSecondary
                            }
                            Text {
                                text: diaryController.calendarModel.monthEntryCount
                                font.family: Theme.fontSerif
                                font.pixelSize: 22
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                        }
                    }
                }

                // Bottom Two-Column Area: Left (MonthGridCard + Mood Histogram), Right (SelectedDayPanel)
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 16
                    Layout.alignment: Qt.AlignTop

                    // Left Column (fixed width matching 7x44 calendar grid + 18px padding)
                    ColumnLayout {
                        id: leftCol
                        Layout.preferredWidth: 368
                        Layout.minimumWidth: 368
                        Layout.maximumWidth: 368
                        Layout.fillWidth: false
                        Layout.alignment: Qt.AlignTop
                        spacing: 16

                        // MonthGridCard (CalendarModel QAbstractTableModel -> TableView)
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: calInner.implicitHeight + 36
                            implicitHeight: calInner.implicitHeight + 36
                            radius: 16
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderCard

                            Column {
                                id: calInner
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 18
                                spacing: 10

                                // Weekday headers ПН-ВС
                                Row {
                                    width: parent.width
                                    spacing: 4
                                    Repeater {
                                        model: ["ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ", "ВС"]
                                        delegate: Text {
                                            width: 44
                                            horizontalAlignment: Text.AlignHCenter
                                            text: modelData
                                            font.family: Theme.fontSans
                                            font.pixelSize: 11
                                            font.weight: Font.DemiBold
                                            font.letterSpacing: 0.5
                                            color: Theme.textMuted
                                        }
                                    }
                                }

                                // 6x7 TableView bound directly to CalendarModel (QAbstractTableModel)
                                TableView {
                                    id: calTable
                                    width: 7 * 44 + 6 * 4
                                    height: 6 * 44 + 5 * 4
                                    columnSpacing: 4
                                    rowSpacing: 4
                                    interactive: false
                                    clip: true
                                    model: diaryController.calendarModel

                                    delegate: Item {
                                        implicitWidth: 44
                                        implicitHeight: 44

                                        readonly property bool hasEntries: model.entryCount > 0
                                        readonly property bool selected: model.isSelected
                                        readonly property bool today: model.isToday
                                        readonly property bool inMonth: model.inCurrentMonth

                                        Rectangle {
                                            anchors.fill: parent
                                            radius: 10
                                            color: {
                                                if (selected) return Theme.accentWarm
                                                if (hasEntries && inMonth) return Theme.bgCalendarActive
                                                if (cellMa.containsMouse && inMonth) return Theme.bgSubtle
                                                return Theme.bgSubtleTransparent
                                            }
                                            border.width: (today && !selected) ? 1.5 : 0
                                            border.color: Theme.accentWarm
                                            opacity: inMonth ? 1.0 : 0.35

                                            Behavior on color { ColorAnimation { duration: 110 } }

                                            Column {
                                                anchors.centerIn: parent
                                                spacing: 3

                                                Text {
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                    text: model.dayNumber
                                                    font.family: Theme.fontSans
                                                    font.pixelSize: 13
                                                    font.weight: (selected || today || hasEntries) ? Font.DemiBold : Font.Normal
                                                    color: selected ? "#FFFFFF" : Theme.textPrimary
                                                }

                                                Rectangle {
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                    width: 4; height: 4; radius: 2
                                                    visible: hasEntries
                                                    color: selected ? "#FFFFFF" : Theme.accentWarm
                                                }
                                            }

                                            MouseArea {
                                                id: cellMa
                                                anchors.fill: parent
                                                hoverEnabled: true
                                                cursorShape: Qt.PointingHandCursor
                                                onClicked: diaryController.selectCalendarDate(model.dateIso)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Mood Histogram Card: НАСТРОЕНИЕ В <МЕСЯЦЕ>
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 158
                            implicitHeight: 158
                            radius: 16
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderCard

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                Text {
                                    text: ("НАСТРОЕНИЕ В " + diaryController.calendarMonthPrepositional).toUpperCase()
                                    font.family: Theme.fontSans
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                    font.letterSpacing: 0.6
                                    color: Theme.textMuted
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    spacing: 10

                                    Repeater {
                                        model: diaryController.monthMoodStatistics
                                        delegate: ColumnLayout {
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            spacing: 5

                                            Item {
                                                Layout.fillWidth: true
                                                Layout.fillHeight: true

                                                Rectangle {
                                                    anchors.bottom: parent.bottom
                                                    anchors.horizontalCenter: parent.horizontalCenter
                                                    width: Math.min(parent.width, 34)
                                                    height: modelData.count > 0 ? Math.max(12, parent.height * modelData.ratio) : 4
                                                    radius: 6
                                                    color: modelData.count > 0
                                                           ? Theme.moodDotColor(modelData.name, modelData.color)
                                                           : Theme.borderDivider

                                                    Behavior on height { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
                                                }
                                            }

                                            Text {
                                                Layout.alignment: Qt.AlignHCenter
                                                text: modelData.name
                                                font.family: Theme.fontSans
                                                font.pixelSize: 10
                                                color: Theme.textSecondary
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Right Column: SelectedDayPanel (height locked to left column, internal ListView scroll)
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 280
                        Layout.alignment: Qt.AlignTop
                        Layout.preferredHeight: leftCol.implicitHeight
                        Layout.maximumHeight: leftCol.implicitHeight
                        implicitHeight: leftCol.implicitHeight
                        radius: 16
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderCard
                        clip: true

                        ColumnLayout {
                            id: dayPanelCol
                            anchors.fill: parent
                            anchors.margins: 20
                            spacing: 14

                            Column {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    text: diaryController.formatDateGenitive(diaryController.calendarModel.selectedDateIso)
                                    font.family: Theme.fontSerif
                                    font.pixelSize: 16
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                Text {
                                    text: diaryController.selectedDayEntriesModel.count > 0
                                          ? (diaryController.selectedDayEntriesModel.count + " " + Theme.entriesWord(diaryController.selectedDayEntriesModel.count))
                                          : "Нет записей за этот день"
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    color: Theme.textMuted
                                }
                            }

                            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDivider }

                            ListView {
                                id: dayEntriesList
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                visible: diaryController.selectedDayEntriesModel.count > 0
                                spacing: 10
                                clip: true
                                boundsBehavior: Flickable.StopAtBounds
                                model: diaryController.selectedDayEntriesModel

                                ScrollBar.vertical: ScrollBar {
                                    id: dayScroll
                                    policy: ScrollBar.AsNeeded
                                    width: 6
                                    padding: 1
                                    contentItem: Rectangle {
                                        implicitWidth: 4
                                        radius: 2
                                        color: dayScroll.pressed ? Theme.textMuted : (dayScroll.hovered ? Theme.borderHover : Theme.borderStrong)
                                    }
                                    background: Rectangle { color: "transparent" }
                                }

                                delegate: Rectangle {
                                    width: dayEntriesList.width - (dayScroll.visible ? 10 : 0)
                                    height: dayEntryCol.implicitHeight + 24
                                    radius: 12
                                    color: dayItemMa.containsMouse ? Theme.bgSubtle : Theme.bgPaper
                                    border.width: 1
                                    border.color: dayItemMa.containsMouse ? Theme.borderHover : Theme.borderSubtle

                                    Behavior on color { ColorAnimation { duration: 110 } }

                                    Column {
                                        id: dayEntryCol
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        anchors.margins: 12
                                        spacing: 6

                                        Row {
                                            spacing: 8
                                            Text {
                                                text: model.timeStr
                                                font.family: Theme.fontSans
                                                font.pixelSize: 11
                                                color: Theme.textMuted
                                                anchors.verticalCenter: parent.verticalCenter
                                            }
                                            MoodBadge {
                                                variant: "tinted"
                                                moodName: model.moodName
                                                moodColor: model.moodColor
                                                anchors.verticalCenter: parent.verticalCenter
                                            }
                                        }

                                        Text {
                                            width: parent.width
                                            text: model.title
                                            font.family: Theme.fontSerif
                                            font.pixelSize: 15
                                            font.weight: Font.DemiBold
                                            color: Theme.textPrimary
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            visible: model.preview !== ""
                                            width: parent.width
                                            text: model.preview
                                            font.family: Theme.fontSans
                                            font.pixelSize: 12
                                            lineHeight: 18
                                            lineHeightMode: Text.FixedHeight
                                            color: Theme.textBody
                                            wrapMode: Text.WordWrap
                                            maximumLineCount: 3
                                            elide: Text.ElideRight
                                        }
                                    }

                                    MouseArea {
                                        id: dayItemMa
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.openEntryRequested(model.entryId)
                                    }
                                }
                            }

                            Item {
                                visible: diaryController.selectedDayEntriesModel.count === 0
                                Layout.fillWidth: true
                                Layout.fillHeight: true

                                Text {
                                    anchors.centerIn: parent
                                    text: "Тихий день без заметок"
                                    font.family: Theme.fontSerif
                                    font.pixelSize: 15
                                    font.italic: true
                                    color: Theme.textMuted
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
