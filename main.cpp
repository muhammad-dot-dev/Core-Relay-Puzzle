// #include <iostream>
// #include <string>
// #include "pathfinding.h"
// #include "robot.h"
// using namespace std;

// string label(Position p) {
//     return string(1, 'A' + p.col) + to_string(p.row + 1);
// }

// void printPath(const Map& map, Position start, Position goal) {
//     cout << label(start) << " -> " << label(goal) << ": ";

//     vector<Position> path;
//     if (!findPath(map, start, goal, path)) {
//         cout << "REJECTED" << endl;
//     }
//     else if (path.empty()) {
//         cout << "0 moves" << endl;
//     }
//     else {
//         for (int i = 0; i < path.size(); i++) {
//             if (i > 0) cout << ", ";
//             cout << label(path[i]);
//         }
//         cout << endl;
//     }
// }

// int main() {
//     Map map = Map::fixedMap();

//     cout << "_____________TASK 01_____________________";

//     printPath(map, {2, 0}, {2, 4});   // checkpoint
//     printPath(map, {2, 0}, {2, 0});   // same tile
//     printPath(map, {2, 0}, {1, 2});   // C2 is a wall
//     printPath(map, {2, 0}, {9, 9});   // out of bounds

//     cout << "____________Task 2_______________________" << endl;

//     Robot robots[3] = {
//         Robot(Role::Engineer, map.engineerStart),
//         Robot(Role::Scout,    map.scoutStart),
//         Robot(Role::Runner,   map.runnerStart)
//     };


//     robots[0].addRoute(map, {1, 1});   // Engineer: B2
//     robots[0].addWait();
//     robots[0].addWait();
//     robots[0].addRoute(map, {1, 0});   // Engineer: A2

//     robots[1].addRoute(map, {3, 1});   // Scout: B4

//     robots[2].addRoute(map, {2, 4});   // Runner: B3, C3, D3, E3

//     // Start of a run: copy all three lists into their queues
//     for (int i = 0; i < 3; i++)
//         robots[i].startRun();

//     for (int i = 0; i < 3; i++){
//         robots[i].printRole();
//         cout << " : plan size " << robots[i].plan.size() << ", queue size " << robots[i].run.size() << endl;
//     }


//     return 0;
// }

#include <iostream>
#include "game.h"
using namespace std;

// Set the three plans for the successful mission (manual's Task 4 plan)
void setSuccessPlan(Game& game) {
    for (int i = 0; i < 3; i++)
        game.robots[i].clearPlan();

    game.robots[0].addRoute(game.map, {1, 1});   // Engineer: B2
    game.robots[0].addWait();
    game.robots[0].addWait();
    game.robots[0].addRoute(game.map, {1, 0});   // Engineer: A2

    game.robots[1].addRoute(game.map, {3, 1});   // Scout: B4

    game.robots[2].addRoute(game.map, {2, 4});   // Runner: B3, C3, D3, E3
}

// Set a plan where the Engineer leaves the plate too early (no waits)
void setBlockedPlan(Game& game) {
    for (int i = 0; i < 3; i++)
        game.robots[i].clearPlan();

    game.robots[0].addRoute(game.map, {1, 1});   // Engineer: B2
    game.robots[0].addRoute(game.map, {1, 0});   // Engineer: A2 (leaves at once)

    game.robots[1].addRoute(game.map, {3, 1});   // Scout: B4

    game.robots[2].addRoute(game.map, {2, 4});   // Runner: B3, C3, D3, E3
}

void runToEnd(Game& game) {
    while (game.result == Result::Planning || game.result == Result::Running)
        game.stepTick();
}

int main() {
    Game game(Map::fixedMap());

    // ---------- Test 1: successful run ----------
    cout << " Test 1: successful run " << endl;
    setSuccessPlan(game);
    runToEnd(game);
    cout << "Finished at tick " << game.tick << endl << endl;      // 4, WON

    vector<string> firstLog = game.log;                            // save the history

    // ---------- Test 2: reset ----------
    cout << " Test 2: reset" << endl;
    game.reset();
    cout << "Tick: " << game.tick << endl;                                        // 0
    cout << "History cleared: " << (game.log.empty() ? "yes" : "no") << endl;     // yes
    cout << "Runner back at A3: "
         << (game.robots[2].pos == game.map.runnerStart ? "yes" : "no") << endl;  // yes
    cout << "Engineer plan kept: " << game.robots[0].plan.size() << " commands" << endl;  // 4
    cout << "Queues empty until run: " << game.robots[0].run.size() << endl << endl;      // 0

    // ---------- Test 3: run again, queues rebuilt, same result ----------
    cout << " Test 3: run again after reset" << endl;
    runToEnd(game);
    cout << "Same events as first run: " << (game.log == firstLog ? "yes" : "no") << endl << endl;

    // ---------- Test 4: blocked move ----------
    cout << " Test 4: blocked move (no Engineer waits) " << endl;
    game.reset();
    setBlockedPlan(game);
    runToEnd(game);

    return 0;
}