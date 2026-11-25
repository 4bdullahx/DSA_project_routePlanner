// StopSelection.h - the places the user has chosen to visit, in the order they were added.
// A Stack remembers the order of additions so "undo last added stop" can pop it.
// Used by both the console menu and the GUI.
#ifndef STOPSELECTION_H
#define STOPSELECTION_H

#include "DynArray.h"
#include "Stack.h"

class StopSelection {
public:
    bool add(int placeId);                  // add a stop (false if already chosen)
    bool remove(int placeId);               // remove a stop (false if it was not chosen)
    bool toggle(int placeId);               // add if missing, remove if present; returns true if now chosen
    int undoLast();                         // remove the most recently added stop still chosen; -1 if none
    bool contains(int placeId) const;       // is this place chosen?
    const DynArray<int>& stops() const;     // the chosen places in the order they were added
    int size() const;                       // number of chosen places
    void clear();                           // remove everything

private:
    DynArray<int> chosen;
    Stack<int> history;   // every add is pushed; undo pops
};

#endif
