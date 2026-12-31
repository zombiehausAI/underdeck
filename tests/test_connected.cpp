#include "extras/notes.h"
#include "extras/sysupdates.h"
#include "games/friends.h"
#include "home/assistant.h"
#include "rgb/openrgb.h"
#include "settings/accounts.h"

#include <QDataStream>
#include <QDir>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

// Answers HTTP requests from a table of paths, and remembers what was asked.
class Web : public QTcpServer {
public:
    QMap<QByteArray, QByteArray> pages;
    QList<QByteArray> asked;

    Web() {
        listen(QHostAddress::LocalHost);
        connect(this, &QTcpServer::newConnection, this, [this] {
            QTcpSocket *socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                const QByteArray request = socket->property("kept").toByteArray() + socket->readAll();
                socket->setProperty("kept", request);
                const qsizetype end = request.indexOf("\r\n\r\n");
                if (end < 0 || (request.startsWith("POST") && !request.endsWith("}"))) {
                    return;
                }
                asked << request;
                const QByteArray path = request.split(' ').value(1).split('?').value(0);
                const QByteArray body = pages.value(path, "{}");
                socket->write("HTTP/1.1 " + QByteArray(pages.contains(path) ? "200 OK" : "401 No")
                              + "\r\nConnection: close\r\nContent-Length: " + QByteArray::number(body.size())
                              + "\r\n\r\n" + body);
                socket->disconnectFromHost();
            });
        });
    }
    QString address() const { return QStringLiteral("http://127.0.0.1:%1").arg(serverPort()); }
};

class ConnectedTest : public QObject {
    Q_OBJECT

    QTemporaryDir m_home;

