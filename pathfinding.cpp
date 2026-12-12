#include <queue>
#include <algorithm>
#include "pathfinding.h"

bool findPath(const Map& map, Position start, Position goal, vector<Position>& path) {
    path.clear();

    if (map.isWall(start) || map.isWall(goal))
        return false;

    if (start == goal)
        return true;

    int dr[4] = {-1, 0, 1, 0};   // up, right, down, left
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

            if (map.isWall(next)) continue;
            if (visited[next.row][next.col]) continue;

            visited[next.row][next.col] = true;
            parentRow[next.row][next.col] = cur.row;
            parentCol[next.row][next.col] = cur.col;
            q.push(next);
        }
    }

    if (!visited[goal.row][goal.col])
        return false;

    Position p = goal;
    while (!(p == start)) {
        path.push_back(p);
        Position prev;
        prev.row = parentRow[p.row][p.col];
        prev.col = parentCol[p.row][p.col];
        p = prev;
    }
    reverse(path.begin(), path.end());
    return true;
}