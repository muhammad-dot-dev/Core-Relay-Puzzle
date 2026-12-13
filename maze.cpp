#include <stack>
#include <queue>
#include "maze.h"

// BFS count floor tiles reachable from start
static int countReachable(const Map& map, Position start) {
    int rowStep[4] = {-1, 0, 1, 0};
    int colStep[4] = {0, 1, 0, -1};

    vector<vector<bool>> seen(map.rows, vector<bool>(map.cols, false));
    queue<Position> q;

    seen[start.row][start.col] = true;
    q.push(start);
    int count = 1;

    while (!q.empty()) {
        Position cur = q.front();
        q.pop();

        for (int i = 0; i < 4; i++) {
            Position next;
            next.row = cur.row + rowStep[i];
            next.col = cur.col + colStep[i];

            if (map.isWall(next)) continue;
            if (seen[next.row][next.col]) continue;

            seen[next.row][next.col] = true;
            count++;
            q.push(next);
        }
    }
    return count;
}

bool generateMaze(Map& map, mt19937& rng, MazeInfo& info) {
    // first create a 7x7 grid of walls
    map.rows = 7;
    map.cols = 7;
    map.terrain.assign(7, vector<Terrain>(7, Terrain::Wall));

    vector<vector<bool>> visited(7, vector<bool>(7, false));
    stack<Position> st;

    int rooms = 0;
    int passages = 0;

    //  Carve room (1,1) mark it visited and push to stack
    Position first;
    first.row = 1;
    first.col = 1;
    map.terrain[1][1] = Terrain::Floor;
    visited[1][1] = true;
    rooms = 1;
    st.push(first);

    // Up, right, down, left, but two tiles away
    int rowStep[4] = {-2, 0, 2, 0};
    int colStep[4] = {0, 2, 0, -2};

    // Repeat until the stack is empty
    while (!st.empty()) {

        Position cur = st.top();

        // List the unvisited rooms two tiles away
        vector<int> candidates;

        for (int i = 0; i < 4; i++) {
            int nextrow = cur.row + rowStep[i];
            int nextcolumn = cur.col + colStep[i];

            // If next possible tile is out of board skip it
            if (nextrow < 1 || nextrow > 5 || nextcolumn < 1 || nextcolumn > 5) 
                continue;   
            // If tile is visited then skip it
            if (visited[nextrow][nextcolumn])
                continue;

            // Add next tile to the stack
            candidates.push_back(i);
        }

        if (!candidates.empty()) {

            // Choose one randomly from possible tile positions
            int pick = candidates[rng() % candidates.size()];

            int nextrow = cur.row + rowStep[pick];
            int nextcol = cur.col + colStep[pick];
            int wallRow = cur.row + rowStep[pick] / 2;     // the wall in between
            int wallCol = cur.col + colStep[pick] / 2;

            // Carve the walls to create the room
            map.terrain[wallRow][wallCol] = Terrain::Floor;
            map.terrain[nextrow][nextcol] = Terrain::Floor;
            visited[nextrow][nextcol] = true;
            rooms++;
            passages++;

            Position next;
            next.row = nextrow;
            next.col = nextcol;
            st.push(next);
        }
        else {
            st.pop();                                  // dead end: backtrack
        }
    }

    // 4. Verify
    info.rooms = rooms;
    info.passages = passages;
    info.reachable = countReachable(map, first);

    return rooms == 9 && passages == 8 && info.reachable == 17;
}