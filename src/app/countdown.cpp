#include "app/countdown.h"

Countdown::Countdown(QObject *parent) : QObject(parent) {
    m_timer.setInterval(200);
    connect(&m_timer, &QTimer::timeout, this, &Countdown::tick);
}

qint64 Countdown::elapsed() const {
    return m_banked + (m_running ? m_since.elapsed() : 0);
}

QString Countdown::text() const {
    // A countdown shows a second until it is wholly gone; a stopwatch only whole ones.
    const qint64 seconds = m_set ? (qMax<qint64>(0, m_set - elapsed()) + 999) / 1000 : elapsed() / 1000;
    const QString tail = QStringLiteral("%1:%2")
        .arg(seconds / 60 % 60, seconds < 3600 ? 1 : 2, 10, QLatin1Char('0'))
        .arg(seconds % 60, 2, 10, QLatin1Char('0'));
    return seconds < 3600 ? tail : QString::number(seconds / 3600) + u':' + tail;
}

void Countdown::add(int minutes) {
    if (m_finished || (!m_set && elapsed())) {
        clear(); // adding to a finished countdown or a stopwatch starts afresh
    }
    m_set += minutes * 60000LL;
    emit changed();
}

void Countdown::toggle() {
    if (m_finished) {
        clear();
        return;
    }
    if (m_running) {
        m_banked = elapsed();
        m_timer.stop();
    } else {
        m_since.start();
        m_timer.start();
    }
    m_running = !m_running;
    emit changed();
}

void Countdown::clear() {
    m_timer.stop();
    m_set = m_banked = 0;
    m_running = m_finished = false;
    emit changed();
}

void Countdown::tick() {
    if (m_set && elapsed() >= m_set) {
        m_timer.stop();
        m_banked = m_set;
        m_running = false;
        m_finished = true;
        emit done();
    }
    emit changed();
}
