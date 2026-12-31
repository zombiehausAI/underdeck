#pragma once

#include "apps/desktop.h"

#include <QObject>
#include <QQuickImageProvider>
#include <QVariantList>

// The applications that can be started, the user's favourites first.
class Apps : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList all READ all NOTIFY changed) // id, name, icon, favourite, game

public:
    explicit Apps(QObject *parent = nullptr);

    QVariantList all() const { return m_all; }
    Q_INVOKABLE void refresh(); // reads the entries again
    Q_INVOKABLE void launch(const QString &id);
    Q_INVOKABLE void toggleFavourite(const QString &id);
    Q_INVOKABLE void toggleGame(const QString &id); // whether it is listed with the games

signals:
    void launching(); // just before a program is started
    void changed();

private:
    void publish();

    QList<AppEntry> m_apps;
    QVariantList m_all;
};

// Serves "image://icon/<name or path>" from the desktop's icon theme.
class IconProvider : public QQuickImageProvider {
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requested) override;
};
