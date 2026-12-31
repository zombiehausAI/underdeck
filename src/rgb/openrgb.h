#pragma once

#include <QColor>
#include <QObject>
#include <QStringList>
#include <QTcpSocket>
#include <QTimer>
#include <QVariantList>

// Lights through OpenRGB's SDK server on this computer: one colour for all of them, one of
// the devices' own effects, or a profile saved in OpenRGB. A connection is made for each
// request. Servers from before protocol versions still do colours and effects.
class OpenRgb : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY changed) // the last result, or empty
    Q_PROPERTY(QVariantList choices READ choices NOTIFY changed) // effects and profiles

public:
    explicit OpenRgb(quint16 port = 6742, QObject *parent = nullptr);

    QString status() const { return m_status; }
    QVariantList choices() const { return m_choices; }
    Q_INVOKABLE void set(const QString &colour); // "#rrggbb"; black is off
    Q_INVOKABLE void look();                     // fills choices
    Q_INVOKABLE void choose(const QString &choice); // a name out of choices

signals:
    void changed();

private:
    enum class Kind { None, Colour, Effect, Profile, Look };
    struct Job {
        Kind kind = Kind::None;
        QString value;
    };

    void start(const Job &job);
    void send(quint32 device, quint32 id, const QByteArray &data = {});
    void read();
    void begin();
    void apply(const QByteArray &description);
    void next();
    void finish(const QString &status);

    QTcpSocket m_socket;
    QTimer m_patience;
    QByteArray m_buffer;
    Job m_job, m_wanted;
    QString m_status;
    QStringList m_effects, m_profiles;
    QVariantList m_choices;
    quint32 m_count = 0, m_device = 0, m_version = 0;
    quint16 m_port;
};
