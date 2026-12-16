import QtQuick
import PersonalDiary

Rectangle {
    id: root
    // Variants: "sidebar" (h=27), "card" (h=20), "removable" (h=25)
    property string variant: "sidebar"
    property string text: ""
    property bool selected: false
    property bool clickable: variant !== "card"

    signal clicked()
    signal removed()

    readonly property bool hovered: ma.containsMouse && clickable

    implicitHeight: variant === "sidebar" ? 27 : (variant === "removable" ? 25 : 20)
    implicitWidth: row.implicitWidth + (variant === "card" ? 14 : 20)
    radius: height / 2

    color: {
        if (selected) return Theme.accentWarmSoft
        if (variant === "sidebar") return hovered ? Theme.bgSubtle : Theme.bgPaper
        if (variant === "removable") return Theme.bgSidebar
        return Theme.bgSubtle
    }

    border.width: (variant === "sidebar" || selected) ? 1 : 0
    border.color: {
        if (selected) return Theme.accentWarm
        if (hovered) return Theme.borderHover
        return Theme.borderSubtle
    }

    Behavior on color { ColorAnimation { duration: 110 } }
    Behavior on border.color { ColorAnimation { duration: 110 } }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 5

        Text {
            text: "#" + root.text
            font.family: Theme.fontSans
            font.pixelSize: root.variant === "card" ? 11 : 12
            font.weight: root.selected ? Font.DemiBold : Font.Medium
            color: root.selected ? Theme.accentWarm : Theme.textSecondary
            elide: Text.ElideRight
            width: Math.min(implicitWidth, 160)
            anchors.verticalCenter: parent.verticalCenter
        }

        Item {
            visible: root.variant === "removable"
            width: 12
            height: 12
            anchors.verticalCenter: parent.verticalCenter

            SvgIcon {
                anchors.centerIn: parent
                name: "close"
                size: 10
                color: removeMa.containsMouse ? Theme.textPrimary : Theme.textMuted
            }

            MouseArea {
                id: removeMa
                anchors.fill: parent
                anchors.margins: -4
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.removed()
            }
        }
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        visible: root.clickable && root.variant !== "removable"
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
