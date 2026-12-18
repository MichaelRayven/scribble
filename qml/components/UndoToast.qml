import QtQuick
import PersonalDiary

Rectangle {
    id: root
    property string message: ""
    property string actionText: "Отменить (Ctrl+Z)"
    property bool shown: false
    property int durationMs: 9000
    property int remainingMs: 0

    signal actionClicked()

    function trigger(msg) {
        message = msg
        remainingMs = durationMs
        shown = true
        tickTimer.restart()
    }

    function dismiss() {
        tickTimer.stop()
        shown = false
        remainingMs = 0
    }

    Timer {
        id: tickTimer
        interval: 50
        repeat: true
        running: false
        onTriggered: {
            if (!root.shown) {
                stop()
                return
            }
            if (toastHover.hovered) {
                return
            }
            root.remainingMs = Math.max(0, root.remainingMs - interval)
            if (root.remainingMs <= 0) {
                stop()
                root.shown = false
            }
        }
    }

    HoverHandler {
        id: toastHover
    }

    visible: opacity > 0.01
    opacity: shown ? 1.0 : 0.0
    Behavior on opacity { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

    height: 54
    width: Math.min(row.implicitWidth + 32, 520)
    radius: 12
    color: Theme.textPrimary

    Row {
        id: row
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: -1
        spacing: 14

        Text {
            text: root.message
            font.family: Theme.fontSans
            font.pixelSize: 13
            color: Theme.bgPaper
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            width: Math.min(implicitWidth, 300)
        }

        ScribbleButton {
            variant: "primaryCompact"
            text: root.actionText
            anchors.verticalCenter: parent.verticalCenter
            onClicked: {
                root.dismiss()
                root.actionClicked()
            }
        }
    }

    // Subtle countdown progress bar (pauses while hovered)
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.bottomMargin: 4
        height: 2.5
        radius: 1.25
        color: "#26FAF8F5"

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            radius: parent.radius
            width: root.durationMs > 0 ? parent.width * (root.remainingMs / root.durationMs) : 0
            color: toastHover.hovered ? Theme.accentWarmHover : Theme.accentWarm
        }
    }
}
