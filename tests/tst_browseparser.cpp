// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "innertube/BrowseParser.h"

#include <QFile>
#include <QtTest>

namespace {

QByteArray readFixture(const char *name)
{
    QFile f(QStringLiteral(TEST_DATA_DIR "/") + QString::fromLatin1(name));
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// Signed-in layouts below are written from SmartTube's models (BrowseHelper.kt, TileItem.java); they are NOT
// copies of live signed-in responses, which need an account.
const char kTile[] = R"({"tileRenderer":{
  "style":"TILE_STYLE_YTLR_DEFAULT","contentType":"TILE_CONTENT_TYPE_VIDEO",
  "onSelectCommand":{"watchEndpoint":{"videoId":"abc123def45"}},
  "header":{"tileHeaderRenderer":{
    "thumbnail":{"thumbnails":[{"url":"https:\/\/i.ytimg.com/small.jpg"},{"url":"https:\/\/i.ytimg.com/big.jpg"}]},
    "thumbnailOverlays":[{"thumbnailOverlayTimeStatusRenderer":{"text":{"simpleText":"12:34"},"style":"DEFAULT"}}]}},
  "metadata":{"tileMetadataRenderer":{
    "title":{"simpleText":"A tile video"},
    "lines":[
      {"lineRenderer":{"items":[{"lineItemRenderer":{"text":{"runs":[{"text":"Some Channel"}]}}}]}},
      {"lineRenderer":{"items":[{"lineItemRenderer":{"text":{"simpleText":"1.2M views"}}},
                                {"lineItemRenderer":{"text":{"simpleText":"•"}}},
                                {"lineItemRenderer":{"text":{"simpleText":"3 days ago"}}}]}}]}}}})";

QByteArray homeResponse()
{
    return QByteArray(R"({"contents":{"tvBrowseRenderer":{"content":{"tvSurfaceContentRenderer":{"content":{"sectionListRenderer":{"contents":[
      {"shelfRenderer":{"headerRenderer":{"shelfHeaderRenderer":{"title":{"simpleText":"Recommended"}}},
                        "content":{"horizontalListRenderer":{"items":[)") + kTile + R"(]}}}},
      {"shelfRenderer":{"headerRenderer":{"shelfHeaderRenderer":{"title":{"runs":[{"text":"Empty row"}]}}},
                        "content":{"horizontalListRenderer":{"items":[]}}}}
    ]}}}}}}})";
}

QByteArray subscriptionsResponse()
{
    return QByteArray(R"({"contents":{"tvBrowseRenderer":{"content":{"tvSecondaryNavRenderer":{"sections":[
      {"tvSecondaryNavSectionRenderer":{"tabs":[{"tabRenderer":{"content":{"tvSurfaceContentRenderer":{"content":{"gridRenderer":{"items":[)")
        + kTile + R"(,
        {"continuationItemRenderer":{"continuationEndpoint":{"continuationCommand":{"token":"TOKEN_1"}}}}
      ]}}}}}}]}}]}}}}})";
}

} // namespace

class BrowseParserTest : public QObject
{
    Q_OBJECT

private slots:
    void anonymousHomeAsksToSignIn()
    {
        const innertube::BrowseResult r = innertube::parseBrowseResponse(readFixture("browse_home_anonymous.json"));
        QVERIFY(r.shelves.isEmpty());
        QVERIFY(r.signInRequired);
        QVERIFY(!r.error.isEmpty());
    }

    void anonymousSubscriptionsAskToSignIn()
    {
        const innertube::BrowseResult r = innertube::parseBrowseResponse(readFixture("browse_subscriptions_anonymous.json"));
        QVERIFY(r.shelves.isEmpty());
        QVERIFY(r.signInRequired);
    }

    void homeRowsWithTiles()
    {
        const innertube::BrowseResult r = innertube::parseBrowseResponse(homeResponse());
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.shelves.size(), 1); // the empty row is dropped
        QCOMPARE(r.shelves[0].title, QStringLiteral("Recommended"));
        QCOMPARE(r.shelves[0].items.size(), 1);

