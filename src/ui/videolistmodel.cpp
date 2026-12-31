#include "ui/videolistmodel.h"

#include <QCoreApplication>

namespace draiver {

int VideoListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant VideoListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const Video &v = m_videos.at(index.row());
    switch (role) {
    case IdRole: return v.id;
    case TitleRole: return v.title;
    case ChannelRole: return v.channelTitle;
    case DurationRole: return v.live ? QString() : formatDuration(v.durationSeconds);
    case DetailsRole: return detailsText(v, m_locale);
    case ThumbnailRole: return v.thumbnailUrl;
    case LiveRole: return v.live;
    }
    return {};
}

QHash<int, QByteArray> VideoListModel::roleNames() const
{
    return {{IdRole, "videoId"},       {TitleRole, "title"},     {ChannelRole, "channel"},
            {DurationRole, "duration"}, {DetailsRole, "details"}, {ThumbnailRole, "thumbnail"},
            {LiveRole, "live"}};
}

void VideoListModel::reset(const QList<Video> &videos)
{
    beginResetModel();
    m_videos = videos;
    endResetModel();
    emit countChanged();
}

void VideoListModel::append(const QList<Video> &videos)
{
    if (videos.isEmpty())
        return;
    beginInsertRows({}, count(), count() + int(videos.size()) - 1);
    m_videos.append(videos);
    endInsertRows();
    emit countChanged();
}

const Video *VideoListModel::find(const QString &id) const
{
    for (const Video &v : m_videos)
        if (v.id == id)
            return &v;
    return nullptr;
}

void VideoListModel::setLocale(const QLocale &locale)
{
    m_locale = locale;
    if (count())
        emit dataChanged(index(0), index(count() - 1), {DetailsRole});
}

QString VideoListModel::detailsText(const Video &v, const QLocale &locale)
{
    QStringList parts;
    if (v.viewCount >= 0) {
        QString number;
        if (v.viewCount >= 1000000000)
            number = QCoreApplication::translate("Format", "%1B").arg(locale.toString(v.viewCount / 1e9, 'f', 1));
        else if (v.viewCount >= 1000000)
            number = QCoreApplication::translate("Format", "%1M").arg(locale.toString(v.viewCount / 1e6, 'f', 1));
        else if (v.viewCount >= 1000)
            number = QCoreApplication::translate("Format", "%1K").arg(locale.toString(v.viewCount / 1e3, 'f', 1));
        else
            number = locale.toString(v.viewCount);
        parts << QCoreApplication::translate("Format", "Views: %1").arg(number);
    }
    if (v.publishedAt.isValid())
        parts << locale.toString(v.publishedAt.toLocalTime().date(), QStringLiteral("d MMM yyyy"));
    return parts.join(QStringLiteral(" · "));
}

} // namespace draiver
