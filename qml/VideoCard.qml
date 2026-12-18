// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Effects

// One video tile, styled after SmartTube: dark rounded card, white when selected,
// and the selected title runs as a one-line marquee.
Item {
    id: card

    required property int index
    required property string videoId
    required property string title
    required property string channel
    required property string views
    required property string published
    required property string duration
    required property int progress // percent watched
    required property string thumbnail
    required property bool isShort
    required property bool isChannel // a followed channel: round avatar and name only
    property bool shortStyle: false // tall thumbnails for Shorts (home rows only)

    // True while this card is the current item of a view that owns the keyboard focus.
    readonly property bool focused: ListView.view
        ? (ListView.isCurrentItem && ListView.view.activeFocus)
        : (GridView.view ? (GridView.isCurrentItem && GridView.view.activeFocus) : false)

    signal activated(int index, string videoId)

    z: focused ? 2 : 0

    Rectangle {
        id: body
        anchors { fill: parent; margins: 8 }
        radius: CardStyle.rounded ? 14 : 0
        color: card.focused ? "#ffffff" : "#121212"
        scale: card.focused ? 1.1 : 1.0
        Behavior on scale { NumberAnimation { duration: 120 } }
        Behavior on color { ColorAnimation { duration: 120 } }

        // Thumbnail with rounded top corners.
        Item {
            id: thumb
            width: parent.width
            height: card.isShort && card.shortStyle ? width * 1.1 : width * 9 / 16
            layer.enabled: true
            layer.effect: MultiEffect {
                maskEnabled: true
                maskSource: thumbMask
            }

            Rectangle { anchors.fill: parent; color: "#272727" }
            Avatar {
                visible: card.isChannel
                anchors.centerIn: parent
                width: parent.height * 0.8; height: width
                source: card.thumbnail
            }
            Image {
                visible: !card.isChannel
                anchors.fill: parent
                // "Откуда брать миниатюры": the start, middle or end frame instead of YouTube's choice.
                source: CardStyle.thumbSource !== "default" && card.videoId.length === 11 && card.thumbnail.indexOf("ytimg.com") >= 0
                        && card.thumbnail.indexOf("/vi") >= 0
                        ? "https://i.ytimg.com/vi/" + card.videoId + "/hq" + CardStyle.thumbSource + ".jpg" : card.thumbnail
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: true
            }
        }
        Item {
            id: thumbMask
            width: thumb.width
            height: thumb.height
            visible: false
            layer.enabled: true
            Rectangle { width: parent.width; height: parent.height + 14; radius: CardStyle.rounded ? 14 : 0 }
        }

        Rectangle {
            visible: card.duration.length > 0
            anchors { right: thumb.right; bottom: thumb.bottom; margins: 6 }
            width: durText.width + 10
            height: durText.height + 4
            radius: 4
            color: "#cc000000"
            Text {
                id: durText
                anchors.centerIn: parent
                text: card.duration
                color: "white"
                font.pixelSize: 14
            }
        }

        Rectangle { // watched part of the video
            visible: card.progress > 0
            anchors { left: thumb.left; bottom: thumb.bottom }
            width: thumb.width * Math.min(100, card.progress) / 100
            height: 4
            color: "#ff0000"
        }

        Column {
            anchors { top: thumb.bottom; topMargin: 10; left: parent.left; right: parent.right; margins: 14 }
            spacing: 6

            // Title: two lines while idle, one scrolling line while selected.
            Item {
                id: titleBox
                width: parent.width
                height: 44
                clip: true

                Text {
                    visible: !card.focused || !CardStyle.scrollTitle
                    width: parent.width
                    text: card.title
                    color: card.focused ? "#222222" : "white"
                    font.pixelSize: 17
                    wrapMode: Text.Wrap
                    maximumLineCount: CardStyle.multiline ? 2 : 1
                    elide: Text.ElideRight
                }

                Text {
                    id: marquee
                    visible: card.focused && CardStyle.scrollTitle
                    y: 8
                    text: card.title
                    color: "#222222"
                    font.pixelSize: 17
                    wrapMode: Text.NoWrap
                    readonly property real overflow: Math.max(0, implicitWidth - titleBox.width + 12)

                    SequentialAnimation on x {
                        running: card.focused && marquee.overflow > 0
                        loops: Animation.Infinite
                        PauseAnimation { duration: 900 }
                        NumberAnimation {
                            from: 0
                            to: -marquee.overflow
                            duration: Math.max(1, marquee.overflow * 18) // ~55 px/s
                        }
                        PauseAnimation { duration: 700 }
                        PropertyAction { value: 0 }
                    }
                    onVisibleChanged: if (!visible) x = 0
                }
            }

            Text {
                width: parent.width
                text: card.channel + (card.views.length > 0 ? "  •  " + card.views : "")
                    + (card.published.length > 0 ? "  •  " + card.published : "")
                color: card.focused ? "#444444" : "#cccccc"
                font.pixelSize: 14
                wrapMode: Text.Wrap
                maximumLineCount: CardStyle.multiline ? 2 : 1
                elide: Text.ElideRight
            }
        }
    }

    TapHandler {
        onTapped: card.activated(card.index, card.videoId)
    }
}
