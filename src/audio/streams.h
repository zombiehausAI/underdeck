#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

// One stream of sound from a program.
struct Stream {
    uint32_t index = 0;
    QString app;
    double level = 0; // 0 to 1
    bool muted = false;
    int channels = 2;
};

// Programs that reach the sound server through ALSA are named "ALSA plug-in [program]".
QString programName(const QString &reported);
// The programs behind the streams, in alphabetical order.
QStringList programNames(const QList<Stream> &streams);
// For each program: the loudest of its streams, and muted only if all of them are.
QVariantMap programStates(const QList<Stream> &streams);
