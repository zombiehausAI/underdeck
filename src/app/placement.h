#pragma once

#include <QList>
#include <QString>

// Where launched programs should open, worked out apart from any desktop so it can be tested.
struct ScreenArea {
    QString name;
    qint64 area = 0;
};

// The screen for launched programs where the desktop does not say which is the main one:
// the largest that is not the dashboard's. Empty when the dashboard has the only screen.
QString launchScreen(const QList<ScreenArea> &screens, const QString &dashboard);

// A KWin script that, until the deadline, moves windows opening on the dashboard's screen to
// the user's main one, or to the fallback if KWin does not give its screens' order.
QString placementScript(const QString &from, const QString &fallback, qint64 deadlineMs);
