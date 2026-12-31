#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace draiver {

struct Video {
    QString id;
    QString title;
    QString channelTitle;
    QString channelId;
    QString description;
    QString thumbnailUrl;
    QDateTime publishedAt;
    qint64 durationSeconds = 0;
    qint64 viewCount = -1; // -1: hidden by the uploader
    bool live = false;

    QJsonObject toJson() const;
    static Video fromJson(const QJsonObject &o);
};

/// YouTube video identifiers are exactly 11 URL-safe characters.
bool isValidVideoId(const QString &id);
QString watchUrl(const QString &videoId);

/// Parses ISO 8601 durations as returned by the Data API (e.g. "P1DT2H3M4S").
/// Returns 0 for malformed input.
qint64 parseIsoDuration(const QString &iso);
/// 75 -> "1:15", 3723 -> "1:02:03"
QString formatDuration(qint64 seconds);

} // namespace draiver
