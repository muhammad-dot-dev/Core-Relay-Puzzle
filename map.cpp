#include <algorithm>
#include <iostream>
#include <optional>
#include <queue>
#include <string>
#include <vector>

using namespace std;

enum class Terrain { Wall, Floor, Gate, Plate, Switch, Exit };

class Position {

    public:

    int row = 0, col = 0;
    // override operators
    bool operator==(const Position& o) const { return row == o.row && col == o.col; }
    bool operator!=(const Position& o) const { return !(*this == o); }

};


class Map {
public:

    int rows = 0, cols = 0;

    vector<vector<Terrain>> terrain;   // terrain only, no robots
    Position engineerStart, scoutStart, runnerStart;
    Position plate, sw, gate, core, exitPos, cartPark;

    // check pos is within board
    bool inBounds(Position p) const {
        return p.row >= 0 && p.row < rows && p.col >= 0 && p.col < cols;
    }

    bool isWall(Position p) const {
        if (!inBounds(p))
             return true;           // out of bounds counts as wall
        return terrain[p.row][p.col] == Terrain::Wall;
    }

    static Map fixedMap() {

        Map m;
        m.rows = 5;
        m.cols = 5;

        // Set every cell as wall and later updating their types
        m.terrain.assign(m.rows, vector<Terrain>(m.cols, Terrain::Wall));

        // Row 2: Engineer A2, Plate B2
        m.terrain[1][0] = Terrain::Floor;
        m.terrain[1][1] = Terrain::Plate;

        // Row 3: Runner A3, Floor B3, Gate C3, Core D3, Exit E3
        m.terrain[2][0] = Terrain::Floor;
        m.terrain[2][1] = Terrain::Floor;
        m.terrain[2][2] = Terrain::Gate;
        m.terrain[2][3] = Terrain::Floor;        // core is an object, not terrain
        m.terrain[2][4] = Terrain::Exit;

        // Row 4: Scout A4, Switch B4, Cart parking E4
        m.terrain[3][0] = Terrain::Floor;
        m.terrain[3][1] = Terrain::Switch;
        m.terrain[3][4] = Terrain::Floor;

        m.engineerStart = {1, 0};   // A2
        m.scoutStart    = {3, 0};   // A4
        m.runnerStart   = {2, 0};   // A3

        m.plate    = {1, 1};        // B2
        m.sw       = {3, 1};        // B4
        m.gate     = {2, 2};        // C3
        m.core     = {2, 3};        // D3
        m.exitPos  = {2, 4};        // E3
        m.cartPark = {3, 4};        // E4
        return m;
    }
};

// Returns false if rejected (wall, out of bounds, unreachable).
// Returns true if OK. path is filled with the route (empty if start == goal).
bool findPath(const Map& map, Position start, Position goal, vector<Position>& path) {
    path.clear();

    if (map.isWall(start) || map.isWall(goal))
        return false;                      // also covers out of bounds

    if (start == goal)
        return true;                       // zero moves, path stays empty

    // Up, right, down, left
    int dr[4] = {-1, 0, 1, 0};
    int dc[4] = {0, 1, 0, -1};

    vector<vector<bool>> visited(map.rows, vector<bool>(map.cols, false));
    vector<vector<int>> parentRow(map.rows, vector<int>(map.cols, -1));
    vector<vector<int>> parentCol(map.rows, vector<int>(map.cols, -1));

    queue<Position> q;
    visited[start.row][start.col] = true;
    q.push(start);

    while (!q.empty()) {
        Position cur = q.front();
        q.pop();

        for (int i = 0; i < 4; i++) {
            Position next;
            next.row = cur.row + dr[i];
            next.col = cur.col + dc[i];

            if (map.isWall(next)) 
                continue;
            if (visited[next.row][next.col]) 
                continue;

            visited[next.row][next.col] = true;     // mark when enqueuing
            parentRow[next.row][next.col] = cur.row;
            parentCol[next.row][next.col] = cur.col;
            q.push(next);
        }
    }

    if (!visited[goal.row][goal.col])
        return false;                      // goal was never reached

    // Go backward from goal to start
    Position p = goal;
    while (!(p == start)) {
        path.push_back(p);
        Position prev;
        prev.row = parentRow[p.row][p.col];
        prev.col = parentCol[p.row][p.col];
        p = prev;
    }
    reverse(path.begin(), path.end());     // start tile is never added
    return true;
}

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

    // Printing Different paths
    printPath(map, {2, 0}, {2, 4});   // start -> checkpoint(goal)
    printPath(map, {2, 0}, {2, 0});   // start -> start same tile
    printPath(map, {2, 0}, {1, 2});   // start -> C2 // C2 is a wall
    printPath(map, {2, 0}, {9, 9});   // out of bounds position

    return 0;
}