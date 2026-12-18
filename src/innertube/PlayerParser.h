// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QJsonObject>
#include <QString>
#include <QtGlobal>

namespace innertube {

// One selectable stream of the response, as the format pickers list it.
struct FormatInfo
{
    int itag = 0;
    QString label; // "1080p, 25fps, 2.45Mbps, avc" / "0.16Mbps, opus"
};

// One audio language (dub) the video offers.
struct AudioLanguage
{
    QString id;   // the track id, e.g. "ru.4" or "en-US.4"
    QString lang; // its language code, "ru" / "en-US"
    QString name; // as YouTube names it, e.g. "Russian"
    bool isDefault = false; // the original-language track
};

// The streams chosen from an InnerTube /player response.
struct StreamChoice
{
    bool ok = false;
    QString error;        // why nothing could be chosen (playability reason, missing formats, ...)
    QString title;
    double duration = 0;  // seconds
    QString videoUrl;     // video stream; the only stream when it is a progressive (muxed) format
    QString audioUrl;     // empty for progressive formats
    qint64 videoLength = 0; // content length in bytes (0 when unknown)
    qint64 audioLength = 0;
    QString videoMime;    // e.g. video/mp4
    QString audioMime;
    int height = 0;
    QString videoCodec;   // "avc1", "vp9" or "av01"
    QString audioCodec;   // "opus" or "mp4a"
    int videoItag = 0;    // of the chosen adaptive streams (0 for a progressive fallback)
    int audioItag = 0;
    QList<FormatInfo> videoFormats; // every adaptive video / original-language audio stream with a plain URL
    QList<FormatInfo> audioFormats;
    QList<AudioLanguage> audioLanguages; // empty when the video has a single, unnamed audio track
    QString audioLanguage;               // language code of the chosen audio track ("" when unnamed)
};

// Picks one video and one audio stream from the adaptive formats. Video: the tallest stream not above maxHeight,
// preferring H.264 (decodable in hardware nearly everywhere) over VP9 over AV1 at the same height. Audio: the
// original (default) language track, never an auto-dubbed one, opus before AAC, highest bitrate. Falls back to the
// best progressive format when the response has no adaptive ones.
// videoItag / audioItag, when not 0, pick that exact stream instead of the automatic choice.
// audioLanguage (a track id or a language code such as "ru") picks that dub; without it, or when the video has no
// such dub, the original-language track is used.
// videoPreset ("height,fps,codec", e.g. "1080,60,vp9"; SmartTube's "Профили видео") picks the best stream up to that
// height, preferring the codec and then the frame rate class; it is ignored when videoItag is set.
StreamChoice chooseStreams(const QJsonObject &playerResponse, int maxHeight = 1080, int videoItag = 0, int audioItag = 0,
                           const QString &audioLanguage = QString(), const QString &videoPreset = QString());

// Reads the player script's "signatureTimestamp:12345" value (0 when absent). The player endpoint rejects requests
// without it ("The page needs to be reloaded").
int extractSignatureTimestamp(const QString &playerJs);

// Finds the player script path ("player_url":"/s/player/<id>/tv-player-ias.vflset/tv-player-ias.js") in the /tv page.
QString extractPlayerScriptPath(const QString &tvHtml);

} // namespace innertube
