#pragma once

#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QObject>
#include <QSet>
#include <QVariantMap>
#include <functional>

// Types and points for the user, through the desktop's remote control portal. The desktop asks
// the user to allow it, and hands out a token so that it need not ask every time.
class Remote : public QObject {
    Q_OBJECT
    // "idle", "asking", "ready", "refused" or "unavailable"
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)

public:
    explicit Remote(QObject *parent = nullptr);
    ~Remote() override;

    QString state() const { return m_state; }

    Q_INVOKABLE void open();
    Q_INVOKABLE void close(); // lets go of anything held, and ends the session
    // Codes are those of Linux's input events, KEY_* and BTN_*.
    Q_INVOKABLE void key(int code, bool down);
    Q_INVOKABLE void button(int code, bool down);
    Q_INVOKABLE void move(double dx, double dy);
    Q_INVOKABLE void scroll(double dx, double dy);
    Q_INVOKABLE void scrollEnd();

signals:
    void stateChanged();

private slots:
    void answered(uint response, const QVariantMap &results);
    void sessionClosed();

private:
    using Then = std::function<void(const QVariantMap &)>;
    // Calls a method that answers later, on a request object named after the token.
    void request(const QString &method, QVariantList arguments, QVariantMap options, Then then);
    void notify(const QString &method, const QVariantList &values, const QVariantMap &options = {});
    void select();
    void start();
    void setState(const QString &state);
    void forget(); // the request still waiting, if any

    QDBusConnection m_bus;
    QString m_state = QStringLiteral("idle"), m_session, m_waiting;
    Then m_then;
    QSet<int> m_keys, m_buttons; // held down
    int m_requests = 0;
    // Raised by close(), so that answers to an older attempt are not acted on.
    int m_attempt = 0;
};
