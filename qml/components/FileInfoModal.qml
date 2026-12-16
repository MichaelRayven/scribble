import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PersonalDiary

Popup {
    id: root
    modal: true
    anchors.centerIn: Overlay.overlay
    width: 460
    padding: 24
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property string entryTitle: "Новая заметка"
    property bool isUnsaved: false
    property string createdAtText: ""
    property string updatedAtText: ""
    property int wordCount: 0
    property int charCount: 0
    property string moodName: ""
    property string moodColor: ""
    property var tags: []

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

    contentItem: ColumnLayout {
        spacing: 16

        // Header
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            SvgIcon {
                name: "info"
                size: 18
                color: Theme.textSecondary
            }

            Text {
                text: "О файле"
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

        // Metadata rows
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 16
            rowSpacing: 12

            Text { text: "Название"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
            Text {
                text: root.entryTitle !== "" ? root.entryTitle : "Новая заметка"
                font.family: Theme.fontSans; font.pixelSize: 13; font.weight: Font.Medium; color: Theme.textPrimary
                Layout.fillWidth: true; elide: Text.ElideRight
            }

            Text { text: "Статус"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
            Row {
                spacing: 6
                Rectangle {
                    width: 7; height: 7; radius: 4
                    color: root.isUnsaved ? Theme.accentWarm : Theme.moodGreat
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: root.isUnsaved ? "Не сохранено" : "Сохранено локально"
                    font.family: Theme.fontSans; font.pixelSize: 12; font.weight: Font.Medium
                    color: root.isUnsaved ? Theme.accentWarm : Theme.statusSuccessText
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            Text { text: "Создано"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
            Text { text: root.createdAtText; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textBody }

            Text { text: "Изменено"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
            Text { text: root.updatedAtText !== "" ? root.updatedAtText : root.createdAtText; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textBody }

            Text { text: "Объём"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
            Text {
                text: root.wordCount + " " + Theme.wordsWord(root.wordCount) + " · " + root.charCount + " симв."
                font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textBody
            }

            Text { text: "Настроение"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
            Item {
                Layout.fillWidth: true
                implicitHeight: 25
                MoodBadge {
                    visible: root.moodName !== ""
                    variant: "tinted"
                    moodName: root.moodName
                    moodColor: root.moodColor
                }
                Text {
                    visible: root.moodName === ""
                    text: "Не указано"
                    font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            Text { text: "Теги"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted; Layout.alignment: Qt.AlignTop }
            Item {
                Layout.fillWidth: true
                implicitHeight: tagsFlow.implicitHeight > 0 ? tagsFlow.implicitHeight : 20
                Flow {
                    id: tagsFlow
                    width: parent.width
                    spacing: 6
                    visible: root.tags && root.tags.length > 0
                    Repeater {
                        model: root.tags
                        delegate: TagChip {
                            variant: "card"
                            text: typeof modelData === "string" ? modelData : modelData.name
                            clickable: false
                        }
                    }
                }
                Text {
                    visible: !root.tags || root.tags.length === 0
                    text: "Нет тегов"
                    font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted
                }
            }

            Text { text: "Расположение"; font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textMuted }
            Text {
                text: "Локально · SQLite (personal_diary.sqlite)"
                font.family: Theme.fontSans; font.pixelSize: 12; color: Theme.textSecondary
                Layout.fillWidth: true; elide: Text.ElideMiddle
            }
        }
    }
}
