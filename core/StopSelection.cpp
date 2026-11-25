// StopSelection.cpp - chosen stops plus an undo stack.
#include "StopSelection.h"

// Append the place and remember it on the history stack.
bool StopSelection::add(int placeId) {
    if (chosen.contains(placeId)) {
        return false;
    }
    chosen.add(placeId);
    history.push(placeId);
    return true;
}

// Remove the place from the chosen list (its old history entry is skipped later by undo).
bool StopSelection::remove(int placeId) {
    int index = chosen.indexOf(placeId);
    if (index == -1) {
        return false;
    }
    chosen.removeAt(index);
    return true;
}

// Flip the place in or out of the selection.
bool StopSelection::toggle(int placeId) {
    if (contains(placeId)) {
        remove(placeId);
        return false;
    }
    add(placeId);
    return true;
}

// Pop the history until we find a place that is still chosen, then remove it.
int StopSelection::undoLast() {
    while (!history.isEmpty()) {
        int placeId = history.pop();
        if (chosen.contains(placeId)) {
            remove(placeId);
            return placeId;
        }
    }
    return -1;
}

// True if the place is chosen.
bool StopSelection::contains(int placeId) const {
    return chosen.contains(placeId);
}

// Chosen places in the order they were added.
const DynArray<int>& StopSelection::stops() const {
    return chosen;
}

// Number of chosen places.
int StopSelection::size() const {
    return chosen.size();
}

// Forget everything, including the undo history.
void StopSelection::clear() {
    chosen.clear();
    history.clear();
}
