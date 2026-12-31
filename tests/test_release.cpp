#include "app/release.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {
QByteArray github(const QByteArray &tag, const QByteArray &host = "github.com") {
    const auto asset = [&](const QByteArray &name) {
        return R"({"name":")" + name + R"(","browser_download_url":"https://)" + host + "/r/" + name + "\"}";
    };
    return R"({"tag_name":")" + tag + R"(","body":"notes","assets":[)" + asset("underdeck-0.2.0-x86_64.tar.gz")
        + "," + asset("SHA256SUMS") + "]}";
}

void write(const QString &path, const QByteArray &content) {
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}
}

class ReleaseTest : public QObject {
    Q_OBJECT

private slots:
    void offersOnlyANewerCompleteReleaseFromGitHub() {
        QCOMPARE(newerRelease(github("v0.2.0"), "0.1.0")->version, "0.2.0");
        QVERIFY(!newerRelease(github("v0.2.0"), "0.2.0"));
        QVERIFY(!newerRelease(github("v0.2.0"), "0.10.0"));
        QVERIFY(!newerRelease(github("v0.2.0", "evil.example"), "0.1.0"));
        QVERIFY(!newerRelease(github("v0.3.0"), "0.1.0")); // its package is for another version
        QVERIFY(!newerRelease("{}", "0.1.0"));
    }

    void matchesAFileToItsChecksum() {
        QTemporaryDir dir;
        write(dir.filePath("a.tar.gz"), "hello");
        const QByteArray sums = "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824  a.tar.gz\n";
        QVERIFY(listedIn(sums, dir.filePath("a.tar.gz")));
        write(dir.filePath("a.tar.gz"), "hellO");
        QVERIFY(!listedIn(sums, dir.filePath("a.tar.gz")));
    }
};

QTEST_GUILESS_MAIN(ReleaseTest)
#include "test_release.moc"
