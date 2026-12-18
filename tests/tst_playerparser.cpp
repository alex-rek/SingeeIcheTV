// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "innertube/PlayerParser.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QtTest>

class PlayerParserTest : public QObject
{
    Q_OBJECT

    static QJsonObject load(const QString &name)
    {
        QFile file(QStringLiteral(TEST_DATA_DIR "/") + name);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        return QJsonDocument::fromJson(file.readAll()).object();
    }

private slots:
    void picksTallestH264UpTo1080()
    {
        const auto choice = innertube::chooseStreams(load("player_android_sample.json"));
        QVERIFY2(choice.ok, qPrintable(choice.error));
        QCOMPARE(choice.title, QStringLiteral("Data Brokers HATE This Free Open Source Tool"));
        QCOMPARE(choice.duration, 1118.0);
        QCOMPARE(choice.height, 1080);
        QCOMPARE(choice.videoCodec, QStringLiteral("avc1"));
        QVERIFY(choice.videoUrl.contains(QStringLiteral("itag=299"))); // 1080p60 H.264
    }

    void audioIsOriginalLanguageOpus()
    {
        const auto choice = innertube::chooseStreams(load("player_android_sample.json"));
        QVERIFY(choice.ok);
        QCOMPARE(choice.audioCodec, QStringLiteral("opus"));
        QVERIFY(choice.audioUrl.contains(QStringLiteral("lang=en-US.4"))); // never an auto-dubbed track
        QVERIFY(choice.audioUrl.contains(QStringLiteral("itag=251")));
    }

    void respectsMaxHeight()
    {
        const auto choice = innertube::chooseStreams(load("player_android_sample.json"), 480);
        QVERIFY(choice.ok);
        QCOMPARE(choice.height, 480);
        QCOMPARE(choice.videoCodec, QStringLiteral("avc1"));
    }

    void allowsVp9Beyond1080()
    {
        const auto choice = innertube::chooseStreams(load("player_android_sample.json"), 1440);
        QVERIFY(choice.ok);
        QCOMPARE(choice.height, 1440);
        QCOMPARE(choice.videoCodec, QStringLiteral("vp9")); // no H.264 above 1080p
    }

    void videoPresetPicksHeightAndCodec()
    {
        const auto vp9 = innertube::chooseStreams(load("player_android_sample.json"), 1080, 0, 0, QString(), QStringLiteral("720,30,vp9"));
        QVERIFY(vp9.ok);
        QCOMPARE(vp9.height, 720);
        QCOMPARE(vp9.videoCodec, QStringLiteral("vp9"));
        const auto avc = innertube::chooseStreams(load("player_android_sample.json"), 1080, 0, 0, QString(), QStringLiteral("480,30,avc"));
        QCOMPARE(avc.height, 480);
        QCOMPARE(avc.videoCodec, QStringLiteral("avc1"));
    }

    void reportsPlayabilityReason()
    {
        const auto choice = innertube::chooseStreams(load("player_login_required.json"));
        QVERIFY(!choice.ok);
        QVERIFY(choice.error.contains(QStringLiteral("Sign in")));
    }

    void fallsBackToProgressive()
    {
        QJsonObject response{
            {"playabilityStatus", QJsonObject{{"status", "OK"}}},
            {"streamingData", QJsonObject{{"formats", QJsonArray{
                QJsonObject{{"url", "https://x.invalid/a"}, {"height", 360}},
                QJsonObject{{"url", "https://x.invalid/b"}, {"height", 720}}}}}}};
        const auto choice = innertube::chooseStreams(response);
        QVERIFY(choice.ok);
        QCOMPARE(choice.videoUrl, QStringLiteral("https://x.invalid/b"));
        QVERIFY(choice.audioUrl.isEmpty());
    }

    void picksTheWantedAudioLanguage()
    {
        const auto audio = [](int itag, const char *track, const char *name, bool isDefault, int bitrate) {
            return QJsonObject{{"itag", itag}, {"url", QStringLiteral("https://x.invalid/%1").arg(itag)},
                               {"mimeType", "audio/webm; codecs=\"opus\""}, {"bitrate", bitrate},
                               {"audioTrack", QJsonObject{{"id", track}, {"displayName", name}, {"audioIsDefault", isDefault}}}};
        };
        const QJsonObject response{
            {"playabilityStatus", QJsonObject{{"status", "OK"}}},
            {"streamingData", QJsonObject{{"adaptiveFormats", QJsonArray{
                QJsonObject{{"itag", 137}, {"url", "https://x.invalid/v"}, {"mimeType", "video/mp4; codecs=\"avc1.640028\""}, {"height", 1080}, {"bitrate", 3000000}},
                audio(251, "en.4", "English original", true, 130000),
                audio(252, "ru.10", "Russian", false, 128000),
                audio(253, "de.10", "German", false, 128000),
                audio(254, "pt-BR.10", "Portuguese (Brazil)", false, 128000)}}}}};

        auto choice = innertube::chooseStreams(response);
        QCOMPARE(choice.audioItag, 251); // the original track by default
        QCOMPARE(choice.audioLanguages.size(), 4);
        QCOMPARE(choice.audioLanguage, QStringLiteral("en"));

        choice = innertube::chooseStreams(response, 1080, 0, 0, QStringLiteral("ru")); // by language code
        QCOMPARE(choice.audioItag, 252);
        QCOMPARE(choice.audioLanguage, QStringLiteral("ru"));
        QCOMPARE(innertube::chooseStreams(response, 1080, 0, 0, QStringLiteral("de.10")).audioItag, 253); // by track id
        QCOMPARE(innertube::chooseStreams(response, 1080, 0, 0, QStringLiteral("pt")).audioItag, 254); // "pt" matches "pt-BR"
        QCOMPARE(innertube::chooseStreams(response, 1080, 0, 0, QStringLiteral("fr")).audioItag, 251); // not offered: original
    }

    void readsSignatureTimestamp()
    {
        QCOMPARE(innertube::extractSignatureTimestamp(QStringLiteral("a={signatureTimestamp:20522001,x:1}")), 20522001);
        QCOMPARE(innertube::extractSignatureTimestamp(QStringLiteral("nothing")), 0);
    }

    void findsPlayerScriptPath()
    {
        QCOMPARE(innertube::extractPlayerScriptPath(QStringLiteral("x,\"player_url\":\"/s/player/ab12/tv-player-ias.vflset/tv-player-ias.js\",y")),
                 QStringLiteral("/s/player/ab12/tv-player-ias.vflset/tv-player-ias.js"));
        QCOMPARE(innertube::extractPlayerScriptPath(QStringLiteral("\"player_url\":\"\\/s\\/player\\/ab12\\/p.js\"")),
                 QStringLiteral("/s/player/ab12/p.js"));
        QVERIFY(innertube::extractPlayerScriptPath(QStringLiteral("nothing")).isEmpty());
    }

    void emptyResponseFails()
    {
        QVERIFY(!innertube::chooseStreams(QJsonObject{}).ok);
    }
};

QTEST_APPLESS_MAIN(PlayerParserTest)
#include "tst_playerparser.moc"
