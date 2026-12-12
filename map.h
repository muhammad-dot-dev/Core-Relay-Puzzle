#pragma once
#include <vector>
using namespace std;

enum class Terrain { Wall, Floor, Gate, Plate, Switch, Exit };

struct Position {
    int row = 0, col = 0;
    bool operator==(const Position& o) const;
    bool operator!=(const Position& o) const;
};

class Map {
public:
    int rows = 0, cols = 0;
    vector<vector<Terrain>> terrain;   // terrain only, no robots
    Position engineerStart, scoutStart, runnerStart;
    Position plate, sw, gate, core, exitPos, cartPark;

    bool inBounds(Position p) const;
    bool isWall(Position p) const;
    static Map fixedMap();
};