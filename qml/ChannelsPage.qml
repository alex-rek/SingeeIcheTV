// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import SingeeIcheTV

// Channels, laid out like SmartTube: followed channels as a column of pills on the left,
// the videos of the selected channel (or of all of them) on the right.
FocusScope {
    id: page

    required property AuthController auth
    property bool active: false

    signal playRequested(string videoId, var queue)
    signal navRequested()
    signal backRequested() // Back pressed in the content: the main window decides (leave the app or go up)
    signal channelRequested(string videoId)
    signal sidebarRequested()

    function focusContent() { chips.forceActiveFocus() }
    function reload() { if (auth.signedIn) { chipFeed.load() } }

    FeedController { id: chipFeed; kind: FeedController.Channels; auth: page.auth }
    FeedController { id: videoFeed; kind: FeedController.Subscriptions; auth: page.auth }

    Connections {
        target: page.auth
        function onAccountSwitched() { chipFeed.clear(); videoFeed.clear(); if (page.auth.signedIn && page.active) page.reload() }
        function onStateChanged() { if (page.auth.signedIn && page.active) page.reload() }
    }
    onActiveChanged: if (active) Qt.callLater(() => { if (chips.count === 0 && !chipFeed.busy) reload() })
    Component.onCompleted: if (active) Qt.callLater(() => { if (chips.count === 0 && !chipFeed.busy) reload() })

    // Show the videos of the pill under the cursor after a short pause, so scrolling the list does not fire a request per step.
    Timer {
        id: switchTimer
        interval: 450
        onTriggered: {
            const id = chipFeed.grid.playlistAt(chips.currentIndex)
            if (id.length === 0 || id === videoFeed.browseId) return
            videoFeed.clear()
            videoFeed.browseId = id
            videoFeed.load()
        }
    }

    Text {
        anchors.centerIn: parent
        visible: chips.count === 0
        color: chipFeed.error.length > 0 ? "#ff6b6b" : "#888888"
        font.pixelSize: 22
        width: parent.width * 0.7
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: chipFeed.busy ? Loc.t("Загрузка…") : !page.auth.signedIn ? Loc.t("Войдите во вкладке «Аккаунт», чтобы увидеть свои каналы")
            : chipFeed.error.length > 0 ? chipFeed.error : Loc.t("Нет подписок")
    }

    ListView {
        id: chips
        width: 300
        anchors { top: parent.top; bottom: parent.bottom; left: parent.left; topMargin: 8 }
        clip: true
        spacing: 12
        model: chipFeed.grid
        keyNavigationEnabled: false
        highlightMoveDuration: 80
        onCountChanged: if (count > 0 && currentIndex < 0) { currentIndex = 0; switchTimer.restart() }
        onCurrentIndexChanged: switchTimer.restart()

        Keys.onUpPressed: (event) => { if (currentIndex > 0) currentIndex-- ; else page.navRequested() }
        Keys.onDownPressed: if (currentIndex < count - 1) currentIndex++
        Keys.onLeftPressed: page.sidebarRequested()
        Keys.onRightPressed: if (grid.count > 0) grid.forceActiveFocus()
        Keys.onReturnPressed: if (grid.count > 0) grid.forceActiveFocus()
        Keys.onEnterPressed: if (grid.count > 0) grid.forceActiveFocus()
        Keys.onEscapePressed: page.backRequested()
        Keys.onBackPressed: page.backRequested()

        highlight: Item {}
        delegate: Item {
            id: pill
            required property int index
            required property string title
            required property string thumbnail
            width: chips.width - 20
            height: 56
            readonly property bool current: ListView.isCurrentItem
            readonly property bool focused: current && chips.activeFocus

            Rectangle {
                anchors.fill: parent
                radius: 28
                color: pill.focused ? "white" : pill.current ? "#8a1f1c" : "#b01513"
                border.width: pill.focused ? 0 : 0
            }
            Avatar {
                id: pic
                visible: pill.thumbnail.length > 0
                anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                width: 56; height: 56
                source: pill.thumbnail
            }
            Text {
                anchors { left: pic.visible ? pic.right : parent.left; leftMargin: pic.visible ? 14 : 28; right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
                elide: Text.ElideRight
                text: pill.title
                color: pill.focused ? "black" : "white"
                font.pixelSize: 24
            }
            TapHandler { onTapped: { chips.currentIndex = pill.index; chips.forceActiveFocus() } }
        }
    }

    GridView {
        id: grid
        anchors { top: parent.top; bottom: parent.bottom; right: parent.right; left: chips.right; topMargin: 8; leftMargin: 8 }
        clip: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / (290 * CardStyle.gridScale))))
        cellHeight: (cellWidth - 16) * 9 / 16 + 120
        model: videoFeed.grid
        keyNavigationEnabled: true
        highlightMoveDuration: 80
        onCountChanged: if (count > 0 && currentIndex < 0) currentIndex = 0
        onCurrentIndexChanged: if (videoFeed.hasMore && currentIndex >= count - 12) videoFeed.loadMore()
        highlight: Item {}

        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Menu || event.key === Qt.Key_C) { page.channelRequested(videoFeed.grid.videoIdAt(currentIndex)); event.accepted = true }
        }
        Keys.onReturnPressed: page.playRequested(videoFeed.grid.videoIdAt(currentIndex), videoFeed.grid)
        Keys.onEnterPressed: page.playRequested(videoFeed.grid.videoIdAt(currentIndex), videoFeed.grid)
        Keys.onUpPressed: (event) => { if (currentIndex < Math.floor(width / cellWidth)) page.navRequested(); else event.accepted = false }
        Keys.onLeftPressed: (event) => {
            if (currentIndex % Math.max(1, Math.floor(width / cellWidth)) === 0) chips.forceActiveFocus()
            else event.accepted = false
        }
        Keys.onEscapePressed: chips.forceActiveFocus()
        Keys.onBackPressed: chips.forceActiveFocus()

        Text {
            anchors.centerIn: parent
            visible: grid.count === 0 && chips.count > 0
            color: videoFeed.error.length > 0 ? "#ff6b6b" : "#888888"
            font.pixelSize: 22
            text: videoFeed.busy ? Loc.t("Загрузка…") : videoFeed.error.length > 0 ? Loc.t(videoFeed.error) : Loc.t("Нет видео")
        }

        delegate: VideoCard {
            width: grid.cellWidth
            height: grid.cellHeight
            onActivated: (index, videoId) => { grid.currentIndex = index; page.playRequested(videoId, videoFeed.grid) }
        }
    }
}
