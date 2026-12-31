#pragma once

#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

class Obs;

// The finer controls of OBS: filters, media, on-screen text, browser sources, how sound is
// monitored, the recording file and the transition.
class ObsTools : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY watchingChanged) // the page is open
    Q_PROPERTY(QVariantList filters READ filters NOTIFY changed)   // source, name, on
    Q_PROPERTY(QVariantList media READ media NOTIFY changed)       // name, playing
    Q_PROPERTY(QVariantList texts READ texts NOTIFY changed)       // name, text
    Q_PROPERTY(QStringList browsers READ browsers NOTIFY changed)
    Q_PROPERTY(QVariantList sounds READ sounds NOTIFY changed)     // name, monitor (0 to 2), offset (ms)
    Q_PROPERTY(int transitionTime READ transitionTime NOTIFY changed) // ms, 0 when it has none
    Q_PROPERTY(QString note READ note NOTIFY noteChanged)

public:
    explicit ObsTools(Obs &obs, QObject *parent = nullptr);

    bool watching() const { return m_watching; }
    void setWatching(bool watching);
    QVariantList filters() const;
    QVariantList media() const;
    QVariantList texts() const;
    QStringList browsers() const { return m_browsers; }
    QVariantList sounds() const;
    int transitionTime() const { return m_transitionTime; }
    QString note() const { return m_note.isActive() ? m_noteText : QString(); }

    Q_INVOKABLE void setFilter(const QString &source, const QString &name, bool on);
    // what is "PLAY", "PAUSE", "RESTART" or "STOP"
    Q_INVOKABLE void control(const QString &name, const QString &what);
    Q_INVOKABLE void setText(const QString &name, const QString &text);
    Q_INVOKABLE void reload(const QString &name); // a browser source
    Q_INVOKABLE void screenshot();                // of the scene on air, into Pictures
    Q_INVOKABLE void splitRecording();
    Q_INVOKABLE void chapter(const QString &name);
    Q_INVOKABLE void setMonitor(const QString &name, int kind); // off, only monitor, both
    Q_INVOKABLE void setOffset(const QString &name, int milliseconds);
    Q_INVOKABLE void setTransitionTime(int milliseconds);
    Q_INVOKABLE void fade(double position, bool released); // studio mode's fader bar

signals:
    void changed();
    void noteChanged();
    void watchingChanged();

private:
    struct Source {
        QString kind, text;
        QStringList filterNames;
        QHash<QString, bool> filterOn;
        bool playing = false;
        int monitor = -1, offset = 0; // -1: it makes no sound
    };

    void load();
    void clear();
    void read(const QString &type, const QJsonObject &data, const QString &id);
    void ask(const char *type, const QString &source);
    void tell(const QString &text);

    Obs &m_obs;
    QTimer m_again, m_note;
    QStringList m_names, m_browsers;
    QHash<QString, Source> m_sources; // inputs and scenes
    QString m_noteText;
    int m_transitionTime = 0;
    bool m_watching = false;
};
