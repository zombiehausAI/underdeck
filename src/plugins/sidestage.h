#pragma once

#include "plugins/stage.h"

// What an extra screen sees as pluginScreen. It has the same plugin as the dashboard's screen,
// because there is one game, but a page of its own.
class SideStage : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *plugin READ plugin NOTIFY changed)
    Q_PROPERTY(QString page READ page NOTIFY changed)
    Q_PROPERTY(QList<QObject *> offered READ offered NOTIFY changed)
    Q_PROPERTY(QVariantList alerts READ alerts NOTIFY alertsChanged)

public:
    // place counts the extra screens from 1, so each starts on another page. tapped holds the
    // page last chosen on this screen for each plugin.
    SideStage(Stage &stage, int place, QVariantMap tapped, QObject *parent = nullptr);

    QObject *plugin() const { return m_stage.plugin(); }
    QString page() const;
    QList<QObject *> offered() const { return m_stage.offered(); }
    QVariantList alerts() const { return m_stage.alerts(); }

    // The page stays until another is tapped: the game only turns the dashboard's screen.
    Q_INVOKABLE void select(const QString &page);
    // These are about the plugin, not this screen, so they act for every screen.
    Q_INVOKABLE void open(const QString &id) { m_stage.open(id); }
    Q_INVOKABLE void close() { m_stage.close(); }
    Q_INVOKABLE void dismiss(const QString &plugin, const QString &alert) { m_stage.dismiss(plugin, alert); }
    // Panels and popups open on the dashboard's screen.
    Q_INVOKABLE void ask(const QString &what) { m_stage.ask(what); }

signals:
    void changed();
    void alertsChanged();
    void chosen(const QString &plugin, const QString &page);

private:
    Stage &m_stage;
    int m_place;
    QVariantMap m_tapped;
};
