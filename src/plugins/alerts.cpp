#include "plugins/alerts.h"

#include <QTimer>

void Alerts::receive(const QVariantMap &message) {
    const QString id = message.value("id").toString().left(60);
    if (message.value("clear").toBool()) {
        remove(id);
        return;
    }
    QString level = message.value("level").toString();
    if (level != "warning" && level != "critical") {
        level = QStringLiteral("info");
    }
    QVariantMap alert{{"id", id},
                      {"level", level},
                      {"title", message.value("title").toString().left(80)},
                      {"text", message.value("text").toString().left(200)},
                      {"serial", ++m_serial}};
    const qsizetype at = indexOf(id);
    if (at >= 0) {
        m_list[at] = alert;
    } else {
        m_list.prepend(alert);
        if (m_list.size() > kMost) {
            m_list.removeLast();
        }
    }
    // A critical one stays until it is cleared or tapped; the others go by themselves.
    const double seconds = message.value("seconds", level == "critical" ? 0 : 8).toDouble();
    if (seconds > 0) {
        const quint64 serial = m_serial;
        QTimer::singleShot(int(qMin(seconds, 3600.0) * 1000), this, [this, id, serial] {
            const qsizetype now = indexOf(id);
            if (now >= 0 && m_list.at(now).toMap().value("serial").toULongLong() == serial) {
                remove(id);
            }
        });
    }
    emit changed();
}

void Alerts::remove(const QString &id) {
    const qsizetype at = indexOf(id);
    if (at >= 0) {
        m_list.removeAt(at);
        emit changed();
    }
}

void Alerts::clear() {
    if (!m_list.isEmpty()) {
        m_list.clear();
        emit changed();
    }
}

qsizetype Alerts::indexOf(const QString &id) const {
    for (qsizetype i = 0; i < m_list.size(); ++i) {
        if (m_list.at(i).toMap().value("id").toString() == id) {
            return i;
        }
    }
    return -1;
}
