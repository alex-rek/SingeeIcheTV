// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "innertube/CommentParser.h"

#include <QtTest>

class CommentParserTest : public QObject
{
    Q_OBJECT

private slots:
    void findsTheCommentsEntryInNextResponse()
    {
        const QByteArray json = R"({"engagementPanels":[
          {"engagementPanelSectionListRenderer":{"panelIdentifier":"video-description-ep-identifier"}},
          {"engagementPanelSectionListRenderer":{"panelIdentifier":"comment-item-section",
            "header":{"engagementPanelTitleHeaderRenderer":{"title":{"runs":[{"text":"Comments"}]},"contextualInfo":{"runs":[{"text":"218"}]}}},
            "content":{"sectionListRenderer":{"contents":[{"itemSectionRenderer":{"continuations":[
              {"reloadContinuationData":{"continuation":"TOKEN1"}}]}}]}}}}]})";
        const innertube::CommentsEntry e = innertube::parseCommentsEntry(json);
        QCOMPARE(e.token, QStringLiteral("TOKEN1"));
        QCOMPARE(e.count, QStringLiteral("218"));
        QVERIFY(innertube::parseCommentsEntry("{}").token.isEmpty());
    }

    void parsesCommentsAndTheNextPageToken()
    {
        const QByteArray json = R"({"continuationContents":{"itemSectionContinuation":{
          "contents":[
            {"commentThreadRenderer":{"comment":{"commentRenderer":{
              "authorText":{"simpleText":"@senex"},
              "authorThumbnail":{"thumbnails":[{"url":"https://example.test/a48.jpg"},{"url":"https://example.test/a88.jpg"}]},
              "contentText":{"runs":[{"text":"Hello "},{"text":"https://x.test","navigationEndpoint":{}},{"text":"\nworld"}]},
              "publishedTimeText":{"simpleText":"3 years ago"},
              "voteCount":{"simpleText":"21"}}}}},
            {"continuationItemRenderer":{}},
            {"commentThreadRenderer":{"comment":{"commentRenderer":{
              "authorText":{"simpleText":"@second"},"contentText":{"simpleText":"Second"}}}}}],
          "continuations":[{"nextContinuationData":{"continuation":"NEXT2"}}]}}})";
        const innertube::CommentsPage page = innertube::parseCommentsPage(json);
        QCOMPARE(page.comments.size(), 2);
        QCOMPARE(page.comments[0].author, QStringLiteral("@senex"));
        QCOMPARE(page.comments[0].text, QStringLiteral("Hello https://x.test\nworld"));
        QCOMPARE(page.comments[0].published, QStringLiteral("3 years ago"));
        QCOMPARE(page.comments[0].likes, QStringLiteral("21"));
        QCOMPARE(page.comments[0].avatar, QStringLiteral("https://example.test/a48.jpg"));
        QCOMPARE(page.comments[1].text, QStringLiteral("Second"));
        QVERIFY(page.comments[1].likes.isEmpty());
        QCOMPARE(page.next, QStringLiteral("NEXT2"));
    }

    void lastPageHasNoToken()
    {
        const QByteArray json = R"({"continuationContents":{"itemSectionContinuation":{"contents":[]}}})";
        const innertube::CommentsPage page = innertube::parseCommentsPage(json);
        QVERIFY(page.comments.isEmpty());
        QVERIFY(page.next.isEmpty());
    }
};

QTEST_APPLESS_MAIN(CommentParserTest)
#include "tst_commentparser.moc"
