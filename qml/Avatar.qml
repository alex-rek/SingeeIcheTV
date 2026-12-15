// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Effects

// Round account photo; a plain silhouette stands in until the photo is there (or when signed out).
Item {
    id: avatar
    property url source
    property bool signedIn: false
    width: 68
    height: 68

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: avatar.signedIn ? "#6a4b2a" : "#444444"
        visible: photo.status !== Image.Ready
        Rectangle { x: parent.width * 0.35; y: parent.height * 0.2; width: parent.width * 0.3; height: width; radius: width / 2; color: "#e8e8e8" }
        Rectangle { x: parent.width * 0.24; y: parent.height * 0.56; width: parent.width * 0.52; height: parent.height * 0.32; radius: width / 3; color: "#e8e8e8" }
    }

    Image {
        id: photo
        anchors.fill: parent
        visible: false
        source: avatar.source
        sourceSize: Qt.size(avatar.width * 2, avatar.height * 2)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        smooth: true
    }
    Rectangle {
        id: mask
        anchors.fill: parent
        radius: width / 2
        visible: false
        layer.enabled: true
    }
    MultiEffect {
        anchors.fill: parent
        source: photo
        visible: photo.status === Image.Ready
        maskEnabled: true
        maskSource: mask
    }
}
