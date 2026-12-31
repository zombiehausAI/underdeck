#include "notify/notifications.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>

namespace {
constexpr int kKept = 30;
constexpr qsizetype kLongestLine = 4 * 1024 * 1024; // pictures travel inside notifications

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

// Bodies may carry a little markup; show the words only.
QString plain(QString text) {
    static const QRegularExpression tag(QStringLiteral("<[^>]*>"));
    text.remove(tag);
    text.replace("&lt;", "<").replace("&gt;", ">").replace("&quot;", "\"").replace("&apos;", "'");
    return text.replace("&amp;", "&").simplified().left(300);
}
}

std::optional<Notification> parseNotification(const QByteArray &line) {
    const QJsonObject message = QJsonDocument::fromJson(line).object();
    if (message.value("member").toString() != u"Notify"
        || message.value("interface").toString() != u"org.freedesktop.Notifications") {
        return std::nullopt;
    }
    // App, the id it replaces, icon, summary, body, actions, hints, timeout.
    const QJsonArray data = message.value("payload").toObject().value("data").toArray();
    if (data.size() < 5) {
        return std::nullopt;
    }
    Notification out{plain(data[0].toString()), plain(data[3].toString()), plain(data[4].toString()),
                     uint(data[1].toInteger())};
    if (out.title.isEmpty() && out.body.isEmpty()) {
        return std::nullopt;
    }
    return out;
}

Notifications::Notifications(QStringList command, QObject *parent) : QObject(parent), m_command(std::move(command)) {
    if (m_command.isEmpty()) {
        m_command = {"busctl", "--user", "monitor", "--json=short",
                     "--match=type='method_call',interface='org.freedesktop.Notifications',member='Notify'"};
    }
    connect(&m_monitor, &QProcess::readyReadStandardOutput, this, &Notifications::read);
    m_enabled = settings().value("notifications/enabled", false).toBool();
    if (m_enabled) {
        listen();
    }
}

Notifications::~Notifications() {
    stop();
}

void Notifications::setEnabled(bool on) {
    if (on == m_enabled) {
        return;
    }
    m_enabled = on;
    settings().setValue("notifications/enabled", on);
    if (on) {
        listen();
    } else {
        stop();
        clear();
    }
    emit enabledChanged();
}

void Notifications::listen() {
    m_pending.clear();
    m_monitor.start(m_command.first(), m_command.mid(1), QIODevice::ReadOnly);
}

void Notifications::stop() {
    if (m_monitor.state() != QProcess::NotRunning) {
        m_monitor.kill();
        m_monitor.waitForFinished(1000);
    }
}

void Notifications::read() {
    m_pending += m_monitor.readAllStandardOutput();
    for (qsizetype end = m_pending.indexOf('\n'); end >= 0; end = m_pending.indexOf('\n')) {
        if (const auto notification = parseNotification(m_pending.left(end))) {
            add(*notification);
        }
        m_pending.remove(0, end + 1);
    }
    if (m_pending.size() > kLongestLine) {
        m_pending.clear();
    }
}

void Notifications::add(const Notification &notification) {
    // A progress notice updates itself many times; keep only its latest state.
    if (notification.replaces) {
        for (qsizetype i = 0; i < m_items.size(); ++i) {
            const QVariantMap old = m_items[i].toMap();
            if (old.value("app") == notification.app && old.value("replaces").toUInt() == notification.replaces) {
                m_items.removeAt(i);
                break;
            }
        }
    }
    m_items.prepend(QVariantMap{{"app", notification.app}, {"title", notification.title},
                                {"body", notification.body}, {"replaces", notification.replaces},
                                {"time", QDateTime::currentDateTime()}});
    while (m_items.size() > kKept) {
        m_items.removeLast();
    }
    emit changed();
}

void Notifications::clear() {
    if (!m_items.isEmpty()) {
        m_items.clear();
        emit changed();
    }
}
