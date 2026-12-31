#include "app/screens.h"

int chooseScreen(const QList<ScreenInfo> &screens, const QString &wantedConnector,
                 const QString &savedModel, const QString &savedConnector) {
    const auto find = [&](const auto &matches) {
        for (int i = 0; i < screens.size(); ++i) {
            if (matches(screens.at(i))) {
                return i;
            }
        }
        return -1;
    };
    if (!wantedConnector.isEmpty()) {
        return find([&](const ScreenInfo &s) { return s.connector == wantedConnector; });
    }
    if (!savedModel.isEmpty() || !savedConnector.isEmpty()) {
        // Two screens of one model are told apart by connector.
        const int exact = find([&](const ScreenInfo &s) { return s.model == savedModel && s.connector == savedConnector; });
        return exact >= 0 || savedModel.isEmpty() ? exact
            : find([&](const ScreenInfo &s) { return s.model == savedModel; });
    }
    return find([](const ScreenInfo &s) { return s.model.contains(QStringLiteral("XENEON EDGE"), Qt::CaseInsensitive); });
}
