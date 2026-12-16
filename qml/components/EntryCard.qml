import QtQuick
import PersonalDiary

Rectangle {
    id: root
    property int entryId: 0
    property string title: ""
    property string preview: ""
    property string dateFormatted: ""
    property string timeStr: ""
    property string moodName: ""
    property string moodColor: ""
    property var tags: []

    signal openRequested(int entryId)
    signal copyRequested(int entryId)
    signal fileInfoRequested(int entryId)
    signal deleteRequested(int entryId)

    readonly property bool cardHovered: cardMa.containsMouse || moreBtn.hovered || entryMenu.opened

    implicitHeight: contentCol.implicitHeight + 32
    height: implicitHeight
    radius: 14
    color: Theme.bgSurface
    border.width: 1
    border.color: cardHovered ? Theme.borderHover : Theme.borderCard

    Behavior on border.color { ColorAnimation { duration: 120 } }

    MouseArea {
        id: cardMa
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.openRequested(root.entryId)
    }

    Column {
        id: contentCol
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        // Top row: Date + Mood + space for Hover More button
        Row {
            width: parent.width
            spacing: 8

            Text {
                text: root.dateFormatted + (root.timeStr !== "" ? " · " + root.timeStr : "")
                font.family: Theme.fontSans
                font.pixelSize: 11
                color: Theme.textMuted
                anchors.verticalCenter: parent.verticalCenter
            }

            MoodBadge {
                variant: "neutral"
                moodName: root.moodName
                moodColor: root.moodColor
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        // Title
        Text {
            width: parent.width - 36
            text: root.title
            font.family: Theme.fontSerif
            font.pixelSize: 16
            font.weight: Font.DemiBold
            color: Theme.textPrimary
            elide: Text.ElideRight
        }

        // Preview body
        Text {
            visible: root.preview !== ""
            width: parent.width
            text: root.preview
            font.family: Theme.fontSans
            font.pixelSize: 13
            lineHeight: 20
            lineHeightMode: Text.FixedHeight
            color: Theme.textBody
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }

        // Tags row
        Flow {
            visible: root.tags && root.tags.length > 0
            width: parent.width
            spacing: 6

            Repeater {
                model: root.tags
                delegate: TagChip {
                    variant: "card"
                    text: modelData.name
                    clickable: false
                }
            }
        }
    }

    // Single hover action button `⋯` in top-right (no edit pencil per spec!)
    ScribbleButton {
        id: moreBtn
        variant: "icon"
        iconName: "more-horizontal"
        iconSize: 15
        width: 28
        height: 28
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 12
        anchors.rightMargin: 12
        opacity: root.cardHovered ? 1.0 : 0.0
        visible: opacity > 0.01
        Behavior on opacity { NumberAnimation { duration: 120 } }
        onClicked: entryMenu.opened ? entryMenu.close() : entryMenu.open()

        EntryMenu {
            id: entryMenu
            x: moreBtn.width - width
            y: moreBtn.height + 4
            onCopyRequested: root.copyRequested(root.entryId)
            onFileInfoRequested: root.fileInfoRequested(root.entryId)
            onDeleteRequested: root.deleteRequested(root.entryId)
        }
    }
}
