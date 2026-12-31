#include "extras/todos.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

#include <algorithm>

namespace {
constexpr int kMost = 100;
}

Todos::Todos(QString file, QObject *parent) : QObject(parent), m_file(std::move(file)) {
    QFile stored(m_file);
    if (stored.open(QIODevice::ReadOnly)) {
        for (const QVariant &item : QJsonDocument::fromJson(stored.read(256 * 1024)).array().toVariantList()) {
            const QVariantMap one = item.toMap();
            if (!one.value("text").toString().isEmpty() && m_items.size() < kMost) {
                m_items << QVariantMap{{"text", one.value("text").toString()}, {"done", one.value("done").toBool()}};
            }
        }
    }
}

bool Todos::add(const QString &text) {
    const QString words = text.simplified().left(200);
    if (words.isEmpty() || m_items.size() >= kMost) {
        return false;
    }
    m_items << QVariantMap{{"text", words}, {"done", false}};
    store();
    return true;
}

void Todos::toggle(int index) {
    if (index < 0 || index >= m_items.size()) {
        return;
    }
    QVariantMap one = m_items[index].toMap();
    one["done"] = !one.value("done").toBool();
    m_items[index] = one;
    store();
}

void Todos::clearDone() {
    m_items.removeIf([](const QVariant &item) { return item.toMap().value("done").toBool(); });
    store();
}

void Todos::store() {
    std::stable_partition(m_items.begin(), m_items.end(),
                          [](const QVariant &item) { return !item.toMap().value("done").toBool(); });
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile file(m_file);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(QJsonDocument(QJsonArray::fromVariantList(m_items)).toJson()) < 0 || !file.commit()) {
        qWarning("Could not save the to-do list to %s.", qPrintable(m_file));
    }
    emit changed();
}
