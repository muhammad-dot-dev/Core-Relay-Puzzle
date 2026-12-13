#include <iostream>
#include <string>
#include "pathfinding.h"
#include "robot.h"
using namespace std;

string label(Position p) {
    return string(1, 'A' + p.col) + to_string(p.row + 1);
}

void printPath(const Map& map, Position start, Position goal) {
    cout << label(start) << " -> " << label(goal) << ": ";

    vector<Position> path;
    if (!findPath(map, start, goal, path)) {
        cout << "REJECTED" << endl;
    }
    else if (path.empty()) {
        cout << "0 moves" << endl;
    }
    else {
        for (int i = 0; i < path.size(); i++) {
            if (i > 0) cout << ", ";
            cout << label(path[i]);
        }
        cout << endl;
    }
}

int main() {
    Map map = Map::fixedMap();

    cout << "_____________TASK 01_____________________";

    printPath(map, {2, 0}, {2, 4});   // checkpoint
    printPath(map, {2, 0}, {2, 0});   // same tile
    printPath(map, {2, 0}, {1, 2});   // C2 is a wall
    printPath(map, {2, 0}, {9, 9});   // out of bounds

    cout << "____________Task 2_______________________" << endl;

    Robot robots[3] = {
        Robot(Role::Engineer, map.engineerStart),
        Robot(Role::Scout,    map.scoutStart),
        Robot(Role::Runner,   map.runnerStart)
    };


    robots[0].addRoute(map, {1, 1});   // Engineer: B2
    robots[0].addWait();
    robots[0].addWait();
    robots[0].addRoute(map, {1, 0});   // Engineer: A2

    robots[1].addRoute(map, {3, 1});   // Scout: B4

    robots[2].addRoute(map, {2, 4});   // Runner: B3, C3, D3, E3

    // Start of a run: copy all three lists into their queues
    for (int i = 0; i < 3; i++)
        robots[i].startRun();

    for (int i = 0; i < 3; i++){
        robots[i].printRole(robots[i].role);
        cout << " : plan size " << robots[i].plan.size() << ", queue size " << robots[i].run.size() << endl;
    }


    return 0;
}