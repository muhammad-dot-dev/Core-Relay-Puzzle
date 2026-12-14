#pragma once
#include <string>
#include "robot.h"

enum class Result { Planning, Running, Won, Failed };

class Game {
public:
    Map map;
    Robot robots[3];            // 0 = Engineer, 1 = Scout, 2 = Runner
    Position cart;
    bool cartFrozen;
    bool hasCore;
    int tick;
    Result result;
    vector<string> log;         // event history 
    bool quiet = false;         // true means no console output
    bool blocked[3];            // did robot i have a blocked Move this tick?
    Position blockedTarget[3];  // the tile it could not enter
    string blockedCause[3];     // why (closed gate, wall, occupied by ...)

    Game(const Map& m);

    void startRun();            // reset state, copy plans into the 3 queues
    void stepTick();            // advance exactly one tick
    void reset();               // back to start, plans are kept

    bool gateOpen() const;
    string blockedReason(int i, Position target) const;
    void moveRobot(int i);
    void moveCart();
    void addEvent(const string& text);
    void printState() const;
};