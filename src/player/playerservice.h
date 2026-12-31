#pragma once

#include "player/platformbridge.h"

#include <QList>
#include <QUrl>

namespace draiver {

class PlayerService {
public:
    enum class Result { Opened, NotInstalled, InvalidVideo, Failed };

    struct Target {
        QString key;
        bool installed;
    };

    explicit PlayerService(std::unique_ptr<PlatformBridge> bridge);

    QList<Target> targets() const;
    Result open(const QString &targetKey, const QString &videoId, const QString &chooserTitle = {});

    /// Page hosting the official YouTube IFrame player. baseUrl is sent as
    /// Referer, which YouTube requires from embedding applications.
    static QString embedHtml(const QString &videoId, const QUrl &baseUrl);
    static QUrl embedBaseUrl() { return QUrl(QStringLiteral("https://io.github.saran0002.draiver")); }

    static QString keyOf(PlayerTarget target);

private:
    std::unique_ptr<PlatformBridge> m_bridge;
};

} // namespace draiver
