import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PersonalDiary

Popup {
    id: root
    modal: true
    anchors.centerIn: Overlay.overlay
    width: 560
    height: Math.min(680, Overlay.overlay ? Overlay.overlay.height - 48 : 680)
    padding: 0
    readonly property bool anyInputFocused: authorField.activeFocus || companionField.activeFocus || hoursInput.activeFocus || minutesInput.activeFocus
    readonly property bool hasShortcutConflict: conflictMessage !== ""
    closePolicy: (capturingAction === "" && !anyInputFocused && !hasShortcutConflict)
                 ? (Popup.CloseOnEscape | Popup.CloseOnPressOutside)
                 : Popup.NoAutoClose

    signal openExportImportRequested()

    property string capturingAction: ""
    property string conflictMessage: ""
    property int settingsRevision: 0
    property var _initialShortcuts: ({})
    property bool _pendingOpenExportImport: false

    function snapshotShortcuts() {
        _initialShortcuts = {
            newNote:       diaryController.shortcutNewNote,
            search:        diaryController.shortcutSearch,
            activity:      diaryController.shortcutActivity,
            save:          diaryController.shortcutSave,
            toggleSidebar: diaryController.shortcutToggleSidebar,
            bold:          diaryController.shortcutBold,
            italic:        diaryController.shortcutItalic,
            heading:       diaryController.shortcutHeading,
            list:          diaryController.shortcutList,
            link:          diaryController.shortcutLink,
            image:         diaryController.shortcutImage
        }
    }

    function restoreInitialShortcuts() {
        if (!_initialShortcuts || !_initialShortcuts.newNote) return
        diaryController.shortcutNewNote       = _initialShortcuts.newNote
        diaryController.shortcutSearch        = _initialShortcuts.search
        diaryController.shortcutActivity      = _initialShortcuts.activity
        diaryController.shortcutSave          = _initialShortcuts.save
        diaryController.shortcutToggleSidebar = _initialShortcuts.toggleSidebar
        diaryController.shortcutBold          = _initialShortcuts.bold
        diaryController.shortcutItalic        = _initialShortcuts.italic
        diaryController.shortcutHeading       = _initialShortcuts.heading
        diaryController.shortcutList          = _initialShortcuts.list
        diaryController.shortcutLink          = _initialShortcuts.link
        diaryController.shortcutImage         = _initialShortcuts.image
        refreshConflictBanner()
    }

    function attemptClose(openExportAfter) {
        _pendingOpenExportImport = !!openExportAfter
        if (hasShortcutConflict) {
            conflictExitDialog.open()
            return
        }
        root.close()
        if (_pendingOpenExportImport) {
            _pendingOpenExportImport = false
            root.openExportImportRequested()
        }
    }

    readonly property var shortcutEntries: [
        { key: "newNote",       label: "Новая заметка",              seq: diaryController.shortcutNewNote,       defSeq: "Alt+D" },
        { key: "search",        label: "Поиск по заметкам",          seq: diaryController.shortcutSearch,        defSeq: "Alt+S" },
        { key: "activity",      label: "Ваша активность",            seq: diaryController.shortcutActivity,      defSeq: "Alt+A" },
        { key: "save",          label: "Сохранить заметку",          seq: diaryController.shortcutSave,          defSeq: "Ctrl+S" },
        { key: "toggleSidebar", label: "Свернуть / открыть сайдбар", seq: diaryController.shortcutToggleSidebar, defSeq: "Alt+B" },
        { key: "bold",          label: "Жирный текст",               seq: diaryController.shortcutBold,          defSeq: "Ctrl+B" },
        { key: "italic",        label: "Курсив",                     seq: diaryController.shortcutItalic,        defSeq: "Ctrl+I" },
        { key: "heading",       label: "Заголовок",                  seq: diaryController.shortcutHeading,       defSeq: "Ctrl+H" },
        { key: "list",          label: "Маркированный список",       seq: diaryController.shortcutList,          defSeq: "Ctrl+Shift+L" },
        { key: "link",          label: "Ссылка",                     seq: diaryController.shortcutLink,          defSeq: "Ctrl+K" },
        { key: "image",         label: "Вставить изображение",       seq: diaryController.shortcutImage,         defSeq: "Ctrl+Shift+I" }
    ]

    Connections {
        target: diaryController
        function onSettingsChanged() {
            root.settingsRevision += 1
            root.refreshConflictBanner()
        }
    }

    onOpened: {
        authorField.text = diaryController.authorName
        companionField.text = diaryController.companionName
        syncTimeFromController()
        snapshotShortcuts()
        _pendingOpenExportImport = false
        capturingAction = ""
        refreshConflictBanner()
    }

    function syncTimeFromController() {
        var parts = (diaryController.reminderTime || "22:00").split(":")
        var h = parts.length >= 1 ? parseInt(parts[0], 10) : 22
        var m = parts.length >= 2 ? parseInt(parts[1], 10) : 0
        if (isNaN(h) || h < 0 || h > 23) h = 22
        if (isNaN(m) || m < 0 || m > 59) m = 0
        hoursSpin.value = h
        minutesSpin.value = m
        hoursInput.text = pad2(h)
        minutesInput.text = pad2(m)
    }

    function pad2(v) { return v < 10 ? ("0" + v) : ("" + v) }

    function commitReminderTime() {
        hoursInput.text = pad2(hoursSpin.value)
        minutesInput.text = pad2(minutesSpin.value)
        diaryController.reminderTime = pad2(hoursSpin.value) + ":" + pad2(minutesSpin.value)
    }

    onClosed: {
        capturingAction = ""
    }

    function refreshConflictBanner() {
        var list = shortcutEntries
        for (var i = 0; i < list.length; ++i) {
            var other = diaryController.shortcutConflictForAction(list[i].key, list[i].seq)
            if (other !== "") {
                conflictMessage = "Горячие клавиши \"" + list[i].seq + "\" уже используются действием \"" + other + "\""
                return
            }
        }
        conflictMessage = ""
    }

    function applyShortcut(actionKey, seq) {
        var conflictOther = diaryController.shortcutConflictForAction(actionKey, seq)
        if (actionKey === "newNote") diaryController.shortcutNewNote = seq
        else if (actionKey === "search") diaryController.shortcutSearch = seq
        else if (actionKey === "activity") diaryController.shortcutActivity = seq
        else if (actionKey === "save") diaryController.shortcutSave = seq
        else if (actionKey === "toggleSidebar") diaryController.shortcutToggleSidebar = seq
        else if (actionKey === "bold") diaryController.shortcutBold = seq
        else if (actionKey === "italic") diaryController.shortcutItalic = seq
        else if (actionKey === "heading") diaryController.shortcutHeading = seq
        else if (actionKey === "list") diaryController.shortcutList = seq
        else if (actionKey === "link") diaryController.shortcutLink = seq
        else if (actionKey === "image") diaryController.shortcutImage = seq

        if (conflictOther !== "") {
            conflictMessage = "Горячие клавиши \"" + seq + "\" уже используются действием \"" + conflictOther + "\""
        } else {
            refreshConflictBanner()
        }
    }

    function keyEventToSequence(event) {
        var key = event.key
        if (key === Qt.Key_Control || key === Qt.Key_Shift || key === Qt.Key_Alt || key === Qt.Key_Meta) {
            return ""
        }
        var parts = []
        if (event.modifiers & Qt.ControlModifier) parts.push("Ctrl")
        if (event.modifiers & Qt.AltModifier) parts.push("Alt")
        if (event.modifiers & Qt.ShiftModifier) parts.push("Shift")
        if (parts.length === 0) return ""

        var keyStr = ""
        if (key >= Qt.Key_A && key <= Qt.Key_Z) {
            keyStr = String.fromCharCode(key)
        } else if (key >= Qt.Key_0 && key <= Qt.Key_9) {
            keyStr = String.fromCharCode(key)
        } else if (key >= Qt.Key_F1 && key <= Qt.Key_F12) {
            keyStr = "F" + (key - Qt.Key_F1 + 1)
        } else {
            // Support Russian layout keys seamlessly (via Qt key code or event.text)
            var ruMap = {
                "й":"Q","ц":"W","у":"E","к":"R","е":"T","н":"Y","г":"U","ш":"I","щ":"O","з":"P",
                "ф":"A","ы":"S","в":"D","а":"F","п":"G","р":"H","о":"J","л":"K","д":"L",
                "я":"Z","ч":"X","с":"C","м":"V","и":"B","т":"N","ь":"M"
            }
            var ch = (key >= 0x0410 && key <= 0x044F)
                     ? String.fromCharCode(key).toLowerCase()
                     : (event.text ? event.text.toLowerCase() : "")
            if (ruMap[ch]) {
                keyStr = ruMap[ch]
            } else {
                return ""
            }
        }
        parts.push(keyStr)
        return parts.join("+")
    }

    Overlay.modal: Rectangle {
        color: Theme.bgOverlay
        MouseArea {
            anchors.fill: parent
            enabled: root.hasShortcutConflict && !conflictExitDialog.opened
            onClicked: root.attemptClose(false)
        }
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

    // Dedicated single-press key capture target + Escape handler for invalid shortcuts
    Item {
        id: keyCaptureTarget
        focus: root.capturingAction !== "" || (root.hasShortcutConflict && !root.anyInputFocused && !conflictExitDialog.opened)
        Keys.onPressed: function(event) {
            if (root.capturingAction === "") {
                if (event.key === Qt.Key_Escape && root.hasShortcutConflict && !conflictExitDialog.opened) {
                    root.attemptClose(false)
                    event.accepted = true
                }
                return
            }
            if (event.key === Qt.Key_Escape) {
                root.capturingAction = ""
                event.accepted = true
                return
            }
            var seq = root.keyEventToSequence(event)
            if (seq !== "") {
                var targetKey = root.capturingAction
                root.capturingAction = ""
                root.applyShortcut(targetKey, seq)
                event.accepted = true
            }
        }
    }

    // Confirmation dialog when closing Settings with conflicting shortcuts
    Popup {
        id: conflictExitDialog
        modal: true
        anchors.centerIn: Overlay.overlay
        width: 448
        padding: 24
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        Overlay.modal: Rectangle {
            color: Theme.bgOverlay
        }

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: 160; easing.type: Easing.OutCubic }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: 110 }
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
                text: "Конфликт горячих клавиш"
                font.family: Theme.fontSerif
                font.pixelSize: 20
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Text {
                width: parent.width
                text: "Некоторые горячие клавиши пересекаются. Отменить текущие изменения горячих клавиш и выйти из настроек?"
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
                    variant: "dangerSoft"
                    text: "Не сохранять"
                    onClicked: {
                        conflictExitDialog.close()
                        root.restoreInitialShortcuts()
                        root.close()
                        if (root._pendingOpenExportImport) {
                            root._pendingOpenExportImport = false
                            root.openExportImportRequested()
                        }
                    }
                }

                ScribbleButton {
                    variant: "secondary"
                    text: "Отмена"
                    onClicked: {
                        root._pendingOpenExportImport = false
                        conflictExitDialog.close()
                    }
                }
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Header
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            Layout.rightMargin: 20
            Layout.topMargin: 20
            Layout.bottomMargin: 16

            Text {
                text: "Настройки"
                font.family: Theme.fontSerif
                font.pixelSize: 20
                font.weight: Font.DemiBold
                color: Theme.textPrimary
                Layout.fillWidth: true
            }

            ScribbleButton {
                variant: "icon"
                iconName: "close"
                iconSize: 15
                onClicked: root.attemptClose(false)
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDivider }

        // Scrollable settings body with styled vertical ScrollBar
        Flickable {
            id: settingsFlick
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: bodyCol.implicitHeight + 48
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                id: vScroll
                policy: ScrollBar.AlwaysOn
                visible: settingsFlick.contentHeight > settingsFlick.height
                width: 8
                padding: 2
                contentItem: Rectangle {
                    implicitWidth: 4
                    radius: 2
                    color: vScroll.pressed ? Theme.textMuted : (vScroll.hovered ? Theme.borderHover : Theme.borderStrong)
                }
                background: Rectangle { color: "transparent" }
            }

            ColumnLayout {
                id: bodyCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 24
                anchors.rightMargin: 28
                anchors.topMargin: 20
                spacing: 20

                // Section 1: Author & Companion
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Text {
                        text: "Профиль и компаньон"
                        font.family: Theme.fontSans
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.minimumWidth: 0
                            spacing: 6
                            Text { text: "Имя автора"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textSecondary }
                            TextField {
                                id: authorField
                                Layout.fillWidth: true
                                Layout.preferredWidth: 0
                                Layout.minimumWidth: 0
                                implicitHeight: 36
                                maximumLength: 40
                                clip: true
                                font.family: Theme.fontSans
                                font.pixelSize: 13
                                color: Theme.textPrimary
                                leftPadding: 12; rightPadding: 12
                                background: Rectangle {
                                    radius: 10
                                    color: Theme.bgSurface
                                    border.width: authorField.activeFocus ? 1.5 : 1
                                    border.color: authorField.activeFocus ? Theme.accentWarm : Theme.borderSubtle
                                }
                                onEditingFinished: {
                                    if (text.trim() !== "") {
                                        diaryController.authorName = text.trim()
                                    }
                                }
                                onAccepted: {
                                    if (text.trim() !== "") {
                                        diaryController.authorName = text.trim()
                                    }
                                    focus = false
                                }
                                Keys.onEscapePressed: function(ev) {
                                    focus = false
                                    ev.accepted = true
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.minimumWidth: 0
                            spacing: 6
                            Text { text: "Имя компаньона"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textSecondary }
                            TextField {
                                id: companionField
                                Layout.fillWidth: true
                                Layout.preferredWidth: 0
                                Layout.minimumWidth: 0
                                implicitHeight: 36
                                maximumLength: 20
                                clip: true
                                enabled: diaryController.companionEnabled
                                font.family: Theme.fontSans
                                font.pixelSize: 13
                                color: Theme.textPrimary
                                leftPadding: 12; rightPadding: 12
                                background: Rectangle {
                                    radius: 10
                                    color: Theme.bgSurface
                                    border.width: companionField.activeFocus ? 1.5 : 1
                                    border.color: companionField.activeFocus ? Theme.accentWarm : Theme.borderSubtle
                                }
                                onEditingFinished: diaryController.companionName = text
                                onAccepted: {
                                    diaryController.companionName = text
                                    focus = false
                                }
                                Keys.onEscapePressed: function(ev) {
                                    focus = false
                                    ev.accepted = true
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Column {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Показывать компаньона в сайдбаре"; font.family: Theme.fontSans; font.pixelSize: 13; color: Theme.textPrimary }
                            Text { text: "Отключите для режима абсолютного минимализма"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
                        }
                        ScribbleToggle {
                            checked: diaryController.companionEnabled
                            onToggled: function(val) { diaryController.companionEnabled = val }
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDivider }

                // Section 2: Daily Reminder
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Text {
                        text: "Напоминание"
                        font.family: Theme.fontSans
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        Column {
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Напоминать о записи в дневнике"; font.family: Theme.fontSans; font.pixelSize: 13; color: Theme.textPrimary }
                            Text { text: "Спокойный ежедневный ритуал ведения дневника"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
                        }

                        // Interactive Time Picker (clickable HH : MM with SpinBox model, wheel & arrows)
                        Rectangle {
                            id: timePickerBox
                            Layout.preferredWidth: 108
                            Layout.minimumWidth: 108
                            Layout.maximumWidth: 108
                            height: 32
                            radius: 8
                            opacity: diaryController.reminderEnabled ? 1.0 : 0.65
                            color: Theme.bgSidebar
                            border.width: (hoursInput.activeFocus || minutesInput.activeFocus) ? 1.5 : 1
                            border.color: (hoursInput.activeFocus || minutesInput.activeFocus) ? Theme.accentWarm : Theme.borderSubtle

                            // Hidden SpinBox value holders for native bounds/wrapping
                            SpinBox { id: hoursSpin; visible: false; from: 0; to: 23; wrap: true }
                            SpinBox { id: minutesSpin; visible: false; from: 0; to: 59; wrap: true }

                            Row {
                                anchors.centerIn: parent
                                spacing: 2

                                // Hours field
                                Item {
                                    width: 42; height: 28

                                    TextInput {
                                        id: hoursInput
                                        anchors.fill: parent
                                        text: root.pad2(hoursSpin.value)
                                        font.family: Theme.fontSans
                                        font.pixelSize: 13
                                        font.weight: Font.Medium
                                        color: Theme.textPrimary
                                        selectionColor: Theme.accentWarmSoft
                                        selectedTextColor: Theme.textPrimary
                                        horizontalAlignment: TextInput.AlignHCenter
                                        verticalAlignment: TextInput.AlignVCenter
                                        validator: IntValidator { bottom: 0; top: 23 }
                                        inputMethodHints: Qt.ImhDigitsOnly
                                        maximumLength: 2
                                        selectByMouse: true

                                        onActiveFocusChanged: {
                                            if (activeFocus) {
                                                if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                                selectAll()
                                            } else {
                                                var v = parseInt(text, 10)
                                                hoursSpin.value = isNaN(v) ? 0 : Math.max(0, Math.min(23, v))
                                                root.commitReminderTime()
                                            }
                                        }
                                        function commitHours() {
                                            var v = parseInt(text, 10)
                                            hoursSpin.value = isNaN(v) ? 0 : Math.max(0, Math.min(23, v))
                                            root.commitReminderTime()
                                        }
                                        onEditingFinished: commitHours()
                                        Keys.onReturnPressed: function(ev) {
                                            commitHours()
                                            minutesInput.forceActiveFocus()
                                            ev.accepted = true
                                        }
                                        Keys.onEnterPressed: function(ev) {
                                            commitHours()
                                            minutesInput.forceActiveFocus()
                                            ev.accepted = true
                                        }
                                        Keys.onEscapePressed: function(ev) {
                                            commitHours()
                                            focus = false
                                            ev.accepted = true
                                        }
                                        Keys.onUpPressed: {
                                            if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                            hoursSpin.increase()
                                            root.commitReminderTime()
                                        }
                                        Keys.onDownPressed: {
                                            if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                            hoursSpin.decrease()
                                            root.commitReminderTime()
                                        }
                                    }

                                    WheelHandler {
                                        onWheel: function(ev) {
                                            if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                            if (ev.angleDelta.y > 0) hoursSpin.increase()
                                            else if (ev.angleDelta.y < 0) hoursSpin.decrease()
                                            root.commitReminderTime()
                                        }
                                    }
                                }

                                Text {
                                    text: ":"
                                    font.family: Theme.fontSans
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    color: Theme.textSecondary
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                // Minutes field
                                Item {
                                    width: 42; height: 28

                                    TextInput {
                                        id: minutesInput
                                        anchors.fill: parent
                                        text: root.pad2(minutesSpin.value)
                                        font.family: Theme.fontSans
                                        font.pixelSize: 13
                                        font.weight: Font.Medium
                                        color: Theme.textPrimary
                                        selectionColor: Theme.accentWarmSoft
                                        selectedTextColor: Theme.textPrimary
                                        horizontalAlignment: TextInput.AlignHCenter
                                        verticalAlignment: TextInput.AlignVCenter
                                        validator: IntValidator { bottom: 0; top: 59 }
                                        inputMethodHints: Qt.ImhDigitsOnly
                                        maximumLength: 2
                                        selectByMouse: true

                                        onActiveFocusChanged: {
                                            if (activeFocus) {
                                                if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                                selectAll()
                                            } else {
                                                var v = parseInt(text, 10)
                                                minutesSpin.value = isNaN(v) ? 0 : Math.max(0, Math.min(59, v))
                                                root.commitReminderTime()
                                            }
                                        }
                                        function commitMinutes() {
                                            var v = parseInt(text, 10)
                                            minutesSpin.value = isNaN(v) ? 0 : Math.max(0, Math.min(59, v))
                                            root.commitReminderTime()
                                        }
                                        onEditingFinished: commitMinutes()
                                        Keys.onReturnPressed: function(ev) {
                                            commitMinutes()
                                            focus = false
                                            ev.accepted = true
                                        }
                                        Keys.onEnterPressed: function(ev) {
                                            commitMinutes()
                                            focus = false
                                            ev.accepted = true
                                        }
                                        Keys.onEscapePressed: function(ev) {
                                            commitMinutes()
                                            focus = false
                                            ev.accepted = true
                                        }
                                        Keys.onUpPressed: {
                                            if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                            minutesSpin.increase()
                                            root.commitReminderTime()
                                        }
                                        Keys.onDownPressed: {
                                            if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                            minutesSpin.decrease()
                                            root.commitReminderTime()
                                        }
                                    }

                                    WheelHandler {
                                        onWheel: function(ev) {
                                            if (!diaryController.reminderEnabled) diaryController.reminderEnabled = true
                                            if (ev.angleDelta.y > 0) minutesSpin.increase()
                                            else if (ev.angleDelta.y < 0) minutesSpin.decrease()
                                            root.commitReminderTime()
                                        }
                                    }
                                }
                            }
                        }

                        ScribbleToggle {
                            checked: diaryController.reminderEnabled
                            onToggled: function(val) { diaryController.reminderEnabled = val }
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDivider }

                // Section 3: All 11 Shortcuts (Navigation + Formatting)
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "Горячие клавиши"
                            font.family: Theme.fontSans
                            font.pixelSize: 14
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                            Layout.fillWidth: true
                        }
                        Text {
                            text: "Сбросить по умолчанию"
                            font.family: Theme.fontSans
                            font.pixelSize: 12
                            font.weight: Font.Medium
                            color: Theme.accentWarm
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    root.capturingAction = ""
                                    diaryController.resetShortcutsToDefault()
                                }
                            }
                        }
                    }

                    // Conflict Error Banner
                    StatusBanner {
                        Layout.fillWidth: true
                        message: root.conflictMessage
                        isError: true
                    }

                    Repeater {
                        model: root.shortcutEntries

                        delegate: RowLayout {
                            Layout.fillWidth: true
                            height: 32

                            readonly property bool hasConflict: root.settingsRevision >= 0 && diaryController.isShortcutConflicting(modelData.seq)
                            readonly property bool isModified: modelData.seq.toLowerCase() !== modelData.defSeq.toLowerCase()

                            Text {
                                text: modelData.label
                                font.family: Theme.fontSans
                                font.pixelSize: 13
                                color: parent.hasConflict ? Theme.dangerText : Theme.textBody
                                Layout.fillWidth: true
                            }

                            // Individual inline reset icon (visible only when shortcut differs from default)
                            Item {
                                visible: parent.isModified
                                width: 26
                                height: 26

                                Rectangle {
                                    anchors.fill: parent
                                    radius: 6
                                    color: resetOneMa.containsMouse ? Theme.bgSubtle : Theme.bgSubtleTransparent
                                    Behavior on color { ColorAnimation { duration: 110 } }
                                }

                                SvgIcon {
                                    anchors.centerIn: parent
                                    name: "rotate-ccw"
                                    size: 13
                                    color: resetOneMa.containsMouse ? Theme.textPrimary : Theme.textMuted
                                }

                                MouseArea {
                                    id: resetOneMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        if (root.capturingAction === modelData.key) {
                                            root.capturingAction = ""
                                        }
                                        root.applyShortcut(modelData.key, modelData.defSeq)
                                    }
                                }

                                ScribbleTooltip {
                                    text: "Сбросить"
                                    shortcutText: Theme.formatShortcut(modelData.defSeq)
                                    arrowSide: "bottom"
                                    shown: resetOneMa.containsMouse
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    anchors.bottom: parent.top
                                    anchors.bottomMargin: 6
                                }
                            }

                            Rectangle {
                                id: keycapBox
                                readonly property bool isCapturing: root.capturingAction === modelData.key
                                readonly property bool isConflicting: parent.hasConflict
                                implicitHeight: 28
                                implicitWidth: Math.max(96, keycapText.implicitWidth + 20)
                                radius: 8
                                color: {
                                    if (isCapturing) return Theme.accentWarmSoft
                                    if (isConflicting) return Theme.dangerBg
                                    return Theme.bgSidebar
                                }
                                border.width: (isCapturing || isConflicting) ? 1.5 : 1
                                border.color: {
                                    if (isCapturing) return Theme.accentWarm
                                    if (isConflicting) return Theme.dangerSoft
                                    return Theme.borderSubtle
                                }

                                Text {
                                    id: keycapText
                                    anchors.centerIn: parent
                                    text: keycapBox.isCapturing ? "Нажмите..." : Theme.formatShortcut(modelData.seq)
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                    color: {
                                        if (keycapBox.isCapturing) return Theme.accentWarm
                                        if (keycapBox.isConflicting) return Theme.dangerText
                                        return Theme.textPrimary
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        if (keycapBox.isCapturing) {
                                            root.capturingAction = ""
                                        } else {
                                            root.capturingAction = modelData.key
                                            keyCaptureTarget.forceActiveFocus()
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDivider }

                // Section 4: Data Transfer
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Text {
                        text: "Перенос данных"
                        font.family: Theme.fontSans
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    ScribbleButton {
                        variant: "secondary"
                        text: "Экспорт / Импорт"
                        iconName: "download"
                        onClicked: root.attemptClose(true)
                    }
                }
            }
        }
    }
}
