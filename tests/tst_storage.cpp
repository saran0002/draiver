#include "storage/appsettings.h"
#include "storage/librarystore.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace draiver;

static Video video(const QString &id)
{
    Video v;
    v.id = id;
    v.title = "title " + id;
    v.durationSeconds = 61;
    v.viewCount = 5;
    return v;
}

class TestStorage : public QObject {
    Q_OBJECT
private slots:
    void persistsEverything()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("sub/library.json");
        {
            LibraryStore s(path);
            s.addSearch("Qt");
            s.addSearch("cmake");
            s.addSearch("  qt ");
            s.addToHistory(video("aaaaaaaaaaa"));
            s.addToHistory(video("bbbbbbbbbbb"));
            s.addToHistory(video("aaaaaaaaaaa"));
            s.toggleFavorite(video("ccccccccccc"));
        }
        LibraryStore s(path);
        QCOMPARE(s.searches(), (QStringList{"qt", "cmake"}));
        QCOMPARE(s.history().size(), 2);
        QCOMPARE(s.history().first().id, "aaaaaaaaaaa");
        QCOMPARE(s.history().first().durationSeconds, 61);
        QVERIFY(s.isFavorite("ccccccccccc"));
        s.toggleFavorite(video("ccccccccccc"));
        QVERIFY(!s.isFavorite("ccccccccccc"));
    }

    void limitsSize()
    {
        QTemporaryDir dir;
        LibraryStore s(dir.filePath("l.json"));
        for (int i = 0; i < LibraryStore::MaxSearches + 5; ++i)
            s.addSearch(QString::number(i));
        QCOMPARE(s.searches().size(), LibraryStore::MaxSearches);
        for (int i = 0; i < LibraryStore::MaxHistory + 5; ++i)
            s.addToHistory(video(QStringLiteral("%1").arg(i, 11, 10, QChar(u'0'))));
        QCOMPARE(s.history().size(), LibraryStore::MaxHistory);
    }

    void keepsCorruptFile()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("l.json");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{broken");
        f.close();
        LibraryStore s(path);
        QVERIFY(s.history().isEmpty());
        QVERIFY(QFile::exists(path + ".corrupt"));
    }

    void settings()
    {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("s.ini"), "built-in");
        QCOMPARE(s.effectiveApiKey(), "built-in");
        s.setApiKey(" mine ");
        QCOMPARE(s.effectiveApiKey(), "mine");
        s.setTheme("neon");
        QCOMPARE(s.theme(), "system");
        s.setTheme("dark");
        QCOMPARE(s.theme(), "dark");
        QCOMPARE(AppSettings::resolveLanguage("system", "uk_UA"), "uk");
        QCOMPARE(AppSettings::resolveLanguage("system", "ru_RU"), "ru");
        QCOMPARE(AppSettings::resolveLanguage("system", "de_DE"), "en");
        QCOMPARE(AppSettings::resolveLanguage("ru", "en_US"), "ru");
    }
};

QTEST_GUILESS_MAIN(TestStorage)
#include "tst_storage.moc"
