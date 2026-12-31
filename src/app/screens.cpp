#include "app/screens.h"

int chooseScreen(const QList<ScreenInfo> &screens, const QString &wantedConnector) {
    for (int i = 0; i < screens.size(); ++i) {
        const ScreenInfo &screen = screens.at(i);
        const bool match = wantedConnector.isEmpty()
            ? screen.model.contains(QStringLiteral("XENEON EDGE"), Qt::CaseInsensitive)
            : screen.connector == wantedConnector;
        if (match) {
            return i;
        }
    }
    return -1;
}