    static QByteArray text(const QByteArray &value) {
        QByteArray out;
        QDataStream stream(&out, QIODevice::WriteOnly);
        stream.setByteOrder(QDataStream::LittleEndian);
        stream << quint16(value.size());
        return out + value;
    }
    template <typename T>
    static QByteArray number(T value) {
        QByteArray out;
        QDataStream stream(&out, QIODevice::WriteOnly);
        stream.setByteOrder(QDataStream::LittleEndian);
        stream << value;
        return out;
    }
    // A device with one mode, one zone with a matrix, and two lights.
    static QByteArray device() {
        QByteArray data = number(quint32(0)) + number(quint32(1));
        for (int i = 0; i < 5; ++i) {
            data += text("x");
        }
        data += number(quint16(1)) + number(quint32(0)) + text("Direct") + QByteArray(36, 0)
            + number(quint16(1)) + QByteArray(4, 0);
        data += number(quint16(1)) + text("zone") + QByteArray(16, 0) + number(quint16(12)) + QByteArray(12, 0);
        data += number(quint16(2)) + text("a") + QByteArray(4, 0) + text("b") + QByteArray(4, 0);
        return data + number(quint16(2)) + QByteArray(8, 0);
    }

private slots:
    void initTestCase() {
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_home.path());
    }

    void readsWhatArchCheckUpdatesFound() {
        const QString pending = m_home.filePath("pending"), log = m_home.filePath("pacman.log");
        QFile file(pending);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("5 package update(s): run arch-update\n2 AUR update(s): run arch-update\n"
                   "1 new Arch news item(s): Something: important\n");
        file.close();
        const QStringList both{"2 AUR update(s)", "1 new Arch news item(s)"};
        QCOMPARE(pendingNotes(pending, log), both);
        const auto upgraded = [&](int days) {
            QFile entry(log);
            QVERIFY(entry.open(QIODevice::WriteOnly));
            entry.write("[" + QDateTime::currentDateTime().addDays(days).toString("yyyy-MM-ddTHH:mm:sstt").toUtf8()
                        + "] [PACMAN] starting full system upgrade\n");
        };
        upgraded(-1);
        QCOMPARE(pendingNotes(pending, log), both);
        upgraded(1); // upgraded since it looked, so what it saw is old news
        QVERIFY(pendingNotes(pending, log).isEmpty());
        QVERIFY(pendingNotes(m_home.filePath("none"), log).isEmpty());
    }

    void keepsNotes() {
        const QString file = m_home.filePath("a/notes.txt");
        Notes(file).setText("milk\neggs");
        QCOMPARE(Notes(file).text(), "milk\neggs");
    }

    void keysAreOnlyForTheUser() {
        Accounts::write("test/key", "secret");
        QCOMPARE(Accounts::read("test/key"), "secret");
        const QString file = QSettings("underdeck", "accounts").fileName();
        QVERIFY(!(QFile::permissions(file) & (QFile::ReadGroup | QFile::ReadOther)));
        Accounts::write("test/key", {});
        QVERIFY(Accounts::read("test/key").isEmpty());
    }

    void switchesAHome() {
        Web web;
        web.pages["/api/states"] = "[{\"entity_id\":\"light.desk\",\"state\":\"on\",\"attributes\":"
            "{\"friendly_name\":\"Desk\"}},{\"entity_id\":\"sensor.door\",\"state\":\"on\"}]";
        web.pages["/api/services/light/toggle"] = "[]";
        HomeAssistant home;
        QVERIFY(!home.connectTo("", "t").isEmpty());
        QVERIFY(!home.connectTo(web.address(), " ").isEmpty());
        QVERIFY(web.asked.isEmpty());
        QCOMPARE(home.connectTo(web.address(), "token"), QString());
        QTRY_COMPARE(home.choices().size(), 1); // the sensor cannot be pressed
        QVERIFY(web.asked.first().toLower().contains("authorization: bearer token")); // Qt versions differ in case
        home.toggle("light.desk");
        QCOMPARE(home.chosen().size(), 1);
        QVERIFY(home.chosen().first().toMap().value("on").toBool());
        home.press("light.desk");
        QTRY_VERIFY(web.asked.size() >= 3);
        QVERIFY(web.asked[1].startsWith("POST /api/services/light/toggle"));
        QVERIFY(web.asked[1].endsWith("{\"entity_id\":\"light.desk\"}"));
        home.forget();
        QVERIFY(!home.connected());
        QVERIFY(home.chosen().isEmpty());
    }

    void listsSteamFriends() {
        QDir().mkpath(m_home.filePath("config"));
        QFile users(m_home.filePath("config/loginusers.vdf"));
        QVERIFY(users.open(QIODevice::WriteOnly));
        users.write("\"users\"\n{\n\"76561190000000001\"\n{\n\"MostRecent\"\t\"0\"\n}\n"
                    "\"76561190000000002\"\n{\n\"MostRecent\"\t\"1\"\n}\n}\n");
        users.close();
        Web web;
        web.pages["/ISteamUser/GetFriendList/v1/"] = "{\"friendslist\":{\"friends\":[{\"steamid\":\"5\"}]}}";
        web.pages["/ISteamUser/GetPlayerSummaries/v2/"] = "{\"response\":{\"players\":["
            "{\"personaname\":\"Away\",\"personastate\":0},{\"personaname\":\"Idle\",\"personastate\":1},"
            "{\"personaname\":\"Zed\",\"personastate\":1,\"gameextrainfo\":\"Chess\"}]}}";
        web.pages["/ISteamUserStats/GetPlayerAchievements/v1/"] =
            "{\"playerstats\":{\"achievements\":[{\"achieved\":1},{\"achieved\":0}]}}";
        Friends friends(m_home.path(), QUrl(web.address()));
        friends.watch(true);
        QVERIFY(web.asked.isEmpty()); // no key, nothing sent
        QVERIFY(!friends.connectWith("short").isEmpty());
        QCOMPARE(friends.connectWith(QString(32, u'a')), QString());
        QTRY_COMPARE(friends.online().size(), 2);
        QCOMPARE(friends.online().first().toMap().value("name").toString(), "Zed");
        QVERIFY(web.asked.first().contains("steamid=76561190000000002"));
        friends.setGame("620");
        QTRY_COMPARE(friends.achievements(), "1 of 2");
        friends.setGame(QString());
        QVERIFY(friends.achievements().isEmpty());
        friends.forget();
        QVERIFY(friends.online().isEmpty());
    }

    void colourseveryLight() {
        QCOMPARE(lightCount(device()), 2);
        QCOMPARE(lightCount(device().left(40)), -1);

        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QByteArray received;
        connect(&server, &QTcpServer::newConnection, &server, [&] {
            QTcpSocket *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [&, socket] {
                received += socket->readAll();
                const auto reply = [socket](quint32 id, const QByteArray &data) {
                    socket->write("ORGB" + number(quint32(0)) + number(id) + number(quint32(data.size())) + data);
                };
                if (received.endsWith(number(quint32(0)) + number(quint32(0))) && received.count("ORGB") == 2) {
                    reply(0, number(quint32(1)));
                } else if (received.endsWith(number(quint32(1)) + number(quint32(0))) && received.count("ORGB") == 3) {
                    reply(1, device());
                }
            });
        });
        OpenRgb rgb(server.serverPort());
        QSignalSpy done(&rgb, &OpenRgb::changed);
        rgb.set("#ff8000");
        QTRY_COMPARE(done.size(), 1);
        QCOMPARE(rgb.status(), QString());
        const QByteArray colour("\xff\x80\x00\x00", 4);
        QTRY_VERIFY(received.endsWith(number(quint32(14)) + number(quint16(2)) + colour + colour));
    }
};

QTEST_GUILESS_MAIN(ConnectedTest)
#include "test_connected.moc"
