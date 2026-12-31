#include "notify/notifications.h"

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

namespace {
QByteArray notify(const QByteArray &app, int replaces, const QByteArray &title, const QByteArray &body) {
    return "{\"type\":\"method_call\",\"interface\":\"org.freedesktop.Notifications\",\"member\":\"Notify\","
           "\"payload\":{\"type\":\"susssasa{sv}i\",\"data\":[\"" + app + "\"," + QByteArray::number(replaces)
           + ",\"icon\",\"" + title + "\",\"" + body + "\",[],{},5000]}}\n";
}
}

class NotificationsTest : public QObject {
    Q_OBJECT

private slots:
    void readsAMonitorLine() {
        const auto one = parseNotification(notify("Chat", 0, "Sam", "<b>hi</b> &amp; bye"));
        QVERIFY(one.has_value());
        QCOMPARE(one->app, "Chat");
        QCOMPARE(one->title, "Sam");
        QCOMPARE(one->body, "hi & bye");
        QVERIFY(!parseNotification("{\"member\":\"Hello\"}").has_value());
        QVERIFY(!parseNotification("not json").has_value());
    }

    void keepsNothingUntilAsked() {
        static QTemporaryDir home; // keeps the user's own settings out of the test
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, home.path());
        QFile feed(home.filePath("feed"));
        QVERIFY(feed.open(QIODevice::WriteOnly));
        feed.write(notify("Files", 7, "Copying", "10%") + notify("Chat", 0, "Sam", "hi")
                   + notify("Files", 7, "Copying", "90%"));
        feed.close();

        Notifications notifications({"cat", feed.fileName()});
        QVERIFY(!notifications.enabled());
        QTest::qWait(100);
        QVERIFY(notifications.items().isEmpty());
        notifications.setEnabled(true);
        QTRY_COMPARE(notifications.items().size(), 2); // the progress notice updated itself
        QCOMPARE(notifications.items().first().toMap().value("body").toString(), "90%");
        notifications.setEnabled(false);
        QVERIFY(notifications.items().isEmpty());
    }
};

QTEST_GUILESS_MAIN(NotificationsTest)
#include "test_notifications.moc"
