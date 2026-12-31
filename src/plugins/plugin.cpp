#include "plugins/plugin.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSaveFile>

namespace {
constexpr qsizetype kMaxLine = 1024 * 1024;

// A file the manifest names must be inside the plugin's own folder.
QString inside(const QString &directory, const QString &name) {
    if (name.isEmpty()) {
        return {};
    }
    const QString path = QDir::cleanPath(directory + "/" + name);
    return path.startsWith(directory + "/") && QFile::exists(path) ? path : QString();
}
}

Plugin *Plugin::read(const QString &directory, const QString &pythonPath, QObject *parent) {
    QFile file(directory + "/manifest.json");
    if (!file.open(QIODevice::ReadOnly)) {
        return nullptr;
    }
    const QJsonObject manifest = QJsonDocument::fromJson(file.read(64 * 1024)).object();
    const QString id = QDir(directory).dirName();
    static const QRegularExpression safe(QStringLiteral("^[a-z][a-z0-9_-]{0,40}$"));
    if (!safe.match(id).hasMatch() || manifest.value("api").toInt() != kApi) {
        qWarning("Ignoring plugin in %s: bad folder name or API version.", qPrintable(directory));
        return nullptr;
    }
    auto *plugin = new Plugin(parent);
    plugin->m_directory = QDir::cleanPath(directory);
    plugin->m_pythonPath = pythonPath;
    plugin->m_id = id;
    plugin->m_name = manifest.value("name").toString(id).left(60);
    plugin->m_widget = inside(plugin->m_directory, manifest.value("widget").toString());
    plugin->m_backend = inside(plugin->m_directory, manifest.value("backend").toString());
    QFile source(directory + "/.source");
    if (source.open(QIODevice::ReadOnly)) {
        plugin->m_source = QString::fromUtf8(source.readLine(200)).trimmed();
        plugin->m_version = QString::fromUtf8(source.readLine(100)).trimmed();
    }
    plugin->readGame(manifest.value("game").toObject());
    plugin->readPages(manifest.value("pages").toArray());
    plugin->readFields(manifest.value("settings").toArray());
    // What it suggests putting on its screen; the user's choice replaces this.
    for (const QJsonValue &widget : manifest.value("widgets").toArray({QStringLiteral("media")})) {
        plugin->m_widgets << widget.toString();
    }
    return plugin;
}

void Plugin::readGame(const QJsonObject &game) {
    m_gameName = game.value("name").toString().left(60);
    for (const QJsonValue &process : game.value("processes").toArray()) {
        const QString name = process.toString().toLower().left(100);
        if (!name.isEmpty() && m_processes.size() < 8) {
            m_processes << name;
        }
    }
}

void Plugin::setDetected(bool detected) {
    if (detected == m_detected) {
        return;
    }
    const bool before = game();
    m_detected = detected;
    send({{"detected", detected}});
    if (game() != before) {
        emit gameChanged();
    }
}

void Plugin::readFields(const QJsonArray &fields) {
    for (const QJsonValue &value : fields) {
        const QJsonObject field = value.toObject();
        const QString key = field.value("key").toString().left(40);
        if (!key.isEmpty() && m_fields.size() < 12) {
            m_fields << QVariantMap{{"key", key},
                                    {"label", field.value("label").toString(key).left(60)},
                                    {"secret", field.value("secret").toBool()},
                                    {"hint", field.value("hint").toString().left(60)}};
        }
    }
}

void Plugin::readPages(const QJsonArray &pages) {
    for (const QJsonValue &value : pages) {
        const QJsonObject page = value.toObject();
        const QString id = page.value("id").toString();
        const QString file = inside(m_directory, page.value("file").toString());
        if (id.isEmpty() || file.isEmpty() || hasPage(id) || m_pages.size() >= 12) {
            continue;
        }
        m_pages << QVariantMap{{"id", id},
                               {"name", page.value("name").toString(id).left(24)},
                               {"file", QUrl::fromLocalFile(file)}};
    }
}

bool Plugin::hasPage(const QString &id) const {
    for (const QVariant &page : m_pages) {
        if (page.toMap().value("id").toString() == id) {
            return true;
        }
    }
    return false;
}

void Plugin::setTakeover(bool takeover) {
    if (takeover != m_takeover) {
        m_takeover = takeover;
        emit stateChanged();
    }
}

void Plugin::setWidgets(const QStringList &widgets) {
    if (widgets != m_widgets) {
        m_widgets = widgets;
        emit stateChanged();
    }
}

void Plugin::forget() {
    m_alerts->clear();
    m_page.clear();
    const bool was = game();
    m_said = m_detected = false;
    if (was) {
        emit gameChanged();
    }
}

Plugin::~Plugin() {
    stop();
}

void Plugin::setEnabled(bool enabled) {
    if (enabled == m_enabled) {
        return;
    }
    m_enabled = enabled;
    m_error.clear();
    enabled ? start() : stop();
    emit stateChanged();
}

