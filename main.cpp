#include <iostream>
#include <string>
#include "pathfinding.h"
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

    printPath(map, {2, 0}, {2, 4});   // checkpoint
    printPath(map, {2, 0}, {2, 0});   // same tile
    printPath(map, {2, 0}, {1, 2});   // C2 is a wall
    printPath(map, {2, 0}, {9, 9});   // out of bounds

    return 0;
}