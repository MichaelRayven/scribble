import QtQuick
import QtQuick.Controls
import PersonalDiary

Popup {
    id: root
    modal: true
    anchors.centerIn: Overlay.overlay
    width: 448
    padding: 24
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    signal discardRequested()
    signal saveRequested()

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
            text: "Несохранённые изменения"
            font.family: Theme.fontSerif
            font.pixelSize: 20
            font.weight: Font.DemiBold
            color: Theme.textPrimary
        }

        Text {
            width: parent.width
            text: "В текущей заметке есть несохранённый текст. Сохранить её перед переходом?"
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
                    root.close()
                    root.discardRequested()
                }
            }

            ScribbleButton {
                variant: "secondary"
                text: "Отмена"
                onClicked: root.close()
            }

            ScribbleButton {
                variant: "primary"
                text: "Сохранить"
                height: 36
                onClicked: {
                    root.close()
                    root.saveRequested()
                }
            }
        }
    }
}
