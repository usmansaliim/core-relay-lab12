#include "relay_game.hpp"
#include <iostream>
using namespace std;

void printRoute(const Level& lv, Cell a, Cell b)
{
    vector<Cell> path;
    cout << cellName(a) << " to " << cellName(b) << ": ";
    if (!findPath(lv, a, b, path))
    {
        cout << "rejected (wall, outside or unreachable)\n";
        return;
    }
    if (path.empty()) cout << "zero moves";
    for (int i = 0; i < (int)path.size(); i++)
    {
        if (i > 0) cout << ", ";
        cout << cellName(path[i]);
    }
    cout << "\n";
}

int main()
{
    Level lv = trainingLevel();

    cout << "Training map:\n";
    for (int r = 0; r < (int)lv.terrain.size(); r++)
    {
        for (int c = 0; c < (int)lv.terrain[r].size(); c++)
        {
            Cell cell{r, c};
            char ch = lv.terrain[r][c];
            if (cell == lv.engineer) ch = 'E';
            else if (cell == lv.scout) ch = 'S';
            else if (cell == lv.runner) ch = 'R';
            else if (cell == lv.plate) ch = 'P';
            else if (cell == lv.gate) ch = 'G';
            else if (cell == lv.switchTile) ch = 'W';
            else if (cell == lv.core) ch = 'C';
            else if (cell == lv.exit) ch = 'X';
            else if (cell == lv.cartParking) ch = 'K';
            cout << ch << " ";
        }
        cout << "\n";
    }
    cout << "\n";

    // checkpoint, gate is closed at start but planning ignores it
    printRoute(lv, lv.runner, lv.exit);
    printRoute(lv, lv.engineer, lv.plate);
    printRoute(lv, lv.scout, lv.switchTile);
    printRoute(lv, lv.runner, lv.runner);
    printRoute(lv, lv.runner, Cell{1, 2});
    printRoute(lv, lv.runner, Cell{0, 7});
    return 0;
}
