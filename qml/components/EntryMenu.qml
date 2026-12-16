import QtQuick
import QtQuick.Controls
import PersonalDiary

Popup {
    id: root
    property bool canDelete: true
    property bool canShowFileInfo: true

    signal copyRequested()
    signal fileInfoRequested()
    signal deleteRequested()

    width: 216
    padding: 6
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; duration: 140; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; duration: 100 }
    }

    background: Rectangle {
        radius: 12
        color: Theme.bgSurface
        border.width: 1
        border.color: Theme.borderSubtle
    }

    contentItem: Column {
        spacing: 2

        // Copy text
        Rectangle {
            width: root.width - 12
            height: 34
            radius: 8
            color: copyMa.containsMouse ? Theme.bgSubtle : "transparent"

            Row {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 10
                spacing: 10

                SvgIcon {
                    name: "copy"
                    size: 14
                    color: Theme.textSecondary
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: "Копировать текст"
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    color: Theme.textPrimary
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            MouseArea {
                id: copyMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    root.close()
                    root.copyRequested()
                }
            }
        }

        // File info
        Rectangle {
            width: root.width - 12
            height: 34
            radius: 8
            opacity: root.canShowFileInfo ? 1.0 : 0.45
            color: (root.canShowFileInfo && infoMa.containsMouse) ? Theme.bgSubtle : Theme.bgSubtleTransparent

            Row {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 10
                spacing: 10

                SvgIcon {
                    name: "info"
                    size: 14
                    color: root.canShowFileInfo ? Theme.textSecondary : Theme.textDisabled
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: "О файле"
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    color: root.canShowFileInfo ? Theme.textPrimary : Theme.textDisabled
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            MouseArea {
                id: infoMa
                anchors.fill: parent
                enabled: root.canShowFileInfo
                hoverEnabled: root.canShowFileInfo
                cursorShape: root.canShowFileInfo ? Qt.PointingHandCursor : Qt.ArrowCursor
                onClicked: {
                    root.close()
                    root.fileInfoRequested()
                }
            }
        }

        Rectangle {
            visible: root.canDelete
            width: root.width - 12
            height: 1
            color: Theme.borderDivider
        }

        // Delete entry
        Rectangle {
            visible: root.canDelete
            width: root.width - 12
            height: 34
            radius: 8
            color: delMa.containsMouse ? Theme.dangerBg : "transparent"

            Row {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 10
                spacing: 10

                SvgIcon {
                    name: "trash"
                    size: 14
                    color: Theme.dangerSoft
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: "Удалить запись"
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    color: Theme.dangerText
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            MouseArea {
                id: delMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    root.close()
                    root.deleteRequested()
                }
            }
        }
    }
}
