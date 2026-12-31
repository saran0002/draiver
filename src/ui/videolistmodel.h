#pragma once

#include "core/video.h"

#include <QAbstractListModel>
#include <QLocale>
#include <functional>

namespace draiver {

class VideoListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Role { IdRole = Qt::UserRole + 1, TitleRole, ChannelRole, DurationRole, DetailsRole, ThumbnailRole, LiveRole };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_videos.size()); }
    void reset(const QList<Video> &videos);
    void append(const QList<Video> &videos);
    const Video *find(const QString &id) const;
    void setLocale(const QLocale &locale);

    /// Localized "1.2M views · 3 Jan 2024".
    static QString detailsText(const Video &v, const QLocale &locale);

signals:
    void countChanged();

private:
    QList<Video> m_videos;
    QLocale m_locale;
};

} // namespace draiver
