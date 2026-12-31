#pragma once

#include <QString>
#include <QStringList>

// The Windows game being played through Wine or Proton, however it was started, or empty.
// It takes a Windows program that is none of Wine's own and no launcher or helper, with a
// 3D library loaded and a game's appetite for memory. known holds the names of the games in
// the application menu, to give it its proper name.
QString wineGame(const QStringList &known, const QString &proc = QStringLiteral("/proc"));
