#include "relay_game.hpp"
#include <stack>

const int mr[4] = {-1, 0, 1, 0};
const int mc[4] = {0, 1, 0, -1};

vector<string> carveMaze(mt19937& rng, int& rooms, int& passages)
{
    vector<string> g(7, string(7, '#'));
    vector<vector<bool>> vis(7, vector<bool>(7, false));
    stack<Cell> st;

    g[1][1] = '.';
    vis[1][1] = true;
    st.push(Cell{1, 1});
    rooms = 1;
    passages = 0;

    while (!st.empty())
    {
        Cell top = st.top();
        vector<Cell> cand;
        for (int d = 0; d < 4; d++)
        {
            Cell n{top.row + 2 * mr[d], top.col + 2 * mc[d]};
            // keep outer border
            if (n.row < 1 || n.row > 5 || n.col < 1 || n.col > 5) continue;
            if (!vis[n.row][n.col]) cand.push_back(n);
        }
        if (cand.empty())
        {
            st.pop();
            continue;
        }
        uniform_int_distribution<int> pick(0, cand.size() - 1);
        Cell nxt = cand[pick(rng)];
        g[(top.row + nxt.row) / 2][(top.col + nxt.col) / 2] = '.';
        g[nxt.row][nxt.col] = '.';
        vis[nxt.row][nxt.col] = true;
        rooms++;
        passages++;
        st.push(nxt);
    }
    return g;
}

int countFloor(const vector<string>& grid, Cell from)
{
    Level lv;
    lv.terrain = grid;
    vector<vector<Cell>> parent;
    vector<vector<int>> dist = bfsDist(lv, from, {}, parent);
    int cnt = 0;
    for (auto& row : dist)
        for (int d : row)
            if (d != -1) cnt++;
    return cnt;
}
