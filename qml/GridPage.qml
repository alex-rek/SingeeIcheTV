// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import SingeeIcheTV

FocusScope {
    id: page

    required property AuthController auth
    property bool active: false
    property int kind: FeedController.Subscriptions
    property string emptyText: Loc.t("Нет видео")
    property string signInText: Loc.t("Войдите во вкладке «Аккаунт», чтобы увидеть этот раздел")
    readonly property bool inPlaylist: feed.browseId.length > 0 && fixedBrowseId.length === 0
    // A page that shows one channel (browse id UC...) and hands control back with closeRequested().
    property string fixedBrowseId: ""

    signal playRequested(string videoId, var queue)
    signal navRequested()
    signal backRequested() // Back pressed in the content: the main window decides (leave the app or go up)
    signal closeRequested()
    signal channelRequested(string videoId)
    signal sidebarRequested()

    function focusContent() { grid.forceActiveFocus() }
    function reload() { if (auth.signedIn) feed.load() }
    function openBrowse(id) {
        fixedBrowseId = id
        feed.clear()
        feed.browseId = id
        if (auth.signedIn) feed.load()
    }

    // A video plays; a playlist tile opens the playlist inside this page.
    function activate(index) {
        const list = feed.grid.playlistAt(index)
        if (list.length > 0) {
            feed.browseId = list
            feed.load()
        } else {
            page.playRequested(feed.grid.videoIdAt(index), feed.grid)
        }
    }
    function closePlaylist() {
        feed.browseId = ""
        feed.load()
    }

    readonly property bool hasHeader: fixedBrowseId.length > 0 && !!feed.channelInfo.title

    FeedController {
        id: feed
        kind: page.kind
        auth: page.auth
    }

    Connections {
        target: page.auth
        function onAccountSwitched() { feed.clear(); if (page.auth.signedIn && page.active) feed.load() }
        function onStateChanged() { if (page.auth.signedIn && page.active) feed.load() }
    }
    // Deferred: a page that is active from the start would otherwise load before the feed has its account.
    onActiveChanged: if (active) Qt.callLater(() => { if (grid.count === 0 && !feed.busy) reload() })
    Component.onCompleted: if (active) Qt.callLater(() => { if (grid.count === 0 && !feed.busy) reload() })

    Text {
        anchors.centerIn: parent
        visible: grid.count === 0
        color: feed.signInRequired || feed.error.length > 0 ? "#ff6b6b" : "#888888"
        font.pixelSize: 22
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        width: parent.width * 0.7
        text: feed.busy ? Loc.t("Загрузка…")
            : feed.signInRequired || !page.auth.signedIn ? page.signInText
            : feed.error.length > 0 ? feed.error
            : page.emptyText
    }

    // Channel header: photo, name, subscriber count and the subscribe button.
    FocusScope {
        id: chHeader
        visible: page.hasHeader
        anchors { top: parent.top; left: parent.left; right: parent.right }
        height: visible ? 120 : 0

        Avatar {
            id: chAvatar
            anchors { left: parent.left; leftMargin: 8; verticalCenter: parent.verticalCenter }
            width: 88; height: 88
            source: feed.channelInfo.avatar || ""
        }
        Column {
            anchors { left: chAvatar.right; leftMargin: 24; right: subBtn.left; rightMargin: 24; verticalCenter: parent.verticalCenter }
            spacing: 6
            Text { width: parent.width; elide: Text.ElideRight; color: "white"; font.pixelSize: 34; font.bold: true; text: feed.channelInfo.title || "" }
            Text { width: parent.width; elide: Text.ElideRight; color: "#aaaaaa"; font.pixelSize: 20; text: feed.channelInfo.subtitle || "" }
        }
        Rectangle {
            id: subBtn
            visible: !!feed.channelInfo.canSubscribe && page.auth.signedIn
            anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
            width: Math.max(220, subText.implicitWidth + 48); height: 56; radius: 28
            property bool on: !!feed.channelInfo.subscribed
            focus: true
            activeFocusOnTab: true
            color: activeFocus ? (on ? "#666666" : "#ff3d3d") : (on ? "#3a3a3a" : "#c4302b")
            border.width: activeFocus ? 3 : 0
            border.color: "white"
            Text {
                id: subText
                anchors.centerIn: parent
                color: "white"; font.pixelSize: 22; font.bold: true
                text: subBtn.on ? Loc.t("Вы подписаны") : Loc.t("Подписаться")
            }
            function toggle() { feed.setSubscribed(!subBtn.on) }
            Keys.onReturnPressed: toggle()
            Keys.onEnterPressed: toggle()
            Keys.onDownPressed: grid.forceActiveFocus()
            Keys.onEscapePressed: page.closeRequested()
            Keys.onBackPressed: page.closeRequested()
            Keys.onLeftPressed: page.sidebarRequested()
            TapHandler { onTapped: subBtn.toggle() }
        }
    }

    GridView {
        id: grid
        anchors { fill: parent; topMargin: 8 + chHeader.height }
        clip: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / (290 * CardStyle.gridScale))))
        cellHeight: (cellWidth - 16) * 9 / 16 + 120
        model: feed.grid
        keyNavigationEnabled: true
        highlightMoveDuration: 80
        // A fresh model leaves nothing selected; select the first card so Enter works at once.
        onCountChanged: if (count > 0 && currentIndex < 0) currentIndex = 0

        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Menu || event.key === Qt.Key_C) { page.channelRequested(feed.grid.videoIdAt(currentIndex)); event.accepted = true }
        }
        Keys.onReturnPressed: page.activate(currentIndex)
        Keys.onEnterPressed: page.activate(currentIndex)
        Keys.onUpPressed: (event) => {
            if (currentIndex < Math.floor(width / cellWidth)) {
                if (page.fixedBrowseId.length === 0) page.navRequested()
                else if (subBtn.visible) subBtn.forceActiveFocus()
                else event.accepted = false
            }
            else event.accepted = false
        }
        Keys.onEscapePressed: { if (page.fixedBrowseId.length > 0) page.closeRequested(); else if (page.inPlaylist) page.closePlaylist(); else page.backRequested() }
        Keys.onBackPressed: { if (page.fixedBrowseId.length > 0) page.closeRequested(); else if (page.inPlaylist) page.closePlaylist(); else page.backRequested() }
        // Page in more subscriptions when the selection nears the end.
        onCurrentIndexChanged: if (feed.hasMore && currentIndex >= count - 12) feed.loadMore()

        highlight: Item {}
        Keys.onLeftPressed: (event) => {
            if (currentIndex % Math.max(1, Math.floor(width / cellWidth)) === 0) page.sidebarRequested()
            else event.accepted = false
        }

        delegate: VideoCard {
            width: grid.cellWidth
            height: grid.cellHeight
            onActivated: (index, videoId) => { grid.currentIndex = index; page.activate(index) }
        }
    }
}
