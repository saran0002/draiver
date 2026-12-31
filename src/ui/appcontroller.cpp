#include "ui/appcontroller.h"

#include <QCoreApplication>
#include <QQmlEngine>

namespace draiver {

using youtube::ErrorKind;

AppController::AppController(AppSettings *settings, LibraryStore *store,
                             std::unique_ptr<PlatformBridge> bridge, QObject *parent)
    : QObject(parent), m_settings(settings), m_store(store), m_player(std::move(bridge))
{
    m_client.setApiKey(m_settings->effectiveApiKey());
    m_history.reset(m_store->history());
    m_favorites.reset(m_store->favorites());

    connect(&m_client, &youtube::Client::busyChanged, this, &AppController::busyChanged);
    connect(&m_client, &youtube::Client::resultsReady, this,
            [this](const QList<Video> &videos, bool append) {
                if (append)
                    m_results.append(videos);
                else
                    m_results.reset(videos);
                m_searched = true;
                emit resultsChanged();
            });
    connect(&m_client, &youtube::Client::failed, this, &AppController::setError);

    connect(m_store, &LibraryStore::searchesChanged, this, &AppController::recentSearchesChanged);
    connect(m_store, &LibraryStore::historyChanged, this,
            [this] { m_history.reset(m_store->history()); });
    connect(m_store, &LibraryStore::favoritesChanged, this, [this] {
        m_favorites.reset(m_store->favorites());
        emit currentChanged();
    });
    connect(m_store, &LibraryStore::saveFailed, this,
            [this] { emit notify(tr("Could not save data on this device")); });

    connect(m_settings, &AppSettings::apiKeyChanged, this, [this] {
        m_client.setApiKey(m_settings->effectiveApiKey());
        setError(ErrorKind::None);
        emit apiKeyChanged();
    });
    connect(m_settings, &AppSettings::themeChanged, this, &AppController::themeChanged);
    connect(m_settings, &AppSettings::languageChanged, this, &AppController::applyLanguage);
    applyLanguage();
}

void AppController::applyLanguage()
{
    const QString code = AppSettings::resolveLanguage(m_settings->language(), QLocale::system().name());
    QCoreApplication::removeTranslator(&m_translator);
    // Source strings are English; draiver_en.qm only exists for completeness.
    if (m_translator.load(QStringLiteral(":/i18n/draiver_") + code + QStringLiteral(".qm")))
        QCoreApplication::installTranslator(&m_translator);
    m_locale = QLocale(code);
    for (VideoListModel *model : {&m_results, &m_history, &m_favorites})
        model->setLocale(m_locale);
    if (m_engine)
        m_engine->retranslate();
    emit languageChanged();
    emit errorChanged();
    emit currentChanged();
    emit playersChanged();
}

QString AppController::error() const
{
    switch (m_error) {
    case ErrorKind::None: return {};
    case ErrorKind::MissingKey: return tr("Add a YouTube Data API key in Settings to search.");
    case ErrorKind::Offline: return tr("No internet connection. Check your network and try again.");
    case ErrorKind::Timeout: return tr("YouTube did not respond in time.");
    case ErrorKind::Tls: return tr("Could not establish a secure connection.");
    case ErrorKind::InvalidKey: return tr("The API key is invalid. Check it in Settings.");
    case ErrorKind::Quota: return tr("The daily YouTube API quota is used up. Try again later.");
    case ErrorKind::Forbidden: return tr("Access denied. Check the API key restrictions.");
    case ErrorKind::BadRequest: return tr("YouTube rejected the request.");
    case ErrorKind::Server: return tr("YouTube is temporarily unavailable.");
    case ErrorKind::Parse: return tr("Received an unexpected response.");
    case ErrorKind::ChannelNotFound: return tr("No channel with this name was found.");
    }
    return {};
}

void AppController::setError(ErrorKind kind)
{
    m_error = kind;
    emit errorChanged();
}

void AppController::search(const QString &query, bool byChannel, const QString &order)
{
    if (query.trimmed().isEmpty())
        return;
    setError(ErrorKind::None);
    m_results.reset({});
    m_searched = false;
    m_store->addSearch(query);
    m_client.search(query, byChannel ? youtube::Client::Mode::Channel : youtube::Client::Mode::Videos,
                    order, m_locale.name().left(2));
    emit resultsChanged();
}

void AppController::loadMore()
{
    if (m_error != ErrorKind::None)
        return; // wait for an explicit retry instead of hammering the API
    m_client.loadMore();
}

void AppController::retry()
{
    setError(ErrorKind::None);
    m_client.retry();
}

void AppController::select(const QString &videoId)
{
    for (const VideoListModel *model : {&m_results, &m_history, &m_favorites}) {
        if (const Video *v = model->find(videoId)) {
            m_current = *v;
            emit currentChanged();
            emit playersChanged();
            return;
        }
    }
}

QVariantMap AppController::current() const
{
    return {
        {"videoId", m_current.id},
        {"title", m_current.title},
        {"channel", m_current.channelTitle},
        {"description", m_current.description},
        {"thumbnail", m_current.thumbnailUrl},
        {"duration", m_current.live ? tr("LIVE") : formatDuration(m_current.durationSeconds)},
        {"details", VideoListModel::detailsText(m_current, m_locale)},
        {"favorite", m_store->isFavorite(m_current.id)},
    };
}

QVariantList AppController::players() const
{
    QVariantList out;
    for (const PlayerService::Target &t : m_player.targets()) {
        QString label;
        if (t.key == u"youtube") label = tr("YouTube app");
        else if (t.key == u"vlc") label = QStringLiteral("VLC");
        else if (t.key == u"mpv") label = QStringLiteral("mpv");
        else if (t.key == u"chooser") label = tr("Choose an app…");
        else label = tr("Browser");
        out << QVariantMap{{"key", t.key}, {"label", label}, {"installed", t.installed}};
    }
    return out;
}

void AppController::openIn(const QString &playerKey)
{
    switch (m_player.open(playerKey, m_current.id, tr("Open video with"))) {
    case PlayerService::Result::Opened:
        m_store->addToHistory(m_current);
        break;
    case PlayerService::Result::NotInstalled:
        emit notify(tr("This player is not installed."));
        break;
    case PlayerService::Result::InvalidVideo:
    case PlayerService::Result::Failed:
        emit notify(tr("Could not open the video."));
        break;
    }
}

bool AppController::hasEmbeddedPlayer() const
{
#ifdef DRAIVER_HAS_WEBVIEW
    return true;
#else
    return false;
#endif
}

QString AppController::watchEmbedded()
{
    const QString html = PlayerService::embedHtml(m_current.id, PlayerService::embedBaseUrl());
    if (!html.isEmpty())
        m_store->addToHistory(m_current);
    return html;
}

void AppController::toggleFavorite()
{
    m_store->toggleFavorite(m_current);
}

QString AppController::version() const
{
    return QCoreApplication::applicationVersion();
}

} // namespace draiver
