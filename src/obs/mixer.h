#pragma once

#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

class Obs;

// The audio inputs of OBS. Names, state and levels are kept apart, so that a moving meter or
// fader does not rebuild the strips.
class ObsMixer : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList inputs READ inputs NOTIFY inputsChanged)
    Q_PROPERTY(QVariantMap state READ state NOTIFY stateChanged)   // name: volume, db, muted
    Q_PROPERTY(QVariantMap levels READ levels NOTIFY levelsChanged) // name: peak in dB
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY watchingChanged)

public:
    explicit ObsMixer(Obs &obs, QObject *parent = nullptr);

    QStringList inputs() const { return m_inputs; }
    QVariantMap state() const { return m_state; }
    QVariantMap levels() const { return m_levels; }
    bool watching() const { return m_watching; }
    void setWatching(bool watching);

    Q_INVOKABLE void setVolume(const QString &name, double volume); // 0 to 1, as OBS multiplies
    Q_INVOKABLE void toggleMute(const QString &name);

signals:
    void inputsChanged();
    void stateChanged();
    void levelsChanged();
    void watchingChanged();

private:
    void load();
    void clear();
    void ask(const QString &name);
    void set(const QString &name, const QString &key, const QVariant &value);
    void remove(const QString &name);
    void read(const QString &type, const QJsonObject &data, const QString &id);

    Obs &m_obs;
    QStringList m_inputs;
    QVariantMap m_state, m_levels;
    bool m_watching = false;
};
