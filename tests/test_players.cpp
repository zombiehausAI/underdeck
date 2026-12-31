#include "media/players.h"

#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>
#include <QTest>

// A stand-in player. Run under dbus-run-session, away from the real ones.
class FakePlayer : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus MEMBER status)
    Q_PROPERTY(QVariantMap Metadata MEMBER metadata)
    Q_PROPERTY(qlonglong Position MEMBER position)
    Q_PROPERTY(bool CanGoNext MEMBER yes)
    Q_PROPERTY(bool CanSeek MEMBER yes)

public:
    explicit FakePlayer(QObject *parent) : QDBusAbstractAdaptor(parent) {}

    QString status = QStringLiteral("Playing");
    QVariantMap metadata{
        {"mpris:trackid", QVariant::fromValue(QDBusObjectPath("/track/1"))},
        {"xesam:title", "Song"},
        {"xesam:artist", QStringList{"One", "Two"}},
        {"mpris:length", qlonglong(200'000'000)},
    };
    qlonglong position = 5'000'000;
    bool yes = true;
    int nexts = 0;
    qlonglong sought = -1;

public slots:
    void Next() { ++nexts; }
    void SetPosition(const QDBusObjectPath &, qlonglong where) { sought = where; }
};

class PlayersTest : public QObject {
    Q_OBJECT

private slots:
    void readsControlsAndForgetsAPlayer() {
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "fake");
        QObject object;
        auto *fake = new FakePlayer(&object);
        QVERIFY(bus.registerObject("/org/mpris/MediaPlayer2", &object));

        Players players;
        QVERIFY(!players.current());
        QVERIFY(bus.registerService("org.mpris.MediaPlayer2.fake"));
        QTRY_VERIFY(players.current() && players.current()->title() == "Song");

        Player *player = players.current();
        QCOMPARE(player->artist(), "One, Two");
        QCOMPARE(player->length(), 200'000);
        QTRY_COMPARE(player->position(), 5'000);
        QVERIFY(player->playing());
        QVERIFY(player->canSeek());

        player->next();
        QTRY_COMPARE(fake->nexts, 1);
        player->seek(60'000);
        QTRY_COMPARE(fake->sought, 60'000'000);

        QVERIFY(bus.unregisterService("org.mpris.MediaPlayer2.fake"));
        QTRY_VERIFY(!players.current());
    }
};

QTEST_GUILESS_MAIN(PlayersTest)
#include "test_players.moc"
