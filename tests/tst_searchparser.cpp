// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "innertube/SearchParser.h"

#include <QFile>
#include <QtTest>

class SearchParserTest : public QObject
{
    Q_OBJECT

private slots:
    void parsesVideosAndShorts()
    {
        QFile f(QStringLiteral(TEST_DATA_DIR "/search_tv_sample.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QString error;
        const QList<VideoItem> items = innertube::parseSearchResponse(f.readAll(), &error);

        QVERIFY2(!items.isEmpty(), qPrintable(error));
        QCOMPARE(items.size(), 9);

        int shorts = 0;
        for (const VideoItem &i : items)
            shorts += i.isShort ? 1 : 0;
        QCOMPARE(shorts, 3);

        // First entry of the sample is a short without a duration badge.
        QCOMPARE(items[0].videoId, QStringLiteral("-Cy7IvQzfXE"));
        QVERIFY(items[0].isShort);
        QVERIFY(items[0].duration.isEmpty());

        const VideoItem &video = items[1];
        QCOMPARE(video.videoId, QStringLiteral("OFbATmx1z18"));
        QVERIFY(!video.isShort);
        QCOMPARE(video.channel, QStringLiteral("SavvyNik"));
        QCOMPARE(video.duration, QStringLiteral("18:38"));
        QVERIFY(video.thumbnail.startsWith(QLatin1String("https://")));
        QVERIFY(!video.title.isEmpty());
        QVERIFY(!video.views.isEmpty());
    }

    void rejectsInvalidJson()
    {
        QString error;
        QVERIFY(innertube::parseSearchResponse("not json", &error).isEmpty());
        QVERIFY(!error.isEmpty());
    }

    void reportsEmptyResponse()
    {
        QString error;
        QVERIFY(innertube::parseSearchResponse("{}", &error).isEmpty());
        QVERIFY(!error.isEmpty());
    }
};

QTEST_APPLESS_MAIN(SearchParserTest)
#include "tst_searchparser.moc"
