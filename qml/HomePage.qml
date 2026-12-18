// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import SingeeIcheTV

FocusScope {
    id: page

    required property AuthController auth
    property bool active: false
    property string topicId: ""   // a section of rows (live, sports, ...) instead of the home feed
    property string emptyText: Loc.t("Нажмите Enter, чтобы загрузить")

    signal playRequested(string videoId, var queue)
    signal navRequested()
    signal backRequested() // Back pressed in the content: the main window decides (leave the app or go up)
    signal channelRequested(string videoId)
    signal sidebarRequested()

    // True while a row below the first one is selected: the header makes room for the rows then.
    readonly property bool compact: rows.activeFocus && rows.currentIndex >= 1
    function focusContent() { rows.forceActiveFocus() }
    function reload() { feed.load() } // works signed out too: the sections are public, only the recommendations are personal

    // The home feed is personal; signed out, a page that names a public section shows that instead.
    property string signedOutTopicId: ""
    readonly property string feedTopicId: page.topicId.length === 0 && !page.auth.signedIn ? page.signedOutTopicId : page.topicId

    FeedController {
        id: feed
        kind: page.feedTopicId === "kids" ? FeedController.Kids : page.feedTopicId.length > 0 ? FeedController.Topic : FeedController.Home
        topicId: page.feedTopicId
        auth: page.auth
    }

    Connections {
        target: page.auth
        function onAccountSwitched() { feed.clear(); if (page.active) feed.load() }
        function onStateChanged() { if (page.auth.signedIn && page.active) { feed.clear(); feed.load() } }
    }
    // Deferred: a page that is active from the start would otherwise load before the feed has its account.
    onActiveChanged: if (active) Qt.callLater(() => { if (rows.count === 0 && !feed.busy) reload() })
    Component.onCompleted: if (active) Qt.callLater(() => { if (rows.count === 0 && !feed.busy) reload() })

    Text {
        anchors.centerIn: parent
        visible: rows.count === 0
        color: feed.signInRequired || feed.error.length > 0 ? "#ff6b6b" : "#888888"
        font.pixelSize: 22
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        width: parent.width * 0.7
        text: feed.busy ? Loc.t("Загрузка…")
            : feed.signInRequired ? Loc.t("Войдите во вкладке «Аккаунт», чтобы видеть рекомендации")
            : feed.error.length > 0 ? feed.error
            : page.feedTopicId.length > 0 ? page.emptyText
            : Loc.t("Нажмите Enter, чтобы загрузить")
    }

    ListView {
        id: rows
        anchors { fill: parent; topMargin: 8; bottomMargin: 8 }
        clip: true
        model: feed.shelves
        spacing: 4
        keyNavigationEnabled: true
        highlightMoveDuration: 120
        preferredHighlightBegin: 0
        preferredHighlightEnd: 360
        highlightRangeMode: ListView.StrictlyEnforceRange

        Keys.onUpPressed: (event) => {
            if (currentIndex <= 0) page.navRequested()
            else event.accepted = false
        }
        onCurrentIndexChanged: if (feed.hasMore && currentIndex >= count - 3) feed.loadMore()
        Keys.onLeftPressed: page.sidebarRequested()
        Keys.onEscapePressed: page.backRequested()
        Keys.onBackPressed: page.backRequested()
        Keys.onReturnPressed: if (count === 0) page.reload()

        delegate: FocusScope {
            id: rowScope
            required property int index
            required property string title
            required property QtObject items
            width: rows.width
            height: 372 // SmartTube's row pitch
            focus: ListView.isCurrentItem

            Text {
                id: rowTitle
                text: rowScope.title
                color: "#8a8a8a"
                font.pixelSize: 24
                height: 40
                x: 8
            }

            ListView {
                id: rowList
                anchors { top: rowTitle.bottom; topMargin: 0; left: parent.left; right: parent.right }
                height: 332 // room around the 292 px cards for the selected one, which grows
                orientation: ListView.Horizontal
                clip: true
                model: rowScope.items
                focus: true
                keyNavigationEnabled: true
                highlightMoveDuration: 80
                highlight: Item {}
                // The selected card stays about third from the left, as in SmartTube; earlier ones slide out.
                preferredHighlightBegin: 296 * 1.6
                preferredHighlightEnd: 296 * 2.6
                highlightRangeMode: ListView.ApplyRange
                onCurrentIndexChanged: if (currentIndex >= count - 6) feed.loadMoreInRow(rowScope.index)
                Keys.onLeftPressed: (event) => {
                    if (currentIndex === 0) page.sidebarRequested()
                    else event.accepted = false
                }

                Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Menu || event.key === Qt.Key_C) { page.channelRequested(rowScope.items.videoIdAt(currentIndex)); event.accepted = true }
        }
                Keys.onReturnPressed: page.playRequested(rowScope.items.videoIdAt(currentIndex), rowScope.items)
                Keys.onEnterPressed: page.playRequested(rowScope.items.videoIdAt(currentIndex), rowScope.items)
                // Up/Down are handled by the outer list; make sure they are not swallowed here.
                Keys.onUpPressed: (event) => event.accepted = false
                Keys.onDownPressed: (event) => event.accepted = false

                delegate: VideoCard {
                    shortStyle: true
                    width: isShort ? 190 : 296
                    y: 16
                    height: 292
                    onActivated: (index, videoId) => { rowList.currentIndex = index; page.playRequested(videoId, rowScope.items) }
                }
            }
        }
    }
}
