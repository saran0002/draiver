// Development and CI host builds only: opens links in the default browser.
#include "core/video.h"
#include "player/platformbridge.h"

#include <QDesktopServices>
#include <QUrl>

namespace draiver {

namespace {

class DesktopBridge : public PlatformBridge {
public:
    bool supports(PlayerTarget t) const override { return t == PlayerTarget::Browser; }
    bool isInstalled(PlayerTarget) const override { return true; }
    bool open(PlayerTarget, const QString &videoId, const QString &) override
    {
        return QDesktopServices::openUrl(QUrl(watchUrl(videoId)));
    }
};

} // namespace

std::unique_ptr<PlatformBridge> createPlatformBridge()
{
    return std::make_unique<DesktopBridge>();
}

} // namespace draiver
