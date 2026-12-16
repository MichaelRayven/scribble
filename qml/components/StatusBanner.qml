import QtQuick
import PersonalDiary

Rectangle {
    id: root
    property string message: ""
    property bool isError: false
    property bool shown: message !== ""

    visible: shown
    implicitHeight: 36
    height: 36
    radius: 10
    color: isError ? Theme.dangerBg : Theme.statusSuccessBg

    Row {
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        spacing: 8

        SvgIcon {
            name: root.isError ? "info" : "check"
            size: 14
            color: root.isError ? Theme.dangerText : Theme.statusSuccessText
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            text: root.message
            font.family: Theme.fontSans
            font.pixelSize: 12
            font.weight: Font.Medium
            color: root.isError ? Theme.dangerText : Theme.statusSuccessText
            elide: Text.ElideRight
            width: parent.width - 24
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
