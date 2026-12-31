#pragma once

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
    Q_PROPERTY(QUrl widget READ widget CONSTANT)
    Q_PROPERTY(bool enabled READ enabled NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)
    Q_PROPERTY(bool needsPackages READ needsPackages NOTIFY stateChanged)
    Q_PROPERTY(bool installing READ installing NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap values READ values NOTIFY valuesChanged)

public:
    static constexpr int kApi = 1;

    // Null when the folder is not a usable plugin.
    static Plugin *read(const QString &directory, const QString &pythonPath, QObject *parent);
    ~Plugin() override;

    QString id() const { return m_id; }
    QString name() const { return m_name; }
    QUrl widget() const { return m_widget.isEmpty() ? QUrl() : QUrl::fromLocalFile(m_widget); }
    bool enabled() const { return m_enabled; }
    QString error() const { return m_error; }
    QVariantMap values() const { return m_values; }

    void setEnabled(bool enabled);
    bool needsPackages() const;
    bool installing() const { return m_install != nullptr; }
    // Makes a private Python environment from requirements.txt. Only on the user's request.
    Q_INVOKABLE void installPackages();
    Q_INVOKABLE void action(const QString &name);

signals:
    void stateChanged();
    void valuesChanged();

private:
    using QObject::QObject;
    void start();
    void stop();
    void receive();
    void fail(const QString &why);
    void step(const QString &program, const QStringList &arguments, std::function<void()> then);

    QString m_directory, m_pythonPath, m_id, m_name, m_widget, m_backend, m_error;
    QVariantMap m_values;
    std::unique_ptr<QProcess> m_process;
    QProcess *m_install = nullptr;
    QByteArray m_buffer;
    bool m_enabled = false;
};
