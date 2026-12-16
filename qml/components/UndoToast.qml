import QtQuick
import PersonalDiary

Rectangle {
    id: root
    property string message: ""
    property string actionText: "Отменить (Ctrl+Z)"
    property bool shown: false

    signal actionClicked()

    function trigger(msg) {
        message = msg
        shown = true
        hideTimer.restart()
    }

    function dismiss() {
        hideTimer.stop()
        shown = false
    }

    Timer {
        id: hideTimer
        interval: 6000
        onTriggered: root.shown = false
    }

    visible: opacity > 0.01
    opacity: shown ? 1.0 : 0.0
    Behavior on opacity { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }

    height: 51
    width: Math.min(row.implicitWidth + 32, 520)
    radius: 12
    color: Theme.textPrimary

    Row {
        id: row
        anchors.centerIn: parent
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
}
