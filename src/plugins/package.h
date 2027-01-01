#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>
#include <optional>

// The parts of adding a plugin that need no network, kept apart so they can be tested.
struct Offer {
    QString repo, version, file;
    QUrl package, sums; // sums is empty when the release has no checksums
};

// "owner/name" from that or from a GitHub address. Empty when it is neither.
QString repository(const QString &text);

// The package in GitHub's answer for a repository's latest release: a .tar.gz or a .zip.
std::optional<Offer> offerIn(const QByteArray &json, const QString &repo);

struct Unpacked {
    QString directory, id; // both empty when there is no plugin here to install
};

// The plugin in an unpacked download: one folder with a manifest.json, or the whole of it.
// A download holding a link of any kind is refused.
Unpacked pluginIn(const QString &unpacked, const QString &repo);

// Whether a release is newer than what is here. Tags that are not numbers count as newer
// when they merely differ. No release is never newer.
bool newerVersion(const QString &offered, const QString &have);

// Moves a plugin into the plugins folder, over an earlier one of the same name. The Python
// packages installed for the earlier one are kept. spare is an empty folder for the old files.
bool place(const Unpacked &plugin, const QString &plugins, const QString &spare);
