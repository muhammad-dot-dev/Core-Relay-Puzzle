#include <iostream>
#include "game.h"

static string tileName(Position p) {
    return string(1, 'A' + p.col) + to_string(p.row + 1);
}

static string resultName(Result r) {
    switch (r) {
        case Result::Planning: return "Planning";
        case Result::Running:  return "Running";
        case Result::Won:      return "WON";
        case Result::Failed:   return "FAILED";
    }
    return "Unknown";
}

Game::Game(const Map& m) {
    map = m;
    robots[0] = Robot(Role::Engineer, map.engineerStart);
    robots[1] = Robot(Role::Scout,    map.scoutStart);
    robots[2] = Robot(Role::Runner,   map.runnerStart);
    reset();
}

void Game::reset() {
    for (int i = 0; i < 3; i++) {
        robots[i].pos = robots[i].start;
        robots[i].run = queue<Command>();     // empty the queue, plan is NOT touched
        blocked[i] = false;
        blockedCause[i] = "";
    }
    cart = map.cartPark;
    cartFrozen = false;
    hasCore = false;
    tick = 0;
    result = Result::Planning;
    log.clear();
}


void Game::startRun() {
    reset();
    for (int i = 0; i < 3; i++)
        robots[i].startRun();                 // copy plan into queue
    result = Result::Running;
}

// check Engineer's position against plates position to check if Engineer is standing on plate 
bool Game::gateOpen() const {
    return robots[0].pos == map.plate;
}

// Why Robot's planned move is not being allowed
string Game::blockedReason(int i, Position target) const {
    if (map.isWall(target))
        return "wall";

    if (target == map.gate && !gateOpen())
        return "closed gate";

    for (int j = 0; j < 3; j++) {

        const Robot& robot = robots[j];
        if (j != i && robot.pos == target)
            return "occupied by " + robot.roleName();
    }

    if (cart == target)
        return "occupied by cart";

    return "";
}

// record an event (stored and printed)
void Game::addEvent(const string& text) {
    string line = "Tick " + to_string(tick) + " | " + text;
    log.push_back(line);
    if (!quiet)
        cout << line << endl;
}

// run the front command of each robot from their queue
void Game::moveRobot(int i) {

    Robot& r = robots[i];
    string robo = r.roleName();

    // Empty queue: stay
    if (r.run.empty()) {
        addEvent(robo + " at " + tileName(r.pos) + " | no command | stays");
        return;
    }

    Command c = r.run.front();

    // Wait: stay one tick, remove the Wait
    if (c.isWait) {
        r.run.pop();
        addEvent(robo + " at " + tileName(r.pos) + " | Wait");
        return;
    }

    // Move: check if blocked
    string reason = blockedReason(i, c.target);
    if (reason != "") {
        addEvent(robo + " at " + tileName(r.pos) + " | " + tileName(c.target)
                 + " blocked by " + reason + " | Move retained");
        blocked[i] = true;
        blockedTarget[i] = c.target;
        blockedCause[i] = reason;
        return;                               // Move stays at the front of the queue
    }

    // Move is legal: move and apply tile effects immediately
    bool gateWasOpen = gateOpen();
    Position from = r.pos;
    r.pos = c.target;
    r.run.pop();

    string note = "";
    // If scout is on switch then cart frozen
    if (r.role == Role::Scout && r.pos == map.sw && !cartFrozen) {
        cartFrozen = true;
        note += " | cart frozen at " + tileName(cart);
    }
    // If runner is on core tile then collect core automatically
    if (r.role == Role::Runner && r.pos == map.core && !hasCore) {
        hasCore = true;
        note += " | core collected";
    }

    bool gateNowOpen = gateOpen();
    if (!gateWasOpen && gateNowOpen) note += " | gate opens";
    if (gateWasOpen && !gateNowOpen) note += " | gate closes";

    addEvent(robo + " moves " + tileName(from) + " -> " + tileName(r.pos) + note);
}

// cart goes to its other endpoint, unless frozen or occupied 
void Game::moveCart() {

    if (cartFrozen) {
        addEvent("Cart stays at " + tileName(cart) + " (frozen)");
        return;
    }

    // Switch cart position between two tiles
    Position target;
    if (cart == map.cartPark)
        target = map.exitPos;
    else
        target = map.cartPark;

    for (int j = 0; j < 3; j++) {
        if (robots[j].pos == target) {
            addEvent("Cart stays at " + tileName(cart) + " (" + tileName(target) + " occupied)");
            return;
        }
    }

    addEvent("Cart moves " + tileName(cart) + " -> " + tileName(target));
    cart = target;
}

// one simulation tick 
void Game::stepTick() {
    if (result == Result::Won || result == Result::Failed)
        return;                               // run is over

    if (result == Result::Planning)
        startRun();                           // build the queues first

    tick++;
    for (int i = 0; i < 3; i++)
        blocked[i] = false;                   // forget last tick's blocked moves

    moveRobot(0);                             // Engineer
    moveRobot(1);                             // Scout
    moveRobot(2);                             // Runner

    // Runner wins: stop immediately (cart does not move)
    if (robots[2].pos == map.exitPos && hasCore) {
        result = Result::Won;
        addEvent("Runner delivered the core at " + tileName(map.exitPos));
        printState();
        return;
    }

    moveCart();

    if (tick >= 12) {
        result = Result::Failed;
        addEvent("Deadline reached, mission failed");
    }

    printState();
}


// console summary
void Game::printState() const {

    if(quiet)
        return;
    cout << "   Engineer " << tileName(robots[0].pos)
         << " | Scout " << tileName(robots[1].pos)
         << " | Runner " << tileName(robots[2].pos)
         << " | Cart " << tileName(cart) << (cartFrozen ? " (frozen)" : " (moving)") << endl;
    cout << "   Gate: " << (gateOpen() ? "open" : "closed")
         << " | Core: " << (hasCore ? "collected" : "not collected")
         << " | Result: " << resultName(result) << endl;
    cout << endl;
}