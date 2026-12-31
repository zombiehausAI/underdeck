#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>
#include <optional>

// The parts of updating that need no network, kept apart so they can be tested.
struct Release {
    QString version, notes;
    QUrl package, sums;
};

// GitHub's answer for the latest release. Empty unless it is newer than the running version
// and carries a package and its checksums, both served by GitHub.
std::optional<Release> newerRelease(const QByteArray &json, const QString &running);

// True when sums, in sha256sum's format, lists this file with its current contents.
bool listedIn(const QByteArray &sums, const QString &file);
