#pragma once
#include <queue>
#include "string"
#include "pathfinding.h"
#include <iostream>

enum class Role { Engineer, Scout, Runner };

struct Command {
    bool isWait = false;     // true = Wait, false = Move
    Position target;         // only used for a Move
};

class Robot {
public:
    Role role;
    Position start;          // starting tile
    Position pos;            // current tile during a run
    vector<Command> plan;    // editable command list
    queue<Command> run;      // FIFO queue used during a run

    Robot() {}
    Robot(Role r, Position s);

    Position plannedEnd() const;                   // last planned position
    bool addRoute(const Map& map, Position goal);  // append a BFS route
    void addWait();                                // append one Wait
    void clearPlan();                              // empty the list
    void startRun();                               // copy plan into queue
    string roleName(Role r);
    void printRole(Role r);
};