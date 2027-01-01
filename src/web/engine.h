#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>
#include <memory>

// The browser engine that plays Twitch's own player. It is large, so a package does not carry
// it: the user adds it if they want it, and it is loaded from their data folder at the next
// start. A build from source uses the system's instead.
class WebEngine : public QObject {
    Q_OBJECT
    // "ready", "missing", "outdated" (made for another Qt), "restart", "busy",
    // "crashed" (left out after a bad start) or "unavailable" (a source build with none)
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool sound READ sound WRITE setSound NOTIFY choicesChanged)
    Q_PROPERTY(bool stopInGames READ stopInGames WRITE setStopInGames NOTIFY choicesChanged)

public:
    // Where an added engine lives, and what it is called in a release.
    static QString folder();
    static QString archiveName();
    // Where its QML module is, if it was added; empty otherwise.
    static QString imports();
    // Loads the engine. It must happen before the application object is made.
    static void load(bool packaged);

    explicit WebEngine(const QString &version, QObject *parent = nullptr);

    QString state() const { return m_state; }
    QString status() const { return m_status; }
    // The one browser profile, which keeps the sign-in. The first player to need it makes it.
    // Functions, not a property: a binding that made the profile would set off itself.
    Q_INVOKABLE QObject *profile() const { return m_profile; }
    Q_INVOKABLE void setProfile(QObject *profile);
    bool sound() const;
    void setSound(bool on);
    bool stopInGames() const;
    void setStopInGames(bool on);

    Q_INVOKABLE void download();
    Q_INVOKABLE void remove();
    Q_INVOKABLE void retry(); // after a bad start

signals:
    void changed();
    void choicesChanged();

private:
    void fetch(const QString &name, std::function<void()> then);
    void unpack();
    void say(const QString &state, const QString &status);

    QString m_version, m_state, m_status;
    QNetworkAccessManager m_network;
    std::unique_ptr<QTemporaryDir> m_work;
    QPointer<QObject> m_profile;
    QTimer m_settled;
};
