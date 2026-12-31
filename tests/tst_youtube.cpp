#include "youtube/youtubeapi.h"

#include <QTest>
#include <QUrlQuery>

using namespace draiver;
using namespace draiver::youtube;

class TestYouTubeApi : public QObject {
    Q_OBJECT
private slots:
    void durations_data()
    {
        QTest::addColumn<QString>("iso");
        QTest::addColumn<qint64>("seconds");
        QTest::addColumn<QString>("text");
        QTest::newRow("seconds") << "PT9S" << qint64(9) << "0:09";
        QTest::newRow("minutes") << "PT4M13S" << qint64(253) << "4:13";
        QTest::newRow("hours") << "PT1H2M3S" << qint64(3723) << "1:02:03";
        QTest::newRow("days") << "P1DT1S" << qint64(86401) << "24:00:01";
        QTest::newRow("live") << "P0D" << qint64(0) << "0:00";
        QTest::newRow("garbage") << "4:13" << qint64(0) << "0:00";
    }
    void durations()
    {
        QFETCH(QString, iso);
        QFETCH(qint64, seconds);
        QFETCH(QString, text);
        QCOMPARE(parseIsoDuration(iso), seconds);
        QCOMPARE(formatDuration(seconds), text);
    }

    void videoIds()
    {
        QVERIFY(isValidVideoId("dQw4w9WgXcQ"));
        QVERIFY(!isValidVideoId("short"));
        QVERIFY(!isValidVideoId("dQw4w9WgXcQ\n"));
        QVERIFY(!isValidVideoId("dQw4w9&a=1\""));
    }

    void urlEncodesSpecialCharacters()
    {
        SearchParams p;
        p.query = "C++ & Qt #1 котики";
        p.pageToken = "CAUQAA";
        const QUrl url = searchUrl(QUrl("https://example.test/youtube/v3"), p);
        QCOMPARE(url.path(), "/youtube/v3/search");
        QVERIFY(url.toString(QUrl::FullyEncoded).contains("q=C%2B%2B%20%26%20Qt%20%231%20"));
        QCOMPARE(QUrlQuery(url).queryItemValue("q", QUrl::FullyDecoded), p.query);
        QCOMPARE(QUrlQuery(url).queryItemValue("pageToken"), "CAUQAA");
        QVERIFY(!QUrlQuery(url).hasQueryItem("key"));
    }

    void parsesSearchPage()
    {
        const auto page = parseSearch(R"({"nextPageToken":"N","items":[
            {"id":{"videoId":"aaaaaaaaaaa"}},{"id":{"videoId":"aaaaaaaaaaa"}},
            {"id":{"channelId":"UC1"}},{"id":{"videoId":"bad"}}]})");
        QVERIFY(page.ok);
        QCOMPARE(page.videoIds, QStringList{"aaaaaaaaaaa"});
        QCOMPARE(page.firstChannelId, "UC1");
        QCOMPARE(page.nextPageToken, "N");
        QVERIFY(!parseSearch("<html>").ok);
        QVERIFY(!parseSearch("{}").ok);
    }

    void parsesVideos()
    {
        const auto page = parseVideos(R"({"items":[{"id":"aaaaaaaaaaa",
          "snippet":{"title":"T & <b>","channelTitle":"C","publishedAt":"2024-01-02T03:04:05Z",
                     "liveBroadcastContent":"none","thumbnails":{"medium":{"url":"https:\/\/i\/m.jpg"}}},
          "contentDetails":{"duration":"PT2M"},"statistics":{"viewCount":"3000000000"}},
          {"id":"bbbbbbbbbbb","snippet":{"liveBroadcastContent":"live"},"statistics":{}}]})");
        QVERIFY(page.ok);
        QCOMPARE(page.videos.size(), 2);
        const Video &v = page.videos[0];
        QCOMPARE(v.title, "T & <b>");
        QCOMPARE(v.durationSeconds, 120);
        QCOMPARE(v.viewCount, 3000000000LL);
        QCOMPARE(v.thumbnailUrl, "https://i/m.jpg");
        QCOMPARE(v.publishedAt.date(), QDate(2024, 1, 2));
        QVERIFY(page.videos[1].live);
        QCOMPARE(page.videos[1].viewCount, -1);
    }

    void classifiesErrors()
    {
        QCOMPARE(classifyHttpError(403, R"({"error":{"errors":[{"reason":"quotaExceeded"}]}})"), ErrorKind::Quota);
        QCOMPARE(classifyHttpError(400, R"({"error":{"message":"API key not valid. Please pass a valid API key."}})"), ErrorKind::InvalidKey);
        QCOMPARE(classifyHttpError(400, R"({"error":{"details":[{"reason":"API_KEY_INVALID"}]}})"), ErrorKind::InvalidKey);
        QCOMPARE(classifyHttpError(403, "{}"), ErrorKind::Forbidden);
        QCOMPARE(classifyHttpError(429, ""), ErrorKind::Quota);
        QCOMPARE(classifyHttpError(503, "oops"), ErrorKind::Server);
        QCOMPARE(classifyHttpError(404, ""), ErrorKind::BadRequest);
    }
};

QTEST_GUILESS_MAIN(TestYouTubeApi)
#include "tst_youtube.moc"
