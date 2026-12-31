#include "input/remote.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QSettings>

namespace {
const QString kService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString kPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString kPortal = QStringLiteral("org.freedesktop.portal.RemoteDesktop");
const QString kRequest = QStringLiteral("org.freedesktop.portal.Request");
const QString kSession = QStringLiteral("org.freedesktop.portal.Session");
constexpr uint kKeyboard = 1, kPointer = 2, kUntilRevoked = 2;

QDBusMessage call(const QString &interface, const QString &method, const QString &path = kPath) {
    return QDBusMessage::createMethodCall(kService, path, interface, method);
}

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}
}

// A connection of its own, so that the name it gives the portal is heard before anything else.
Remote::Remote(QObject *parent)
    : QObject(parent),
      m_bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("underdeck-remote"))) {
    // So the desktop can say who is asking. Older portals do not have this, which is fine.
    QDBusMessage name = call(QStringLiteral("org.freedesktop.host.portal.Registry"), QStringLiteral("Register"));
    name << QStringLiteral("underdeck") << QVariantMap();
    m_bus.asyncCall(name);
}

Remote::~Remote() {
    close();
    QDBusConnection::disconnectFromBus(m_bus.name());
}

void Remote::setState(const QString &state) {
    if (m_state != state) {
        m_state = state;
        emit stateChanged();
    }
}

void Remote::forget() {
    if (!m_waiting.isEmpty()) {
        m_bus.disconnect(kService, m_waiting, kRequest, QStringLiteral("Response"), this,
                         SLOT(answered(uint,QVariantMap)));
        m_waiting.clear();
    }
    m_then = {};
}

void Remote::request(const QString &method, QVariantList arguments, QVariantMap options, Then then) {
    forget();
    const QString token = QStringLiteral("underdeck%1").arg(++m_requests);
    // The path is known beforehand, so the answer cannot arrive before anyone listens.
    QString sender = m_bus.baseService().mid(1);
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    m_waiting = QStringLiteral("%1/request/%2/%3").arg(kPath, sender, token);
    m_then = std::move(then);
    m_bus.connect(kService, m_waiting, kRequest, QStringLiteral("Response"), this,
                  SLOT(answered(uint,QVariantMap)));

    options.insert(QStringLiteral("handle_token"), token);
    arguments.append(options);
    QDBusMessage message = call(kPortal, method);
    message.setArguments(arguments);
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, attempt = m_attempt] {
        watcher->deleteLater();
        if (attempt == m_attempt && watcher->isError()) {
            forget();
            setState(QStringLiteral("unavailable"));
        }
    });
}

void Remote::answered(uint response, const QVariantMap &results) {
    const Then then = std::move(m_then);
    forget();
    if (response != 0) {
        close();
        setState(QStringLiteral("refused"));
    } else if (then) {
        then(results);
    }
}

void Remote::open() {
    if (m_state == QLatin1String("asking") || m_state == QLatin1String("ready")) {
        return;
    }
    setState(QStringLiteral("asking"));
    const QString token = QStringLiteral("underdeck_session%1").arg(++m_requests);
    request(QStringLiteral("CreateSession"), {}, {{QStringLiteral("session_handle_token"), token}},
            [this](const QVariantMap &results) {
                m_session = results.value(QStringLiteral("session_handle")).toString();
                m_bus.connect(kService, m_session, kSession, QStringLiteral("Closed"), this,
                              SLOT(sessionClosed()));
                select();
            });
}

void Remote::select() {
    QVariantMap options{{QStringLiteral("types"), kKeyboard | kPointer},
                        {QStringLiteral("persist_mode"), kUntilRevoked}};
    const QString token = settings().value(QStringLiteral("remote/token")).toString();
    if (!token.isEmpty()) {
        options.insert(QStringLiteral("restore_token"), token);
    }
    request(QStringLiteral("SelectDevices"), {QVariant::fromValue(QDBusObjectPath(m_session))}, options,
            [this](const QVariantMap &) { start(); });
}

void Remote::start() {
    request(QStringLiteral("Start"), {QVariant::fromValue(QDBusObjectPath(m_session)), QString()}, {},
            [this](const QVariantMap &results) {
                // A token works once: keep the new one.
                settings().setValue(QStringLiteral("remote/token"),
                                    results.value(QStringLiteral("restore_token")).toString());
                setState(QStringLiteral("ready"));
            });
}

void Remote::notify(const QString &method, const QVariantList &values, const QVariantMap &options) {
    if (m_state != QLatin1String("ready")) {
        return;
    }
    QDBusMessage message = call(kPortal, method);
    message << QVariant::fromValue(QDBusObjectPath(m_session)) << options;
    for (const QVariant &value : values) {
        message << value;
    }
    m_bus.send(message);
}

void Remote::key(int code, bool down) {
    if (m_state != QLatin1String("ready") || down == m_keys.contains(code)) {
        return;
    }
    down ? void(m_keys.insert(code)) : void(m_keys.remove(code));
    notify(QStringLiteral("NotifyKeyboardKeycode"), {code, uint(down)});
}

void Remote::button(int code, bool down) {
    if (m_state != QLatin1String("ready") || down == m_buttons.contains(code)) {
        return;
    }
    down ? void(m_buttons.insert(code)) : void(m_buttons.remove(code));
    notify(QStringLiteral("NotifyPointerButton"), {code, uint(down)});
}

void Remote::move(double dx, double dy) {
    notify(QStringLiteral("NotifyPointerMotion"), {dx, dy});
}

void Remote::scroll(double dx, double dy) {
    notify(QStringLiteral("NotifyPointerAxis"), {dx, dy});
}

void Remote::scrollEnd() {
    notify(QStringLiteral("NotifyPointerAxis"), {0.0, 0.0}, {{QStringLiteral("finish"), true}});
}

void Remote::close() {
    // Nothing must stay held down once the card is gone.
    for (const int code : QSet<int>(m_keys)) {
        key(code, false);
    }
    for (const int code : QSet<int>(m_buttons)) {
        button(code, false);
    }
    m_keys.clear();
    m_buttons.clear();
    ++m_attempt;
    forget();
    if (!m_session.isEmpty()) {
        m_bus.disconnect(kService, m_session, kSession, QStringLiteral("Closed"), this, SLOT(sessionClosed()));
        m_bus.send(call(kSession, QStringLiteral("Close"), m_session));
        m_session.clear();
    }
    setState(QStringLiteral("idle"));
}

// The desktop ended it, from its own indicator for instance.
void Remote::sessionClosed() {
    m_keys.clear();
    m_buttons.clear();
    m_session.clear();
    ++m_attempt;
    forget();
    setState(QStringLiteral("idle"));
}
