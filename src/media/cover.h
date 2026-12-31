#pragma once

#include <QColor>
#include <QImage>
#include <QNetworkAccessManager>
#include <QObject>
#include <QQuickImageProvider>
#include <utility>

// Two strong colours from a picture, bright enough to use as an accent on a dark ground.
std::pair<QColor, QColor> coloursFrom(const QImage &image);

// Loads the current cover art. Web addresses are only fetched when allowed.
class Cover : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString source READ source NOTIFY changed)
    Q_PROPERTY(QColor first READ first NOTIFY changed)
    Q_PROPERTY(QColor second READ second NOTIFY changed)

public:
    explicit Cover(bool allowNetwork, QObject *parent = nullptr);

    void load(const QString &url);
    void setAllowNetwork(bool allow);
    QString source() const;
    QColor first() const { return m_colours.first; }
    QColor second() const { return m_colours.second; }
    QImage image() const { return m_image; }

signals:
    void changed();

private:
    void show(const QByteArray &data);

    QNetworkAccessManager m_network;
    QString m_url;
    QImage m_image;
    std::pair<QColor, QColor> m_colours;
    int m_serial = 0;
    bool m_allowNetwork;
};

// Hands the loaded picture to QML, so it is not fetched a second time.
class CoverProvider : public QQuickImageProvider {
public:
    explicit CoverProvider(const Cover *cover) : QQuickImageProvider(Image), m_cover(cover) {}
    QImage requestImage(const QString &, QSize *size, const QSize &) override;

private:
    const Cover *m_cover;
};
