#pragma once

#include <QList>
#include <QString>
#include <optional>

struct Fan {
    QString name;
    double rpm = 0;
    QString key; // tells it apart from the others, for the user's own name
};

// Temperatures and fans from the machine's sensor chips. Tests supply their own.
class Chips {
public:
    virtual ~Chips() = default;
    virtual std::optional<double> cpuTemperature() const = 0;
    virtual std::optional<double> driveTemperature() const = 0; // the hottest drive
    virtual QList<Fan> fans() const = 0;                        // without the GPU's
};

// Chips read through libsensors, with the user's own names and settings.
class LibChips : public Chips {
public:
    LibChips();
    ~LibChips() override;
    std::optional<double> cpuTemperature() const override;
    std::optional<double> driveTemperature() const override;
    QList<Fan> fans() const override;

private:
    bool m_ready = false;
};
