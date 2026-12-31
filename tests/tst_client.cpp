// Drives the real network client against a local HTTP server (test double only;
// the application itself never contains canned results).
#include "youtube/youtubeclient.h"

#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

using namespace draiver;
using namespace draiver::youtube;

class Server : public QTcpServer {
public:
    struct Reply { int status; QByteArray body; };
    QList<Reply> replies; // served in order; empty means "never answer"
    QList<QByteArray> requests;

    Server()
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            QTcpSocket *s = nextPendingConnection();
            connect(s, &QTcpSocket::readyRead, this, [this, s] {
                const QByteArray request = s->readAll();
                if (!request.contains("\r\n\r\n"))
                    return;
                requests << request;
                if (replies.isEmpty())
                    return;
                const Reply r = replies.takeFirst();
                s->write("HTTP/1.1 " + QByteArray::number(r.status) + " X\r\nConnection: close\r\nContent-Length: "
                         + QByteArray::number(r.body.size()) + "\r\n\r\n" + r.body);
                s->disconnectFromHost();
            });
        });
        listen(QHostAddress::LocalHost);
    }
    QUrl url() const { return QUrl(QStringLiteral("http://127.0.0.1:%1").arg(serverPort())); }
};

static const QByteArray Search1 = R"({"nextPageToken":"P2","items":[{"id":{"videoId":"aaaaaaaaaaa"}}]})";
static const QByteArray Videos1 = R"({"items":[{"id":"aaaaaaaaaaa","snippet":{"title":"One"}}]})";
static const QByteArray Search2 = R"({"items":[{"id":{"videoId":"aaaaaaaaaaa"}},{"id":{"videoId":"bbbbbbbbbbb"}}]})";
static const QByteArray Videos2 = R"({"items":[{"id":"bbbbbbbbbbb","snippet":{"title":"Two"}}]})";

class TestClient : public QObject {
    Q_OBJECT
    ErrorKind m_error = ErrorKind::None;
    QList<Video> m_videos;
    int m_results = 0;
    int m_failures = 0;

    void wire(Client &c, const QUrl &url)
    {
        m_error = ErrorKind::None;
        m_videos.clear();
        m_results = m_failures = 0;
        c.setBaseUrl(url);
        c.setApiKey("secret-key");
        connect(&c, &Client::resultsReady, this, [this](const QList<Video> &v, bool append) {
            if (!append)
                m_videos.clear();
            m_videos << v;
            ++m_results;
        });
        connect(&c, &Client::failed, this, [this](ErrorKind k) { m_error = k; ++m_failures; });
    }

private slots:
    void paginatesWithoutDuplicates()
    {
        Server server;
        server.replies = {{200, Search1}, {200, Videos1}, {200, Search2}, {200, Videos2}};
        Client c;
        wire(c, server.url());
        c.search("qt", Client::Mode::Videos, "relevance");
        QTRY_COMPARE(m_results, 1);
        QVERIFY(c.hasMore());
        c.loadMore();
        QTRY_COMPARE(m_results, 2);
        QCOMPARE(m_videos.size(), 2);
        QCOMPARE(m_videos[1].title, "Two");
        QVERIFY(!c.hasMore());
        QVERIFY(server.requests[2].contains("pageToken=P2"));
        QVERIFY(server.requests[3].contains("id=bbbbbbbbbbb "));
        QVERIFY(server.requests[0].toLower().contains("x-goog-api-key: secret-key"));
        QVERIFY(!server.requests[0].contains("key=secret-key"));
    }

    void searchesByChannel()
    {
        Server server;
        server.replies = {{200, R"({"items":[{"id":{"channelId":"UC123"}}]})"}, {200, Search1}, {200, Videos1}};
        Client c;
        wire(c, server.url());
        c.search("Some Author", Client::Mode::Channel, "relevance");
        QTRY_COMPARE(m_results, 1);
        QVERIFY(server.requests[0].contains("type=channel"));
        QVERIFY(server.requests[1].contains("channelId=UC123"));
        QVERIFY(server.requests[1].contains("order=date"));
    }

    void reportsMissingChannel()
    {
        Server server;
        server.replies = {{200, R"({"items":[]})"}};
        Client c;
        wire(c, server.url());
        c.search("nobody", Client::Mode::Channel, "date");
        QTRY_COMPARE(m_failures, 1);
        QCOMPARE(m_error, ErrorKind::ChannelNotFound);
    }

    void reportsHttpErrorAndRetries()
    {
        Server server;
        server.replies = {{403, R"({"error":{"errors":[{"reason":"quotaExceeded"}]}})"}, {200, Search1}, {200, Videos1}};
        Client c;
        wire(c, server.url());
        c.search("qt", Client::Mode::Videos, "date");
        QTRY_COMPARE(m_failures, 1);
        QCOMPARE(m_error, ErrorKind::Quota);
        QVERIFY(!c.busy());
        c.retry();
        QTRY_COMPARE(m_results, 1);
    }

    void reportsOffline()
    {
        QTcpServer closed;
        QVERIFY(closed.listen(QHostAddress::LocalHost));
        const quint16 port = closed.serverPort();
        closed.close();
        Client c;
        wire(c, QUrl(QStringLiteral("http://127.0.0.1:%1").arg(port)));
        c.search("qt", Client::Mode::Videos, "date");
        QTRY_COMPARE(m_failures, 1);
        QCOMPARE(m_error, ErrorKind::Offline);
    }

    void reportsTimeout()
    {
        Server server;
        Client c;
        wire(c, server.url());
        c.setTimeoutMs(200);
        c.search("qt", Client::Mode::Videos, "date");
        QTRY_COMPARE_WITH_TIMEOUT(m_failures, 1, 3000);
        QCOMPARE(m_error, ErrorKind::Timeout);
    }

    void requiresKey()
    {
        Client c;
        wire(c, QUrl("http://127.0.0.1:1"));
        c.setApiKey("  ");
        c.search("qt", Client::Mode::Videos, "date");
        QCOMPARE(m_error, ErrorKind::MissingKey);
    }

    void newSearchCancelsOldOne()
    {
        Server server;
        Client c;
        wire(c, server.url());
        c.search("first", Client::Mode::Videos, "date");
        QTRY_COMPARE(server.requests.size(), 1);
        server.replies = {{200, Search1}, {200, Videos1}};
        c.search("second", Client::Mode::Videos, "date");
        QTRY_COMPARE(m_results, 1);
        QCOMPARE(m_failures, 0);
    }
};

QTEST_GUILESS_MAIN(TestClient)
#include "tst_client.moc"
