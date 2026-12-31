#pragma once

#include <QObject>
#include <QVariantList>

// What the user still has to decide: which screen, and whether to set up its touch.
class Setup : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList screens READ screens NOTIFY changed) // connector, label, chosen
    Q_PROPERTY(bool needsScreen READ needsScreen NOTIFY changed)
    Q_PROPERTY(bool needsTouch READ needsTouch NOTIFY changed)

public:
    explicit Setup(QObject *parent = nullptr);

    QVariantList screens() const;
    bool needsScreen() const;
    bool needsTouch() const;

    // The remembered screen, by model, then connector. Empty when none was chosen.
    QString savedModel() const;
    QString savedConnector() const;

    Q_INVOKABLE void choose(const QString &connector);
    Q_INVOKABLE void setUpTouch();
    // Does it without asking, once, so that a later change by the user stays.
    void autoTouch() {
        if (needsTouch()) {
            setUpTouch();
        }
    }
    // For the installer: matches touch to a connected Edge. Returns the exit code.
    static int installTouch(bool undo);
    Q_INVOKABLE void declineTouch();

signals:
    void changed();
    void screenChosen();

private:
    int current() const;
};
