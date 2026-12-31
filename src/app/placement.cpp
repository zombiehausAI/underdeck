#include "app/placement.h"

#include <QJsonArray>
#include <QJsonDocument>

QString launchScreen(const QList<ScreenArea> &screens, const QString &dashboard) {
    ScreenArea best;
    for (const ScreenArea &screen : screens) {
        if (screen.name != dashboard && screen.area > best.area) {
            best = screen;
        }
    }
    return best.name;
}

QString placementScript(const QString &from, const QString &fallback, qint64 deadlineMs) {
    // As JSON, so that no screen name can be read as code.
    const QString names = QString::fromUtf8(QJsonDocument(QJsonArray{from, fallback}).toJson(QJsonDocument::Compact));
    return QStringLiteral(R"(const [from, fallback] = %1;
function place(window) {
    if (Date.now() > %2 || window.specialWindow || window.resourceClass === "underdeck"
        || !window.output || window.output.name !== from) {
        return;
    }
    // KWin's order starts with the screen the user made primary.
    const target = (workspace.screenOrder || []).find(screen => screen.name !== from)
        || workspace.screens.find(screen => screen.name === fallback);
    if (target) {
        workspace.sendClientToScreen(window, target);
    }
}
workspace.windowAdded.connect(place);
)").arg(names).arg(deadlineMs);
}
