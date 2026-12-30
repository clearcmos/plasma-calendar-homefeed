// SPDX-License-Identifier: MIT
#include "feedsource.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <kconfig_version.h>

#include <QRegularExpression>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTest>
#include <QUrl>

using namespace Qt::StringLiterals;

// KConfig 6.33 deprecated sync(), which CI's -Werror turns into an error.
static void syncToDisk(KConfigGroup &group)
{
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}

// Drives the shared fetcher against file:// URLs, which QNetworkAccessManager
// serves through the same reply path as HTTP, so no server is needed.
class FeedSourceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        // CTest points XDG_CONFIG_HOME into the build tree; never write the
        // user's real rc file.
        QVERIFY(qEnvironmentVariableIsSet("XDG_CONFIG_HOME"));
        QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation).startsWith(qEnvironmentVariable("XDG_CONFIG_HOME")));
    }

    void fetchesTheConfiguredFeed()
    {
        configure(fixtureUrl(u"feed.json"_s), u"#3daee9"_s, u"send-trip --to phone"_s);
        HomeFeed::FeedSource source;
        QSignalSpy fetched(&source, &HomeFeed::FeedSource::eventsFetched);
        QSignalSpy notices(&source, &HomeFeed::FeedSource::noticesFetched);
        QVERIFY(fetched.wait());
        QCOMPARE(fetched.takeFirst().at(0).value<QList<HomeFeed::FeedEvent>>().size(), 8);
        QCOMPARE(notices.size(), 1);
        QCOMPARE(notices.takeFirst().at(0).toStringList().size(), 2);
        QVERIFY(!source.isFetching());
        QCOMPARE(source.eventColor(), u"#3daee9"_s);
        QCOMPARE(source.sendCommand(), u"send-trip --to phone"_s);
    }

    void readsTheAuthHeaderFile()
    {
        QTemporaryFile file;
        QVERIFY(file.open());
        file.write("Basic Y21vczpzZWNyZXQ=\n");
        file.close();
        QCOMPARE(HomeFeed::FeedSource::readAuthHeader(file.fileName()), QByteArray("Basic Y21vczpzZWNyZXQ="));
        QVERIFY(HomeFeed::FeedSource::readAuthHeader(file.fileName() + u".missing"_s).isEmpty());
    }

    void fetchesWithAnAuthHeaderFileSet()
    {
        configure(fixtureUrl(u"feed.json"_s), u"#3daee9"_s);
        KConfigGroup general = KSharedConfig::openConfig(u"plasma-calendar-homefeedrc"_s, KConfig::NoGlobals)->group(u"General"_s);
        general.writeEntry("AuthHeaderFile", u"/nonexistent/home-feed-auth"_s);
        syncToDisk(general);
        HomeFeed::FeedSource source;
        QSignalSpy fetched(&source, &HomeFeed::FeedSource::eventsFetched);
        QVERIFY(fetched.wait());
        QCOMPARE(fetched.takeFirst().at(0).value<QList<HomeFeed::FeedEvent>>().size(), 8);
        general.deleteEntry("AuthHeaderFile");
        syncToDisk(general);
    }

    void staysOfflineWithoutAUrl()
    {
        configure(QString(), QString());
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"No FeedUrl configured"_s));
        HomeFeed::FeedSource source;
        QVERIFY(!source.isFetching());
    }

    void reportsNothingWhenTheFetchFails()
    {
        configure(fixtureUrl(u"missing.json"_s), QString());
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Feed fetch failed"_s));
        HomeFeed::FeedSource source;
        QSignalSpy fetched(&source, &HomeFeed::FeedSource::eventsFetched);
        QTRY_VERIFY(!source.isFetching());
        QCOMPARE(fetched.size(), 0);
    }

    void reportsNothingForARejectedDocument()
    {
        configure(fixtureUrl(u"rejected.json"_s), QString());
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"Feed rejected"_s));
        HomeFeed::FeedSource source;
        QSignalSpy fetched(&source, &HomeFeed::FeedSource::eventsFetched);
        QTRY_VERIFY(!source.isFetching());
        QCOMPARE(fetched.size(), 0);
    }

private:
    static QString fixtureUrl(const QString &name)
    {
        return QUrl::fromLocalFile(QStringLiteral(FIXTURE_DIR) + u'/' + name).toString();
    }

    static void configure(const QString &feedUrl, const QString &eventColor, const QString &sendCommand = QString())
    {
        KConfigGroup general = KSharedConfig::openConfig(u"plasma-calendar-homefeedrc"_s, KConfig::NoGlobals)->group(u"General"_s);
        general.writeEntry("FeedUrl", feedUrl);
        general.writeEntry("EventColor", eventColor);
        general.writeEntry("SendCommand", sendCommand);
        syncToDisk(general);
    }
};

QTEST_GUILESS_MAIN(FeedSourceTest)

#include "feedsourcetest.moc"
