#pragma once

#include <QObject>
#include <QVariantList>

// The warnings one plugin has raised. Raising an id again replaces it.
class Alerts : public QObject {
    Q_OBJECT

public:
    static constexpr int kMost = 5;

    using QObject::QObject;

    QVariantList list() const { return m_list; }
    // Takes id, title, text, level (info, warning, critical), seconds, or clear.
    void receive(const QVariantMap &message);
    void remove(const QString &id);
    void clear();

signals:
    void changed();

private:
    qsizetype indexOf(const QString &id) const;

    QVariantList m_list;
    quint64 m_serial = 0;
};
