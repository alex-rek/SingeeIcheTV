// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

// Look of the video cards (Settings → Главный экран); Main.qml keeps these in step with the settings.
QtObject {
    property bool multiline: true      // titles may take two lines
    property bool rounded: true        // rounded card corners
    property bool scrollTitle: true    // the selected title runs as a marquee
    property string thumbSource: "default" // "default", "1" start, "2" middle, "3" end of the video
    property real gridScale: 1.0       // video grid scale
}
