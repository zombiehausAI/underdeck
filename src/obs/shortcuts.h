#pragma once

#include <QJsonObject>
#include <QObject>
#include <QVariantList>

class Obs;

// The user's own OBS buttons, any of OBS's hotkeys, and which scene to show for which game.
class ObsShortcuts : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList chosen READ chosen NOTIFY changed)  // name, label
    Q_PROPERTY(QVariantList offered READ offered NOTIFY changed) // the others: name, label
    Q_PROPERTY(QVariantList rules READ rules NOTIFY changed)     // game ("" for none running), scene

public:
    explicit ObsShortcuts(Obs &obs, QObject *parent = nullptr);

    QVariantList chosen() const;
    QVariantList offered() const;
    QVariantList rules() const;

    Q_INVOKABLE void load(); // asks OBS what it has hotkeys for
    Q_INVOKABLE void add(const QString &name);
    Q_INVOKABLE void remove(const QString &name);
    Q_INVOKABLE void trigger(const QString &name);
    Q_INVOKABLE void setRule(const QString &game, const QString &scene); // no scene: forget it

    void gameRunning(const QString &name); // empty when none is

signals:
    void changed();

private:
    void read(const QString &type, const QJsonObject &data);

    Obs &m_obs;
    QStringList m_hotkeys;
    QString m_game;
};
