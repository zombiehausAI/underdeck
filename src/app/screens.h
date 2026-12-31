#pragma once

#include <QList>
#include <QString>

// What is known about a screen, kept apart from QScreen so the choice can be tested.
struct ScreenInfo {
    QString connector;
    QString model;
};

// Index of the screen to use, or -1 to wait for it. A connector named on the command line
// wins. Then the screen the user chose, by model and then connector. With no choice made, the
// Edge is found by the model name in its EDID, never by connector.
int chooseScreen(const QList<ScreenInfo> &screens, const QString &wantedConnector,
                 const QString &savedModel = {}, const QString &savedConnector = {});
