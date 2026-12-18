import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PersonalDiary

Item {
    id: root
    property bool sidebarCollapsed: true
    property bool shortcutsSuspended: false
    property int currentEntryId: 0
    property bool isDirty: false

    property string entryDateIso: diaryController.todayIso()
    property string entryTimeStr: diaryController.currentTimeStr()
    property int selectedMoodId: 0
    property string selectedMoodName: ""
    property string selectedMoodColor: ""
    property var selectedTagIds: []
    property var selectedTagObjects: []
    property bool isFavorite: false
    property string updatedAtFormatted: ""
    property string currentPrompt: diaryController.randomPrompt()

    property bool _loading: false

    signal toggleSidebarRequested()
    signal openFileInfoRequested(var info)
    signal entryDeletedFromEditor(int entryId)

    function startNewNote(forDateIso) {
        _loading = true
        currentEntryId = 0
        titleInput.text = ""
        bodyInput.text = ""
        entryDateIso = (forDateIso && forDateIso !== "") ? forDateIso : diaryController.todayIso()
        entryTimeStr = diaryController.currentTimeStr()
        selectedMoodId = 0
        selectedMoodName = ""
        selectedMoodColor = ""
        selectedTagIds = []
        selectedTagObjects = []
        isFavorite = false
        updatedAtFormatted = ""
        currentPrompt = diaryController.randomPrompt()
        isDirty = false
        _loading = false
        titleInput.forceActiveFocus()
    }

    function loadEntry(entryId) {
        var data = diaryController.getEntryById(entryId)
        if (!data || !data.entryId) {
            startNewNote("")
            return
        }
        _loading = true
        currentEntryId = data.entryId
        titleInput.text = data.title || ""
        bodyInput.text = data.content || ""
        entryDateIso = data.dateIso || diaryController.todayIso()
        entryTimeStr = data.timeStr || diaryController.currentTimeStr()
        selectedMoodId = data.moodId || 0
        selectedMoodName = data.moodName || ""
        selectedMoodColor = data.moodColor || ""
        selectedTagIds = data.tagIds ? data.tagIds.slice() : []
        selectedTagObjects = data.tags ? data.tags.slice() : []
        isFavorite = !!data.isFavorite
        updatedAtFormatted = data.updatedAtFormatted || ""
        isDirty = false
        _loading = false
    }

    function saveCurrentNote() {
        var titleVal = titleInput.text.trim()
        if (titleVal === "") titleVal = "Новая заметка"
        var contentVal = bodyInput.text

        if (currentEntryId <= 0) {
            var newId = diaryController.createEntry(
                titleVal, contentVal, entryDateIso, entryTimeStr,
                selectedMoodId, selectedTagIds, isFavorite
            )
            if (newId > 0) {
                loadEntry(newId)
                return true
            }
            return false
        } else {
            var ok = diaryController.updateEntry(
                currentEntryId, titleVal, contentVal, entryDateIso, entryTimeStr,
                selectedMoodId, selectedTagIds, isFavorite
            )
            if (ok) {
                loadEntry(currentEntryId)
                return true
            }
            return false
        }
    }

    function countWords(text) {
        var trimmed = text.trim()
        if (trimmed === "") return 0
        return trimmed.split(/\s+/).length
    }

    function buildFileInfo() {
        return {
            title: titleInput.text.trim() !== "" ? titleInput.text.trim() : "Новая заметка",
            isUnsaved: isDirty || currentEntryId <= 0,
            createdAt: diaryController.formatDateHeader(entryDateIso, entryTimeStr),
            updatedAt: updatedAtFormatted !== "" ? updatedAtFormatted : diaryController.formatDateHeader(entryDateIso, entryTimeStr),
            wordCount: countWords(bodyInput.text),
            charCount: bodyInput.text.length,
            moodName: selectedMoodName,
            moodColor: selectedMoodColor,
            tags: selectedTagObjects
        }
    }

    function addTagObject(tagId, tagName) {
        if (selectedTagIds.indexOf(tagId) !== -1) return
        var ids = selectedTagIds.slice()
        ids.push(tagId)
        selectedTagIds = ids
        var objs = selectedTagObjects.slice()
        objs.push({ id: tagId, name: tagName })
        selectedTagObjects = objs
        isDirty = true
    }

    function removeTagId(tagId) {
        selectedTagIds = selectedTagIds.filter(function(id) { return id !== tagId })
        selectedTagObjects = selectedTagObjects.filter(function(o) { return o.id !== tagId })
        isDirty = true
    }

    property int _pendingImgCursor: 0
    property int _pendingImgSelStart: 0
    property int _pendingImgSelEnd: 0

    function applyFormatSelection(res) {
        if (!res || res.selectStart === undefined) return
        bodyInput.forceActiveFocus()
        if (res.selectEnd > res.selectStart) {
            bodyInput.select(res.selectStart, res.selectEnd)
        } else {
            bodyInput.cursorPosition = res.selectStart
        }
    }

    function applyMarkdownFormat(kind) {
        if (kind === "image") {
            _pendingImgCursor = bodyInput.cursorPosition
            _pendingImgSelStart = bodyInput.selectionStart
            _pendingImgSelEnd = bodyInput.selectionEnd
            imageFileDialog.open()
            return
        }
        var res = diaryController.applyFormatToDocument(
            bodyInput.textDocument, kind,
            bodyInput.cursorPosition, bodyInput.selectionStart, bodyInput.selectionEnd, ""
        )
        applyFormatSelection(res)
    }

    FileDialog {
        id: imageFileDialog
        title: "Выберите изображение"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Изображения (*.png *.jpg *.jpeg *.webp *.gif *.svg)", "Все файлы (*)"]
        onAccepted: {
            var res = diaryController.applyFormatToDocument(
                bodyInput.textDocument, "image",
                root._pendingImgCursor, root._pendingImgSelStart, root._pendingImgSelEnd,
                selectedFile.toString()
            )
            root.applyFormatSelection(res)
        }
    }

    // Formatting & editor shortcuts are handled globally by C++ ShortcutEventFilter (EN + RU layouts)

    // --- Header Bar ---
    Rectangle {
        id: headerBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 56
        color: Theme.bgPaper

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            spacing: 10

            // Sidebar toggle (shown when collapsed)
            ScribbleButton {
                visible: root.sidebarCollapsed
                variant: "icon"
                iconName: "sidebar-toggle"
                iconSize: 16
                onClicked: root.toggleSidebarRequested()
            }

            // Breadcrumb
            Row {
                spacing: 6
                Layout.maximumWidth: 260

                SvgIcon {
                    visible: root.sidebarCollapsed
                    name: "diary"
                    size: 14
                    color: Theme.textMuted
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: titleInput.text.trim() !== "" ? titleInput.text.trim() : "Новая заметка"
                    font.family: Theme.fontSans
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    color: Theme.textSecondary
                    elide: Text.ElideRight
                    width: Math.min(implicitWidth, 210)
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            // Date & Time
            Text {
                text: "·  " + diaryController.formatDateHeader(root.entryDateIso, root.entryTimeStr)
                font.family: Theme.fontSans
                font.pixelSize: 11
                color: Theme.textMuted
            }

            // Save status badge ("Не сохранено" / "Сохранено")
            Rectangle {
                visible: root.isDirty || root.currentEntryId > 0
                implicitHeight: 22
                implicitWidth: saveStatusRow.implicitWidth + 14
                radius: 11
                color: root.isDirty ? Theme.accentWarmSoft : Theme.statusSuccessBg

                Row {
                    id: saveStatusRow
                    anchors.centerIn: parent
                    spacing: 5
                    Rectangle {
                        width: 6; height: 6; radius: 3
                        color: root.isDirty ? Theme.accentWarm : Theme.statusSuccessText
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: root.isDirty ? "Не сохранено" : "Сохранено"
                        font.family: Theme.fontSans
                        font.pixelSize: 11
                        font.weight: Font.Medium
                        color: root.isDirty ? Theme.accentWarm : Theme.statusSuccessText
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            Item { Layout.fillWidth: true }

            // Undo / Redo Group (supports text editor undo/redo + CommandHistory undo/redo)
            Rectangle {
                id: undoRedoGroup
                readonly property bool canUndoNow: bodyInput.canUndo || titleInput.canUndo || diaryController.canUndo
                readonly property bool canRedoNow: bodyInput.canRedo || titleInput.canRedo || diaryController.canRedo

                implicitHeight: 32
                implicitWidth: 66
                radius: 8
                color: Theme.bgSidebar
                border.width: 1
                border.color: Theme.borderSubtle

                Row {
                    anchors.fill: parent
                    Item {
                        width: 32; height: 32

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 2
                            radius: 6
                            color: (undoMa.containsMouse && undoRedoGroup.canUndoNow) ? Theme.bgPaper : Theme.bgPaperTransparent
                            Behavior on color { ColorAnimation { duration: 110 } }
                        }

                        SvgIcon {
                            anchors.centerIn: parent
                            name: "undo"
                            size: 14
                            color: undoRedoGroup.canUndoNow
                                   ? (undoMa.containsMouse ? Theme.textPrimary : Theme.textSecondary)
                                   : Theme.textDisabled
                        }

                        MouseArea {
                            id: undoMa
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: undoRedoGroup.canUndoNow ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                if (titleInput.activeFocus && titleInput.canUndo) {
                                    titleInput.undo()
                                } else if (bodyInput.canUndo) {
                                    bodyInput.undo()
                                } else if (titleInput.canUndo) {
                                    titleInput.undo()
                                } else if (diaryController.canUndo) {
                                    diaryController.undo()
                                    if (root.currentEntryId > 0) root.loadEntry(root.currentEntryId)
                                }
                            }
                        }

                        ScribbleTooltip {
                            text: "Отменить"
                            shortcutText: "Ctrl + Z"
                            arrowSide: "top"
                            shown: undoMa.containsMouse
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.top: parent.bottom
                            anchors.topMargin: 6
                        }
                    }

                    Rectangle { width: 1; height: 16; color: Theme.borderSubtle; anchors.verticalCenter: parent.verticalCenter }

                    Item {
                        width: 32; height: 32

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 2
                            radius: 6
                            color: (redoMa.containsMouse && undoRedoGroup.canRedoNow) ? Theme.bgPaper : Theme.bgPaperTransparent
                            Behavior on color { ColorAnimation { duration: 110 } }
                        }

                        SvgIcon {
                            anchors.centerIn: parent
                            name: "redo"
                            size: 14
                            color: undoRedoGroup.canRedoNow
                                   ? (redoMa.containsMouse ? Theme.textPrimary : Theme.textSecondary)
                                   : Theme.textDisabled
                        }

                        MouseArea {
                            id: redoMa
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: undoRedoGroup.canRedoNow ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                if (titleInput.activeFocus && titleInput.canRedo) {
                                    titleInput.redo()
                                } else if (bodyInput.canRedo) {
                                    bodyInput.redo()
                                } else if (titleInput.canRedo) {
                                    titleInput.redo()
                                } else if (diaryController.canRedo) {
                                    diaryController.redo()
                                    if (root.currentEntryId > 0) root.loadEntry(root.currentEntryId)
                                }
                            }
                        }

                        ScribbleTooltip {
                            text: "Повторить"
                            shortcutText: "Ctrl + Shift + Z"
                            arrowSide: "top"
                            shown: redoMa.containsMouse
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.top: parent.bottom
                            anchors.topMargin: 6
                        }
                    }
                }
            }

            // Save Primary Button + Dynamic Hover Tooltip (NO inline Ctrl+S text per spec!)
            Item {
                implicitWidth: saveBtn.implicitWidth
                implicitHeight: saveBtn.implicitHeight

                ScribbleButton {
                    id: saveBtn
                    variant: "primary"
                    text: "Сохранить"
                    enabled: root.isDirty
                    onClicked: root.saveCurrentNote()
                }

                ScribbleTooltip {
                    text: "Сохранить"
                    shortcutText: Theme.formatShortcut(diaryController.shortcutSave)
                    arrowSide: "top"
                    shown: saveBtn.hovered && saveBtn.enabled
                    anchors.horizontalCenter: saveBtn.horizontalCenter
                    anchors.top: saveBtn.bottom
                    anchors.topMargin: 6
                }
            }

            // More Menu Button `⋯` strictly to the right of Save
            Item {
                implicitWidth: 32
                implicitHeight: 32

                ScribbleButton {
                    id: moreBtn
                    variant: "icon"
                    iconName: "more-horizontal"
                    iconSize: 16
                    active: editorMenu.opened
                    onClicked: editorMenu.opened ? editorMenu.close() : editorMenu.open()
                }

                EntryMenu {
                    id: editorMenu
                    canDelete: root.currentEntryId > 0
                    canShowFileInfo: root.currentEntryId > 0
                    x: moreBtn.width - width
                    y: moreBtn.height + 6
                    onCopyRequested: {
                        var fullText = (titleInput.text.trim() !== "" ? titleInput.text.trim() + "\n\n" : "") + bodyInput.text
                        diaryController.copyToClipboard(fullText)
                    }
                    onFileInfoRequested: root.openFileInfoRequested(root.buildFileInfo())
                    onDeleteRequested: {
                        if (root.currentEntryId > 0) {
                            var idToDel = root.currentEntryId
                            root.entryDeletedFromEditor(idToDel)
                        }
                    }
                }
            }
        }
    }

    // --- Scrollable Centered Paper Canvas ---
    Flickable {
        id: editorFlick
        anchors.top: headerBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        contentWidth: width
        contentHeight: Math.max(height, canvasCol.implicitHeight + 130)
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: canvasCol
            width: Math.min(parent.width - 64, Theme.editorMaxWidth)
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 32
            spacing: 14

            // Meta Row: Mood Trigger Pill + Removable Tag Chips + [+ Тег] Dashed Pill
            Flow {
                width: parent.width
                spacing: 8

                // Mood Trigger Pill + MoodPopover
                Item {
                    implicitWidth: moodTrigger.implicitWidth
                    implicitHeight: moodTrigger.implicitHeight

                    Rectangle {
                        id: moodTrigger
                        readonly property bool hasMood: root.selectedMoodId > 0 && root.selectedMoodName !== ""
                        implicitHeight: 28
                        implicitWidth: moodRow.implicitWidth + 20
                        radius: 14
                        color: hasMood ? Theme.moodSoftColor(root.selectedMoodName, root.selectedMoodColor)
                                       : (moodMa.containsMouse ? Theme.bgSidebar : Theme.bgSubtle)
                        border.width: moodPopover.opened ? 1 : 0
                        border.color: Theme.borderHover

                        Row {
                            id: moodRow
                            anchors.centerIn: parent
                            spacing: 6

                            SvgIcon {
                                visible: !moodTrigger.hasMood
                                name: "mood-smile"
                                size: 14
                                color: Theme.textSecondary
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            Rectangle {
                                visible: moodTrigger.hasMood
                                width: 8; height: 8; radius: 4
                                color: Theme.moodDotColor(root.selectedMoodName, root.selectedMoodColor)
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            Text {
                                text: moodTrigger.hasMood ? root.selectedMoodName : "Настроение"
                                font.family: Theme.fontSans
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                color: moodTrigger.hasMood
                                       ? Theme.moodTextColor(root.selectedMoodName, root.selectedMoodColor)
                                       : Theme.textSecondary
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            SvgIcon {
                                name: "chevron-down"
                                size: 12
                                color: moodTrigger.hasMood
                                       ? Theme.moodTextColor(root.selectedMoodName, root.selectedMoodColor)
                                       : Theme.textMuted
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }

                        MouseArea {
                            id: moodMa
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: moodPopover.open()
                        }
                    }

                    MoodPopover {
                        id: moodPopover
                        x: 0
                        y: moodTrigger.height + 6
                        selectedMoodId: root.selectedMoodId
                        onMoodChosen: function(mId, mName, mColor) {
                            root.selectedMoodId = mId
                            root.selectedMoodName = mName
                            root.selectedMoodColor = mColor
                            root.isDirty = true
                        }
                    }
                }

                // Vertical divider between Mood and Tags
                Item {
                    width: 1
                    height: 28
                    Rectangle {
                        width: 1
                        height: 16
                        anchors.centerIn: parent
                        color: Theme.borderStrong
                    }
                }

                // Selected removable tag chips
                Repeater {
                    model: root.selectedTagObjects
                    delegate: TagChip {
                        variant: "removable"
                        text: modelData.name
                        onRemoved: root.removeTagId(modelData.id)
                    }
                }

                // [+ Тег] Dashed Pill + inline tag picker/creator popup
                Item {
                    implicitWidth: addTagBtn.implicitWidth
                    implicitHeight: addTagBtn.implicitHeight

                    ScribbleButton {
                        id: addTagBtn
                        variant: "dashedPill"
                        text: "+ Тег"
                        onClicked: {
                            newTagField.text = ""
                            tagPickerPopup.open()
                            newTagField.forceActiveFocus()
                        }
                    }

                    Popup {
                        id: tagPickerPopup
                        x: 0
                        y: addTagBtn.height + 6
                        width: 240
                        padding: 10
                        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                        background: Rectangle {
                            radius: 12
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderSubtle
                        }

                        contentItem: Column {
                            spacing: 10
                            readonly property string filterQuery: newTagField.text.trim().replace(/^#/, "").toLowerCase()

                            function findExactTag() {
                                if (filterQuery === "") return null
                                for (var i = 0; i < tagFlowRepeater.count; ++i) {
                                    var item = tagFlowRepeater.itemAt(i)
                                    if (item && item.tagNameLower === filterQuery) {
                                        return { id: item.tagItemId, name: item.tagItemName }
                                    }
                                }
                                return null
                            }

                            function commitTypedTag() {
                                var clean = newTagField.text.trim().replace(/^#/, "").slice(0, 24)
                                if (clean === "") return
                                var existing = findExactTag()
                                if (existing) {
                                    if (root.selectedTagIds.indexOf(existing.id) === -1) {
                                        root.addTagObject(existing.id, existing.name)
                                    }
                                    newTagField.text = ""
                                    tagPickerPopup.close()
                                    return
                                }
                                var createdId = diaryController.createTag(clean, false, "#C67B52", "")
                                if (createdId > 0) {
                                    root.addTagObject(createdId, clean)
                                    newTagField.text = ""
                                    tagPickerPopup.close()
                                }
                            }

                            TextField {
                                id: newTagField
                                width: parent.width
                                height: 32
                                maximumLength: 24
                                validator: RegularExpressionValidator { regularExpression: /^[^\s]*$/ }
                                placeholderText: "Название тега..."
                                placeholderTextColor: Theme.textMuted
                                font.family: Theme.fontSans
                                font.pixelSize: 12
                                color: Theme.textPrimary
                                leftPadding: 10; rightPadding: 38
                                background: Rectangle {
                                    radius: 8
                                    color: Theme.bgPaper
                                    border.width: newTagField.activeFocus ? 1.5 : 1
                                    border.color: newTagField.activeFocus ? Theme.accentWarm : Theme.borderSubtle
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.right: parent.right
                                    anchors.rightMargin: 8
                                    text: newTagField.text.length + "/24"
                                    font.family: Theme.fontSans
                                    font.pixelSize: 10
                                    color: newTagField.text.length >= 24 ? Theme.accentWarm : Theme.textMuted
                                }
                                onAccepted: parent.commitTypedTag()
                            }

                            // Quick "+ Создать #<текст>" action when typing a new tag
                            Rectangle {
                                visible: parent.filterQuery !== "" && !parent.findExactTag()
                                width: parent.width
                                height: 30
                                radius: 8
                                color: createTagMa.containsMouse ? Theme.accentWarmSoft : Theme.bgPaper
                                border.width: 1
                                border.color: Theme.borderSubtle

                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    text: "+ Создать #" + newTagField.text.trim().replace(/^#/, "")
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                    color: Theme.accentWarm
                                    elide: Text.ElideRight
                                }

                                MouseArea {
                                    id: createTagMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: parent.parent.commitTypedTag()
                                }
                            }

                            Flow {
                                width: parent.width
                                spacing: 6
                                Repeater {
                                    id: tagFlowRepeater
                                    model: diaryController.topicTagsModel
                                    delegate: TagChip {
                                        readonly property int tagItemId: model.tagId
                                        readonly property string tagItemName: model.tagName
                                        readonly property string tagNameLower: model.tagName.toLowerCase()
                                        visible: tagPickerPopup.contentItem.filterQuery === ""
                                                 || tagNameLower.indexOf(tagPickerPopup.contentItem.filterQuery) !== -1
                                        variant: "sidebar"
                                        text: model.tagName
                                        selected: root.selectedTagIds.indexOf(model.tagId) !== -1
                                        onClicked: {
                                            if (root.selectedTagIds.indexOf(model.tagId) !== -1) {
                                                root.removeTagId(model.tagId)
                                            } else {
                                                root.addTagObject(model.tagId, model.tagName)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Title Input (Display / L — Lora SemiBold 30px)
            TextInput {
                id: titleInput
                width: parent.width
                font.family: Theme.fontSerif
                font.pixelSize: 30
                font.weight: Font.DemiBold
                color: Theme.textPrimary
                selectionColor: Theme.accentWarmSoft
                selectedTextColor: Theme.textPrimary
                wrapMode: TextInput.Wrap
                onTextChanged: if (!root._loading) root.isDirty = true
                Keys.onReturnPressed: bodyInput.forceActiveFocus()

                Text {
                    visible: titleInput.text === ""
                    text: "Новая заметка"
                    font.family: Theme.fontSerif
                    font.pixelSize: 30
                    font.weight: Font.DemiBold
                    color: Theme.textMuted
                }
            }

            // Body Editor (Body / L — Lora Regular 16px, lineHeight 27px)
            TextArea {
                id: bodyInput
                width: parent.width
                implicitHeight: Math.max(360, contentHeight + 40)
                font.family: Theme.fontSerif
                font.pixelSize: 16
                color: Theme.textBodyEditor
                selectionColor: Theme.accentWarmSoft
                selectedTextColor: Theme.textPrimary
                wrapMode: TextArea.Wrap
                leftPadding: 0; rightPadding: 0; topPadding: 4; bottomPadding: 20
                background: null
                onTextChanged: if (!root._loading) root.isDirty = true

                // Lead / Italic placeholder prompt (randomized from resources/prompts.json)
                Text {
                    visible: bodyInput.text === ""
                    anchors.top: parent.top
                    anchors.topMargin: 4
                    width: parent.width
                    wrapMode: Text.WordWrap
                    text: root.currentPrompt
                    font.family: Theme.fontSerif
                    font.pixelSize: 17
                    font.italic: true
                    color: Theme.textMuted
                }
            }
        }
    }

    // --- Floating FormattingDock ---
    FormattingDock {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 24
        onFormatAction: function(kind) { root.applyMarkdownFormat(kind) }
    }
}
