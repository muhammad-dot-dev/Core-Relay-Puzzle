#pragma once
#include <random>
#include "map.h"

struct MazeInfo {
    int rooms = 0;
    int passages = 0;
    int reachable = 0;
};

// Carves a 7x7 maze into map. Returns true if the counts check out (9, 8, 17).
bool generateMaze(Map& map, mt19937& rng, MazeInfo& info);