#include "core/video.h"
#include "player/platformbridge.h"

#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>

namespace draiver {

namespace {

constexpr auto IntentClass = "android/content/Intent";
constexpr jint FlagActivityNewTask = 0x10000000;

QString packageFor(PlayerTarget target)
{
    switch (target) {
    case PlayerTarget::YouTube: return QStringLiteral("com.google.android.youtube");
    case PlayerTarget::Vlc: return QStringLiteral("org.videolan.vlc");
    case PlayerTarget::Mpv: return QStringLiteral("is.xyz.mpv");
    default: return {};
    }
}

QJniObject context()
{
    return QJniObject(QNativeInterface::QAndroidApplication::context());
}

class AndroidBridge : public PlatformBridge {
public:
    bool supports(PlayerTarget) const override { return true; }

    bool isInstalled(PlayerTarget target) const override
    {
        const QString pkg = packageFor(target);
        if (pkg.isEmpty())
            return true;
        QJniEnvironment env;
        const QJniObject pm = context().callObjectMethod(
            "getPackageManager", "()Landroid/content/pm/PackageManager;");
        // Visibility on Android 11+ is granted by <queries> in the manifest.
        const QJniObject launch = pm.callObjectMethod(
            "getLaunchIntentForPackage", "(Ljava/lang/String;)Landroid/content/Intent;",
            QJniObject::fromString(pkg).object<jstring>());
        return !env.checkAndClearExceptions() && launch.isValid();
    }

    bool open(PlayerTarget target, const QString &videoId, const QString &chooserTitle) override
    {
        QJniEnvironment env;
        const QJniObject uri = QJniObject::callStaticObjectMethod(
            "android/net/Uri", "parse", "(Ljava/lang/String;)Landroid/net/Uri;",
            QJniObject::fromString(watchUrl(videoId)).object<jstring>());
        const QJniObject action = QJniObject::getStaticObjectField(IntentClass, "ACTION_VIEW",
                                                                   "Ljava/lang/String;");
        QJniObject intent(IntentClass, "(Ljava/lang/String;Landroid/net/Uri;)V",
                          action.object<jstring>(), uri.object());

        const QString pkg = packageFor(target);
        if (!pkg.isEmpty()) {
            intent.callObjectMethod("setPackage", "(Ljava/lang/String;)Landroid/content/Intent;",
                                    QJniObject::fromString(pkg).object<jstring>());
        } else if (target == PlayerTarget::SystemChooser) {
            intent = QJniObject::callStaticObjectMethod(
                IntentClass, "createChooser",
                "(Landroid/content/Intent;Ljava/lang/CharSequence;)Landroid/content/Intent;",
                intent.object(), QJniObject::fromString(chooserTitle).object<jstring>());
        }
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", FlagActivityNewTask);
        context().callMethod<void>("startActivity", "(Landroid/content/Intent;)V", intent.object());
        // ActivityNotFoundException surfaces here.
        return !env.checkAndClearExceptions();
    }
};

} // namespace

std::unique_ptr<PlatformBridge> createPlatformBridge()
{
    return std::make_unique<AndroidBridge>();
}

} // namespace draiver