        const VideoItem &v = r.shelves[0].items[0];
        QCOMPARE(v.videoId, QStringLiteral("abc123def45"));
        QCOMPARE(v.title, QStringLiteral("A tile video"));
        QCOMPARE(v.channel, QStringLiteral("Some Channel"));
        QCOMPARE(v.views, QStringLiteral("1.2M views"));
        QCOMPARE(v.published, QStringLiteral("3 days ago"));
        QCOMPARE(v.duration, QStringLiteral("12:34"));
        QCOMPARE(v.thumbnail, QStringLiteral("https://i.ytimg.com/big.jpg"));
        QVERIFY(!v.isShort);
    }

    void subscriptionsGridWithContinuation()
    {
        const innertube::BrowseResult r = innertube::parseBrowseResponse(subscriptionsResponse());
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.shelves.size(), 1);
        QCOMPARE(r.shelves[0].items.size(), 1);
        QCOMPARE(r.continuation, QStringLiteral("TOKEN_1"));
    }

    void continuationAppendsItems()
    {
        const QByteArray json = QByteArray(R"({"onResponseReceivedActions":[{"appendContinuationItemsAction":{"continuationItems":[)")
            + kTile + R"(,{"continuationItemRenderer":{"continuationEndpoint":{"continuationCommand":{"token":"TOKEN_2"}}}}]}}]})";
        const innertube::BrowseResult r = innertube::parseContinuationResponse(json);
        QCOMPARE(r.shelves.size(), 1);
        QCOMPARE(r.shelves[0].items.size(), 1);
        QCOMPARE(r.continuation, QStringLiteral("TOKEN_2"));
    }

    void playlistTileOpensPlaylistPage()
    {
        const QByteArray json = QByteArray(R"({"contents":{"tvBrowseRenderer":{"content":{"tvSecondaryNavRenderer":{"sections":[
          {"tvSecondaryNavSectionRenderer":{"tabs":[{"tabRenderer":{"content":{"tvSurfaceContentRenderer":{"content":{"gridRenderer":{"items":[
            {"tileRenderer":{"contentType":"TILE_CONTENT_TYPE_PLAYLIST",
             "onSelectCommand":{"watchEndpoint":{"playlistId":"PLabc"}},
             "header":{"tileHeaderRenderer":{"thumbnail":{"thumbnails":[{"url":"https:\/\/i.ytimg.com/p.jpg"}]},
               "thumbnailOverlays":[{"thumbnailOverlayTimeStatusRenderer":{"text":{"simpleText":"12 videos"}}}]}},
             "metadata":{"tileMetadataRenderer":{"title":{"simpleText":"My list"}}}}}
          ]}}}}}}]}}]}}}}})");
        const innertube::BrowseResult r = innertube::parseBrowseResponse(json);
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.shelves.size(), 1);
        const VideoItem &v = r.shelves[0].items[0];
        QVERIFY(v.videoId.isEmpty());
        QCOMPARE(v.playlistId, QStringLiteral("VLPLabc"));
        QCOMPARE(v.title, QStringLiteral("My list"));
        QCOMPARE(v.duration, QStringLiteral("12 videos"));
    }

    void playlistPageListsItsVideos()
    {
        const QByteArray json = QByteArray(R"({"contents":{"tvBrowseRenderer":{"content":{"tvSurfaceContentRenderer":{"content":{"twoColumnRenderer":{
          "leftColumn":{"entityMetadataRenderer":{}},
          "rightColumn":{"playlistVideoListRenderer":{"playlistId":"LL","contents":[)") + kTile + R"(],
            "continuations":[{"nextContinuationData":{"continuation":"PL_NEXT"}}]}}}}}}}}})";
        const innertube::BrowseResult r = innertube::parseBrowseResponse(json);
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.shelves[0].items.size(), 1);
        QCOMPARE(r.shelves[0].items[0].videoId, QStringLiteral("abc123def45"));
        QCOMPARE(r.continuation, QStringLiteral("PL_NEXT"));
    }

    void watchNextGivesSuggestions()
    {
        const QByteArray json = QByteArray(R"({"contents":{"singleColumnWatchNextResults":{"pivot":{"sectionListRenderer":{"contents":[
          {"shelfRenderer":{"headerRenderer":{"shelfHeaderRenderer":{"title":{"simpleText":"Suggestions"}}},
                            "content":{"horizontalListRenderer":{"items":[)") + kTile + R"(]}}}}]}}}}})";
        const innertube::BrowseResult r = innertube::parseWatchNextResponse(json);
        QVERIFY2(r.error.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.shelves.size(), 1);
        QCOMPARE(r.shelves[0].items[0].videoId, QStringLiteral("abc123def45"));
    }

    void reportsApiError()
    {
        const innertube::BrowseResult r = innertube::parseBrowseResponse(R"({"error":{"code":400,"message":"bad"}})");
        QCOMPARE(r.error, QStringLiteral("bad"));
    }
};

QTEST_APPLESS_MAIN(BrowseParserTest)
#include "tst_browseparser.moc"
