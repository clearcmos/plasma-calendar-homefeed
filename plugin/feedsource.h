// SPDX-License-Identifier: MIT
#pragma once

#include "feedparser.h"

#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>

#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>

class QNetworkReply;

namespace HomeFeed
{

// Fetches the feed named by plasma-calendar-homefeedrc [General] FeedUrl on
// construction and every RefreshMinutes, and reports each document that
// parses. A failed fetch or a rejected document is only logged, so consumers
// keep what they had. Shared by the clock plugin and the panel applet.
class FeedSource : public QObject
{
    Q_OBJECT

public:
    explicit FeedSource(QObject *parent = nullptr);
    ~FeedSource() override;

    void refresh();
    bool isFetching() const;
    const QString &eventColor() const;
    // [General] SendCommand, the applet's send buttons; empty hides them.
    const QString &sendCommand() const;
    // The trimmed contents of an AuthHeaderFile, sent as the Authorization
    // header; empty when the file is missing, unreadable, or blank.
    static QByteArray readAuthHeader(const QString &path);

Q_SIGNALS:
    // [General] changed: events from the old settings no longer apply. A fetch
    // with the new settings follows.
    void settingsChanged();
    void eventsFetched(const QList<HomeFeed::FeedEvent> &events);
    // Emitted with every accepted document, before eventsFetched.
    void noticesFetched(const QStringList &notices);

private:
    void readSettings(const KConfigGroup &group);
    void onReplyFinished(QNetworkReply *reply);

    KSharedConfig::Ptr m_config;
    KConfigWatcher::Ptr m_configWatcher;
    QUrl m_feedUrl;
    QString m_eventColor;
    QString m_sendCommand;
    QString m_authHeaderFile;
    bool m_warnedMissingUrl = false;
    bool m_warnedMissingAuth = false;

    QNetworkAccessManager m_network;
    QNetworkReply *m_pendingReply = nullptr;
    QTimer m_refreshTimer;
};

}
