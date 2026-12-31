#pragma once

#include <QList>

struct PlayerState {
    bool playing = false;
    quint64 started = 0; // higher means it began playing more recently
    bool hasTrack = false;
};

// Which player to show. A player the user picked wins; otherwise the one that started
// playing last; with none playing, stay where we were unless it has nothing loaded.
int choosePlayer(const QList<PlayerState> &players, int current, int picked);
