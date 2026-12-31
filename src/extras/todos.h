#pragma once

#include <QObject>
#include <QVariantList>

// A short list of things to do, kept in one file.
class Todos : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY changed) // text, done; unfinished first

public:
    explicit Todos(QString file, QObject *parent = nullptr);

    QVariantList items() const { return m_items; }
    Q_INVOKABLE bool add(const QString &text); // false when there is nothing to add
    Q_INVOKABLE void toggle(int index);
    Q_INVOKABLE void clearDone();

signals:
    void changed();

private:
    void store();

    QString m_file;
    QVariantList m_items;
};
