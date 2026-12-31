#include "settings/accounts.h"

#include <QFile>
#include <QSettings>

namespace {
QSettings file() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("accounts"));
}
}

QString Accounts::read(const QString &key) {
    return file().value(key).toString();
}

void Accounts::write(const QString &key, const QString &value) {
    QSettings settings = file();
    value.isEmpty() ? settings.remove(key) : settings.setValue(key, value);
    settings.sync();
    QFile::setPermissions(settings.fileName(), QFile::ReadOwner | QFile::WriteOwner);
}
