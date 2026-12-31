#include "sensors/gpu.h"
#include "sensors/monitor.h"

#include <QDir>
#include <QTemporaryDir>
#include <QTest>

namespace {
void write(const QString &root, const QString &path, const QByteArray &content) {
    QDir().mkpath(QFileInfo(root + path).path());
    QFile file(root + path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

class NoChips : public Chips {
    std::optional<double> cpuTemperature() const override { return std::nullopt; }
    std::optional<double> driveTemperature() const override { return std::nullopt; }
    QList<Fan> fans() const override { return {}; }
};
}

class SensorsTest : public QObject {
    Q_OBJECT

private slots:
    void readsProc() {
        QTemporaryDir dir;
        write(dir.path(), "/proc/stat", "cpu  100 0 100 700 100 0 0 0 5 0\ncpu0 1 1 1 1 1 1 1 1 0 0\n");
        write(dir.path(), "/proc/meminfo", "MemTotal: 1000 kB\nMemFree: 1 kB\nMemAvailable: 400 kB\n");
        QCOMPARE(readCpu(dir.path())->total, 1000u);
        QCOMPARE(readCpu(dir.path())->busy, 200u);
        QCOMPARE(readMemory(dir.path())->used, 600u * 1024);
    }

    void countsOnlyRealInterfaces() {
        QTemporaryDir dir;
        write(dir.path(), "/sys/class/net/eth0/device", "");
        write(dir.path(), "/sys/class/net/eth0/statistics/rx_bytes", "500\n");
        write(dir.path(), "/sys/class/net/lo/statistics/rx_bytes", "900\n");
        QCOMPARE(readNetwork(dir.path())->in, 500u);
    }

    void picksTheCardWithMostMemory() {
        QTemporaryDir dir;
        write(dir.path(), "/sys/class/drm/card0/device/mem_info_vram_total", "512\n");
        write(dir.path(), "/sys/class/drm/card1/device/mem_info_vram_total", "4096\n");
        write(dir.path(), "/sys/class/drm/card1/device/gpu_busy_percent", "42\n");
        write(dir.path(), "/sys/class/drm/card1/device/hwmon/hwmon2/temp1_input", "61000\n");
        const auto gpu = readGpu(dir.path());
        QCOMPARE(*gpu->busy, 42.0);
        QCOMPARE(*gpu->temperature, 61.0);
        QVERIFY(!gpu->watts); // not there, so not zero
    }

    void leavesOutWhatCannotBeRead() {
        QTemporaryDir dir;
        const NoChips chips;
        write(dir.path(), "/proc/meminfo", "MemTotal: 1000 kB\nMemAvailable: 400 kB\n");
        Monitor monitor(chips, dir.path());
        QVERIFY(monitor.ids().contains("ram"));
        QVERIFY(!monitor.ids().contains("cpu"));
        QVERIFY(!monitor.ids().contains("gpu"));
        QVERIFY(!monitor.ids().contains("fans"));
    }
};

QTEST_GUILESS_MAIN(SensorsTest)
#include "test_sensors.moc"
