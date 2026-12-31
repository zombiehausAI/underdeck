#include "audio/streams.h"

#include <algorithm>

QString programName(const QString &reported) {
    const QString prefix = QStringLiteral("ALSA plug-in [");
    return reported.startsWith(prefix) && reported.endsWith(']')
        ? reported.mid(prefix.size(), reported.size() - prefix.size() - 1) : reported;
}

QStringList programNames(const QList<Stream> &streams) {
    QStringList names;
    for (const Stream &stream : streams) {
        if (!names.contains(stream.app)) {
            names << stream.app;
        }
    }
    names.sort(Qt::CaseInsensitive);
    return names;
}

QVariantMap programStates(const QList<Stream> &streams) {
    QVariantMap states;
    for (const Stream &stream : streams) {
        QVariantMap one = states.value(stream.app).toMap();
        one["level"] = std::max(one.value("level").toDouble(), stream.level);
        one["muted"] = one.value("muted", true).toBool() && stream.muted;
        states.insert(stream.app, one);
    }
    return states;
}
