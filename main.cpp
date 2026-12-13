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

// #include <iostream>
// #include "game.h"
// using namespace std;

// string resultText(Result r) {
//     switch (r) {
//         case Result::Planning: return "Planning";
//         case Result::Running:  return "Running";
//         case Result::Won:      return "WON";
//         case Result::Failed:   return "FAILED";
//     }
//     return "Unknown";
// }

// void clearAllPlans(Game& game) {
//     for (int i = 0; i < 3; i++)
//         game.robots[i].clearPlan();
// }

// // The original successful plan from the manual
// void setSuccessPlan(Game& game) {
//     clearAllPlans(game);

//     game.robots[0].addRoute(game.map, {1, 1});   // Engineer: B2
//     game.robots[0].addWait();
//     game.robots[0].addWait();
//     game.robots[0].addRoute(game.map, {1, 0});   // Engineer: A2

//     game.robots[1].addRoute(game.map, {3, 1});   // Scout: B4

//     game.robots[2].addRoute(game.map, {2, 4});   // Runner: B3, C3, D3, E3
// }

// void runToEnd(Game& game) {
//     while (game.result == Result::Planning || game.result == Result::Running)
//         game.stepTick();
// }

// void summary(const string& name, Game& game) {
//     cout << ">>> " << name << ": " << resultText(game.result)
//          << " at tick " << game.tick << endl << endl;
// }

// int main() {
//     Game game(Map::fixedMap());

//     // ----- 1. Successful plan -----
//     cout << "===== 1. Successful plan =====" << endl;
//     game.reset();
//     setSuccessPlan(game);
//     runToEnd(game);
//     summary("Successful plan", game);             // WON at tick 4

//     // ----- 2. Failed plan: both Engineer waits removed -----
//     cout << "===== 2. Failed plan (no Engineer waits) =====" << endl;
//     game.reset();
//     setSuccessPlan(game);
//     game.robots[0].clearPlan();
//     game.robots[0].addRoute(game.map, {1, 1});    // B2
//     game.robots[0].addRoute(game.map, {1, 0});    // A2
//     runToEnd(game);
//     summary("No waits", game);                    // FAILED at tick 12

//     // ----- 3. Repaired plan: fewest waits (1) -----
//     cout << "===== 3. Repaired plan (1 Engineer wait) =====" << endl;
//     game.reset();
//     setSuccessPlan(game);
//     game.robots[0].clearPlan();
//     game.robots[0].addRoute(game.map, {1, 1});    // B2
//     game.robots[0].addWait();
//     game.robots[0].addRoute(game.map, {1, 0});    // A2
//     runToEnd(game);
//     summary("1 wait", game);                      // WON at tick 4

//     // ----- 4a. Clear the Scout plan -----
//     cout << "===== 4a. Scout plan cleared =====" << endl;
//     game.reset();
//     setSuccessPlan(game);
//     game.robots[1].clearPlan();
//     runToEnd(game);
//     summary("Scout cleared", game);               // WON at tick 5

//     // ----- 4b. Delay the Scout by one tick -----
//     cout << "===== 4b. Scout delayed one tick =====" << endl;
//     game.reset();
//     setSuccessPlan(game);
//     game.robots[1].clearPlan();
//     game.robots[1].addWait();
//     game.robots[1].addRoute(game.map, {3, 1});    // B4
//     runToEnd(game);
//     summary("Scout delayed", game);               // FAILED at tick 12

//     // ----- 4c. Append waypoint C2 (a wall) -----
//     cout << "===== 4c. Append C2 =====" << endl;
//     game.reset();
//     setSuccessPlan(game);
//     int before = game.robots[2].plan.size();
//     bool accepted = game.robots[2].addRoute(game.map, {1, 2});
//     cout << "C2 accepted: " << (accepted ? "yes" : "no") << endl;                  // no
//     cout << "Runner commands before: " << before
//          << ", after: " << game.robots[2].plan.size() << endl << endl;             // 4, 4

//     // ----- 4d. Reset and repeat -----
//     cout << "===== 4d. Reset and repeat =====" << endl;
//     game.reset();
//     setSuccessPlan(game);
//     runToEnd(game);
//     vector<string> firstLog = game.log;
//     int firstTick = game.tick;
//     Result firstResult = game.result;

//     game.reset();
//     runToEnd(game);                               // plans were kept by reset
//     cout << "Same events: " << (game.log == firstLog ? "yes" : "no") << endl;
//     cout << "Same outcome: "
//          << ((game.tick == firstTick && game.result == firstResult) ? "yes" : "no")
//          << endl;

//     return 0;
// }

#include <iostream>
#include "maze.h"
#include "map.h"
using namespace std;

void printMaze(const Map& map) {
    for (int r = 0; r < map.rows; r++) {
        for (int c = 0; c < map.cols; c++) {
            if (map.terrain[r][c] == Terrain::Wall) cout << "# ";
            else cout << ". ";
        }
        cout << endl;
    }
}

int main() {
    unsigned int seed;
    cout << "Enter seed: ";
    cin >> seed;

    mt19937 rng(seed);          // one generator, created once

    Map maze;
    MazeInfo info;
    bool ok = generateMaze(maze, rng, info);

    printMaze(maze);
    cout << "Rooms visited: " << info.rooms << " (expected 9)" << endl;
    cout << "Passages carved: " << info.passages << " (expected 8)" << endl;
    cout << "Reachable floor tiles: " << info.reachable << " (expected 17)" << endl;
    cout << "Verification: " << (ok ? "PASSED" : "FAILED") << endl;

    // Same seed again must give the same maze
    mt19937 rng2(seed);
    Map maze2;
    MazeInfo info2;
    generateMaze(maze2, rng2, info2);
    cout << "Same seed gives same layout: "
         << (maze.terrain == maze2.terrain ? "yes" : "no") << endl;

    return 0;
}