#include "twitch/events.h"

#include <QJsonDocument>

namespace {
// A socket may be let go of from inside its own signal.
void drop(std::unique_ptr<QWebSocket> &socket, QObject *receiver) {
    if (socket) {
        socket->disconnect(receiver);
        socket->abort();
        socket.release()->deleteLater();
    }
}
}

TwitchEvents::TwitchEvents(const QUrl &url, QObject *parent) : QObject(parent), m_url(url) {
    m_retry.setSingleShot(true);
    m_retry.setInterval(5000);
    connect(&m_retry, &QTimer::timeout, this, [this] { open(m_url); });
    m_silence.setSingleShot(true);
    connect(&m_silence, &QTimer::timeout, this, [this] { lost(m_socket.get()); });
}

TwitchEvents::~TwitchEvents() {
    stop();
}

void TwitchEvents::start() {
    m_wanted = true;
    if (!m_socket && !m_retry.isActive()) {
        open(m_url);
    }
}

void TwitchEvents::stop() {
    m_wanted = false;
    m_retry.stop();
    m_silence.stop();
    drop(m_socket, this);
    drop(m_next, this);
}

void TwitchEvents::open(const QUrl &url) {
    auto socket = std::make_unique<QWebSocket>();
    QWebSocket *raw = socket.get();
    connect(raw, &QWebSocket::textMessageReceived, this, [this, raw](const QString &text) { read(raw, text); });
    connect(raw, &QWebSocket::disconnected, this, [this, raw] { lost(raw); });
    connect(raw, &QWebSocket::errorOccurred, this, [this, raw] { lost(raw); });
    (m_socket ? m_next : m_socket) = std::move(socket);
    raw->open(url);
}

void TwitchEvents::lost(QWebSocket *which) {
    if (which && which == m_next.get()) {
        drop(m_next, this);
    } else if (which && which == m_socket.get()) {
        // Start over: a new session, subscribed afresh.
        m_silence.stop();
        drop(m_socket, this);
        drop(m_next, this);
        if (m_wanted) {
            m_retry.start();
        }
    }
}

void TwitchEvents::read(QWebSocket *from, const QString &text) {
    const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
    const QJsonObject payload = message.value("payload").toObject();
    const QString type = message.value("metadata").toObject().value("message_type").toString();
    const QJsonObject session = payload.value("session").toObject();
    if (m_silence.interval() > 0 && from == m_socket.get()) {
        m_silence.start(); // anything heard shows it is alive
    }
    if (type == u"session_welcome") {
        const int seconds = session.value("keepalive_timeout_seconds").toInt(10);
        m_silence.start(seconds * 1500);
        if (from == m_next.get()) {
            // Moved: the subscriptions came along.
            drop(m_socket, this);
            m_socket = std::move(m_next);
        } else {
            emit welcome(session.value("id").toString());
        }
    } else if (type == u"session_reconnect") {
        open(QUrl(session.value("reconnect_url").toString()));
    } else if (type == u"notification") {
        emit event(payload.value("subscription").toObject().value("type").toString(),
                   payload.value("event").toObject());
    }
}
