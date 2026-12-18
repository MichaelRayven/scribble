import QtQuick
import QtQuick.Layouts
import PersonalDiary

Rectangle {
    id: root
    property string activeScreen: "editor" // "editor", "search", "activity"
    property int activeEntryId: 0

    signal collapseRequested()
    signal navigateRequested(string screen)
    signal openEntryRequested(int entryId)
    signal settingsRequested()

    color: Theme.bgSidebar

    // Right 1px subtle border
    Rectangle {
        width: 1
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        color: Theme.borderSubtle
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        anchors.topMargin: 16
        anchors.bottomMargin: 16
        spacing: 14

        // Header: Scribble wordmark + collapse button
        RowLayout {
            Layout.fillWidth: true

            Text {
                text: "Scribble"
                font.family: Theme.fontSerif
                font.pixelSize: 20
                font.weight: Font.DemiBold
                color: Theme.textPrimary
                Layout.fillWidth: true
            }

            Item {
                implicitWidth: 32
                implicitHeight: 32

                ScribbleButton {
                    id: collapseSidebarBtn
                    variant: "icon"
                    iconName: "sidebar-toggle"
                    iconSize: 16
                    onClicked: root.collapseRequested()
                }

                ScribbleTooltip {
                    text: "Свернуть панель"
                    shortcutText: Theme.formatShortcut(diaryController.shortcutToggleSidebar)
                    arrowSide: "top"
                    shown: collapseSidebarBtn.hovered
                    anchors.right: collapseSidebarBtn.right
                    anchors.top: collapseSidebarBtn.bottom
                    anchors.topMargin: 6
                }
            }
        }

        // Morty Companion Widget (toggled in Settings)
        MortyWidget {
            visible: diaryController.companionEnabled
            Layout.fillWidth: true
        }

        // Primary 3 Navigation Tabs
        Column {
            Layout.fillWidth: true
            spacing: 4

            Repeater {
                model: [
                    { id: "editor",   label: "Новая заметка", icon: "diary",    sc: diaryController.shortcutNewNote },
                    { id: "search",   label: "Поиск",         icon: "search",   sc: diaryController.shortcutSearch },
                    { id: "activity", label: "Активность",    icon: "calendar", sc: diaryController.shortcutActivity }
                ]

                delegate: Rectangle {
                    id: navDelegate
                    readonly property bool isActive: root.activeScreen === modelData.id
                    readonly property bool isHovered: navMa.containsMouse

                    width: parent.width
                    height: 36
                    radius: 10
                    color: isActive ? Theme.bgSurface : (isHovered ? Theme.bgPaper : Theme.bgPaperTransparent)
                    border.width: isActive ? 1 : 0
                    border.color: Theme.borderCard

                    Behavior on color { ColorAnimation { duration: 110 } }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 10
                        spacing: 10

                        // Spec: active tab icon is dark charcoal (#2D2926), NOT terracotta
                        SvgIcon {
                            name: modelData.icon
                            size: 16
                            color: navDelegate.isActive ? Theme.textPrimary : Theme.textSecondary
                        }

                        Text {
                            text: modelData.label
                            font.family: Theme.fontSans
                            font.pixelSize: 13
                            font.weight: navDelegate.isActive ? Font.DemiBold : Font.Medium
                            color: navDelegate.isActive ? Theme.textPrimary : Theme.textSecondary
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }

                        Text {
                            text: Theme.formatShortcut(modelData.sc)
                            font.family: Theme.fontSans
                            font.pixelSize: 10
                            color: Theme.textMuted
                        }
                    }

                    MouseArea {
                        id: navMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.navigateRequested(modelData.id)
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Theme.borderSubtle
        }

        // Unified Recent entries list (always shown across all screens)
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            Column {
                anchors.left: parent.left
                anchors.right: parent.right
                spacing: 8

                Text {
                    text: "НЕДАВНИЕ"
                    font.family: Theme.fontSans
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.6
                    color: Theme.textMuted
                }

                Column {
                    width: parent.width
                    spacing: 2

                    Repeater {
                        model: diaryController.recentEntriesModel
                        delegate: Rectangle {
                            readonly property bool isCurrent: root.activeScreen === "editor" && root.activeEntryId === model.entryId
                            width: parent.width
                            height: 34
                            radius: 8
                            color: isCurrent ? Theme.bgPaper : (recMa.containsMouse ? Theme.bgPaper : "transparent")

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 8
                                spacing: 8

                                Rectangle {
                                    width: 6
                                    height: 6
                                    radius: 3
                                    color: model.moodName !== "" ? Theme.moodDotColor(model.moodName, model.moodColor) : Theme.borderStrong
                                }

                                Text {
                                    text: model.title
                                    font.family: Theme.fontSans
                                    font.pixelSize: 12
                                    font.weight: isCurrent ? Font.Medium : Font.Normal
                                    color: isCurrent ? Theme.textPrimary : Theme.textSecondary
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }

                            MouseArea {
                                id: recMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.openEntryRequested(model.entryId)
                            }
                        }
                    }
                }

                Text {
                    visible: diaryController.recentEntriesModel.count === 0
                    text: "Пока нет записей"
                    font.family: Theme.fontSans
                    font.pixelSize: 12
                    color: Theme.textMuted
                    leftPadding: 4
                }
            }
        }

        // Bottom: Settings button (left-aligned)
        Rectangle {
            Layout.fillWidth: true
            height: 36
            radius: 10
            color: setMa.containsMouse ? Theme.bgPaper : "transparent"

            Row {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 10
                spacing: 10

                SvgIcon {
                    name: "settings"
                    size: 16
                    color: setMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: "Настройки"
                    font.family: Theme.fontSans
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    color: setMa.containsMouse ? Theme.textPrimary : Theme.textSecondary
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            MouseArea {
                id: setMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.settingsRequested()
            }
        }
    }
}
