import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PersonalDiary

Item {
    id: root
    property bool sidebarCollapsed: true
    property string selectedMoodName: ""
    property string selectedMoodColor: ""

    signal toggleSidebarRequested()
    signal openEntryRequested(int entryId)
    signal openFileInfoRequested(var info)
    signal deleteEntryRequested(int entryId)

    function clearAllFilters() {
        searchField.text = ""
        root.selectedMoodName = ""
        root.selectedMoodColor = ""
        dateRangePopover.dateFrom = ""
        dateRangePopover.dateTo = ""
        diaryController.clearFilters()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Top bar (minimal, shows sidebar toggle if collapsed)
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

        // Centered Search Container
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                width: Math.min(parent.width - 64, 740)
                height: parent.height
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 16

                // Title + Counter
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Text {
                        text: "Поиск по заметкам"
                        font.family: Theme.fontSerif
                        font.pixelSize: 24
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Rectangle {
                        radius: 999
                        color: Theme.bgSubtle
                        implicitHeight: 24
                        implicitWidth: cntText.implicitWidth + 16

                        Text {
                            id: cntText
                            anchors.centerIn: parent
                            text: diaryController.entryModel.count + " " + Theme.entriesWord(diaryController.entryModel.count)
                            font.family: Theme.fontSans
                            font.pixelSize: 11
                            font.weight: Font.Medium
                            color: Theme.textSecondary
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        visible: diaryController.hasActiveFilters
                        text: "Сбросить фильтры"
                        font.family: Theme.fontSans
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        color: Theme.accentWarm
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.clearAllFilters()
                        }
                    }
                }

                // SearchInput (text or #tag) + Date Range Calendar + Mood Dropdown
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    // SearchInput
                    Rectangle {
                        Layout.fillWidth: true
                        height: 36
                        radius: 10
                        color: Theme.bgSurface
                        border.width: searchField.activeFocus ? 1.5 : 1
                        border.color: searchField.activeFocus ? Theme.accentWarm : Theme.borderSubtle

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 8
                            spacing: 8

                            SvgIcon {
                                name: "search"
                                size: 15
                                color: Theme.textMuted
                            }

                            TextInput {
                                id: searchField
                                Layout.fillWidth: true
                                Layout.preferredWidth: 0
                                Layout.minimumWidth: 0
                                clip: true
                                font.family: Theme.fontSans
                                font.pixelSize: 13
                                color: Theme.textPrimary
                                selectionColor: Theme.accentWarmSoft
                                selectedTextColor: Theme.textPrimary
                                text: diaryController.searchQuery
                                onTextChanged: diaryController.searchQuery = text

                                Text {
                                    visible: searchField.text === ""
                                    text: "Поиск по тексту или тегу..."
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    color: Theme.textMuted
                                    elide: Text.ElideRight
                                    width: parent.width
                                }
                            }

                            ScribbleButton {
                                visible: searchField.text !== ""
                                variant: "icon"
                                iconName: "close"
                                iconSize: 12
                                width: 22; height: 22
                                onClicked: {
                                    searchField.text = ""
                                    diaryController.searchQuery = ""
                                }
                            }
                        }
                    }

                    // FilterDropdown: Дата (Calendar with date range picker)
                    Item {
                        implicitWidth: dateDrop.implicitWidth
                        implicitHeight: 36

                        Rectangle {
                            id: dateDrop
                            readonly property bool isActive: diaryController.dateFromFilter !== "" || diaryController.dateToFilter !== ""
                            readonly property string labelText: {
                                var f = diaryController.dateFromFilter
                                var t = diaryController.dateToFilter
                                if (f !== "" && t !== "" && f !== t) {
                                    return dateRangePopover.formatShortIso(f) + " – " + dateRangePopover.formatShortIso(t)
                                }
                                if (f !== "") return dateRangePopover.formatShortIso(f)
                                if (t !== "") return dateRangePopover.formatShortIso(t)
                                return "Дата"
                            }

                            height: 36
                            implicitWidth: dateDropRow.implicitWidth + 22
                            radius: 10
                            color: isActive ? Theme.accentWarmSoft : Theme.bgSurface
                            border.width: 1
                            border.color: isActive ? Theme.accentWarm : (dateDropMa.containsMouse ? Theme.borderHover : Theme.borderSubtle)

                            Row {
                                id: dateDropRow
                                anchors.centerIn: parent
                                spacing: 6

                                SvgIcon {
                                    name: "calendar"
                                    size: 14
                                    color: dateDrop.isActive ? Theme.accentWarm : Theme.textSecondary
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                Text {
                                    text: dateDrop.labelText
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                    color: dateDrop.isActive ? Theme.accentWarm : Theme.textBody
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                SvgIcon {
                                    name: "chevron-down"
                                    size: 13
                                    color: dateDrop.isActive ? Theme.accentWarm : Theme.textMuted
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }

                            MouseArea {
                                id: dateDropMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    dateRangePopover.dateFrom = diaryController.dateFromFilter
                                    dateRangePopover.dateTo = diaryController.dateToFilter
                                    dateRangePopover.open()
                                }
                            }
                        }

                        DateRangePopover {
                            id: dateRangePopover
                            x: dateDrop.width - width
                            y: dateDrop.height + 6
                            onRangeChanged: function(fromIso, toIso) {
                                diaryController.dateFromFilter = fromIso
                                diaryController.dateToFilter = toIso !== "" ? toIso : fromIso
                            }
                        }
                    }

                    // FilterDropdown: Настроение
                    Item {
                        implicitWidth: moodDrop.implicitWidth
                        implicitHeight: 36

                        Rectangle {
                            id: moodDrop
                            readonly property bool isActive: diaryController.selectedMoodFilterId > 0
                            height: 36
                            implicitWidth: moodDropRow.implicitWidth + 22
                            radius: 10
                            color: isActive ? Theme.moodSoftColor(root.selectedMoodName, root.selectedMoodColor) : Theme.bgSurface
                            border.width: 1
                            border.color: isActive ? Theme.moodDotColor(root.selectedMoodName, root.selectedMoodColor)
                                                   : (moodDropMa.containsMouse ? Theme.borderHover : Theme.borderSubtle)

                            Row {
                                id: moodDropRow
                                anchors.centerIn: parent
                                spacing: 6

                                SvgIcon {
                                    visible: !moodDrop.isActive
                                    name: "mood-smile"
                                    size: 14
                                    color: Theme.textSecondary
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                Rectangle {
                                    visible: moodDrop.isActive
                                    width: 8; height: 8; radius: 4
                                    color: Theme.moodDotColor(root.selectedMoodName, root.selectedMoodColor)
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                Text {
                                    text: moodDrop.isActive && root.selectedMoodName !== "" ? root.selectedMoodName : "Настроение"
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                    color: moodDrop.isActive
                                           ? Theme.moodTextColor(root.selectedMoodName, root.selectedMoodColor)
                                           : Theme.textBody
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                SvgIcon {
                                    name: "chevron-down"
                                    size: 13
                                    color: moodDrop.isActive
                                           ? Theme.moodTextColor(root.selectedMoodName, root.selectedMoodColor)
                                           : Theme.textMuted
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }

                            MouseArea {
                                id: moodDropMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: moodFilterPopover.open()
                            }
                        }

                        MoodPopover {
                            id: moodFilterPopover
                            x: moodDrop.width - width
                            y: moodDrop.height + 6
                            selectedMoodId: diaryController.selectedMoodFilterId
                            onMoodChosen: function(mId, mName, mColor) {
                                root.selectedMoodName = mName
                                root.selectedMoodColor = mColor
                                diaryController.selectedMoodFilterId = mId
                            }
                        }
                    }
                }

                // Entries Feed
                ListView {
                    id: feedList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12
                    clip: true
                    bottomMargin: 24
                    model: diaryController.entryModel

                    delegate: EntryCard {
                        width: feedList.width
                        entryId: model.entryId
                        title: model.title
                        preview: model.preview
                        dateFormatted: model.dateFormatted
                        timeStr: model.timeStr
                        moodName: model.moodName
                        moodColor: model.moodColor
                        tags: model.tags

                        onOpenRequested: function(id) { root.openEntryRequested(id) }
                        onCopyRequested: function(id) {
                            var d = diaryController.getEntryById(id)
                            if (d && d.entryId) {
                                diaryController.copyToClipboard(d.title + "\n\n" + d.content)
                            }
                        }
                        onFileInfoRequested: function(id) {
                            var d = diaryController.getEntryById(id)
                            if (d && d.entryId) {
                                root.openFileInfoRequested({
                                    title: d.title,
                                    isUnsaved: false,
                                    createdAt: d.dateFull,
                                    updatedAt: d.updatedAtFormatted,
                                    wordCount: d.wordCount,
                                    charCount: d.charCount,
                                    moodName: d.moodName,
                                    moodColor: d.moodColor,
                                    tags: d.tags
                                })
                            }
                        }
                        onDeleteRequested: function(id) { root.deleteEntryRequested(id) }
                    }

                    // Empty state
                    Item {
                        visible: feedList.count === 0
                        anchors.centerIn: parent
                        width: 320
                        height: 120

                        Column {
                            anchors.centerIn: parent
                            spacing: 8
                            SvgIcon {
                                name: "search"
                                size: 24
                                color: Theme.textMuted
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                            Text {
                                text: "Ничего не найдено"
                                font.family: Theme.fontSerif
                                font.pixelSize: 16
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                            Text {
                                text: "Попробуйте изменить запрос или сбросить фильтры"
                                font.family: Theme.fontSans
                                font.pixelSize: 12
                                color: Theme.textMuted
                                anchors.horizontalCenter: parent.horizontalCenter
                            }
                        }
                    }
                }
            }
        }
    }
}
