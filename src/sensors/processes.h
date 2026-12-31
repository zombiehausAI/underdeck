#pragma once

#include <QHash>
#include <QObject>
#include <QTimer>
#include <QVariantList>

struct ProcessUse {
    QString name;
    quint64 ticks = 0; // processor time since it started
    quint64 bytes = 0; // memory it holds
};

// Every process under the given root, by process id.
QHash<int, ProcessUse> readProcesses(const QString &root);

// The programs using the processor most. Only looks while a tile is showing it.
class Processes : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList top READ top NOTIFY changed) // name, cpu (percent of all), bytes

public:
    explicit Processes(QString root = {}, QObject *parent = nullptr);

    QVariantList top() const { return m_top; }
    Q_INVOKABLE void watch(bool on); // counted, so that tiles can come and go
    void sample();

signals:
    void changed();

private:
    QString m_root;
    QTimer m_timer;
    QHash<int, ProcessUse> m_before;
    quint64 m_total = 0;
    QVariantList m_top;
    int m_watchers = 0;
};
