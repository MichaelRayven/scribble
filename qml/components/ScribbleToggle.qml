import QtQuick
import PersonalDiary

Rectangle {
    id: root
    property bool checked: false
    property bool enabled: true
    signal toggled(bool newValue)

    implicitWidth: 42
    implicitHeight: 24
    width: 42
    height: 24
    radius: 12
    opacity: enabled ? 1.0 : 0.45
    color: checked ? Theme.accentWarm : Theme.borderStrong
    Behavior on color { ColorAnimation { duration: 150 } }

    Rectangle {
        width: 18
        height: 18
        radius: 9
        color: Theme.bgSurface
        y: 3
        x: root.checked ? 21 : 3
        Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.enabled
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: {
            root.checked = !root.checked
            root.toggled(root.checked)
        }
    }
}
