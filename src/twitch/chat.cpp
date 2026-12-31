#include "twitch/chat.h"

#include <QJsonArray>
#include <QRegularExpression>

namespace {
// What is said, with emotes as pictures. Everything typed by someone is escaped.
QString rich(const QJsonObject &message) {
    static const QRegularExpression plain(QStringLiteral("^[A-Za-z0-9_]+$"));
    const QJsonArray fragments = message.value("fragments").toArray();
    if (fragments.isEmpty()) {
        return message.value("text").toString().toHtmlEscaped();
    }
    QString out;
    for (const QJsonValue &one : fragments) {
        const QJsonObject fragment = one.toObject();
        const QString id = fragment.value("emote").toObject().value("id").toString();
        if (plain.match(id).hasMatch()) {
            out += QStringLiteral("<img src=\"https://static-cdn.jtvnw.net/emoticons/v2/%1/default/dark/2.0\" "
                                  "width=\"36\" height=\"36\" align=\"middle\">").arg(id);
        } else {
            out += fragment.value("text").toString().toHtmlEscaped();
        }
    }
    return out;
}
}

int TwitchChat::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_lines.size();
}

QVariant TwitchChat::data(const QModelIndex &index, int role) const {
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Line &line = m_lines.at(index.row());
    switch (role) {
    case Id: return line.id;
    case UserId: return line.userId;
    case Name: return line.name;
    case Colour: return line.colour;
    case Text: return line.text;
    case Rich: return line.rich;
    case Badges: return line.badges;
    default: return {};
    }
}

QHash<int, QByteArray> TwitchChat::roleNames() const {
    return {{Id, "messageId"}, {UserId, "userId"}, {Name, "name"}, {Colour, "colour"}, {Text, "words"},
            {Rich, "rich"}, {Badges, "badges"}};
}

void TwitchChat::add(const QJsonObject &event) {
    const QJsonObject message = event.value("message").toObject();
    QStringList badges;
    for (const QJsonValue &one : event.value("badges").toArray()) {
        const QJsonObject badge = one.toObject();
        const QString picture = m_badges.value(badge.value("set_id").toString() + '/' + badge.value("id").toString());
        if (!picture.isEmpty()) {
            badges << picture;
        }
    }
    beginInsertRows({}, m_lines.size(), m_lines.size());
    m_lines.append({event.value("message_id").toString(), event.value("chatter_user_id").toString(),
                    event.value("chatter_user_name").toString(), event.value("color").toString(),
                    message.value("text").toString(), rich(message), badges});
    endInsertRows();
    while (m_lines.size() > kKept) {
        drop(0);
    }
}

void TwitchChat::learnBadges(const QJsonObject &answer) {
    for (const QJsonValue &one : answer.value("data").toArray()) {
        const QString set = one.toObject().value("set_id").toString();
        for (const QJsonValue &version : one.toObject().value("versions").toArray()) {
            const QString picture = version.toObject().value("image_url_2x").toString();
            // Pictures only ever come from Twitch.
            if (picture.startsWith(u"https://static-cdn.jtvnw.net/")) {
                m_badges.insert(set + '/' + version.toObject().value("id").toString(), picture);
            }
        }
    }
}

void TwitchChat::drop(int row) {
    beginRemoveRows({}, row, row);
    m_lines.removeAt(row);
    endRemoveRows();
}

void TwitchChat::remove(const QString &messageId) {
    for (int row = m_lines.size() - 1; row >= 0; --row) {
        if (m_lines.at(row).id == messageId) {
            drop(row);
        }
    }
}

void TwitchChat::removeFrom(const QString &userId) {
    for (int row = m_lines.size() - 1; row >= 0; --row) {
        if (userId.isEmpty() || m_lines.at(row).userId == userId) {
            drop(row);
        }
    }
}
