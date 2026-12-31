#pragma once

#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

// Everything the user has chosen about how the dashboard looks, as flat keys such as
// "accent" or "alpha.cards". A key that is absent means the style's own value.
class Look : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap values READ values NOTIFY changed)
    Q_PROPERTY(double textScale READ textScale NOTIFY changed) // every size of text is multiplied by it

public:
    // directory holds look.json, saved looks and imported pictures.
    explicit Look(QString directory, QObject *parent = nullptr);
    ~Look() override;

    QVariantMap values() const { return m_values; }
    double textScale() const { return qBound(0.8, m_values.value("font.scale", 1.0).toDouble(), 1.5); }

    Q_INVOKABLE void set(const QString &key, const QVariant &value);
    Q_INVOKABLE void unset(const QString &key) { removePrefix(key, true); }
    Q_INVOKABLE void removePrefix(const QString &prefix, bool exact = false);
    Q_INVOKABLE void reset() { removePrefix(QString()); }

    // A saved look carries its picture inside it, so it can be given to someone else.
    Q_INVOKABLE QString saveCopy();                 // returns the new file's path, or empty
    Q_INVOKABLE bool load(const QString &path);     // false when the file is not a look
    Q_INVOKABLE QStringList saved() const;          // paths, newest first

    // The themes that come with the app: looks that set colours and shape, not the layout.
    Q_INVOKABLE QVariantList themes(const QString &directory = QStringLiteral(":/themes")) const; // name, values
    // Replaces the appearance with a theme's, keeping the style, what was moved, hidden or paged,
    // and the user's picture. An empty theme goes back to the style's own.
    Q_INVOKABLE void applyTheme(const QVariantMap &values);

    // The value in the form it may be stored, or invalid. Looks from others pass through here.
    static QVariant clean(const QString &key, const QVariant &value);

signals:
    void changed();

private:
    void write() const;
    QString file() const { return m_directory + "/look.json"; }

    QString m_directory;
    QVariantMap m_values;
    QTimer m_save;
};
