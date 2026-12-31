#pragma once

#include "app/release.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>
#include <memory>

// Looks for a newer release on GitHub and, when the user accepts, installs it.
class Updater : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString current READ current CONSTANT)
    Q_PROPERTY(QString available READ available NOTIFY changed) // empty when there is none to offer
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool automatic READ automatic WRITE setAutomatic NOTIFY changed)
    Q_PROPERTY(bool canInstall READ canInstall CONSTANT)

public:
    explicit Updater(QObject *parent = nullptr);

    QString current() const;
    QString available() const { return m_release && !m_later ? m_release->version : QString(); }
    QString notes() const { return m_release ? m_release->notes : QString(); }
    QString status() const { return m_status; }
    bool busy() const { return m_busy; }
    bool automatic() const;
    void setAutomatic(bool on);
    // Only a packaged install can replace itself.
    bool canInstall() const;

    void start(); // checks now and then daily, if automatic
    Q_INVOKABLE void check();
    Q_INVOKABLE void install();
    Q_INVOKABLE void later();

signals:
    void changed();
    void installed(const QString &program); // the new version is in place; restart into it

private:
    void download(const QUrl &url, const QString &name, std::function<void()> then);
    void unpack();
    void say(const QString &status, bool busy);

    QNetworkAccessManager m_network;
    QTimer m_daily;
    std::optional<Release> m_release;
    std::unique_ptr<QTemporaryDir> m_work;
    QString m_status;
    bool m_busy = false;
    bool m_later = false;
};
