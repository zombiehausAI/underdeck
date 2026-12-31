#include "rgb/protocol.h"

#include <QDataStream>
#include <QIODevice>

namespace {
constexpr qint64 kMostBytes = 4 * 1024 * 1024;

// Reads little-endian fields and notices running off the end.
struct Reader {
    QDataStream in;
    const QByteArray &data;

    explicit Reader(const QByteArray &bytes) : in(bytes), data(bytes) { in.setByteOrder(QDataStream::LittleEndian); }
    qsizetype at() const { return in.device()->pos(); }
    quint16 small() {
        quint16 value = 0;
        in >> value;
        return value;
    }
    quint32 large() {
        quint32 value = 0;
        in >> value;
        return value;
    }
    void skip(qint64 bytes) {
        if (bytes < 0 || bytes > kMostBytes || in.skipRawData(int(bytes)) != bytes) {
            in.setStatus(QDataStream::ReadPastEnd);
        }
    }
    // A length and that many bytes, the last of them a zero.
    QString text() {
        const quint16 length = small();
        const qsizetype from = at();
        skip(length);
        return good() ? QString::fromUtf8(data.mid(from, length).constData()) : QString();
    }
    bool good() const { return in.status() == QDataStream::Ok; }
};
}

RgbDevice readDevice(const QByteArray &description, int version) {
    Reader data(description);
    RgbDevice device;
    data.skip(8); // size and device type
    const int texts = version >= 1 ? 6 : 5; // name, vendor, description, version, serial, location
    for (int i = 0; i < texts; ++i) {
        data.text();
    }
    const quint16 modes = data.small();
    device.active = int(data.large());
    for (int i = 0; i < modes && data.good(); ++i) {
        const qsizetype from = data.at();
        const QString name = data.text();
        data.skip(9 * 4);
        data.skip(4 * data.small()); // the mode's colours
        if (data.good()) {
            device.modes.append({name, description.mid(from, data.at() - from)});
        }
    }
    const quint16 zones = data.small();
    for (int i = 0; i < zones && data.good(); ++i) {
        data.text();
        data.skip(4 * 4);
        data.skip(data.small()); // the matrix map
    }
    const quint16 lights = data.small();
    for (int i = 0; i < lights && data.good(); ++i) {
        data.text();
        data.skip(4);
    }
    const qsizetype from = data.at();
    const quint16 colours = data.small();
    data.skip(4 * colours);
    device.good = data.good();
    if (device.good) {
        device.lights = colours;
        device.colours = description.mid(from, data.at() - from);
    }
    return device;
}

QStringList readProfiles(const QByteArray &list) {
    Reader data(list);
    data.skip(4); // size
    const quint16 count = data.small();
    QStringList names;
    for (int i = 0; i < count && data.good(); ++i) {
        const QString name = data.text();
        if (!name.isEmpty()) {
            names << name;
        }
    }
    return names;
}
