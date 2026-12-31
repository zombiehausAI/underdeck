#include "settings/look.h"

#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

namespace {
constexpr qint64 kMaxLook = 24 * 1024 * 1024;
const QStringList kKinds{"plain", "gradient", "cover", "picture", "video"};
const QStringList kStyles{"aurora", "cockpit", "paper", "ambient"};

QVariant number(const QVariant &value, double low, double high) {
    bool ok = false;
    const double n = value.toDouble(&ok);
    return ok && std::isfinite(n) ? QVariant(std::clamp(n, low, high)) : QVariant();
}

QJsonObject readObject(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > kMaxLook) {
        return {};
    }
    return QJsonDocument::fromJson(file.readAll()).object();
}

bool writeFile(const QString &path, const QByteArray &data) {
    QDir().mkpath(QFileInfo(path).path());
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}
}

Look::Look(QString directory, QObject *parent) : QObject(parent), m_directory(std::move(directory)) {
    const QJsonObject stored = readObject(file());
    for (auto it = stored.begin(); it != stored.end(); ++it) {
        const QVariant value = clean(it.key(), it.value().toVariant());
        if (value.isValid()) {
            m_values.insert(it.key(), value);
        }
    }
    // Sliders change many times a second; the file is written once they settle.
    m_save.setSingleShot(true);
    m_save.setInterval(400);
    connect(&m_save, &QTimer::timeout, this, &Look::write);
}

Look::~Look() {
    if (m_save.isActive()) {
        write();
    }
}

QVariant Look::clean(const QString &key, const QVariant &value) {
    static const QRegularExpression part(QStringLiteral("^place\\.(aurora|cockpit|paper|ambient)\\.(wide|deck|tall)\\.[a-z0-9_-]+$"));
    static const QRegularExpression colour(QStringLiteral("^(accent|ink|bg\\.color2?|tone\\.[a-z]+)$"));
    static const QRegularExpression percent(QStringLiteral("^(card|bg\\.dim|bg\\.blur|alpha\\.[a-z]+)$"));
    static const QRegularExpression flag(QStringLiteral("^(clock\\.12h|clock\\.seconds|hide\\.[a-z0-9_-]+)$"));
    static const QRegularExpression page(QStringLiteral("^page\\.[a-z0-9_-]+$"));
    const QString text = value.toString();
    if (key == "style") {
        return kStyles.contains(text) ? QVariant(text) : QVariant();
    }
    if (key == "bg.kind") {
        return kKinds.contains(text) ? QVariant(text) : QVariant();
    }
    if (key == "bg.fit") {
        return QStringList{"fill", "fit", "stretch", "tile"}.contains(text) ? QVariant(text) : QVariant();
    }
    if (key == "bg.picture") {
        // Only files on this computer: a look never reaches out to the network.
        return text.startsWith('/') ? QVariant(text) : QVariant();
    }
    if (key == "visualiser") {
        return QStringList{"bars", "mirror", "dots", "wave", "pulse", "radial"}.contains(text) ? QVariant(text)
                                                                                               : QVariant();
    }
    if (key == "font") {
        return !text.isEmpty() && text.size() < 100 ? QVariant(text) : QVariant();
    }
    if (key == "font.scale") {
        return number(value, 0.8, 1.5);
    }
    if (key == "corner") {
        return number(value, 0, 80);
    }
    if (colour.match(key).hasMatch()) {
        const QColor parsed = QColor::fromString(text);
        return parsed.isValid() ? QVariant(parsed.name()) : QVariant();
    }
    if (percent.match(key).hasMatch()) {
        return number(value, 0, 100);
    }
    if (flag.match(key).hasMatch()) {
        return value.typeId() == QMetaType::Bool ? value : QVariant();
    }
    if (page.match(key).hasMatch()) {
        const QVariant n = number(value, 1, 3);
        return n.isValid() ? QVariant(qRound(n.toDouble())) : QVariant();
    }
    if (part.match(key).hasMatch()) {
        const QVariantMap in = value.toMap();
        QVariantMap out;
        for (const char *axis : {"x", "y"}) {
            if (in.contains(axis) && number(in.value(axis), -3000, 3000).isValid()) {
                out.insert(axis, number(in.value(axis), -3000, 3000));
            }
        }
        if (in.contains("size") && number(in.value("size"), 0.4, 3).isValid()) {
            out.insert("size", number(in.value("size"), 0.4, 3));
        }
        if (in.value("gone").toBool()) {
            out.insert("gone", true);
        }
        return out;
    }
    return {};
}

