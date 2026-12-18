// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// The panel that slides in over the right edge of the player (SmartTube's settings, description, queue ...).
// A page is { title, items: [{ label, desc, value, check, box, id }] } or { title, text } for plain reading.
// `check` draws a radio button (a tick box when `box` is set); `desc` is an explanation under the label.
FocusScope {
    id: panel

    property bool open: false
    property var page: ({ title: "", items: [] })
    readonly property bool isText: page.text !== undefined
    readonly property bool isComments: page.comments === true
    // Comments page: the list is fed by the owner, because it grows while the panel is open.
    property var commentItems: []
    property string commentsStatus: ""
    property string commentsTotal: ""
    signal moreRequested()

    readonly property int cursorIndex: list.currentIndex
    signal chosen(var item)
    signal backRequested()

    // The list only knows its new model after the binding ran, so put the cursor on the ticked row a moment later.
    onPageChanged: Qt.callLater(() => {
        var index = 0
        const items = page.items || []
        for (var i = 0; i < items.length; ++i)
            if (items[i].check) { index = i; break }
        if (page.cursor !== undefined) index = Math.min(page.cursor, Math.max(0, items.length - 1))
        list.currentIndex = index
        list.positionViewAtIndex(index, ListView.Contain)
        flick.contentY = 0
    })

    width: Math.min(600, parent.width * 0.5)
    height: parent.height
    x: open ? parent.width - width : parent.width
    visible: x < parent.width
    Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutQuad } }

    Rectangle { anchors.fill: parent; color: "#f2141414" }
    Rectangle { anchors { left: parent.left; top: parent.top; bottom: parent.bottom } width: 1; color: "#33ffffff" }

    Text {
        id: title
        anchors { top: parent.top; topMargin: 44; left: parent.left; leftMargin: 36; right: parent.right; rightMargin: 36 }
        text: Loc.t(panel.page.title) + (panel.isComments && panel.commentsTotal ? "  (" + panel.commentsTotal + ")" : "")
        color: "white"
        font.pixelSize: 32
        font.bold: true
        elide: Text.ElideRight
    }

    ListView {
        id: list
        visible: !panel.isText && !panel.isComments
        anchors { top: title.bottom; topMargin: 24; left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 24 }
        clip: true
        focus: !panel.isText && !panel.isComments
        model: panel.page.items || []
        highlightMoveDuration: 0
        keyNavigationEnabled: true

        delegate: Rectangle {
            id: row
            required property int index
            required property var modelData
            readonly property bool current: ListView.isCurrentItem && panel.activeFocus
            // A long value ("Завершать воспроизведение после одного видео") goes under the label, like SmartTube does.
            readonly property string valueStr: row.modelData.value !== undefined ? String(row.modelData.value) : ""
            readonly property bool longValue: valueStr.length > 18
            width: list.width
            height: Math.max(68, texts.implicitHeight + 24)
            color: current ? "#33ffffff" : "transparent"

            Column {
                id: texts
                anchors { left: parent.left; leftMargin: 36; right: valueText.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
                spacing: 2
                Text {
                    width: parent.width
                    text: Loc.t(row.modelData.label)
                    color: "white"
                    font.pixelSize: 26
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
                Text {
                    visible: text.length > 0
                    width: parent.width
                    text: Loc.t(row.modelData.desc || (row.longValue ? row.valueStr : ""))
                    color: "#9a9a9a"
                    font.pixelSize: 19
                    wrapMode: Text.Wrap
                    maximumLineCount: 4
                    elide: Text.ElideRight
                }
            }
            Text {
                id: valueText
                anchors { right: parent.right; rightMargin: 36; verticalCenter: parent.verticalCenter }
                visible: row.modelData.check === undefined
                text: row.longValue ? "" : Loc.t(row.valueStr)
                color: "#aaaaaa"
                font.pixelSize: 24
            }
            // Choice lists show radio buttons like SmartTube: a ring, with a red dot in the chosen one.
            // Boxes (several may be ticked) are rounded squares, red with a tick when on.
            Rectangle {
                visible: row.modelData.check !== undefined && row.modelData.box === true
                anchors { right: parent.right; rightMargin: 36; verticalCenter: parent.verticalCenter }
                width: 32; height: 32; radius: 6
                color: row.modelData.check ? "#e53935" : "transparent"
                border { width: 3; color: row.modelData.check ? "#e53935" : "#b0b0b0" }
                Text {
                    visible: row.modelData.check === true
                    anchors.centerIn: parent
                    text: "\u2713"
                    color: "white"
                    font.pixelSize: 24
                    font.bold: true
                }
            }
            Rectangle {
                visible: row.modelData.check !== undefined && row.modelData.box !== true
                anchors { right: parent.right; rightMargin: 36; verticalCenter: parent.verticalCenter }
                width: 32; height: 32; radius: 16
                color: "transparent"
                border { width: 3; color: row.modelData.check ? "#e53935" : "#b0b0b0" }
                Rectangle {
                    visible: row.modelData.check === true
                    anchors.centerIn: parent
                    width: 16; height: 16; radius: 8
                    color: "#e53935"
                }
            }
            TapHandler { onTapped: { list.currentIndex = row.index; panel.chosen(row.modelData) } }
        }

        Keys.onReturnPressed: if (currentItem) panel.chosen(model[currentIndex])
        Keys.onEnterPressed: if (currentItem) panel.chosen(model[currentIndex])
    }

    ListView {
        id: commentList
        visible: panel.isComments
        focus: panel.isComments
        anchors { top: title.bottom; topMargin: 16; left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 16 }
        clip: true
        model: panel.commentItems
        keyNavigationEnabled: true
        highlightMoveDuration: 0
        spacing: 4
        onCurrentIndexChanged: if (panel.isComments && currentIndex >= count - 5) panel.moreRequested()

        header: Text {
            visible: panel.commentsStatus.length > 0
            height: visible ? 60 : 0
            width: commentList.width
            leftPadding: 36
            verticalAlignment: Text.AlignVCenter
            color: "#aaaaaa"
            font.pixelSize: 22
            text: Loc.t(panel.commentsStatus)
        }

        delegate: Rectangle {
            id: crow
            required property int index
            required property var modelData
            readonly property bool current: ListView.isCurrentItem && panel.activeFocus
            width: commentList.width
            height: ctext.height + chead.height + 28
            color: current ? "#33ffffff" : "transparent"

            Text {
                id: chead
                anchors { top: parent.top; topMargin: 10; left: parent.left; leftMargin: 36; right: parent.right; rightMargin: 36 }
                color: "#8ab4f8"
                font.pixelSize: 20
                font.bold: true
                elide: Text.ElideRight
                text: crow.modelData.author + (crow.modelData.published ? "  ·  " + crow.modelData.published : "")
                      + (crow.modelData.likes ? "  ·  👍 " + crow.modelData.likes : "")
            }
            Text {
                id: ctext
                anchors { top: chead.bottom; topMargin: 4; left: parent.left; leftMargin: 36; right: parent.right; rightMargin: 36 }
                color: "white"
                font.pixelSize: 22
                wrapMode: Text.Wrap
                maximumLineCount: 8
                elide: Text.ElideRight
                text: crow.modelData.text
            }
        }
    }

    Flickable {
        id: flick
        visible: panel.isText
        focus: panel.isText
        anchors { top: title.bottom; topMargin: 24; left: parent.left; leftMargin: 36; right: parent.right; rightMargin: 36; bottom: parent.bottom; bottomMargin: 24 }
        clip: true
        contentWidth: width
        contentHeight: body.implicitHeight
        Text {
            id: body
            width: flick.width
            text: Loc.t(panel.page.text || "")
            color: "#dddddd"
            wrapMode: Text.Wrap
            font.pixelSize: 22
            lineHeight: 1.15
        }
        Keys.onUpPressed: contentY = Math.max(0, contentY - 140)
        Keys.onDownPressed: contentY = Math.max(0, Math.min(contentHeight - height, contentY + 140))
    }

    Keys.onLeftPressed: panel.backRequested()
    Keys.onEscapePressed: panel.backRequested()
    Keys.onBackPressed: panel.backRequested()
    Keys.onRightPressed: (event) => event.accepted = true
}
