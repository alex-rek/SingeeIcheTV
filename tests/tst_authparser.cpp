// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "innertube/AuthParser.h"

#include <QtTest>

class AuthParserTest : public QObject
{
    Q_OBJECT

private slots:
    void findsBaseScriptInAllLayouts_data()
    {
        QTest::addColumn<QString>("html");
        QTest::addColumn<QString>("path");
        QTest::newRow("script tag") << QStringLiteral("<script id=\"base-js\" src=\"/s/a/m=base\"></script>")
                                    << QStringLiteral("/s/a/m=base");
        QTest::newRow("cobalt") << QStringLiteral("s.src = '/s/b/m=base'; document.head.append(s)")
                                << QStringLiteral("/s/b/m=base");
        QTest::newRow("new cobalt") << QStringLiteral("a.src = '/s/c/d=1'; b.id = 'base-js'")
                                    << QStringLiteral("/s/c/d=1");
        QTest::newRow("missing") << QStringLiteral("<html></html>") << QString();
    }

    void findsBaseScriptInAllLayouts()
    {
        QFETCH(QString, html);
        QFETCH(QString, path);
        QCOMPARE(innertube::extractBaseScriptPath(html), path);
    }

    void extractsClientCredentials()
    {
        QString id, secret;
        const QString js = QStringLiteral("x={clientId:\"123-abc.apps.googleusercontent.com\",\nclientSecret:\"Sec_ret123\"};");
        QVERIFY(innertube::extractClientCredentials(js, &id, &secret));
        QCOMPARE(id, QStringLiteral("123-abc.apps.googleusercontent.com"));
        QCOMPARE(secret, QStringLiteral("Sec_ret123"));
        QVERIFY(!innertube::extractClientCredentials(QStringLiteral("nothing here"), &id, &secret));
    }

    void parsesDeviceCode()
    {
        const innertube::DeviceCode c = innertube::parseDeviceCode(
            R"({"device_code":"DEV","user_code":"ABC-DEF-GHI","expires_in":1800,"interval":5,"verification_url":"https:\/\/www.google.com/device"})");
        QVERIFY(c.isValid());
        QCOMPARE(c.userCode, QStringLiteral("ABC-DEF-GHI"));
        QCOMPARE(c.verificationUrl, QStringLiteral("https://www.google.com/device"));
        QCOMPARE(c.intervalSec, 5);
        QCOMPARE(c.expiresInSec, 1800);
        QVERIFY(!innertube::parseDeviceCode("{}").isValid());
    }

    void parsesTokenResponses()
    {
        const innertube::TokenResponse ok = innertube::parseTokenResponse(
            R"({"access_token":"AT","refresh_token":"RT","expires_in":3599,"token_type":"Bearer"})");
        QCOMPARE(ok.accessToken, QStringLiteral("AT"));
        QCOMPARE(ok.refreshToken, QStringLiteral("RT"));
        QCOMPARE(ok.expiresInSec, 3599);
        QVERIFY(ok.error.isEmpty());

        QCOMPARE(innertube::parseTokenResponse(R"({"error":"authorization_pending"})").error,
                 QStringLiteral("authorization_pending"));
        QCOMPARE(innertube::parseTokenResponse("garbage").error, QStringLiteral("invalid_response"));
    }
};

QTEST_APPLESS_MAIN(AuthParserTest)
#include "tst_authparser.moc"
