#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariantList>

// One game Steam is fetching or has waiting, as its manifest records it.
struct Download {
    QString id, name;
    qint64 done = 0, total = 0; // bytes
    bool paused = false, running = false;
};

// What is left to download in every library, the running one first.
QList<Download> steamDownloads(const QString &steam);

// Follows Steam's downloads, reading only while something shows them.
class Downloads : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed) // title, detail, share

public:
    explicit Downloads(QString steam, QObject *parent = nullptr);

    QVariantList rows() const { return m_rows; }
    Q_INVOKABLE void watch(bool on); // counted

signals:
    void changed();

private:
    void read();

    struct Seen {
        qint64 done = 0, at = 0;
        double speed = 0; // bytes a second
    };

    QString m_steam;
    QVariantList m_rows;
    QHash<QString, Seen> m_seen;
    QTimer m_timer;
    QElapsedTimer m_clock;
    int m_watchers = 0;
};
