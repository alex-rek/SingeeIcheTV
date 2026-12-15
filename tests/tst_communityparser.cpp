// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "CommunityParser.h"

#include <QtTest>

class CommunityParserTest : public QObject
{
    Q_OBJECT

private slots:
    void hashPrefixIsFourHexDigitsOfSha256()
    {
        // sha256("dQw4w9WgXcQ") = 5f6b...
        const QString prefix = community::hashPrefix(QStringLiteral("dQw4w9WgXcQ"));
        QCOMPARE(prefix.size(), 4);
        QCOMPARE(prefix, QStringLiteral("5f6b"));
    }

    void skipSegmentsOfTheAskedVideoOnly()
    {
        const QByteArray json = R"([
          {"videoID":"otherVideo1","segments":[{"category":"sponsor","actionType":"skip","segment":[1,2],"UUID":"x"}]},
          {"videoID":"dQw4w9WgXcQ","segments":[
            {"category":"sponsor","actionType":"skip","segment":[10.5,40],"UUID":"a"},
            {"category":"intro","actionType":"mute","segment":[0,5],"UUID":"b"},
            {"category":"outro","actionType":"skip","segment":[200,200],"UUID":"c"},
            {"category":"selfpromo","segment":[50,60],"UUID":"d"}]}])";
        const auto segments = community::parseSkipSegments(json, QStringLiteral("dQw4w9WgXcQ"));
        QCOMPARE(segments.size(), 2); // mute and empty segments are dropped, a missing actionType means skip
        QCOMPARE(segments[0].uuid, QStringLiteral("a"));
        QCOMPARE(segments[0].start, 10.5);
        QCOMPARE(segments[0].end, 40.0);
        QCOMPARE(segments[1].category, QStringLiteral("selfpromo"));
    }

    void brandingPicksTrustedTitleAndThumbnail()
    {
        const QByteArray json = R"({"dQw4w9WgXcQ":{
          "titles":[{"title":"Original","original":true,"votes":9,"locked":false},
                    {"title":"Bad","original":false,"votes":-2,"locked":false},
                    {"title":"> Rick Astley - Never Gonna Give You Up","original":false,"votes":3,"locked":false}],
          "thumbnails":[{"timestamp":null,"original":true,"votes":0,"locked":false},
                        {"timestamp":43.25,"original":false,"votes":1,"locked":false}]}})";
        const auto b = community::parseBranding(json, QStringLiteral("dQw4w9WgXcQ"));
        QCOMPARE(b.title, QStringLiteral("Rick Astley - Never Gonna Give You Up"));
        QVERIFY(b.thumbnailUrl.contains(QStringLiteral("videoID=dQw4w9WgXcQ")));
        QVERIFY(b.thumbnailUrl.contains(QStringLiteral("time=43.250")));
    }

    void brandingIsEmptyWhenNothingIsKnown()
    {
        const auto b = community::parseBranding(R"({"abcdefghijk":{"titles":[],"thumbnails":[]}})", QStringLiteral("dQw4w9WgXcQ"));
        QVERIFY(b.title.isEmpty() && b.thumbnailUrl.isEmpty());
    }
};

QTEST_APPLESS_MAIN(CommunityParserTest)
#include "tst_communityparser.moc"
