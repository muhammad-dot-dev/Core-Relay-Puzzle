#include "robot.h"


Robot::Robot(Role r, Position s) {
    role = r;
    start = s;
    pos = s;
}

// Target of the last Move, or the start tile if there are no Moves
Position Robot::plannedEnd() const {
    for (int i = (int)plan.size() - 1; i >= 0; i--) {
        if (!plan[i].isWait)
            return plan[i].target;
    }
    return start;
}

bool Robot::addRoute(const Map& map, Position goal) {
    vector<Position> path;
    // Check user's plan is implementable or not
    if (!findPath(map, plannedEnd(), goal, path))
        return false;                 // rejected: plan stays unchanged

    for (int i = 0; i < (int)path.size(); i++) {
        Command c;
        c.isWait = false;
        c.target = path[i];
        plan.push_back(c);
    }
    return true;                      // empty path = zero moves added
}

void Robot::addWait() {
    Command c;
    c.isWait = true;
    plan.push_back(c);
}

void Robot::clearPlan() {
    plan.clear();
}

// Add the plan taken from command into run queue of each robot
void Robot::startRun() {
    run = queue<Command>();           // empty the queue first
    for (int i = 0; i < (int)plan.size(); i++)
        run.push(plan[i]);
}

string Robot:: roleName() const {

    switch (role) {
        case Role::Engineer: return "Engineer";
        case Role::Scout:    return "Scout";
        case Role::Runner:   return "Runner";
    }
    return "Unknown";
}

void Robot:: printRole() {
    cout << roleName();
}