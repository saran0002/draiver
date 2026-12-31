#include "player/playerservice.h"

#include <QTest>

using namespace draiver;

class FakeBridge : public PlatformBridge {
public:
    bool vlcInstalled = false;
    bool openResult = true;
    int opened = 0;
    bool supports(PlayerTarget t) const override { return t != PlayerTarget::Mpv; }
    bool isInstalled(PlayerTarget t) const override { return t != PlayerTarget::Vlc || vlcInstalled; }
    bool open(PlayerTarget, const QString &, const QString &) override { ++opened; return openResult; }
};

class TestPlayer : public QObject {
    Q_OBJECT
private slots:
    void handlesEveryOutcome()
    {
        auto owned = std::make_unique<FakeBridge>();
        FakeBridge *bridge = owned.get();
        PlayerService service(std::move(owned));
        using R = PlayerService::Result;

        QCOMPARE(service.targets().size(), 4);
        QCOMPARE(service.open("vlc", "dQw4w9WgXcQ"), R::NotInstalled);
        QCOMPARE(service.open("mpv", "dQw4w9WgXcQ"), R::Failed);
        QCOMPARE(service.open("youtube", "../../etc"), R::InvalidVideo);
        QCOMPARE(bridge->opened, 0);
        bridge->vlcInstalled = true;
        QCOMPARE(service.open("vlc", "dQw4w9WgXcQ"), R::Opened);
        bridge->openResult = false;
        QCOMPARE(service.open("chooser", "dQw4w9WgXcQ"), R::Failed);
    }

    void embedPageUsesOfficialPlayer()
    {
        const QString html = PlayerService::embedHtml("dQw4w9WgXcQ", PlayerService::embedBaseUrl());
        QVERIFY(html.contains("https://www.youtube.com/embed/dQw4w9WgXcQ?"));
        QVERIFY(html.contains("origin=https://io.github.saran0002.draiver"));
        QVERIFY(PlayerService::embedHtml("\"><script>", PlayerService::embedBaseUrl()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPlayer)
#include "tst_player.moc"
