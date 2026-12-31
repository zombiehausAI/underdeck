#pragma once

#include <QList>
#include <QObject>
#include <QProcess>
#include <QVariantList>

// A folder of sounds, played at the touch of a button through the default output.
class Sounds : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList all READ all NOTIFY changed) // names, in order
    Q_PROPERTY(QString folder READ folder NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)

public:
    // The player command is replaced in tests; empty finds the system's.
    explicit Sounds(QString player = {}, QObject *parent = nullptr);
    ~Sounds() override;

    QVariantList all() const;
    QString folder() const;
    bool playing() const { return !m_playing.isEmpty(); }
    Q_INVOKABLE void showFolderOf(const QString &sound);
    Q_INVOKABLE void play(int index);
    Q_INVOKABLE void stop();

signals:
    void changed();
    void playingChanged();

private:
    void list();

    QString m_player;
    QStringList m_files;
    QList<QProcess *> m_playing;
};
