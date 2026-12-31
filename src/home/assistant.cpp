#include "home/assistant.h"

#include "settings/accounts.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QSettings>

#include <algorithm>

namespace {
constexpr qint64 kMostBytes = 16 * 1024 * 1024; // a large home lists thousands of states

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

QStringList picked() {
    return settings().value("home/chosen").toStringList();
}

// What can be pressed, and what pressing it asks for.
QString service(const QString &id) {
    const QString domain = id.section(u'.', 0, 0);
    if (domain == u"light" || domain == u"switch" || domain == u"fan" || domain == u"input_boolean") {
        return domain + "/toggle";
    }
    return domain == u"scene" || domain == u"script" ? domain + "/turn_on" : QString();
}
}

HomeAssistant::HomeAssistant(QObject *parent) : QObject(parent) {
    m_timer.setInterval(5000);
    connect(&m_timer, &QTimer::timeout, this, &HomeAssistant::refresh);
}

bool HomeAssistant::connected() const {
    return !Accounts::read("home/token").isEmpty();
}

QString HomeAssistant::connectTo(const QString &address, const QString &token) {
    const QString typed = address.trimmed();
    const QUrl url = QUrl::fromUserInput(typed.contains(u"://") ? typed : "http://" + typed);
    if (typed.isEmpty() || !url.isValid() || url.host().isEmpty()
        || (url.scheme() != u"http" && url.scheme() != u"https")) {
        return QStringLiteral("That is not an address. It looks like homeassistant.local:8123.");
    }
    if (token.trimmed().isEmpty()) {
        return QStringLiteral("A long-lived access token is needed, from your Home Assistant profile.");
    }
    QUrl base = url.adjusted(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment | QUrl::RemoveUserInfo);
    if (url.port() < 0 && !typed.contains(u"://")) {
        base.setPort(8123);
    }
    Accounts::write("home/address", base.toString());
    Accounts::write("home/token", token.trimmed());
    m_entities.clear();
    m_status = QStringLiteral("Connecting…");
    emit changed();
    refresh();
    return {};
}

void HomeAssistant::forget() {
    Accounts::write("home/address", {});
    Accounts::write("home/token", {});
    settings().remove("home");
    m_entities.clear();
    m_status.clear();
    emit changed();
}

QNetworkRequest HomeAssistant::request(const QString &path) const {
    QNetworkRequest request{QUrl(Accounts::read("home/address") + path)};
    request.setRawHeader("Authorization", "Bearer " + Accounts::read("home/token").toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    // A redirect must not carry the token somewhere else.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(10000);
    return request;
}

void HomeAssistant::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    if (!m_watchers) {
        m_timer.stop();
    } else if (!m_timer.isActive()) {
        m_timer.start();
        refresh();
    }
}

void HomeAssistant::refresh() {
    if (!connected() || m_asking) {
        return;
    }
    m_asking = true;
    QNetworkReply *reply = m_network.get(request("/api/states"));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_asking = false;
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError || code != 200) {
            m_status = code == 401 ? QStringLiteral("Home Assistant did not accept the token.")
                                   : QStringLiteral("Could not reach Home Assistant.");
            emit changed();
            return;
        }
        read(reply->read(kMostBytes));
    });
}

void HomeAssistant::read(const QByteArray &json) {
    m_entities.clear();
    const QJsonArray states = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &value : states) {
        const QJsonObject state = value.toObject();
        const QString id = state.value("entity_id").toString();
        if (service(id).isEmpty()) {
            continue;
        }
        const QString name = state.value("attributes").toObject().value("friendly_name").toString();
        m_entities.append({id, name.isEmpty() ? id : name, state.value("state").toString() == u"on"});
    }
    std::sort(m_entities.begin(), m_entities.end(),
              [](const Entity &a, const Entity &b) { return a.name.localeAwareCompare(b.name) < 0; });
    m_status = m_entities.isEmpty() ? QStringLiteral("Nothing to switch was found.") : QString();
    emit changed();
}

QVariantList HomeAssistant::chosen() const {
    QVariantList list;
    for (const QString &id : picked()) {
        for (const Entity &entity : m_entities) {
            if (entity.id == id) {
                list << QVariantMap{{"id", id}, {"name", entity.name}, {"on", entity.on}};
            }
        }
    }
    return list;
}

QVariantList HomeAssistant::choices() const {
    const QStringList ids = picked();
    QVariantList list;
    for (const Entity &entity : m_entities) {
        list << QVariantMap{{"name", entity.id}, {"label", entity.name}, {"current", ids.contains(entity.id)}};
    }
    return list;
}

void HomeAssistant::toggle(const QString &id) {
    QStringList ids = picked();
    if (!ids.removeOne(id)) {
        ids.append(id);
    }
    settings().setValue("home/chosen", ids);
    emit changed();
}

void HomeAssistant::press(const QString &id) {
    const QString call = service(id);
    if (call.isEmpty() || !connected()) {
        return;
    }
    const QByteArray body = QJsonDocument(QJsonObject{{"entity_id", id}}).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = m_network.post(request("/api/services/" + call), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            m_status = QStringLiteral("Home Assistant did not do that.");
            emit changed();
        }
        refresh();
    });
}