void Look::set(const QString &key, const QVariant &value) {
    const QVariant cleaned = clean(key, value);
    if (cleaned.isValid() && m_values.value(key) != cleaned) {
        m_values.insert(key, cleaned);
        m_save.start();
        emit changed();
    }
}

void Look::removePrefix(const QString &prefix, bool exact) {
    const auto removed = m_values.removeIf([&](const auto &entry) {
        return exact ? entry.key() == prefix : entry.key().startsWith(prefix);
    });
    if (removed) {
        m_save.start();
        emit changed();
    }
}

void Look::write() const {
    if (!writeFile(file(), QJsonDocument(QJsonObject::fromVariantMap(m_values)).toJson())) {
        qWarning("Could not save the look to %s.", qPrintable(file()));
    }
}

QString Look::saveCopy() {
    QVariantMap values = m_values;
    QJsonObject look{{"underdeck", 1}};
    QFile picture(values.take("bg.picture").toString());
    if (picture.fileName().size() && picture.size() <= 16 * 1024 * 1024 && picture.open(QIODevice::ReadOnly)) {
        look.insert("picture", QString::fromLatin1(picture.readAll().toBase64()));
        look.insert("pictureType", QFileInfo(picture).suffix().toLower());
    }
    look.insert("values", QJsonObject::fromVariantMap(values));
    const QString path = m_directory + "/looks/look-"
        + QDateTime::currentDateTime().toString("yyyy-MM-dd-HHmmss") + ".underdeck.json";
    return writeFile(path, QJsonDocument(look).toJson(QJsonDocument::Compact)) ? path : QString();
}

bool Look::load(const QString &path) {
    const QJsonObject look = readObject(path);
    if (look.value("underdeck").toInt() != 1 || !look.value("values").isObject()) {
        return false;
    }
    QVariantMap values;
    const QJsonObject stored = look.value("values").toObject();
    for (auto it = stored.begin(); it != stored.end(); ++it) {
        const QVariant value = clean(it.key(), it.value().toVariant());
        // A path from someone else's computer means nothing here.
        if (value.isValid() && it.key() != "bg.picture") {
            values.insert(it.key(), value);
        }
    }
    // The type only picks a file name ending, and only from this list.
    const QString type = look.value("pictureType").toString();
    const QByteArray picture = QByteArray::fromBase64(look.value("picture").toString().toLatin1());
    if (!picture.isEmpty() && QStringList{"png", "jpg", "jpeg", "gif", "webp"}.contains(type)) {
        const QString target = m_directory + "/backgrounds/" + QFileInfo(path).completeBaseName() + "." + type;
        if (writeFile(target, picture)) {
            values.insert("bg.picture", target);
        }
    }
    m_values = values;
    m_save.start();
    emit changed();
    return true;
}

QVariantList Look::themes(const QString &directory) const {
    QVariantList themes;
    const QDir folder(directory);
    for (const QString &name : folder.entryList({"*.underdeck.json"}, QDir::Files, QDir::Name)) {
        const QJsonObject theme = readObject(folder.filePath(name));
        themes << QVariantMap{{"name", theme.value("name").toString()},
                              {"values", theme.value("values").toObject().toVariantMap()}};
    }
    return themes;
}

void Look::applyTheme(const QVariantMap &values) {
    static const QRegularExpression appearance(QStringLiteral(
        "^(accent|ink|card|corner|font|bg\\.(kind|color2?|dim|blur)|alpha\\..+|tone\\..+)$"));
    m_values.removeIf([](const auto &entry) { return appearance.match(entry.key()).hasMatch(); });
    // Paper is drawn without card backgrounds: its text would sit against their edges.
    const bool bare = m_values.value("style") == "paper";
    for (auto it = values.begin(); it != values.end(); ++it) {
        const QVariant value = clean(it.key(), it.value());
        if (value.isValid() && appearance.match(it.key()).hasMatch() && !(bare && it.key() == "card")) {
            m_values.insert(it.key(), value);
        }
    }
    m_save.start();
    emit changed();
}

QStringList Look::saved() const {
    QStringList result;
    const QDir looks(m_directory + "/looks");
    for (const QString &name : looks.entryList({"*.underdeck.json"}, QDir::Files, QDir::Time)) {
        result.append(looks.filePath(name));
    }
    return result;
}
