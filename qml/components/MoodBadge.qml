import QtQuick
import PersonalDiary

Rectangle {
    id: root
    // Variants: "neutral" (h=20, dot 7x7), "tinted" (h=25, dot 8x8)
    property string variant: "neutral"
    property string moodName: ""
    property string moodColor: ""

    visible: moodName !== ""
    implicitHeight: variant === "tinted" ? 25 : 20
    implicitWidth: row.implicitWidth + (variant === "tinted" ? 18 : 14)
    radius: height / 2
    color: variant === "tinted" ? Theme.moodSoftColor(moodName, moodColor) : Theme.bgSubtle

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 6

        Rectangle {
            width: root.variant === "tinted" ? 8 : 7
            height: width
            radius: width / 2
            color: Theme.moodDotColor(root.moodName, root.moodColor)
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            text: root.moodName
            font.family: Theme.fontSans
            font.pixelSize: root.variant === "tinted" ? 12 : 11
            font.weight: Font.Medium
            color: root.variant === "tinted" ? Theme.moodTextColor(root.moodName, root.moodColor) : Theme.textSecondary
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
