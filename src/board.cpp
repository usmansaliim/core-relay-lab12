#include "relay_game.hpp"
#include <queue>
#include <algorithm>

const string robotName[3] = {"Engineer", "Scout", "Runner"};

// up, right, down, left
const int dr[4] = {-1, 0, 1, 0};
const int dc[4] = {0, 1, 0, -1};

bool inside(const Level& lv, Cell c)
{
    return c.row >= 0 && c.row < (int)lv.terrain.size() && c.col >= 0 && c.col < (int)lv.terrain[0].size();
}

bool isWall(const Level& lv, Cell c)
{
    return lv.terrain[c.row][c.col] == '#';
}

string cellName(Cell c)
{
    // A3 is [2][0]
    return string(1, (char)('A' + c.col)) + to_string(c.row + 1);
}

vector<vector<int>> bfsDist(const Level& lv, Cell start, const vector<Cell>& blocked, vector<vector<Cell>>& parent)
{
    int R = lv.terrain.size(), C = lv.terrain[0].size();
    vector<vector<int>> dist(R, vector<int>(C, -1));
    parent.assign(R, vector<Cell>(C, Cell{-1, -1}));

    queue<Cell> q;
    dist[start.row][start.col] = 0;
    q.push(start);
    while (!q.empty())
    {
        Cell cur = q.front();
        q.pop();
        for (int d = 0; d < 4; d++)
        {
            Cell nxt{cur.row + dr[d], cur.col + dc[d]};
            if (!inside(lv, nxt) || isWall(lv, nxt)) continue;
            if (dist[nxt.row][nxt.col] != -1) continue;
            if (find(blocked.begin(), blocked.end(), nxt) != blocked.end()) continue;
            // mark visited when enqueuing
            dist[nxt.row][nxt.col] = dist[cur.row][cur.col] + 1;
            parent[nxt.row][nxt.col] = cur;
            q.push(nxt);
        }
    }
    return dist;
}

bool findPath(const Level& lv, Cell start, Cell goal, vector<Cell>& path, const vector<Cell>& blocked)
{
    path.clear();
    if (!inside(lv, goal) || isWall(lv, goal)) return false;
    if (start == goal) return true;   // zero moves

    vector<vector<Cell>> parent;
    vector<vector<int>> dist = bfsDist(lv, start, blocked, parent);
    if (dist[goal.row][goal.col] == -1) return false;

    Cell cur = goal;
    while (!(cur == start))
    {
        path.push_back(cur);
        cur = parent[cur.row][cur.col];
    }
    reverse(path.begin(), path.end());
    return true;
}
