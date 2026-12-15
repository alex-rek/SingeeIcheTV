// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "PlayerParser.h"

#include <QJsonArray>
#include <QRegularExpression>

#include <algorithm>
#include <tuple>

namespace innertube {

namespace {

QString codecOf(const QJsonObject &format)
{
    const QString mime = format.value("mimeType").toString();
    const int start = mime.indexOf(QStringLiteral("codecs=\""));
    if (start < 0)
        return {};
    const QString codecs = mime.mid(start + 8, mime.indexOf('"', start + 8) - start - 8);
    const QString first = codecs.section(',', 0, 0).trimmed();
    if (first.startsWith(QStringLiteral("avc1"))) return QStringLiteral("avc1");
    if (first.startsWith(QStringLiteral("av01"))) return QStringLiteral("av01");
    if (first.startsWith(QStringLiteral("vp9")) || first.startsWith(QStringLiteral("vp09"))) return QStringLiteral("vp9");
    if (first.startsWith(QStringLiteral("opus"))) return QStringLiteral("opus");
    if (first.startsWith(QStringLiteral("mp4a"))) return QStringLiteral("mp4a");
    return first;
}

int videoCodecRank(const QString &codec)
{
    if (codec == QLatin1String("avc1")) return 3;
    if (codec == QLatin1String("vp9")) return 2;
    if (codec == QLatin1String("av01")) return 1;
    return 0;
}

int audioCodecRank(const QString &codec, const QJsonObject &format)
{
    if (codec == QLatin1String("opus")) return 3;
    // HE-AAC (mp4a.40.5) is the low-bitrate variant; keep it behind regular AAC.
    if (codec == QLatin1String("mp4a"))
        return format.value("mimeType").toString().contains(QLatin1String("mp4a.40.5")) ? 1 : 2;
    return 0;
}

bool isOriginalAudio(const QJsonObject &format)
{
    if (format.value("isDrc").toBool())
        return false; // dynamic-range-compressed copy of the same track
    const QJsonObject track = format.value("audioTrack").toObject();
    if (track.isEmpty())
        return true;
    return track.value("audioIsDefault").toBool();
}

int heightOf(const QJsonObject &format)
{
    int h = format.value("height").toInt();
    if (h > 0)
        return h;
    return format.value("qualityLabel").toString().section('p', 0, 0).toInt();
}

} // namespace

StreamChoice chooseStreams(const QJsonObject &response, int maxHeight, int wantVideoItag, int wantAudioItag)
{
    StreamChoice out;

    const QJsonObject playability = response.value("playabilityStatus").toObject();
    const QString status = playability.value("status").toString();
    if (!status.isEmpty() && status != QLatin1String("OK")) {
        const QString reason = playability.value("reason").toString();
        out.error = reason.isEmpty() ? status : reason;
        return out;
    }

    const QJsonObject details = response.value("videoDetails").toObject();
    out.title = details.value("title").toString();
    out.duration = details.value("lengthSeconds").toString().toDouble();

    const QJsonObject streaming = response.value("streamingData").toObject();
    if (streaming.isEmpty()) {
        out.error = QStringLiteral("The response has no streaming data");
        return out;
    }

    QJsonObject bestVideo;
    QJsonObject bestAudio;
    for (const QJsonValue &value : streaming.value("adaptiveFormats").toArray()) {
        const QJsonObject f = value.toObject();
        if (f.value("url").toString().isEmpty())
            continue; // ciphered formats are not supported (the Android client does not return any)
        const QString mime = f.value("mimeType").toString();
        if (mime.startsWith(QLatin1String("video/"))) {
            const int h = heightOf(f);
            if (h > 0) {
                const QString label = QStringLiteral("%1p, %2fps, %3Mbps, %4").arg(h).arg(f.value("fps").toInt(25))
                    .arg(f.value("bitrate").toInt() / 1e6, 0, 'f', 2).arg(codecOf(f).replace(QLatin1String("avc1"), QLatin1String("avc")));
                out.videoFormats.append({f.value("itag").toInt(), label});
            }
            if (wantVideoItag > 0) {
                if (f.value("itag").toInt() == wantVideoItag) bestVideo = f;
                continue;
            }
            if (h <= 0 || h > maxHeight)
                continue;
            if (bestVideo.isEmpty()) { bestVideo = f; continue; }
            const int bh = heightOf(bestVideo);
            const int rank = videoCodecRank(codecOf(f)), bestRank = videoCodecRank(codecOf(bestVideo));
            const auto key = [](int height, int r, const QJsonObject &o) {
                return std::tuple(height, r, o.value("fps").toInt(), o.value("bitrate").toInt());
            };
            if (key(h, rank, f) > key(bh, bestRank, bestVideo))
                bestVideo = f;
        } else if (mime.startsWith(QLatin1String("audio/"))) {
            if (!isOriginalAudio(f))
                continue;
            out.audioFormats.append({f.value("itag").toInt(), QStringLiteral("%1Mbps, %2").arg(f.value("bitrate").toInt() / 1e6, 0, 'f', 2).arg(codecOf(f))});
            if (wantAudioItag > 0) {
                if (f.value("itag").toInt() == wantAudioItag) bestAudio = f;
                continue;
            }
            if (bestAudio.isEmpty()) { bestAudio = f; continue; }
            const auto key = [](const QJsonObject &o) {
                return std::tuple(audioCodecRank(codecOf(o), o), o.value("bitrate").toInt());
            };
            if (key(f) > key(bestAudio))
                bestAudio = f;
        }
    }

    std::stable_sort(out.videoFormats.begin(), out.videoFormats.end(), [](const FormatInfo &a, const FormatInfo &b) { return a.label.section('p', 0, 0).toInt() > b.label.section('p', 0, 0).toInt(); });
    std::stable_sort(out.audioFormats.begin(), out.audioFormats.end(), [](const FormatInfo &a, const FormatInfo &b) { return a.label.section('M', 0, 0).toDouble() > b.label.section('M', 0, 0).toDouble(); });
    if (!bestVideo.isEmpty() && !bestAudio.isEmpty()) {
        out.videoUrl = bestVideo.value("url").toString();
        out.audioUrl = bestAudio.value("url").toString();
        out.videoItag = bestVideo.value("itag").toInt();
        out.audioItag = bestAudio.value("itag").toInt();
        out.height = heightOf(bestVideo);
        out.videoCodec = codecOf(bestVideo);
        out.audioCodec = codecOf(bestAudio);
        out.videoLength = bestVideo.value("contentLength").toString().toLongLong();
        out.audioLength = bestAudio.value("contentLength").toString().toLongLong();
        out.videoMime = bestVideo.value("mimeType").toString().section(';', 0, 0);
        out.audioMime = bestAudio.value("mimeType").toString().section(';', 0, 0);
        out.ok = true;
        return out;
    }

    // Progressive fallback: one stream with video and audio (usually up to 720p).
    QJsonObject bestMuxed;
    for (const QJsonValue &value : streaming.value("formats").toArray()) {
        const QJsonObject f = value.toObject();
        if (f.value("url").toString().isEmpty() || heightOf(f) > maxHeight)
            continue;
        if (bestMuxed.isEmpty() || heightOf(f) > heightOf(bestMuxed))
            bestMuxed = f;
    }
    if (!bestMuxed.isEmpty()) {
        out.videoUrl = bestMuxed.value("url").toString();
        out.height = heightOf(bestMuxed);
        out.videoLength = bestMuxed.value("contentLength").toString().toLongLong();
        out.videoMime = bestMuxed.value("mimeType").toString().section(';', 0, 0);
        out.ok = true;
        return out;
    }

    out.error = QStringLiteral("No playable streams in the response");
    return out;
}

int extractSignatureTimestamp(const QString &playerJs)
{
    static const QRegularExpression re(QStringLiteral("signatureTimestamp:(\\d+)"));
    const auto m = re.match(playerJs);
    return m.hasMatch() ? m.captured(1).toInt() : 0;
}

QString extractPlayerScriptPath(const QString &tvHtml)
{
    static const QRegularExpression re(QStringLiteral("\"player_url\"\\s*:\\s*\"([^\"]+)\""));
    const auto m = re.match(tvHtml);
    return m.hasMatch() ? QString(m.captured(1)).replace(QStringLiteral("\\/"), QStringLiteral("/")) : QString();
}

} // namespace innertube
