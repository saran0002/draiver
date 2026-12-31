#pragma once

#include "youtube/youtubeapi.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QSet>

class QNetworkReply;

namespace draiver::youtube {

/// Asynchronous search with pagination: search.list, then videos.list for
/// duration and statistics. A new search cancels the one in flight.
class Client : public QObject {
    Q_OBJECT
public:
    enum class Mode { Videos, Channel };

    explicit Client(QObject *parent = nullptr);

    void setApiKey(const QString &key) { m_apiKey = key.trimmed(); }
    void setBaseUrl(const QUrl &url) { m_base = url; }
    void setTimeoutMs(int ms) { m_timeoutMs = ms; }

    void search(const QString &query, Mode mode, const QString &order, const QString &language = {});
    void loadMore();
    /// Repeats the request that failed last.
    void retry();
    void cancel();

    bool busy() const { return m_busy; }
    bool hasMore() const { return !m_nextPageToken.isEmpty(); }

signals:
    void busyChanged();
    void resultsReady(const QList<draiver::Video> &videos, bool append);
    void failed(draiver::youtube::ErrorKind kind);

private:
    enum class Step { None, ResolveChannel, Search };

    void run(Step step);
    void fetchDetails(const SearchPage &page);
    void get(const QUrl &url, void (Client::*handler)(const QByteArray &));
    void handleChannel(const QByteArray &body);
    void handleSearch(const QByteArray &body);
    void handleVideos(const QByteArray &body);
    void fail(ErrorKind kind);
    void setBusy(bool busy);

    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QUrl m_base{QStringLiteral("https://www.googleapis.com/youtube/v3")};
    QString m_apiKey;
    SearchParams m_params;
    Mode m_mode = Mode::Videos;
    Step m_step = Step::None;
    QString m_nextPageToken; // token for the page after the last delivered one
    QString m_pendingToken;
    QSet<QString> m_seen;
    int m_timeoutMs = 15000;
    bool m_busy = false;
};

} // namespace draiver::youtube
