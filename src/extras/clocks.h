#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>

// The time in other places, for friends who live there.
class Clocks : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList chosen READ chosen NOTIFY changed)   // city, time (a date), days ahead
    Q_PROPERTY(QVariantList choices READ choices NOTIFY changed) // name, label, current

public:
    explicit Clocks(QObject *parent = nullptr);

    QVariantList chosen() const;
    QVariantList choices() const;
    Q_INVOKABLE void toggle(const QString &zone); // an IANA name, such as Europe/London

signals:
    void changed();

private:
    QTimer m_minute;
};
