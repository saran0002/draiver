#pragma once

#include "player/playerservice.h"
#include "storage/appsettings.h"
#include "storage/librarystore.h"
#include "ui/videolistmodel.h"
#include "youtube/youtubeclient.h"

#include <QTranslator>
#include <QVariantMap>

class QQmlEngine;

namespace draiver {

/// The single object QML talks to (context property "App").
class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(draiver::VideoListModel *results READ results CONSTANT)
    Q_PROPERTY(draiver::VideoListModel *history READ historyModel CONSTANT)
    Q_PROPERTY(draiver::VideoListModel *favorites READ favoritesModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY resultsChanged)
    Q_PROPERTY(bool searched READ searched NOTIFY resultsChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool needsApiKey READ needsApiKey NOTIFY apiKeyChanged)
    Q_PROPERTY(QString apiKey READ apiKey WRITE setApiKey NOTIFY apiKeyChanged)
    Q_PROPERTY(bool hasBuiltInKey READ hasBuiltInKey CONSTANT)
    Q_PROPERTY(QStringList recentSearches READ recentSearches NOTIFY recentSearchesChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)
    Q_PROPERTY(QVariantList players READ players NOTIFY playersChanged)
    Q_PROPERTY(bool hasEmbeddedPlayer READ hasEmbeddedPlayer CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)

public:
    AppController(AppSettings *settings, LibraryStore *store,
                  std::unique_ptr<PlatformBridge> bridge, QObject *parent = nullptr);

    void setEngine(QQmlEngine *engine) { m_engine = engine; }
    youtube::Client *client() { return &m_client; }

    VideoListModel *results() { return &m_results; }
    VideoListModel *historyModel() { return &m_history; }
    VideoListModel *favoritesModel() { return &m_favorites; }
    bool busy() const { return m_client.busy(); }
    bool hasMore() const { return m_client.hasMore(); }
    bool searched() const { return m_searched; }
    QString error() const;
    bool needsApiKey() const { return m_settings->effectiveApiKey().isEmpty(); }
    QString apiKey() const { return m_settings->userApiKey(); }
    void setApiKey(const QString &key) { m_settings->setApiKey(key); }
    bool hasBuiltInKey() const { return m_settings->hasBuiltInKey(); }
    QStringList recentSearches() const { return m_store->searches(); }
    QString theme() const { return m_settings->theme(); }
    void setTheme(const QString &t) { m_settings->setTheme(t); }
    QString language() const { return m_settings->language(); }
    void setLanguage(const QString &l) { m_settings->setLanguage(l); }
    QVariantMap current() const;
    QVariantList players() const;
    bool hasEmbeddedPlayer() const;
    QString version() const;

    Q_INVOKABLE void search(const QString &query, bool byChannel, const QString &order);
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void select(const QString &videoId);
    Q_INVOKABLE void openIn(const QString &playerKey);
    /// Returns the IFrame player page and records the view.
    Q_INVOKABLE QString watchEmbedded();
    Q_INVOKABLE QUrl embedBaseUrl() const { return PlayerService::embedBaseUrl(); }
    Q_INVOKABLE void toggleFavorite();
    Q_INVOKABLE void clearHistory() { m_store->clearHistory(); }
    Q_INVOKABLE void clearSearches() { m_store->clearSearches(); }
    Q_INVOKABLE void refreshPlayers() { emit playersChanged(); }

signals:
    void busyChanged();
    void resultsChanged();
    void errorChanged();
    void apiKeyChanged();
    void recentSearchesChanged();
    void themeChanged();
    void languageChanged();
    void currentChanged();
    void playersChanged();
    void notify(const QString &message);

private:
    void applyLanguage();
    void setError(youtube::ErrorKind kind);

    AppSettings *m_settings;
    LibraryStore *m_store;
    PlayerService m_player;
    youtube::Client m_client;
    VideoListModel m_results, m_history, m_favorites;
    QTranslator m_translator;
    QQmlEngine *m_engine = nullptr;
    QLocale m_locale;
    youtube::ErrorKind m_error = youtube::ErrorKind::None;
    Video m_current;
    bool m_searched = false;
};

} // namespace draiver
