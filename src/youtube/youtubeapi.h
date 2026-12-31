#pragma once

// Pure request building and response parsing for YouTube Data API v3.
// No networking here, so everything is unit-testable.

#include "core/video.h"

#include <QStringList>
#include <QUrl>

namespace draiver::youtube {

enum class ErrorKind {
    None,
    MissingKey,
    Offline,
    Timeout,
    Tls,
    InvalidKey,
    Quota,
    Forbidden,
    BadRequest,
    Server,
    Parse,
    ChannelNotFound
};

struct SearchParams {
    QString query;
    QString channelId;
    QString type = QStringLiteral("video"); // "video" or "channel"
    QString order = QStringLiteral("relevance"); // relevance | date | viewCount
    QString pageToken;
    QString language; // relevanceLanguage
    int maxResults = 20;
};

struct SearchPage {
    QStringList videoIds;
    QString firstChannelId;
    QString nextPageToken;
    bool ok = false;
};

struct VideoPage {
    QList<Video> videos;
    bool ok = false;
};

QUrl searchUrl(const QUrl &base, const SearchParams &p);
QUrl videosUrl(const QUrl &base, const QStringList &ids);
SearchPage parseSearch(const QByteArray &json);
VideoPage parseVideos(const QByteArray &json);
/// Maps an HTTP status and Google error body to an ErrorKind.
ErrorKind classifyHttpError(int status, const QByteArray &body);

} // namespace draiver::youtube
