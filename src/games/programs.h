#pragma once

#include <QByteArray>
#include <QSet>
#include <QStringList>

// The running processes' folders, and the path each was started as, with "/" between folders.
// Wine and Proton name a Windows program by its Windows path, so games they run are found
// the same way as native ones, whoever started them.
QStringList processFolders(const QString &proc);
QByteArray programPath(const QString &folder);
// The file names of what is running, in lower case.
QSet<QString> runningPrograms(const QString &proc = QStringLiteral("/proc"));
