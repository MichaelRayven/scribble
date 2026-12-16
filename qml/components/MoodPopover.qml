import QtQuick
import QtQuick.Controls
import PersonalDiary

Popup {
    id: root
    property int selectedMoodId: 0
    property var moodModel: diaryController.moodTagsModel
    signal moodChosen(int moodId, string moodName, string moodColor)

    width: 210
    padding: 6
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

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

        Repeater {
            model: root.moodModel
            delegate: Rectangle {
                width: root.width - 12
                height: 32
                radius: 8
                color: itemMa.containsMouse ? Theme.bgSubtle : "transparent"

                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    spacing: 10

                    Rectangle {
                        width: 10
                        height: 10
                        radius: 5
                        color: Theme.moodDotColor(model.tagName, model.tagColor)
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: model.tagName
                        font.family: Theme.fontSans
                        font.pixelSize: 12
                        font.weight: root.selectedMoodId === model.tagId ? Font.DemiBold : Font.Medium
                        color: Theme.textPrimary
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                SvgIcon {
                    visible: root.selectedMoodId === model.tagId
                    name: "check"
                    size: 13
                    color: Theme.accentWarm
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                }

                MouseArea {
                    id: itemMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.moodChosen(model.tagId, model.tagName, model.tagColor)
                        root.close()
                    }
                }
            }
        }

        Rectangle {
            width: root.width - 12
            height: 1
            color: Theme.borderDivider
        }

        Rectangle {
            width: root.width - 12
            height: 32
            radius: 8
            color: clearMa.containsMouse ? Theme.bgSubtle : "transparent"

            Text {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 10
                text: "Без настроения"
                font.family: Theme.fontSans
                font.pixelSize: 12
                font.weight: root.selectedMoodId === 0 ? Font.DemiBold : Font.Normal
                color: Theme.textSecondary
            }

            SvgIcon {
                visible: root.selectedMoodId === 0
                name: "check"
                size: 13
                color: Theme.accentWarm
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: parent.right
                anchors.rightMargin: 10
            }

            MouseArea {
                id: clearMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    root.moodChosen(0, "", "")
                    root.close()
                }
            }
        }
    }
}
