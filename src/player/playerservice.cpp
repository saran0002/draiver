#include "player/playerservice.h"

#include "core/video.h"

namespace draiver {

namespace {
constexpr PlayerTarget AllTargets[] = {PlayerTarget::YouTube, PlayerTarget::Vlc, PlayerTarget::Mpv,
                                       PlayerTarget::SystemChooser, PlayerTarget::Browser};
}

PlayerService::PlayerService(std::unique_ptr<PlatformBridge> bridge) : m_bridge(std::move(bridge)) {}

QString PlayerService::keyOf(PlayerTarget target)
{
    switch (target) {
    case PlayerTarget::YouTube: return QStringLiteral("youtube");
    case PlayerTarget::Vlc: return QStringLiteral("vlc");
    case PlayerTarget::Mpv: return QStringLiteral("mpv");
    case PlayerTarget::SystemChooser: return QStringLiteral("chooser");
    case PlayerTarget::Browser: return QStringLiteral("browser");
    }
    return {};
}

QList<PlayerService::Target> PlayerService::targets() const
{
    QList<Target> out;
    for (PlayerTarget t : AllTargets)
        if (m_bridge->supports(t))
            out.append({keyOf(t), m_bridge->isInstalled(t)});
    return out;
}

PlayerService::Result PlayerService::open(const QString &targetKey, const QString &videoId,
                                          const QString &chooserTitle)
{
    if (!isValidVideoId(videoId))
        return Result::InvalidVideo;
    for (PlayerTarget t : AllTargets) {
        if (keyOf(t) != targetKey || !m_bridge->supports(t))
            continue;
        if (!m_bridge->isInstalled(t))
            return Result::NotInstalled;
        return m_bridge->open(t, videoId, chooserTitle) ? Result::Opened : Result::Failed;
    }
    return Result::Failed;
}

QString PlayerService::embedHtml(const QString &videoId, const QUrl &baseUrl)
{
    if (!isValidVideoId(videoId))
        return {};
    const QString origin = baseUrl.toString(QUrl::FullyEncoded);
    return QStringLiteral(
               "<!doctype html><html><head>"
               "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
               "<meta name=\"referrer\" content=\"strict-origin-when-cross-origin\">"
               "<style>html,body{margin:0;height:100%;background:#000}iframe{border:0;width:100%;height:100%}</style>"
               "</head><body><iframe src=\"https://www.youtube.com/embed/%1?playsinline=1&rel=0&origin=%2\" "
               "referrerpolicy=\"strict-origin-when-cross-origin\" "
               "allow=\"autoplay; encrypted-media; picture-in-picture\" allowfullscreen></iframe></body></html>")
        .arg(videoId, origin);
}

} // namespace draiver
