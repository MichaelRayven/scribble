import QtQuick
import PersonalDiary

Rectangle {
    id: root

    // Variants: "primary", "primaryCompact", "secondary", "subtle", "dashedPill", "ghost", "icon", "dangerSoft"
    property string variant: "primary"
    property string text: ""
    property string iconName: ""
    property int iconSize: 15
    property bool enabled: true
    property bool active: false

    signal clicked()

    readonly property bool hovered: mouseArea.containsMouse && root.enabled
    readonly property bool pressed: mouseArea.pressed && root.enabled

    implicitHeight: {
        if (variant === "primary") return 34
        if (variant === "primaryCompact") return 27
        if (variant === "secondary") return 36
        if (variant === "subtle") return 30
        if (variant === "dashedPill") return 27
        if (variant === "ghost") return 32
        if (variant === "icon") return 32
        if (variant === "dangerSoft") return 36
        return 34
    }

    implicitWidth: {
        if (variant === "icon") return 32
        var padH = (variant === "primary") ? 18
                 : (variant === "primaryCompact" || variant === "dashedPill") ? 12
                 : (variant === "secondary" || variant === "dangerSoft") ? 16
                 : 10
        return contentRow.implicitWidth + padH * 2
    }

    radius: {
        if (variant === "dashedPill") return height / 2
        if (variant === "primary" || variant === "secondary" || variant === "dangerSoft") return 10
        return 8
    }

    opacity: enabled ? 1.0 : 0.45

    color: {
        if (variant === "primary" || variant === "primaryCompact") {
            return pressed || hovered ? Theme.accentWarmHover : Theme.accentWarm
        }
        if (variant === "secondary") {
            return hovered ? Theme.bgSubtle : Theme.bgSidebar
        }
        if (variant === "subtle") {
            return hovered ? Theme.bgSidebar : Theme.bgSubtle
        }
        if (variant === "dashedPill") {
            return hovered ? Theme.bgSubtle : Theme.bgSubtleTransparent
        }
        if (variant === "dangerSoft") {
            return hovered ? "#F8DFDA" : Theme.dangerBg
        }
        if (variant === "ghost" || variant === "icon") {
            return (hovered || active) ? Theme.bgSubtle : Theme.bgSubtleTransparent
        }
        return Theme.bgSubtleTransparent
    }

    border.width: (variant === "secondary" || variant === "subtle") ? 1 : 0
    border.color: {
        if (variant === "secondary") return hovered ? Theme.borderHover : Theme.borderStrong
        if (variant === "subtle") return hovered ? Theme.borderHover : Theme.borderSubtle
        return Theme.borderTransparent
    }

    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    // Dashed pill outline
    Canvas {
        id: dashedBorder
        anchors.fill: parent
        visible: root.variant === "dashedPill"
        onVisibleChanged: if (visible) requestPaint()
        onWidthChanged: if (visible) requestPaint()
        onHeightChanged: if (visible) requestPaint()
        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            ctx.strokeStyle = root.hovered ? Theme.borderHover : Theme.borderStrong
            ctx.lineWidth = 1
            ctx.setLineDash([3, 3])
            var r = height / 2 - 0.5
            ctx.beginPath()
            ctx.roundedRect(0.5, 0.5, width - 1, height - 1, r, r)
            ctx.stroke()
        }
    }

    Row {
        id: contentRow
        anchors.centerIn: parent
        spacing: 6

        SvgIcon {
            visible: root.iconName !== ""
            name: root.iconName
            size: root.iconSize
            anchors.verticalCenter: parent.verticalCenter
            color: {
                if (root.variant === "primary" || root.variant === "primaryCompact") return Theme.bgSurface
                if (root.variant === "dangerSoft") return Theme.dangerText
                if (root.variant === "dashedPill") return Theme.textSecondary
                if (root.variant === "icon") {
                    return (root.active || root.hovered) ? Theme.textPrimary : Theme.textSecondary
                }
                return Theme.textPrimary
            }
        }

        Text {
            visible: root.text !== ""
            text: root.text
            anchors.verticalCenter: parent.verticalCenter
            font.family: Theme.fontSans
            font.pixelSize: (root.variant === "primaryCompact" || root.variant === "dashedPill" || root.variant === "subtle") ? 12 : 13
            font.weight: (root.variant === "primary" || root.variant === "primaryCompact" || root.variant === "dangerSoft") ? Font.Medium : Font.Medium
            color: {
                if (root.variant === "primary" || root.variant === "primaryCompact") return Theme.bgSurface
                if (root.variant === "dangerSoft") return Theme.dangerText
                if (root.variant === "dashedPill") return root.hovered ? Theme.textPrimary : Theme.textSecondary
                return Theme.textPrimary
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: root.clicked()
    }
}
