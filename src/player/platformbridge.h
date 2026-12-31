#pragma once

#include <QString>
#include <memory>

namespace draiver {

enum class PlayerTarget { YouTube, Vlc, Mpv, SystemChooser, Browser };

/// The only seam between shared C++ code and the operating system.
/// Implemented once per platform under src/platform/.
class PlatformBridge {
public:
    virtual ~PlatformBridge() = default;
    /// Whether the target makes sense on this OS at all.
    virtual bool supports(PlayerTarget target) const = 0;
    /// Whether the app or mechanism is currently available.
    virtual bool isInstalled(PlayerTarget target) const = 0;
    /// Hands the official watch URL of a validated video ID to the target.
    virtual bool open(PlayerTarget target, const QString &videoId, const QString &chooserTitle) = 0;
};

std::unique_ptr<PlatformBridge> createPlatformBridge();

} // namespace draiver
