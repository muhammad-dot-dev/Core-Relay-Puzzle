#include <algorithm>
#include <queue>
#include "generator.h"
#include "game.h"

// BFS from start distance is -1 for tiles that were not reached.
// If useBlockedTile is true that tile is treated like a wall.
static void runBfs(const Map& map, Position start, bool useBlockedTile, Position blockedTile, vector<vector<int>>& distance, vector<vector<Position>>& parent) {

    int rowOffset[4] = {-1, 0, 1, 0};     // up, right, down, left
    int colOffset[4] = {0, 1, 0, -1};

    distance.assign(map.rows, vector<int>(map.cols, -1));
    parent.assign(map.rows, vector<Position>(map.cols, Position()));

    queue<Position> toVisit;

    distance[start.row][start.col] = 0;
    toVisit.push(start);

    while (!toVisit.empty()) {
        Position current = toVisit.front();
        toVisit.pop();

        for (int i = 0; i < 4; i++) {

            // Create 4 tiles (UP/DOWN/LEFT/RIGHT)
            Position next;
            next.row = current.row + rowOffset[i];
            next.col = current.col + colOffset[i];

            if (map.isWall(next)) 
                continue;
            if (useBlockedTile && next == blockedTile) 
                continue;
            if (distance[next.row][next.col] != -1) 
                continue;

            distance[next.row][next.col] = distance[current.row][current.col] + 1;
            parent[next.row][next.col] = current;
            toVisit.push(next);
        }
    }
}

// Farthest reached tile Scanning row by row with ">" keeps the smallest row,
// then the smallest column, when there is a tie.
static Position findFarthest(const Map& map, const vector<vector<int>>& distance) {
    Position farthest;
    int bestDistance = -1;

    for (int row = 0; row < map.rows; row++) {
        for (int col = 0; col < map.cols; col++) {
            if (distance[row][col] > bestDistance) {
                bestDistance = distance[row][col];
                farthest.row = row;
                farthest.col = col;
            }
        }
    }
    return farthest;
}

// Route from start to end, including both tiles.
static vector<Position> buildRoute(Position start, Position end, const vector<vector<Position>>& parent) {
    vector<Position> route;
    Position current = end;

    while (!(current == start)) {
        route.push_back(current);
        current = parent[current.row][current.col];
    }
    route.push_back(start);

    reverse(route.begin(), route.end());
    return route;
}

// Replay with the real stepTick() Every trial starts from the original state.
static bool replayWins(const Map& map) {

    for (int scoutWaits = 0; scoutWaits <= 3; scoutWaits++) {
        Game game(map);
        game.quiet = true;

        game.robots[0].addRoute(game.map, map.plate);          // Engineer to plate, stays
        for (int i = 0; i < scoutWaits; i++)
            game.robots[1].addWait();                          // initial waits

        game.robots[1].addRoute(game.map, map.sw);             // Scout to switch
        game.robots[2].addRoute(game.map, map.exitPos);        // Runner through the core

        while (game.result == Result::Planning || game.result == Result::Running)
            game.stepTick();

        if (game.result == Result::Won)
            return true;
    }
    return false;
}

// One attempt Returns true if the board is accepted.
// Find locations of Scout / Switch / Engineer and  Plate as well before trying attempts
static bool tryOneAttempt(Map& map, mt19937& rng) {

    // carve the maze
    MazeInfo info;
    if (!generateMaze(map, rng, info))
        return false;

    // Random carved room for the Runner (9 rooms at odd row/col)
    int roomIndex = rng() % 9;
    Position runnerStart;
    runnerStart.row = 1 + 2 * (roomIndex / 3);
    runnerStart.col = 1 + 2 * (roomIndex % 3);

    // BFS from the Runner, find the farthest tile
    vector<vector<int>> distance;
    vector<vector<Position>> parent;
    runBfs(map, runnerStart, false, Position(), distance, parent);
    Position farthest = findFarthest(map, distance);

    // Route including the start tile
    vector<Position> route = buildRoute(runnerStart, farthest, parent);

    // Last tile = cart parking, tile before it = exit. Remove parking from route.
    Position cartParking = route.back();
    Position exitTile = route[route.size() - 2];
    route.pop_back();

    // Reject routes shorter than four moves (route has L + 1 tiles)
    int moves = (int)route.size() - 1;
    if (moves < 4)
        return false;

    // Gate at index L/2, core at the next index
    int gateIndex = moves / 2;
    int coreIndex = gateIndex + 1;
    Position gateTile = route[gateIndex];
    Position coreTile = route[coreIndex];

    // Block the gate and confirm the core is unreachable
    runBfs(map, runnerStart, true, gateTile, distance, parent);
    if (distance[coreTile.row][coreTile.col] != -1)
        return false;

    // Reachable off route tiles (with the gate closed)
    vector<vector<bool>> onRoute(map.rows, vector<bool>(map.cols, false));
    for (int i = 0; i < (int)route.size(); i++)
        onRoute[route[i].row][route[i].col] = true;

    vector<Position> candidates;
    for (int row = 0; row < map.rows; row++) {
        for (int col = 0; col < map.cols; col++) {
            if (distance[row][col] == -1)
                continue;      // not reachable
            if (onRoute[row][col])
                continue;             // on the route
            Position tile;
            tile.row = row;
            tile.col = col;
            candidates.push_back(tile);
        }
    }
    if (candidates.size() < 4)
        return false;

    // Placement: four distinct positions (standin for the instructor's helper)
    shuffle(candidates.begin(), candidates.end(), rng);
    Position engineerTile = candidates[0];
    Position plateTile    = candidates[1];
    Position scoutTile    = candidates[2];
    Position switchTile   = candidates[3];

    // Both support robots must reach their objectives with the gate closed
    vector<vector<int>> supportDistance;
    vector<vector<Position>> supportParent;

    runBfs(map, engineerTile, true, gateTile, supportDistance, supportParent);
    if (supportDistance[plateTile.row][plateTile.col] == -1)
        return false;

    runBfs(map, scoutTile, true, gateTile, supportDistance, supportParent);
    if (supportDistance[switchTile.row][switchTile.col] == -1)
        return false;

    // Store everything in the map
    map.runnerStart   = runnerStart;
    map.engineerStart = engineerTile;
    map.scoutStart    = scoutTile;
    map.plate         = plateTile;
    map.sw            = switchTile;
    map.gate          = gateTile;
    map.core          = coreTile;
    map.exitPos       = exitTile;
    map.cartPark      = cartParking;

    map.terrain[gateTile.row][gateTile.col]     = Terrain::Gate;
    map.terrain[plateTile.row][plateTile.col]   = Terrain::Plate;
    map.terrain[switchTile.row][switchTile.col] = Terrain::Switch;
    map.terrain[exitTile.row][exitTile.col]     = Terrain::Exit;

    // Replay with the real stepTick()
    return replayWins(map);
}

bool generateMission(Map& map, mt19937& rng, int maxAttempts, int& acceptedAttempt, bool forceReject) {
    
    // Try for 100(maxAttemps) times
    for (int attempt = 1; attempt <= maxAttempts; attempt++) {
        Map candidate;

        if (!tryOneAttempt(candidate, rng))
            continue;                                  // try again

        if (forceReject)
            continue;                                  // test the failure branch

        map = candidate;
        acceptedAttempt = attempt;
        return true;
    }

    acceptedAttempt = 0;
    return false;                                      // 100 attempts used up
}