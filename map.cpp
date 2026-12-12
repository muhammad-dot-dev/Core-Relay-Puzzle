#include "map.h"

bool Position::operator==(const Position& o) const {
    return row == o.row && col == o.col;
}

bool Position::operator!=(const Position& o) const {
    return !(*this == o);
}

bool Map::inBounds(Position p) const {
    return p.row >= 0 && p.row < rows && p.col >= 0 && p.col < cols;
}

bool Map::isWall(Position p) const {
    if (!inBounds(p)) return true;           // out of bounds counts as wall
    return terrain[p.row][p.col] == Terrain::Wall;
}

Map Map::fixedMap() {
    Map m;
    m.rows = 5;
    m.cols = 5;
    m.terrain.assign(m.rows, vector<Terrain>(m.cols, Terrain::Wall));

    m.terrain[1][0] = Terrain::Floor;    // A2
    m.terrain[1][1] = Terrain::Plate;    // B2

    m.terrain[2][0] = Terrain::Floor;    // A3
    m.terrain[2][1] = Terrain::Floor;    // B3
    m.terrain[2][2] = Terrain::Gate;     // C3
    m.terrain[2][3] = Terrain::Floor;    // D3 (core is an object, not terrain)
    m.terrain[2][4] = Terrain::Exit;     // E3

    m.terrain[3][0] = Terrain::Floor;    // A4
    m.terrain[3][1] = Terrain::Switch;   // B4
    m.terrain[3][4] = Terrain::Floor;    // E4

    m.engineerStart = {1, 0};
    m.scoutStart    = {3, 0};
    m.runnerStart   = {2, 0};

    m.plate    = {1, 1};
    m.sw       = {3, 1};
    m.gate     = {2, 2};
    m.core     = {2, 3};
    m.exitPos  = {2, 4};
    m.cartPark = {3, 4};
    return m;
}