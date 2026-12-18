import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PersonalDiary

ApplicationWindow {
    id: win
    visible: true
    width: 1280
    height: 800
    minimumWidth: 960
    minimumHeight: 640
    title: "Scribble — Личный дневник"
    color: Theme.bgPaper

    // Persisted in SQLite user_settings; open by default on fresh database
    readonly property bool sidebarOpen: diaryController.sidebarOpen
    property string activeScreen: "editor" // "editor", "search", "activity"
    property var pendingAction: null

    function requestGuardedAction(actionFn) {
        if (activeScreen === "editor" && editorScreen.isDirty) {
            pendingAction = actionFn
            unsavedModal.open()
        } else {
            actionFn()
        }
    }

    function navigateTo(screen) {
        if (screen === "editor") {
            requestGuardedAction(function() {
                activeScreen = "editor"
                editorScreen.startNewNote("")
            })
        } else {
            requestGuardedAction(function() {
                activeScreen = screen
            })
        }
    }

    function openEntryById(entryId) {
        requestGuardedAction(function() {
            activeScreen = "editor"
            editorScreen.loadEntry(entryId)
        })
    }

    function showFileInfo(info) {
        fileInfoModal.entryTitle = info.title || "Новая заметка"
        fileInfoModal.isUnsaved = !!info.isUnsaved
        fileInfoModal.createdAtText = info.createdAt || ""
        fileInfoModal.updatedAtText = info.updatedAt || ""
        fileInfoModal.wordCount = info.wordCount || 0
        fileInfoModal.charCount = info.charCount || 0
        fileInfoModal.moodName = info.moodName || ""
        fileInfoModal.moodColor = info.moodColor || ""
        fileInfoModal.tags = info.tags || []
        fileInfoModal.open()
    }

    function confirmDeleteEntry(entryId, fromEditor) {
        if (entryId <= 0) return
        var data = diaryController.getEntryById(entryId)
        deleteConfirmModal.targetEntryId = entryId
        deleteConfirmModal.targetEntryTitle = (data && data.title && data.title.trim() !== "")
                                              ? data.title.trim()
                                              : "Без названия"
        deleteConfirmModal.deleteFromEditor = !!fromEditor
        deleteConfirmModal.open()
    }

    Connections {
        target: diaryController
        function onEntryDeleted(title) {
            undoToast.trigger("Запись «" + title + "» удалена")
        }
        function onNotification(message, isError) {
            notifToast.show(message, isError, false)
        }
        function onReminderTriggered(title, message) {
            notifToast.show(message, false, true)
        }
        function onShortcutTriggered(action) {
            if (action === "newNote") win.navigateTo("editor")
            else if (action === "search") win.navigateTo("search")
            else if (action === "activity") win.navigateTo("activity")
            else if (action === "save" && win.activeScreen === "editor") editorScreen.saveCurrentNote()
            else if (action === "toggleSidebar") diaryController.sidebarOpen = !diaryController.sidebarOpen
            else if (action === "undoToast" && undoToast.shown) {
                undoToast.dismiss()
                diaryController.undo()
            } else if (win.activeScreen === "editor"
                       && (action === "bold" || action === "italic" || action === "heading"
                           || action === "list" || action === "link" || action === "image")) {
                editorScreen.applyMarkdownFormat(action)
            }
        }
    }

    // Undo Toast Ctrl+Z (EN layout fallback)
    Shortcut {
        enabled: !settingsModal.opened && undoToast.shown
        sequence: "Ctrl+Z"
        onActivated: {
            undoToast.dismiss()
            diaryController.undo()
        }
    }

    // --- Main Workspace (Sidebar + 3 Zen Screens) ---
    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Collapsible Sidebar (260px -> 0px)
        Item {
            Layout.fillHeight: true
            Layout.preferredWidth: win.sidebarOpen ? Theme.sidebarWidth : 0
            clip: true

            Behavior on Layout.preferredWidth {
                NumberAnimation { duration: Theme.animDuration; easing.type: Easing.OutCubic }
            }

            Sidebar {
                width: Theme.sidebarWidth
                height: parent.height
                activeScreen: win.activeScreen
                activeEntryId: editorScreen.currentEntryId
                onCollapseRequested: diaryController.sidebarOpen = false
                onNavigateRequested: function(screen) { win.navigateTo(screen) }
                onOpenEntryRequested: function(entryId) { win.openEntryById(entryId) }
                onSettingsRequested: settingsModal.open()
            }
        }

        // Content Stack with 200ms EaseOut Dissolve transitions
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            EditorScreen {
                id: editorScreen
                anchors.fill: parent
                sidebarCollapsed: !win.sidebarOpen
                shortcutsSuspended: settingsModal.opened
                visible: opacity > 0.01
                opacity: win.activeScreen === "editor" ? 1.0 : 0.0
                Behavior on opacity { NumberAnimation { duration: Theme.animDuration; easing.type: Easing.OutCubic } }

                onToggleSidebarRequested: diaryController.sidebarOpen = !diaryController.sidebarOpen
                onOpenFileInfoRequested: function(info) { win.showFileInfo(info) }
                onEntryDeletedFromEditor: function(entryId) {
                    win.confirmDeleteEntry(entryId, true)
                }
            }

            SearchScreen {
                id: searchScreen
                anchors.fill: parent
                sidebarCollapsed: !win.sidebarOpen
                visible: opacity > 0.01
                opacity: win.activeScreen === "search" ? 1.0 : 0.0
                Behavior on opacity { NumberAnimation { duration: Theme.animDuration; easing.type: Easing.OutCubic } }

                onToggleSidebarRequested: diaryController.sidebarOpen = !diaryController.sidebarOpen
                onOpenEntryRequested: function(entryId) { win.openEntryById(entryId) }
                onOpenFileInfoRequested: function(info) { win.showFileInfo(info) }
                onDeleteEntryRequested: function(entryId) { win.confirmDeleteEntry(entryId, false) }
            }

            ActivityScreen {
                id: activityScreen
                anchors.fill: parent
                sidebarCollapsed: !win.sidebarOpen
                visible: opacity > 0.01
                opacity: win.activeScreen === "activity" ? 1.0 : 0.0
                Behavior on opacity { NumberAnimation { duration: Theme.animDuration; easing.type: Easing.OutCubic } }

                onToggleSidebarRequested: diaryController.sidebarOpen = !diaryController.sidebarOpen
                onOpenEntryRequested: function(entryId) { win.openEntryById(entryId) }
            }
        }
    }

    // --- Global Notification & Reminder Banner ---
    Rectangle {
        id: notifToast
        property bool shown: false
        property bool isError: false
        property bool isReminder: false
        property string message: ""

        function show(msg, err, reminder) {
            message = msg
            isError = !!err
            isReminder = !!reminder
            shown = true
            notifTimer.interval = reminder ? 10000 : 3200
            notifTimer.restart()
        }

        Timer {
            id: notifTimer
            interval: 3200
            onTriggered: notifToast.shown = false
        }

        visible: opacity > 0.01
        opacity: shown ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 16
        z: 950
        height: 40
        width: Math.min(notifRow.implicitWidth + 28, 520)
        radius: 12
        color: isError ? Theme.dangerBg : (isReminder ? Theme.accentWarmSoft : Theme.statusSuccessBg)
        border.width: 1
        border.color: isError ? Theme.dangerSoft : (isReminder ? Theme.accentWarm : Theme.borderSubtle)

        Row {
            id: notifRow
            anchors.centerIn: parent
            spacing: 10

            SvgIcon {
                name: notifToast.isError ? "info" : (notifToast.isReminder ? "diary" : "check")
                size: 14
                color: notifToast.isError ? Theme.dangerText : (notifToast.isReminder ? Theme.accentWarm : Theme.statusSuccessText)
                anchors.verticalCenter: parent.verticalCenter
            }

            Text {
                text: notifToast.message
                font.family: Theme.fontSans
                font.pixelSize: 12
                font.weight: Font.Medium
                color: notifToast.isError ? Theme.dangerText : (notifToast.isReminder ? Theme.textPrimary : Theme.statusSuccessText)
                elide: Text.ElideRight
                width: Math.min(implicitWidth, 340)
                anchors.verticalCenter: parent.verticalCenter
            }

            ScribbleButton {
                visible: notifToast.isReminder
                variant: "primaryCompact"
                text: "Написать"
                anchors.verticalCenter: parent.verticalCenter
                onClicked: {
                    notifToast.shown = false
                    win.navigateTo("editor")
                }
            }
        }
    }

    // --- Global Undo Toast (Command pattern) ---
    UndoToast {
        id: undoToast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 28
        z: 900
        onActionClicked: diaryController.undo()
    }

    // --- Modals ---
    UnsavedChangesModal {
        id: unsavedModal
        onDiscardRequested: {
            editorScreen.isDirty = false
            if (win.pendingAction) {
                var fn = win.pendingAction
                win.pendingAction = null
                fn()
            }
        }
        onSaveRequested: {
            editorScreen.saveCurrentNote()
            if (win.pendingAction) {
                var fn = win.pendingAction
                win.pendingAction = null
                fn()
            }
        }
    }

    FileInfoModal {
        id: fileInfoModal
    }

    SettingsModal {
        id: settingsModal
        onOpenedChanged: diaryController.shortcutsSuspended = opened
        onOpenExportImportRequested: exportImportModal.open()
    }

    ExportImportModal {
        id: exportImportModal
    }

    Popup {
        id: deleteConfirmModal
        property int targetEntryId: 0
        property string targetEntryTitle: ""
        property bool deleteFromEditor: false

        modal: true
        anchors.centerIn: Overlay.overlay
        width: 440
        padding: 24
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        Overlay.modal: Rectangle {
            color: Theme.bgOverlay
        }

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: 180; easing.type: Easing.OutCubic }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: 120 }
        }

        background: Rectangle {
            radius: 20
            color: Theme.bgPaper
            border.width: 1
            border.color: Theme.borderSubtle
        }

        contentItem: Column {
            spacing: 16

            Text {
                text: "Удалить заметку?"
                font.family: Theme.fontSerif
                font.pixelSize: 20
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Text {
                width: parent.width
                text: "Заметка «" + deleteConfirmModal.targetEntryTitle + "» будет удалена."
                font.family: Theme.fontSans
                font.pixelSize: 13
                lineHeight: 20
                lineHeightMode: Text.FixedHeight
                color: Theme.textBody
                wrapMode: Text.WordWrap
            }

            Item { width: 1; height: 4 }

            Row {
                anchors.right: parent.right
                spacing: 10

                ScribbleButton {
                    variant: "secondary"
                    text: "Отмена"
                    onClicked: deleteConfirmModal.close()
                }

                ScribbleButton {
                    variant: "dangerSoft"
                    text: "Удалить"
                    onClicked: {
                        var idToDelete = deleteConfirmModal.targetEntryId
                        var fromEd = deleteConfirmModal.deleteFromEditor
                        deleteConfirmModal.close()
                        if (diaryController.deleteEntry(idToDelete)) {
                            if (fromEd || editorScreen.currentEntryId === idToDelete) {
                                editorScreen.startNewNote("")
                            }
                        }
                    }
                }
            }
        }
    }
}
