#include "youtube/youtubeapi.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

namespace draiver::youtube {

namespace {

QUrl endpoint(const QUrl &base, const QString &name, const QList<std::pair<QString, QString>> &items)
{
    QUrl url(base);
    url.setPath(base.path() + u'/' + name);
    // Encode every value ourselves: QUrlQuery leaves '+' untouched, which
    // Google would decode as a space ("C++" must stay "C++").
    QStringList parts;
    for (const auto &[key, value] : items)
        parts << key + u'=' + QString::fromLatin1(QUrl::toPercentEncoding(value));
    url.setQuery(parts.join(u'&'), QUrl::StrictMode);
    return url;
}

QString bestThumbnail(const QJsonObject &thumbnails)
{
    for (const char *key : {"medium", "high", "default"}) {
        const QString url = thumbnails.value(QLatin1String(key)).toObject().value("url").toString();
        if (!url.isEmpty())
            return url;
    }
    return {};
}

} // namespace

QUrl searchUrl(const QUrl &base, const SearchParams &p)
{
    QList<std::pair<QString, QString>> q{
        {"part", "snippet"},
        {"type", p.type},
        {"maxResults", QString::number(qBound(1, p.maxResults, 50))},
        {"order", p.order},
    };
    if (!p.query.isEmpty())
        q.append({"q", p.query});
    if (!p.channelId.isEmpty())
        q.append({"channelId", p.channelId});
    if (!p.pageToken.isEmpty())
        q.append({"pageToken", p.pageToken});
    if (!p.language.isEmpty())
        q.append({"relevanceLanguage", p.language});
    return endpoint(base, "search", q);
}

QUrl videosUrl(const QUrl &base, const QStringList &ids)
{
    return endpoint(base, "videos",
                    {{"part", "snippet,contentDetails,statistics"}, {"id", ids.join(u',')}});
}

SearchPage parseSearch(const QByteArray &json)
{
    SearchPage page;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject() || !doc.object().value("items").isArray())
        return page;
    page.ok = true;
    page.nextPageToken = doc.object().value("nextPageToken").toString();
    const QJsonArray items = doc.object().value("items").toArray();
    for (const auto &item : items) {
        const QJsonObject id = item.toObject().value("id").toObject();
        const QString videoId = id.value("videoId").toString();
        if (isValidVideoId(videoId) && !page.videoIds.contains(videoId))
            page.videoIds << videoId;
        if (page.firstChannelId.isEmpty())
            page.firstChannelId = id.value("channelId").toString();
    }
    return page;
}

VideoPage parseVideos(const QByteArray &json)
{
    VideoPage page;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject() || !doc.object().value("items").isArray())
        return page;
    page.ok = true;
    const QJsonArray items = doc.object().value("items").toArray();
    for (const auto &value : items) {
        const QJsonObject item = value.toObject();
        const QJsonObject snippet = item.value("snippet").toObject();
        Video v;
        v.id = item.value("id").toString();
        if (!isValidVideoId(v.id))
            continue;
        v.title = snippet.value("title").toString();
        v.channelTitle = snippet.value("channelTitle").toString();
        v.channelId = snippet.value("channelId").toString();
        v.description = snippet.value("description").toString();
        v.thumbnailUrl = bestThumbnail(snippet.value("thumbnails").toObject());
        v.publishedAt = QDateTime::fromString(snippet.value("publishedAt").toString(), Qt::ISODate);
        v.live = snippet.value("liveBroadcastContent").toString() == u"live";
        v.durationSeconds = parseIsoDuration(
            item.value("contentDetails").toObject().value("duration").toString());
        // The API encodes 64-bit counters as strings.
        const QJsonValue views = item.value("statistics").toObject().value("viewCount");
        v.viewCount = views.isString() ? views.toString().toLongLong() : -1;
        page.videos << v;
    }
    return page;
}

ErrorKind classifyHttpError(int status, const QByteArray &body)
{
    const QJsonObject error = QJsonDocument::fromJson(body).object().value("error").toObject();
    QStringList reasons;
    for (const auto &e : error.value("errors").toArray())
        reasons << e.toObject().value("reason").toString();
    for (const auto &d : error.value("details").toArray())
        reasons << d.toObject().value("reason").toString();
    const QString message = error.value("message").toString();

    for (const QString &r : reasons) {
        if (r == u"quotaExceeded" || r == u"dailyLimitExceeded" || r == u"rateLimitExceeded"
            || r == u"RATE_LIMIT_EXCEEDED")
            return ErrorKind::Quota;
        if (r == u"keyInvalid" || r == u"keyExpired" || r == u"API_KEY_INVALID")
            return ErrorKind::InvalidKey;
    }
    if (message.contains(u"API key not valid", Qt::CaseInsensitive))
        return ErrorKind::InvalidKey;
    if (status == 429)
        return ErrorKind::Quota;
    if (status == 401 || status == 403)
        return ErrorKind::Forbidden;
    if (status >= 500)
        return ErrorKind::Server;
    return ErrorKind::BadRequest;
}

} // namespace draiver::youtube
