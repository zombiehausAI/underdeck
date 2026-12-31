#pragma once

#include <QObject>

// One page of notes, kept in a plain text file.
class Notes : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY changed)

public:
    explicit Notes(QString file, QObject *parent = nullptr);

    QString text() const { return m_text; }
    void setText(const QString &text);

signals:
    void changed();

private:
    QString m_file, m_text;
};
