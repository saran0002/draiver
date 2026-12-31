#include "storage/librarystore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

namespace draiver {

namespace {

QList<Video> readVideos(const QJsonValue &value)
{
    QList<Video> out;
    for (const auto &item : value.toArray()) {
        const Video v = Video::fromJson(item.toObject());
        if (isValidVideoId(v.id))
            out << v;
    }
    return out;
}

QJsonArray writeVideos(const QList<Video> &videos)
{
    QJsonArray out;
    for (const Video &v : videos)
        out << v.toJson();
    return out;
}

qsizetype indexOfId(const QList<Video> &list, const QString &id)
{
    for (qsizetype i = 0; i < list.size(); ++i)
        if (list[i].id == id)
            return i;
    return -1;
}

} // namespace

LibraryStore::LibraryStore(const QString &filePath, QObject *parent)
    : QObject(parent), m_path(filePath)
{
    load();
}

void LibraryStore::addSearch(const QString &query)
{
    const QString q = query.trimmed();
    if (q.isEmpty())
        return;
    for (qsizetype i = m_searches.size() - 1; i >= 0; --i)
        if (m_searches[i].compare(q, Qt::CaseInsensitive) == 0)
            m_searches.removeAt(i);
    m_searches.prepend(q);
    while (m_searches.size() > MaxSearches)
        m_searches.removeLast();
    save();
    emit searchesChanged();
}

void LibraryStore::clearSearches()
{
    m_searches.clear();
    save();
    emit searchesChanged();
}

void LibraryStore::addToHistory(const Video &video)
{
    if (!isValidVideoId(video.id))
        return;
    const qsizetype i = indexOfId(m_history, video.id);
    if (i >= 0)
        m_history.removeAt(i);
    m_history.prepend(video);
    while (m_history.size() > MaxHistory)
        m_history.removeLast();
    save();
    emit historyChanged();
}

void LibraryStore::clearHistory()
{
    m_history.clear();
    save();
    emit historyChanged();
}

bool LibraryStore::isFavorite(const QString &videoId) const
{
    return indexOfId(m_favorites, videoId) >= 0;
}

void LibraryStore::toggleFavorite(const Video &video)
{
    if (!isValidVideoId(video.id))
        return;
    const qsizetype i = indexOfId(m_favorites, video.id);
    if (i >= 0)
        m_favorites.removeAt(i);
    else
        m_favorites.prepend(video);
    save();
    emit favoritesChanged();
}

void LibraryStore::load()
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    file.close();
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        // Keep the damaged file for diagnosis instead of overwriting it.
        QFile::remove(m_path + ".corrupt");
        QFile::rename(m_path, m_path + ".corrupt");
        return;
    }
    const QJsonObject root = doc.object();
    for (const auto &s : root.value("searches").toArray())
        m_searches << s.toString();
    m_history = readVideos(root.value("history"));
    m_favorites = readVideos(root.value("favorites"));
}

void LibraryStore::save()
{
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    const QJsonObject root{
        {"version", 1},
        {"searches", QJsonArray::fromStringList(m_searches)},
        {"history", writeVideos(m_history)},
        {"favorites", writeVideos(m_favorites)},
    };
    const QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        emit saveFailed();
}

} // namespace draiver
