import QtQuick
import PersonalDiary

Item {
    id: root
    property string name: ""
    property int size: 16
    property color color: Theme.textSecondary

    readonly property string colorHex: {
        var s = root.color.toString() // "#rrggbb" or "#aarrggbb"
        if (s.length === 9) return s.substring(3)
        if (s.length === 7) return s.substring(1)
        return "766e65"
    }

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    Image {
        anchors.fill: parent
        source: root.name !== "" ? ("image://icons/" + root.name + "/" + root.colorHex) : ""
        sourceSize.width: root.size * 3
        sourceSize.height: root.size * 3
        smooth: true
        mipmap: true
        cache: true
    }
}
