#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>

// The user's own buttons, on a few pads. A button is a name, an icon, a colour and the steps a
// tap takes. They are kept in a file of their own: a saved look must never carry commands.
class Pads : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList all READ all NOTIFY changed) // one list of buttons for each pad

public:
    static constexpr int kPads = 3, kButtons = 24, kSteps = 10;

    explicit Pads(QString file, QObject *parent = nullptr);

    QVariantList all() const;
    // Adds (index -1) or replaces a button; false when it has nothing to do or the pad is full.
    Q_INVOKABLE bool save(int pad, int index, const QVariantMap &button);
    Q_INVOKABLE void remove(int pad, int index);
    Q_INVOKABLE void move(int pad, int index, int by);
    Q_INVOKABLE void press(int pad, int index);

    // A step as it will be kept, or empty when it cannot be used. Its type is app, url,
    // command or wait.
    static QVariantMap step(const QVariantMap &step);

signals:
    void changed();
    void openApp(const QString &id);
    void run(const QString &program, const QStringList &arguments);

private:
    void next();
    void store();
    bool there(int pad, int index) const;

    QString m_file;
    QList<QVariantMap> m_pads[kPads];
    QVariantList m_queue; // steps still to take
    QTimer m_gap;
};
