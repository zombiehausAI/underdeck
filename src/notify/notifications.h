#pragma once

#include <QObject>
#include <QProcess>
#include <QVariantList>
#include <optional>

struct Notification {
    QString app, title, body;
    uint replaces = 0; // the sender's earlier one that this updates, or 0
};

// One line of "busctl monitor --json=short": the notification in it, if it is one.
std::optional<Notification> parseNotification(const QByteArray &line);

// Shows the desktop's notifications as they pass by; the desktop still handles them. Off
// until the user asks, and nothing is ever written to disk.
class Notifications : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(QVariantList items READ items NOTIFY changed) // newest first: app, title, body, time

public:
    // The command is replaced in tests.
    explicit Notifications(QStringList command = {}, QObject *parent = nullptr);
    ~Notifications() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool on);
    QVariantList items() const { return m_items; }
    Q_INVOKABLE void clear();

signals:
    void enabledChanged();
    void changed();

private:
    void listen();
    void stop();
    void read();
    void add(const Notification &notification);

    QStringList m_command;
    QProcess m_monitor;
    QByteArray m_pending;
    QVariantList m_items;
    bool m_enabled = false;
};
