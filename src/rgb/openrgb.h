#pragma once

#include <QColor>
#include <QObject>
#include <QTcpSocket>
#include <QTimer>

// Sets every light OpenRGB knows to one colour, through its SDK server on this computer.
// Protocol version 0, which every server speaks: each device is asked how many lights it
// has, put in its direct mode and filled. A connection is made for each change.
class OpenRgb : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY changed) // the last result, or empty

public:
    explicit OpenRgb(quint16 port = 6742, QObject *parent = nullptr);

    QString status() const { return m_status; }
    Q_INVOKABLE void set(const QString &colour); // "#rrggbb"; black is off

signals:
    void changed();

private:
    void send(quint32 device, quint32 id, const QByteArray &data = {});
    void read();
    void next();
    void finish(const QString &status);

    QTcpSocket m_socket;
    QTimer m_patience;
    QByteArray m_buffer;
    QColor m_colour, m_wanted;
    QString m_status;
    quint32 m_count = 0, m_device = 0;
    quint16 m_port;
    bool m_busy = false;
};

// The number of lights in a device description, or -1 when it does not make sense.
int lightCount(const QByteArray &description);
