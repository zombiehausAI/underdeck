#include "media/selection.h"

int choosePlayer(const QList<PlayerState> &players, int current, int picked) {
    if (picked >= 0 && picked < players.size()) {
        return picked;
    }
    int best = -1;
    for (int i = 0; i < players.size(); ++i) {
        if (players.at(i).playing && (best < 0 || players.at(i).started > players.at(best).started)) {
            best = i;
        }
    }
    if (best >= 0) {
        return best;
    }
    const bool here = current >= 0 && current < players.size();
    if (here && players.at(current).hasTrack) {
        return current;
    }
    for (int i = 0; i < players.size(); ++i) {
        if (players.at(i).hasTrack) {
            return i;
        }
    }
    if (here) {
        return current;
    }
    return players.isEmpty() ? -1 : 0;
}
