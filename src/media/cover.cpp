#include "media/cover.h"

#include <QBuffer>
#include <QFile>
#include <QImageReader>
#include <QNetworkReply>
#include <QUrl>
#include <array>

namespace {
// Covers come from other programs and the web, so their size is limited.
constexpr qint64 kMaxBytes = 8 * 1024 * 1024;
const std::pair<QColor, QColor> kPlain{QColor(0xff, 0x6b, 0x8b), QColor(0x6a, 0x5c, 0xff)};
}

std::pair<QColor, QColor> coloursFrom(const QImage &image) {
    if (image.isNull()) {
        return kPlain;
    }
    const QImage small = image.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_RGB32);
    std::array<double, 12> weight{};
    for (int y = 0; y < small.height(); ++y) {
        for (int x = 0; x < small.width(); ++x) {
            const QColor pixel = small.pixelColor(x, y);
            // Near-grey and near-black pixels have a hue, but not one anyone sees.
            if (pixel.hsvHue() >= 0 && pixel.hsvSaturationF() > 0.2 && pixel.valueF() > 0.2) {
                weight[pixel.hsvHue() / 30] += pixel.hsvSaturationF() * pixel.valueF();
            }
        }
    }
    int best = 0;
    for (int i = 1; i < 12; ++i) {
        best = weight[i] > weight[best] ? i : best;
    }
    if (weight[best] < 1) {
        return {QColor(0xe8, 0xe8, 0xee), QColor(0x6c, 0x70, 0x80)}; // a grey cover
    }
    int other = (best + 4) % 12;
    for (int i = 0; i < 12; ++i) {
        const int away = std::min(std::abs(i - best), 12 - std::abs(i - best));
        other = away >= 2 && weight[i] > weight[other] ? i : other;
    }
    return {QColor::fromHsv(best * 30 + 15, 170, 255), QColor::fromHsv(other * 30 + 15, 190, 220)};
}

Cover::Cover(bool allowNetwork, QObject *parent)
    : QObject(parent), m_colours(kPlain), m_allowNetwork(allowNetwork) {}

QString Cover::source() const {
    return m_image.isNull() ? QString() : QStringLiteral("image://cover/%1").arg(m_serial);
}

void Cover::setAllowNetwork(bool allow) {
    if (allow != m_allowNetwork) {
        m_allowNetwork = allow;
        const QString url = m_url;
        m_url.clear();
        load(url);
    }
}

void Cover::load(const QString &url) {
    if (url == m_url) {
        return;
    }
    m_url = url;
    const QUrl address(url);
    if (address.isLocalFile()) {
        QFile file(address.toLocalFile());
        show(file.open(QIODevice::ReadOnly) && file.size() <= kMaxBytes ? file.readAll() : QByteArray());
    } else if (address.scheme() == QLatin1String("data")) {
        show(QByteArray::fromBase64(url.section(QLatin1Char(','), 1).toLatin1()));
    } else if (m_allowNetwork && (address.scheme() == QLatin1String("https") || address.scheme() == QLatin1String("http"))) {
        QNetworkRequest request(address);
        request.setTransferTimeout(8000);
        QNetworkReply *reply = m_network.get(request);
        connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 received) {
            if (received > kMaxBytes) {
                reply->abort();
            }
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, url] {
            // A slow answer for an earlier track is ignored.
            if (url == m_url) {
                show(reply->error() == QNetworkReply::NoError ? reply->readAll() : QByteArray());
            }
            reply->deleteLater();
        });
    } else {
        show({});
    }
}

void Cover::show(const QByteArray &data) {
    QBuffer buffer;
    buffer.setData(data);
    QImageReader reader(&buffer);
    const QSize size = reader.size();
    if (size.width() > 1280 || size.height() > 1280) {
        reader.setScaledSize(size.scaled(1280, 1280, Qt::KeepAspectRatio));
    }
    m_image = reader.read();
    m_colours = coloursFrom(m_image);
    ++m_serial;
    emit changed();
}

QImage CoverProvider::requestImage(const QString &, QSize *size, const QSize &) {
    const QImage image = m_cover->image();
    if (size) {
        *size = image.size();
    }
    return image;
}
