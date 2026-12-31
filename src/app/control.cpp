#include "app/control.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLocalSocket>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>

namespace {
QString socketName() {
    return QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + "/underdeck.sock";
}

QString autostartFile() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart/underdeck.desktop";
}

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}
}

Control::Control(QObject *parent) : QObject(parent) {}

bool Control::claim() {
    QLocalSocket other;
    other.connectToServer(socketName());
    if (other.waitForConnected(300)) {
        other.write("show\n");
        other.waitForBytesWritten(300);
        return false;
    }
    // A crash leaves the socket file behind.
    QLocalServer::removeServer(socketName());
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!m_server.listen(socketName())) {
        qWarning("Could not listen for a second start: %s", qPrintable(m_server.errorString()));
    }
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *socket = m_server.nextPendingConnection()) {
            socket->deleteLater();
            apply(false);
        }
    });
    return true;
}

void Control::manage(std::function<void(bool)> setHidden) {
    m_setHidden = std::move(setHidden);
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return; // starting Underdeck again brings it back
    }
    m_menu = std::make_unique<QMenu>();
    connect(m_menu->addAction(QStringLiteral("Show")), &QAction::triggered, this, [this] { apply(false); });
    connect(m_menu->addAction(QStringLiteral("Hide")), &QAction::triggered, this, [this] { apply(true); });
    connect(m_menu->addAction(QStringLiteral("Quit")), &QAction::triggered, this, &Control::quit);
    m_tray = std::make_unique<QSystemTrayIcon>(QIcon(QStringLiteral(":/icons/underdeck.svg")));
    m_tray->setToolTip(QStringLiteral("Underdeck"));
    m_tray->setContextMenu(m_menu.get());
    connect(m_tray.get(), &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) {
            apply(false);
        }
    });
    m_tray->show();
}

void Control::apply(bool hidden) {
    if (m_setHidden) {
        m_setHidden(hidden);
    }
}

void Control::quit() {
    qApp->quit();
}

bool Control::autostart() const {
    return QFile::exists(autostartFile());
}

void Control::setAutostart(bool on) {
    if (on) {
        QDir().mkpath(QFileInfo(autostartFile()).path());
        QFile file(autostartFile());
        if (file.open(QIODevice::WriteOnly)) {
            QString program = QCoreApplication::applicationFilePath();
            static const QRegularExpression version(QStringLiteral("/lib/underdeck/[0-9.]+/bin/"));
            program.replace(version, QStringLiteral("/lib/underdeck/current/bin/"));
            file.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=Underdeck\nExec=\"%1\"\n")
                           .arg(program).toUtf8());
        }
    } else {
        QFile::remove(autostartFile());
    }
    emit autostartChanged();
}

bool Control::covers() const {
    return settings().value(QStringLiteral("network/covers"), true).toBool();
}

void Control::setCovers(bool on) {
    settings().setValue(QStringLiteral("network/covers"), on);
    emit coversChanged();
}

bool Control::fahrenheit() const {
    return settings().value(QStringLiteral("units/fahrenheit"), false).toBool();
}

void Control::setFahrenheit(bool on) {
    if (!settings().contains(QStringLiteral("units/weatherFahrenheit"))) {
        settings().setValue(QStringLiteral("units/weatherFahrenheit"), fahrenheit());
    }
    settings().setValue(QStringLiteral("units/fahrenheit"), on);
    emit fahrenheitChanged();
}

int Control::number(const char *key, int fallback) const {
    return settings().value(QLatin1String(key), fallback).toInt();
}

void Control::setNumber(const char *key, int value) {
    settings().setValue(QLatin1String(key), value);
    emit nightChanged();
}
