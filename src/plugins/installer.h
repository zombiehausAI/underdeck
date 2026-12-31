#pragma once

#include "plugins/package.h"
#include "plugins/plugins.h"

#include <QNetworkAccessManager>
#include <QTemporaryDir>
#include <functional>
#include <memory>

// Adds a plugin from the latest release of a GitHub repository, or brings one up to date.
// Nothing is downloaded before the user has seen what was found and said yes.
class Installer : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    // repo, version and file of what can be installed; empty before a successful look.
    Q_PROPERTY(QVariantMap offer READ offer NOTIFY changed)

public:
    Installer(Plugins &plugins, QString state, QObject *parent = nullptr);

    QString status() const { return m_status; }
    bool busy() const { return m_busy; }
    QVariantMap offer() const;

    Q_INVOKABLE void look(const QString &text);
    Q_INVOKABLE void install();
    Q_INVOKABLE void clear();

signals:
    void changed();

private:
    void download(const QUrl &url, const QString &name, std::function<void()> then);
    void unpack();
    void finish();
    void say(const QString &status, bool busy = false);

    Plugins &m_plugins;
    QString m_state;
    QNetworkAccessManager m_network;
    std::optional<Offer> m_offer;
    std::unique_ptr<QTemporaryDir> m_work;
    QString m_status;
    bool m_busy = false;
};
