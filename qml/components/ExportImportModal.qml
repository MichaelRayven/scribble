import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PersonalDiary

Popup {
    id: root
    modal: true
    anchors.centerIn: Overlay.overlay
    width: 520
    padding: 24
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property bool skipDuplicates: true
    property string statusMessage: ""
    property bool statusIsError: false

    onOpened: {
        statusMessage = ""
        statusIsError = false
    }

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

    FileDialog {
        id: exportJsonDialog
        title: "Экспорт дневника в JSON"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["JSON резервная копия (*.json)"]
        onAccepted: {
            var ok = diaryController.exportDiaryToJson(selectedFile.toString())
            root.statusIsError = !ok
            root.statusMessage = ok
                ? ("Резервная копия JSON сохранена (" + diaryController.totalEntryCount + " " + Theme.entriesWord(diaryController.totalEntryCount) + ")")
                : "Не удалось сохранить резервную копию"
        }
    }

    FileDialog {
        id: exportMdDialog
        title: "Экспорт дневника в Markdown"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "md"
        nameFilters: ["Markdown документ (*.md)"]
        onAccepted: {
            var ok = diaryController.exportDiaryToMarkdown(selectedFile.toString())
            root.statusIsError = !ok
            root.statusMessage = ok
                ? "Дневник экспортирован в Markdown (.md)"
                : "Не удалось экспортировать в Markdown"
        }
    }

    FileDialog {
        id: importJsonDialog
        title: "Импорт дневника из JSON"
        fileMode: FileDialog.OpenFile
        nameFilters: ["JSON резервная копия (*.json)"]
        onAccepted: {
            var ok = diaryController.importDiaryFromJson(selectedFile.toString(), root.skipDuplicates)
            root.statusIsError = !ok
            root.statusMessage = ok
                ? "Импорт из JSON успешно завершён"
                : "Ошибка чтения файла резервной копии"
        }
    }

    contentItem: ColumnLayout {
        spacing: 16

        // Header
        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "Экспорт и импорт"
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
                onClicked: root.close()
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDivider }

        // Backup card (Export)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: expCol.implicitHeight + 32
            radius: 14
            color: Theme.bgSurface
            border.width: 1
            border.color: Theme.borderCard

            ColumnLayout {
                id: expCol
                anchors.fill: parent
                anchors.margins: 16
                spacing: 10

                Text {
                    text: "Резервная копия"
                    font.family: Theme.fontSans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    text: "Сохраните все записи (" + diaryController.totalEntryCount + "), теги и настроения в локальный JSON-файл или читаемый Markdown."
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    color: Theme.textSecondary
                    wrapMode: Text.WordWrap
                }

                Row {
                    spacing: 10
                    ScribbleButton {
                        variant: "primary"
                        text: "Экспорт в JSON"
                        iconName: "download"
                        onClicked: exportJsonDialog.open()
                    }
                    ScribbleButton {
                        variant: "secondary"
                        text: "Экспорт в Markdown"
                        height: 34
                        onClicked: exportMdDialog.open()
                    }
                }
            }
        }

        // Restore card (Import)
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: impCol.implicitHeight + 32
            radius: 14
            color: Theme.bgSurface
            border.width: 1
            border.color: Theme.borderCard

            ColumnLayout {
                id: impCol
                anchors.fill: parent
                anchors.margins: 16
                spacing: 10

                Text {
                    text: "Восстановление из файла"
                    font.family: Theme.fontSans
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    text: "Импортируйте ранее сохранённый JSON-файл. Недостающие теги и настроения будут созданы автоматически."
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    color: Theme.textSecondary
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: "Пропускать дубликаты заметок"
                        font.family: Theme.fontSans
                        font.pixelSize: 12
                        color: Theme.textBody
                        Layout.fillWidth: true
                    }
                    ScribbleToggle {
                        checked: root.skipDuplicates
                        onToggled: function(val) { root.skipDuplicates = val }
                    }
                }

                ScribbleButton {
                    variant: "secondary"
                    text: "Выбрать JSON-файл"
                    iconName: "upload"
                    onClicked: importJsonDialog.open()
                }
            }
        }

        // StatusBanner feedback
        StatusBanner {
            Layout.fillWidth: true
            message: root.statusMessage
            isError: root.statusIsError
        }
    }
}
