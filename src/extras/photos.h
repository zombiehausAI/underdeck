#pragma once

#include <QObject>
#include <QTimer>
#include <QUrl>

// A folder of pictures, one after another.
class Photos : public QObject {
    Q_OBJECT
    Q_PROPERTY(QUrl current READ current NOTIFY changed) // empty without pictures
    Q_PROPERTY(QString folder READ folder NOTIFY changed)

public:
    explicit Photos(QObject *parent = nullptr);

    QUrl current() const;
    QString folder() const;
    Q_INVOKABLE void showFolderOf(const QString &picture);
    Q_INVOKABLE void step(int by);
    Q_INVOKABLE void watch(bool on); // counted; pictures only turn while looked at

signals:
    void changed();

private:
    void list();

    QTimer m_timer;
    QStringList m_pictures;
    int m_at = 0, m_watchers = 0;
};
