#include "plugins/sidestage.h"

SideStage::SideStage(Stage &stage, int place, QVariantMap tapped, QObject *parent)
    : QObject(parent), m_stage(stage), m_place(place), m_tapped(std::move(tapped)) {
    connect(&stage, &Stage::changed, this, &SideStage::changed);
    connect(&stage, &Stage::alertsChanged, this, &SideStage::alertsChanged);
}

QString SideStage::page() const {
    const auto *current = static_cast<Plugin *>(m_stage.plugin());
    if (!current || current->pages().isEmpty()) {
        return {};
    }
    const QString tapped = m_tapped.value(current->id()).toString();
    if (current->hasPage(tapped)) {
        return tapped;
    }
    return current->pages().at(m_place % current->pages().size()).toMap().value("id").toString();
}

void SideStage::select(const QString &page) {
    const auto *current = static_cast<Plugin *>(m_stage.plugin());
    if (!current || !current->hasPage(page)) {
        return;
    }
    m_tapped.insert(current->id(), page);
    emit chosen(current->id(), page);
    emit changed();
}
