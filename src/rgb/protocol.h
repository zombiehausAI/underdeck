#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

// The parts of what OpenRGB sends that Underdeck uses.
struct RgbMode {
    QString name;
    QByteArray block; // the mode exactly as described, which is how it is sent back
};

struct RgbDevice {
    bool good = false;
    QList<RgbMode> modes;
    int active = -1;       // the mode in use
    int lights = 0;
    QByteArray colours;    // their number and values, as described
};

// A device description, as protocol versions 0 to 2 lay it out.
RgbDevice readDevice(const QByteArray &description, int version);
QStringList readProfiles(const QByteArray &list);
