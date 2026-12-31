#pragma once

#include "plugins/alerts.h"

#include <QObject>
#include <QProcess>
#include <QUrl>
#include <QVariantMap>

// One plugin folder: its manifest, its QML widget and, if it has one, its helper program.
// The helper exchanges one JSON object per line with us.
class Plugin : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString source READ source CONSTANT) // the GitHub repository it came from, if it did
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QUrl widget READ widget CONSTANT)
    Q_PROPERTY(bool enabled READ enabled NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(bool needsPackages READ needsPackages NOTIFY stateChanged)
    Q_PROPERTY(bool installing READ installing NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap values READ values NOTIFY valuesChanged)
    Q_PROPERTY(QVariantList pages READ pages CONSTANT) // id, name, file; for the whole screen
    Q_PROPERTY(bool game READ game NOTIFY gameChanged)
    Q_PROPERTY(bool takeover READ takeover NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged) // the plugin's own
    Q_PROPERTY(QVariantList fields READ fields CONSTANT) // key, label, secret, hint
    Q_PROPERTY(QStringList widgets READ widgets NOTIFY stateChanged) // for the page to place

public:
    static constexpr int kApi = 1;

    // Null when the folder is not a usable plugin.
    static Plugin *read(const QString &directory, const QString &pythonPath, QObject *parent);
    ~Plugin() override;

    QString id() const { return m_id; }
    QString name() const { return m_name; }
    QString source() const { return m_source; }
    QString version() const { return m_version; }
    QUrl widget() const { return m_widget.isEmpty() ? QUrl() : QUrl::fromLocalFile(m_widget); }
    bool enabled() const { return m_enabled; }
    QString error() const { return m_error; }
    QVariantMap values() const { return m_values; }
    QVariantList pages() const { return m_pages; }
    bool hasPage(const QString &id) const;
    // Whether its game is there, by the helper's word or by its program running.
    bool game() const { return m_said || m_detected; }
    // From the manifest's "game": what it is called, and the programs that are it.
    QString gameName() const { return m_gameName; }
    QStringList processes() const { return m_processes; }
    void setDetected(bool detected);
    QString page() const { return m_page; }
    bool takeover() const { return m_takeover; }
    void setTakeover(bool takeover);
    Alerts *alerts() const { return m_alerts; }
    QStringList widgets() const { return m_widgets; }
    void setWidgets(const QStringList &widgets);

    void setEnabled(bool enabled);
    bool needsPackages() const;
    bool installing() const { return m_install != nullptr; }
    // Makes a private Python environment from requirements.txt. Only on the user's request.
    Q_INVOKABLE void installPackages();
    Q_INVOKABLE void action(const QString &name, const QVariant &value = {});
    // Keeps a choice of the plugin's own, such as its theme, and tells its helper.
    Q_INVOKABLE void save(const QString &key, const QVariant &value);
    Q_INVOKABLE void saveAll(const QVariantMap &values);
    QVariantList fields() const { return m_fields; }
    QVariantMap settings() const { return m_settings; }
    void setStore(const QString &file);

signals:
    void stateChanged();
    void valuesChanged();
    void gameChanged();
    void pageChanged();
    void settingsChanged();

private:
    using QObject::QObject;
    void start();
    void stop();
    void receive();
    void fail(const QString &why);
    void readGame(const QJsonObject &game);
    void readPages(const QJsonArray &pages);
    void readFields(const QJsonArray &fields);
    void forget(); // what a helper said is void once it has gone
    void send(const QJsonObject &message);
    void step(const QString &program, const QStringList &arguments, std::function<void()> then);

    QString m_directory, m_pythonPath, m_id, m_name, m_widget, m_backend, m_error, m_source, m_version;
    QVariantMap m_values;
    QVariantList m_pages;
    QVariantList m_fields;
    QString m_page;
    QStringList m_widgets;
    QVariantMap m_settings;
    QString m_store;
    Alerts *m_alerts = new Alerts(this);
    bool m_said = false, m_detected = false;
    QString m_gameName;
    QStringList m_processes;
    bool m_takeover = true;
    std::unique_ptr<QProcess> m_process;
    QProcess *m_install = nullptr;
    QByteArray m_buffer;
    bool m_enabled = false;
};
