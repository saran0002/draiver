#pragma once

#include "core/video.h"

#include <QObject>
#include <QStringList>

namespace draiver {

/// Search history, watch history and favorites in one atomic JSON file.
class LibraryStore : public QObject {
    Q_OBJECT
public:
    static constexpr int MaxSearches = 30;
    static constexpr int MaxHistory = 200;

    explicit LibraryStore(const QString &filePath, QObject *parent = nullptr);

    QStringList searches() const { return m_searches; }
    QList<Video> history() const { return m_history; }
    QList<Video> favorites() const { return m_favorites; }

    void addSearch(const QString &query);
    void clearSearches();
    void addToHistory(const Video &video);
    void clearHistory();
    bool isFavorite(const QString &videoId) const;
    void toggleFavorite(const Video &video);

signals:
    void searchesChanged();
    void historyChanged();
    void favoritesChanged();
    void saveFailed();

private:
    void load();
    void save();

    QString m_path;
    QStringList m_searches;
    QList<Video> m_history;
    QList<Video> m_favorites;
};

} // namespace draiver
