#include "core/video.h"

#include <QRegularExpression>

namespace draiver {

QJsonObject Video::toJson() const
{
    return {
        {"id", id},
        {"title", title},
        {"channelTitle", channelTitle},
        {"channelId", channelId},
        {"description", description},
        {"thumbnailUrl", thumbnailUrl},
        {"publishedAt", publishedAt.toString(Qt::ISODate)},
        {"durationSeconds", durationSeconds},
        {"viewCount", viewCount},
        {"live", live},
    };
}

Video Video::fromJson(const QJsonObject &o)
{
    Video v;
    v.id = o.value("id").toString();
    v.title = o.value("title").toString();
    v.channelTitle = o.value("channelTitle").toString();
    v.channelId = o.value("channelId").toString();
    v.description = o.value("description").toString();
    v.thumbnailUrl = o.value("thumbnailUrl").toString();
    v.publishedAt = QDateTime::fromString(o.value("publishedAt").toString(), Qt::ISODate);
    v.durationSeconds = o.value("durationSeconds").toInteger();
    v.viewCount = o.value("viewCount").toInteger(-1);
    v.live = o.value("live").toBool();
    return v;
}

bool isValidVideoId(const QString &id)
{
    static const QRegularExpression re(QStringLiteral("\\A[A-Za-z0-9_-]{11}\\z"));
    return re.match(id).hasMatch();
}

QString watchUrl(const QString &videoId)
{
    return QStringLiteral("https://www.youtube.com/watch?v=") + videoId;
}

qint64 parseIsoDuration(const QString &iso)
{
    static const QRegularExpression re(QStringLiteral(
        "\\AP(?:(\\d+)W)?(?:(\\d+)D)?(?:T(?:(\\d+)H)?(?:(\\d+)M)?(?:(\\d+)S)?)?\\z"));
    const auto m = re.match(iso);
    if (!m.hasMatch())
        return 0;
    return m.captured(1).toLongLong() * 604800 + m.captured(2).toLongLong() * 86400
        + m.captured(3).toLongLong() * 3600 + m.captured(4).toLongLong() * 60
        + m.captured(5).toLongLong();
}

QString formatDuration(qint64 seconds)
{
    if (seconds < 0)
        seconds = 0;
    const qint64 h = seconds / 3600;
    const qint64 m = (seconds % 3600) / 60;
    const qint64 s = seconds % 60;
    const QChar zero = u'0';
    if (h > 0)
        return QStringLiteral("%1:%2:%3").arg(h).arg(m, 2, 10, zero).arg(s, 2, 10, zero);
    return QStringLiteral("%1:%2").arg(m).arg(s, 2, 10, zero);
}

} // namespace draiver
