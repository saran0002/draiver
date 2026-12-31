// Objective-C++ bridge to UIKit. Built with ARC.
#include "core/video.h"
#include "player/platformbridge.h"

#import <UIKit/UIKit.h>

namespace draiver {

namespace {

NSURL *urlFor(PlayerTarget target, const QString &videoId)
{
    const QString web = watchUrl(videoId);
    switch (target) {
    case PlayerTarget::YouTube:
        return [NSURL URLWithString:(QStringLiteral("youtube://www.youtube.com/watch?v=") + videoId).toNSString()];
    case PlayerTarget::Vlc: {
        NSURLComponents *c = [[NSURLComponents alloc] init];
        c.scheme = @"vlc-x-callback";
        c.host = @"x-callback-url";
        c.path = @"/stream";
        c.queryItems = @[ [NSURLQueryItem queryItemWithName:@"url" value:web.toNSString()] ];
        return c.URL;
    }
    default:
        return [NSURL URLWithString:web.toNSString()];
    }
}

UIViewController *topViewController()
{
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class])
            continue;
        for (UIWindow *window in ((UIWindowScene *)scene).windows) {
            if (!window.isKeyWindow)
                continue;
            UIViewController *top = window.rootViewController;
            while (top.presentedViewController)
                top = top.presentedViewController;
            return top;
        }
    }
    // Apps without a scene manifest (Qt's default) still expose windows here.
    for (UIWindow *window in UIApplication.sharedApplication.windows) {
        if (window.rootViewController)
            return window.rootViewController;
    }
    return nil;
}

class IosBridge : public PlatformBridge {
public:
    // mpv has no official iOS application.
    bool supports(PlayerTarget target) const override { return target != PlayerTarget::Mpv; }

    bool isInstalled(PlayerTarget target) const override
    {
        if (target != PlayerTarget::YouTube && target != PlayerTarget::Vlc)
            return true;
        // Requires the schemes to be listed in LSApplicationQueriesSchemes.
        return [UIApplication.sharedApplication canOpenURL:urlFor(target, QStringLiteral("dQw4w9WgXcQ"))];
    }

    bool open(PlayerTarget target, const QString &videoId, const QString &) override
    {
        NSURL *url = urlFor(target, videoId);
        if (!url)
            return false;
        if (target != PlayerTarget::SystemChooser) {
            [UIApplication.sharedApplication openURL:url options:@{} completionHandler:nil];
            return true;
        }
        UIViewController *host = topViewController();
        if (!host)
            return false;
        UIActivityViewController *sheet =
            [[UIActivityViewController alloc] initWithActivityItems:@[ url ] applicationActivities:nil];
        // iPad presents the sheet as a popover and needs an anchor.
        sheet.popoverPresentationController.sourceView = host.view;
        sheet.popoverPresentationController.sourceRect =
            CGRectMake(CGRectGetMidX(host.view.bounds), CGRectGetMidY(host.view.bounds), 1, 1);
        [host presentViewController:sheet animated:YES completion:nil];
        return true;
    }
};

} // namespace

std::unique_ptr<PlatformBridge> createPlatformBridge()
{
    return std::make_unique<IosBridge>();
}

} // namespace draiver
