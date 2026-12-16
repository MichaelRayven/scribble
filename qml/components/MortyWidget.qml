import QtQuick
import PersonalDiary

Rectangle {
    id: root
    property int streakDays: diaryController.currentStreakDays
    property string companionName: diaryController.companionName

    readonly property string avatarSource: {
        if (streakDays <= 0) return "qrc:/qt/qml/PersonalDiary/resources/mascot/cat_sleepy.svg"
        if (streakDays <= 3) return "qrc:/qt/qml/PersonalDiary/resources/mascot/cat_calm.svg"
        if (streakDays <= 9) return "qrc:/qt/qml/PersonalDiary/resources/mascot/cat_happy.svg"
        return "qrc:/qt/qml/PersonalDiary/resources/mascot/cat_glowing.svg"
    }

    readonly property string statusText: {
        if (streakDays <= 0) return "Дремлет"
        if (streakDays <= 3) return "Внимательный"
        if (streakDays <= 9) return "Радостный"
        return "Вдохновлённый"
    }

    implicitHeight: 68
    height: 68
    radius: 12
    color: Theme.bgPaper
    border.width: 1
    border.color: Theme.borderSubtle

    Row {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 11

        Image {
            width: 46
            height: 46
            source: root.avatarSource
            sourceSize.width: 92
            sourceSize.height: 92
            smooth: true
            anchors.verticalCenter: parent.verticalCenter
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            width: parent.width - 57

            Row {
                width: parent.width
                spacing: 6
                Text {
                    text: root.companionName
                    font.family: Theme.fontSans
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                    elide: Text.ElideRight
                    width: Math.min(implicitWidth, Math.max(24, parent.width - streakBadge.width - 6))
                    anchors.verticalCenter: parent.verticalCenter
                }

                Rectangle {
                    id: streakBadge
                    radius: 999
                    color: root.streakDays > 0 ? Theme.accentWarmSoft : Theme.bgSubtle
                    implicitHeight: 18
                    implicitWidth: streakLbl.implicitWidth + 10
                    width: implicitWidth
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        id: streakLbl
                        anchors.centerIn: parent
                        text: root.streakDays + " " + Theme.daysWord(root.streakDays)
                        font.family: Theme.fontSans
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                        color: root.streakDays > 0 ? Theme.accentWarm : Theme.textMuted
                    }
                }
            }

            Text {
                text: root.statusText
                font.family: Theme.fontSans
                font.pixelSize: 11
                color: Theme.textSecondary
            }
        }
    }
}
