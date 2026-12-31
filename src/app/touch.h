#pragma once

#include <QString>
#include <optional>

// The Edge's touchscreen, as KWin knows it. KWin does not match it to the Edge by itself.
// Empty results mean there is no such device, or this is not KDE.
namespace touch {
// The connector it is assigned to; an empty string means to no screen.
std::optional<QString> assignedTo();
bool assign(const QString &connector);
}
