#pragma once

#include <QAbstractListModel>
#include <QJsonObject>
#include <QStringList>

// The last lines of chat. A model, so that a new line does not move what is being read.
class TwitchChat : public QAbstractListModel {
    Q_OBJECT

public:
    static constexpr int kKept = 200;
    enum Role { Id = Qt::UserRole + 1, UserId, Name, Colour, Text, Rich, Badges };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void add(const QJsonObject &event); // of channel.chat.message
    void remove(const QString &messageId);
    void removeFrom(const QString &userId); // empty: all of it
    // The pictures of badges, from Twitch's lists of them.
    void learnBadges(const QJsonObject &answer);

private:
    struct Line {
        QString id, userId, name, colour, text, rich;
        QStringList badges;
    };
    void drop(int row);

    QList<Line> m_lines;
    QHash<QString, QString> m_badges; // "set/version" to its picture
};
