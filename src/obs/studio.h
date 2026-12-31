#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>

class Obs;

// What the full OBS view shows beyond the outputs: a preview, the sources of a scene, studio
// mode, transitions, profiles, scene collections and statistics.
class ObsStudio : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY watchingChanged) // the view is open
    Q_PROPERTY(QString picture READ picture NOTIFY pictureChanged)             // what goes out
    Q_PROPERTY(QString previewPicture READ previewPicture NOTIFY pictureChanged) // studio mode only
    Q_PROPERTY(bool studioMode READ studioMode NOTIFY changed)
    Q_PROPERTY(QString previewScene READ previewScene NOTIFY changed)
    Q_PROPERTY(QVariantList sources READ sources NOTIFY sourcesChanged) // each: id, name, shown
    Q_PROPERTY(QVariantList transitions READ transitions NOTIFY changed) // each: name, label, current
    Q_PROPERTY(QString transition READ transition NOTIFY changed)
    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY changed)
    Q_PROPERTY(QString profile READ profile NOTIFY changed)
    Q_PROPERTY(QVariantList collections READ collections NOTIFY changed)
    Q_PROPERTY(QString collection READ collection NOTIFY changed)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged) // fps, cpu, dropped, disk, times

public:
    explicit ObsStudio(Obs &obs, QObject *parent = nullptr);

    bool watching() const { return m_watching; }
    void setWatching(bool watching);
    QString picture() const { return m_picture; }
    QString previewPicture() const { return m_previewPicture; }
    bool studioMode() const { return m_studio; }
    QString previewScene() const { return m_preview; }
    QVariantList sources() const { return m_sources; }
    QVariantList transitions() const { return choices(m_transitions, m_transition); }
    QString transition() const { return m_transition; }
    QVariantList profiles() const { return choices(m_profiles, m_profile); }
    QString profile() const { return m_profile; }
    QVariantList collections() const { return choices(m_collections, m_collection); }
    QString collection() const { return m_collection; }
    QVariantMap stats() const { return m_stats; }

    // In studio mode a scene is lined up first; otherwise it goes straight out.
    Q_INVOKABLE void pickScene(const QString &name);
    Q_INVOKABLE void showSource(int id, bool shown);
    Q_INVOKABLE void setStudioMode(bool on);
    Q_INVOKABLE void transitionNow();
    Q_INVOKABLE void setTransition(const QString &name);
    Q_INVOKABLE void setProfile(const QString &name);
    Q_INVOKABLE void setCollection(const QString &name);

signals:
    void watchingChanged();
    void changed();
    void sourcesChanged();
    void pictureChanged();
    void statsChanged();

private:
    static QVariantList choices(const QStringList &names, const QString &current);
    QString shownScene() const; // whose sources are listed
    void load();
    void listSources();
    void clear();
    void tick();
    void read(const QString &type, const QJsonObject &data, const QString &id);

    Obs &m_obs;
    QTimer m_timer;
    QStringList m_transitions, m_profiles, m_collections;
    QString m_picture, m_previewPicture, m_preview, m_transition, m_profile, m_collection, m_listed;
    QVariantList m_sources;
    QVariantMap m_stats;
    bool m_watching = false, m_studio = false;
    int m_ticks = 0;
};