void Plugin::start() {
    if (m_backend.isEmpty()) {
        return;
    }
    m_process = std::make_unique<QProcess>();
    m_process->setWorkingDirectory(m_directory);
    m_process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    connect(m_process.get(), &QProcess::readyReadStandardOutput, this, &Plugin::receive);
    connect(m_process.get(), &QProcess::finished, this, [this](int code) {
        fail(QStringLiteral("The helper stopped (code %1).").arg(code));
    });
    connect(m_process.get(), &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            fail(QStringLiteral("The helper could not be started."));
        }
    });
    if (m_backend.endsWith(".py")) {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert("PYTHONPATH", m_pythonPath);
        environment.insert("PYTHONDONTWRITEBYTECODE", "1");
        m_process->setProcessEnvironment(environment);
        // A private environment, if the user made one for this plugin's packages.
        const QString own = m_directory + "/.venv/bin/python";
        m_process->start(QFile::exists(own) ? own : QStringLiteral("python3"), {m_backend});
    } else {
        m_process->start(m_backend, QStringList());
    }
    if (!m_settings.isEmpty()) {
        send({{"settings", QJsonObject::fromVariantMap(m_settings)}});
    }
}

void Plugin::stop() {
    if (m_process) {
        m_process->disconnect(this);
        m_process->kill();
        m_process->waitForFinished(500);
        m_process.reset();
    }
    m_buffer.clear();
    forget();
}

void Plugin::receive() {
    m_buffer += m_process->readAllStandardOutput();
    bool changed = false;
    for (qsizetype end; (end = m_buffer.indexOf('\n')) >= 0;) {
        const QJsonObject message = QJsonDocument::fromJson(m_buffer.left(end)).object();
        m_buffer.remove(0, end + 1);
        if (message.contains("game")) {
            const bool before = game();
            m_said = message.value("game").toBool();
            if (game() != before) {
                emit gameChanged();
            }
        }
        if (message.contains("page") && message.value("page").toString() != m_page) {
            m_page = message.value("page").toString();
            emit pageChanged();
        }
        if (message.contains("alert")) {
            m_alerts->receive(message.value("alert").toObject().toVariantMap());
        }
        const QJsonObject values = message.value("values").toObject();
        for (auto it = values.begin(); it != values.end(); ++it) {
            m_values.insert(it.key(), it.value().toVariant());
            changed = true;
        }
    }
    if (m_buffer.size() > kMaxLine) {
        fail(QStringLiteral("The helper sent too much without a new line."));
        return;
    }
    if (changed) {
        emit valuesChanged();
    }
}

void Plugin::fail(const QString &why) {
    m_error = why;
    if (m_process) {
        m_process->disconnect(this);
        m_process->kill();
        // We may be inside one of its signals.
        m_process.release()->deleteLater();
    }
    forget();
    emit stateChanged();
}

void Plugin::action(const QString &name, const QVariant &value) {
    QJsonObject message{{"action", name}};
    if (value.isValid()) {
        message.insert("value", QJsonValue::fromVariant(value));
    }
    send(message);
}

void Plugin::send(const QJsonObject &message) {
    if (m_process) {
        m_process->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
    }
}

void Plugin::setStore(const QString &file) {
    m_store = file;
    QFile stored(file);
    if (stored.open(QIODevice::ReadOnly)) {
        m_settings = QJsonDocument::fromJson(stored.read(kMaxLine)).object().toVariantMap();
    }
}

void Plugin::save(const QString &key, const QVariant &value) {
    saveAll({{key, value}});
}

void Plugin::saveAll(const QVariantMap &values) {
    // A value from QML may still be wrapped in its JavaScript form.
    for (auto it = values.begin(); it != values.end(); ++it) {
        m_settings.insert(it.key(), QJsonValue::fromVariant(it.value()).toVariant());
    }
    const QJsonObject all = QJsonObject::fromVariantMap(m_settings);
    const QByteArray text = QJsonDocument(all).toJson();
    QSaveFile stored(m_store);
    if (!m_store.isEmpty() && text.size() <= kMaxLine && stored.open(QIODevice::WriteOnly)) {
        // It may hold a passphrase, so only the user can read it.
        stored.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        stored.write(text);
        stored.commit();
    }
    send({{"settings", all}});
    emit settingsChanged();
}

bool Plugin::needsPackages() const {
    return QFile::exists(m_directory + "/requirements.txt") && !QFile::exists(m_directory + "/.venv/.ready");
}

void Plugin::step(const QString &program, const QStringList &arguments, std::function<void()> then) {
    m_install = new QProcess(this);
    m_install->setWorkingDirectory(m_directory);
    m_install->setProcessChannelMode(QProcess::ForwardedChannels);
    const auto done = [this, then = std::move(then)](bool ok) {
        m_install->deleteLater();
        m_install = nullptr;
        if (ok) {
            then();
        } else {
            m_error = QStringLiteral("Installing its packages failed.");
        }
        emit stateChanged();
    };
    connect(m_install, &QProcess::finished, this,
            [done](int code, QProcess::ExitStatus status) { done(code == 0 && status == QProcess::NormalExit); });
    connect(m_install, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            done(false);
        }
    });
    m_install->start(program, arguments);
    emit stateChanged();
}

void Plugin::installPackages() {
    if (m_install || !needsPackages()) {
        return;
    }
    m_error.clear();
    step("python3", {"-m", "venv", ".venv"}, [this] {
        step(m_directory + "/.venv/bin/pip", {"install", "-r", "requirements.txt"}, [this] {
            QFile ready(m_directory + "/.venv/.ready");
            if (ready.open(QIODevice::WriteOnly) && m_enabled) {
                stop();
                start();
            }
        });
    });
}
