#include "youtube/youtubeclient.h"

#include <QNetworkReply>
#include <QNetworkRequest>

namespace draiver::youtube {

Client::Client(QObject *parent) : QObject(parent) {}

void Client::search(const QString &query, Mode mode, const QString &order, const QString &language)
{
    cancel();
    m_params = {};
    m_params.query = query.trimmed();
    m_params.order = order.isEmpty() ? QStringLiteral("relevance") : order;
    m_params.language = language;
    m_mode = mode;
    m_nextPageToken.clear();
    m_seen.clear();
    m_step = Step::None;
    if (m_params.query.isEmpty())
        return;
    run(mode == Mode::Channel ? Step::ResolveChannel : Step::Search);
}

void Client::loadMore()
{
    if (m_busy || m_nextPageToken.isEmpty())
        return;
    m_params.pageToken = m_nextPageToken;
    run(Step::Search);
}

void Client::retry()
{
    if (!m_busy && m_step != Step::None)
        run(m_step);
}

void Client::cancel()
{
    if (m_reply) {
        QNetworkReply *reply = m_reply;
        m_reply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
    setBusy(false);
}

void Client::run(Step step)
{
    m_step = step;
    if (m_apiKey.isEmpty()) {
        fail(ErrorKind::MissingKey);
        return;
    }
    setBusy(true);
    if (step == Step::ResolveChannel) {
        SearchParams p;
        p.query = m_params.query;
        p.type = QStringLiteral("channel");
        p.maxResults = 1;
        get(searchUrl(m_base, p), &Client::handleChannel);
    } else {
        get(searchUrl(m_base, m_params), &Client::handleSearch);
    }
}

void Client::get(const QUrl &url, void (Client::*handler)(const QByteArray &))
{
    QNetworkRequest request(url);
    // The key travels in a header so it never appears in logged URLs.
    request.setRawHeader("X-Goog-Api-Key", m_apiKey.toUtf8());
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(m_timeoutMs);
    QNetworkReply *reply = m_network.get(request);
    m_reply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply, handler] {
        reply->deleteLater();
        if (reply != m_reply)
            return;
        m_reply = nullptr;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray body = reply->readAll();

        if (status >= 400) {
            fail(classifyHttpError(status, body));
            return;
        }
        switch (reply->error()) {
        case QNetworkReply::NoError:
            (this->*handler)(body);
            return;
        case QNetworkReply::OperationCanceledError: // transfer timeout
        case QNetworkReply::TimeoutError:
            fail(ErrorKind::Timeout);
            return;
        case QNetworkReply::SslHandshakeFailedError:
            fail(ErrorKind::Tls);
            return;
        default:
            fail(ErrorKind::Offline);
        }
    });
}

void Client::handleChannel(const QByteArray &body)
{
    const SearchPage page = parseSearch(body);
    if (!page.ok)
        return fail(ErrorKind::Parse);
    if (page.firstChannelId.isEmpty())
        return fail(ErrorKind::ChannelNotFound);
    m_params.channelId = page.firstChannelId;
    m_params.query.clear();
    // Without a text query "relevance" is meaningless: show newest first.
    if (m_params.order == u"relevance")
        m_params.order = QStringLiteral("date");
    m_step = Step::Search;
    get(searchUrl(m_base, m_params), &Client::handleSearch);
}

void Client::handleSearch(const QByteArray &body)
{
    const SearchPage page = parseSearch(body);
    if (!page.ok)
        return fail(ErrorKind::Parse);
    fetchDetails(page);
}

void Client::fetchDetails(const SearchPage &page)
{
    m_pendingToken = page.nextPageToken;
    QStringList fresh;
    for (const QString &id : page.videoIds)
        if (!m_seen.contains(id))
            fresh << id;
    if (fresh.isEmpty()) {
        const bool append = !m_params.pageToken.isEmpty();
        m_nextPageToken = m_pendingToken;
        setBusy(false);
        emit resultsReady({}, append);
        return;
    }
    get(videosUrl(m_base, fresh), &Client::handleVideos);
}

void Client::handleVideos(const QByteArray &body)
{
    const VideoPage page = parseVideos(body);
    if (!page.ok)
        return fail(ErrorKind::Parse);
    for (const Video &v : page.videos)
        m_seen.insert(v.id);
    const bool append = !m_params.pageToken.isEmpty();
    m_nextPageToken = m_pendingToken;
    setBusy(false);
    emit resultsReady(page.videos, append);
}

void Client::fail(ErrorKind kind)
{
    setBusy(false);
    emit failed(kind);
}

void Client::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

} // namespace draiver::youtube
