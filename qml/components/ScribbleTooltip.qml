import QtQuick
import PersonalDiary

Item {
    id: root
    property string text: ""
    property string shortcutText: ""
    property bool shown: false
    property string arrowSide: "top" // "top" (tooltip below trigger) or "bottom" (tooltip above trigger)

    property bool _delayedVisible: false

    onShownChanged: {
        if (shown) {
            showTimer.restart()
        } else {
            showTimer.stop()
            _delayedVisible = false
        }
    }

    Timer {
        id: showTimer
        interval: 380
        onTriggered: root._delayedVisible = true
    }

    implicitWidth: bubble.implicitWidth
    implicitHeight: bubble.implicitHeight + 5
    z: 999
    visible: opacity > 0.01
    opacity: _delayedVisible ? 1.0 : 0.0
    Behavior on opacity { NumberAnimation { duration: 130; easing.type: Easing.OutCubic } }

    // Arrow pointing up (top)
    Canvas {
        visible: root.arrowSide === "top"
        width: 10
        height: 5
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            ctx.fillStyle = Theme.textPrimary
            ctx.beginPath()
            ctx.moveTo(0, 5)
            ctx.lineTo(5, 0)
            ctx.lineTo(10, 5)
            ctx.closePath()
            ctx.fill()
        }
    }

    Rectangle {
        id: bubble
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.arrowSide === "top" ? 5 : 0
        radius: 8
        color: Theme.textPrimary
        implicitWidth: row.implicitWidth + 20
        implicitHeight: row.implicitHeight + 12

        Row {
            id: row
            anchors.centerIn: parent
            spacing: 7

            Text {
                text: root.text
                font.family: Theme.fontSans
                font.pixelSize: 11
                font.weight: Font.Medium
                color: Theme.bgPaper
                anchors.verticalCenter: parent.verticalCenter
            }

            Rectangle {
                visible: root.shortcutText !== ""
                radius: 5
                color: Theme.textBodyEditor
                implicitWidth: scLabel.implicitWidth + 10
                implicitHeight: 18
                anchors.verticalCenter: parent.verticalCenter

                Text {
                    id: scLabel
                    anchors.centerIn: parent
                    text: root.shortcutText
                    font.family: Theme.fontSans
                    font.pixelSize: 10
                    font.weight: Font.Medium
                    color: Theme.bgPaper
                }
            }
        }
    }

    // Arrow pointing down (bottom)
    Canvas {
        visible: root.arrowSide === "bottom"
        width: 10
        height: 5
        anchors.horizontalCenter: parent.horizontalCenter
        y: bubble.height
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            ctx.fillStyle = Theme.textPrimary
            ctx.beginPath()
            ctx.moveTo(0, 0)
            ctx.lineTo(5, 5)
            ctx.lineTo(10, 0)
            ctx.closePath()
            ctx.fill()
        }
    }
}
