import QtQuick
import PersonalDiary

Rectangle {
    id: root
    signal formatAction(string kind)

    implicitHeight: 38
    implicitWidth: row.implicitWidth + 32
    height: 38
    radius: 19
    color: Theme.bgSurface
    border.width: 1
    border.color: Theme.borderSubtle

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 8

        // Bold
        Item {
            width: 28; height: 28
            Rectangle {
                anchors.fill: parent; radius: 7
                color: bMa.containsMouse ? Theme.bgSubtle : "transparent"
                Text {
                    anchors.centerIn: parent
                    text: "B"
                    font.family: Theme.fontSerif
                    font.pixelSize: 14
                    font.weight: Font.Bold
                    color: bMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                }
                MouseArea {
                    id: bMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: root.formatAction("bold")
                }
            }
            ScribbleTooltip {
                text: "Жирный"
                shortcutText: Theme.formatShortcut(diaryController.shortcutBold)
                arrowSide: "bottom"
                shown: bMa.containsMouse
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top
                anchors.bottomMargin: 8
            }
        }

        // Italic
        Item {
            width: 28; height: 28
            Rectangle {
                anchors.fill: parent; radius: 7
                color: iMa.containsMouse ? Theme.bgSubtle : "transparent"
                Text {
                    anchors.centerIn: parent
                    text: "I"
                    font.family: Theme.fontSerif
                    font.pixelSize: 14
                    font.italic: true
                    color: iMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                }
                MouseArea {
                    id: iMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: root.formatAction("italic")
                }
            }
            ScribbleTooltip {
                text: "Курсив"
                shortcutText: Theme.formatShortcut(diaryController.shortcutItalic)
                arrowSide: "bottom"
                shown: iMa.containsMouse
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top
                anchors.bottomMargin: 8
            }
        }

        // Heading
        Item {
            width: 28; height: 28
            Rectangle {
                anchors.fill: parent; radius: 7
                color: hMa.containsMouse ? Theme.bgSubtle : "transparent"
                Text {
                    anchors.centerIn: parent
                    text: "H"
                    font.family: Theme.fontSerif
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    color: hMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                }
                MouseArea {
                    id: hMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: root.formatAction("heading")
                }
            }
            ScribbleTooltip {
                text: "Заголовок"
                shortcutText: Theme.formatShortcut(diaryController.shortcutHeading)
                arrowSide: "bottom"
                shown: hMa.containsMouse
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top
                anchors.bottomMargin: 8
            }
        }

        Rectangle { width: 1; height: 16; color: Theme.borderDivider; anchors.verticalCenter: parent.verticalCenter }

        // Bullet list
        Item {
            width: 28; height: 28
            Rectangle {
                anchors.fill: parent; radius: 7
                color: lMa.containsMouse ? Theme.bgSubtle : "transparent"
                SvgIcon {
                    anchors.centerIn: parent; name: "list-bullet"; size: 15
                    color: lMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                }
                MouseArea {
                    id: lMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: root.formatAction("list")
                }
            }
            ScribbleTooltip {
                text: "Список"
                shortcutText: Theme.formatShortcut(diaryController.shortcutList)
                arrowSide: "bottom"
                shown: lMa.containsMouse
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top
                anchors.bottomMargin: 8
            }
        }

        // Link
        Item {
            width: 28; height: 28
            Rectangle {
                anchors.fill: parent; radius: 7
                color: lnkMa.containsMouse ? Theme.bgSubtle : "transparent"
                SvgIcon {
                    anchors.centerIn: parent; name: "link"; size: 15
                    color: lnkMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                }
                MouseArea {
                    id: lnkMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: root.formatAction("link")
                }
            }
            ScribbleTooltip {
                text: "Ссылка"
                shortcutText: Theme.formatShortcut(diaryController.shortcutLink)
                arrowSide: "bottom"
                shown: lnkMa.containsMouse
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top
                anchors.bottomMargin: 8
            }
        }

        // Quote / Image markdown
        Item {
            width: 28; height: 28
            Rectangle {
                anchors.fill: parent; radius: 7
                color: imgMa.containsMouse ? Theme.bgSubtle : "transparent"
                SvgIcon {
                    anchors.centerIn: parent; name: "image"; size: 15
                    color: imgMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                }
                MouseArea {
                    id: imgMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onClicked: root.formatAction("image")
                }
            }
            ScribbleTooltip {
                text: "Вставить изображение"
                shortcutText: Theme.formatShortcut(diaryController.shortcutImage)
                arrowSide: "bottom"
                shown: imgMa.containsMouse
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.top
                anchors.bottomMargin: 8
            }
        }
    }
}
