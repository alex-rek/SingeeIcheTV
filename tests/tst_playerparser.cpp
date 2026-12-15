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
