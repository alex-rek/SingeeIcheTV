// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import SingeeIcheTV

FocusScope {
    id: page

    property bool autoFocusResults: true
    signal playRequested(string videoId, var queue)
    signal navRequested()
    signal channelRequested(string videoId)
    signal sidebarRequested()

    function focusContent() { field.forceActiveFocus() }

    SearchController { id: search }

    TextField {
        id: field
        anchors { top: parent.top; left: parent.left; right: parent.right; leftMargin: 8; rightMargin: 8; topMargin: 8 }
        height: 52
        font.pixelSize: 22
        placeholderText: Loc.t("Поиск на YouTube")
        color: "white"
        placeholderTextColor: "#888888"
        background: Rectangle {
            radius: 8
            color: "#272727"
            border.width: field.activeFocus ? 2 : 0
            border.color: "#3ea6ff"
        }
        onAccepted: {
            search.search(text)
            if (page.autoFocusResults) grid.forceActiveFocus()
        }
        Keys.onUpPressed: page.navRequested()
        Keys.onEscapePressed: page.navRequested()
        KeyNavigation.down: grid
    }

    Text {
        anchors.centerIn: parent
        visible: grid.count === 0
        color: search.error.length > 0 ? "#ff6b6b" : "#888888"
        font.pixelSize: 22
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        width: parent.width * 0.7
        text: search.busy ? Loc.t("Поиск…") : (search.error.length > 0 ? Loc.t(search.error) : Loc.t("Введите запрос и нажмите Enter"))
    }

    GridView {
        id: grid
        anchors { top: field.bottom; topMargin: 12; left: parent.left; right: parent.right; bottom: parent.bottom }
        clip: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / (290 * CardStyle.gridScale))))
        cellHeight: (cellWidth - 16) * 9 / 16 + 120
        model: search.model
        keyNavigationEnabled: true
        highlightMoveDuration: 80
        // A fresh model leaves nothing selected; select the first card so Enter works at once.
        onCountChanged: if (count > 0 && currentIndex < 0) currentIndex = 0

        Keys.onPressed: (event) => {
            if (event.key === Qt.Key_Menu || event.key === Qt.Key_C) { page.channelRequested(search.model.videoIdAt(currentIndex)); event.accepted = true }
        }
        Keys.onReturnPressed: page.playRequested(search.model.videoIdAt(currentIndex), search.model)
        Keys.onEnterPressed: page.playRequested(search.model.videoIdAt(currentIndex), search.model)
        Keys.onUpPressed: (event) => {
            if (currentIndex < Math.floor(width / cellWidth)) field.forceActiveFocus()
            else event.accepted = false
        }
        Keys.onEscapePressed: field.forceActiveFocus()

        highlight: Item {}
        Keys.onLeftPressed: (event) => {
            if (currentIndex % Math.max(1, Math.floor(width / cellWidth)) === 0) page.sidebarRequested()
            else event.accepted = false
        }

        delegate: VideoCard {
            width: grid.cellWidth
            height: grid.cellHeight
            onActivated: (index, videoId) => { grid.currentIndex = index; page.playRequested(videoId, search.model) }
        }
    }
}
