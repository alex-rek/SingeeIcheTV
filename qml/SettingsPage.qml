// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import SingeeIcheTV

FocusScope {
    id: page

    required property SettingsController settings

    signal navRequested()
    signal sidebarRequested()
    signal accountsRequested()

    signal groupRequested(string name)
    function focusContent() { cards.forceActiveFocus() }

    readonly property var heights: [360, 480, 720, 1080, 1440, 2160]

    function cycleHeight(step) {
        var i = heights.indexOf(settings.maxHeight)
        if (i < 0) i = 3
        settings.maxHeight = heights[(i + step + heights.length) % heights.length]
    }

    // The cards of the settings screen, like SmartTube's.
    readonly property var groups: [
        { name: "Аккаунты",     icon: "settings_account", accounts: true },
        { name: "Язык/Страна",  icon: "action_chat" },
        { name: "Общие",        icon: "icon_settings" },
        { name: "Главный экран", icon: "icon_home" },
        { name: "Плеер",        icon: "settings_hq" },
        { name: "Субтитры",     icon: "lb_ic_cc" },
        { name: "Поиск",        icon: "action_search" },
        { name: "SponsorBlock", icon: "sponsorblock" },
        { name: "DeArrow",      icon: "dearrow" },
        { name: "Бэкап и восстановление", icon: "icon_history" },
        { name: "О приложении", icon: "action_info" }
    ]
    function openGroup(g) {
        if (g.accounts) page.accountsRequested()
        else page.groupRequested(g.name)
    }

    GridView {
        id: cards
            anchors { fill: parent; topMargin: 12 }
        cellWidth: 190
        cellHeight: 212
        model: page.groups
        keyNavigationEnabled: true
        highlightMoveDuration: 0
        highlight: Item {}
        currentIndex: 0
        readonly property int perRow: Math.max(1, Math.floor(width / cellWidth))

        Keys.onUpPressed: (event) => {
            if (currentIndex < perRow) page.navRequested()
            else event.accepted = false
        }
        Keys.onLeftPressed: (event) => {
            if (currentIndex % perRow === 0) page.sidebarRequested()
            else event.accepted = false
        }
        Keys.onEscapePressed: page.sidebarRequested()
        Keys.onBackPressed: page.sidebarRequested()
        Keys.onReturnPressed: page.openGroup(page.groups[currentIndex])
        Keys.onEnterPressed: page.openGroup(page.groups[currentIndex])

        delegate: Item {
            id: card
            required property int index
            required property var modelData
            readonly property bool current: GridView.isCurrentItem && cards.activeFocus
            width: cards.cellWidth
            height: cards.cellHeight
            z: current ? 2 : 0

            Rectangle {
                id: body
                anchors.centerIn: parent
                width: 170; height: 192
                radius: 14
                color: card.current ? "#ffffff" : "#121212"
                scale: card.current ? 1.1 : 1.0
                Behavior on scale { NumberAnimation { duration: 120 } }
                Behavior on color { ColorAnimation { duration: 120 } }

                // The icons are white: on the white selected card they sit on a dark tile.
                Rectangle {
                    visible: card.current
                    anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 32 }
                    width: 94; height: 94; radius: 8
                    color: "#121212"
                }
                Image {
                    anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 32 }
                    width: 94; height: 94
                    sourceSize: Qt.size(188, 188)
                    smooth: true
                    source: ["sponsorblock", "dearrow"].includes(card.modelData.icon) ? "" : "icons/" + card.modelData.icon + ".png"
                }
                CardGlyph {
                    visible: ["sponsorblock", "dearrow"].includes(card.modelData.icon)
                    anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 32 }
                    width: 94; height: 94
                    kind: card.modelData.icon
                    fg: card.current ? "#ffffff" : "#ffffff"
                }
                Text {
                    // Long names ("Бэкап и восстановление") wrap onto a second line instead of being cut.
                    anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 12 }
                    width: parent.width - 16
                    height: 56
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignBottom
                    wrapMode: Text.Wrap
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 16
                    elide: Text.ElideRight
                    text: Loc.t(card.modelData.name)
                    color: card.current ? "#111111" : "white"
                    font.pixelSize: 22
                }
            }
            TapHandler { onTapped: { cards.currentIndex = card.index; page.openGroup(card.modelData) } }
        }
    }
}
