#include "relay_game.hpp"
#include <iostream>
using namespace std;

void printLevel(const Level& lv)
{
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
}

bool sameLevel(const Level& a, const Level& b)
{
    return a.terrain == b.terrain && a.engineer == b.engineer && a.scout == b.scout && a.runner == b.runner
        && a.plate == b.plate && a.gate == b.gate && a.switchTile == b.switchTile && a.core == b.core
        && a.exit == b.exit && a.cartParking == b.cartParking;
}

int main()
{
    unsigned int seed;
    cout << "Enter seed: ";
    cin >> seed;

    mt19937 rng(seed);
    Level lv;
    Plans win;
    int attempt, tick;
    if (!generateLevel(rng, lv, win, attempt, tick, false, true))
    {
        cout << "Generation failed, using fixed map\n";
        return 0;
    }
    cout << "Seed: " << seed << "  Accepted attempt: " << attempt << "  Delivery tick: " << tick << "\n";
    printLevel(lv);
    cout << "Winning plan:\n";
    for (int r = 0; r < 3; r++)
    {
        cout << "  " << robotName[r] << ": ";
        for (const Command& c : planOf(win, r)) cout << commandText(c) << " ";
        cout << "\n";
    }

    Sim s;
    resetSim(s, lv);
    startRun(s, win);
    while (stepTick(s, false) == ReplayResult::Running) {}
    cout << "Replay: " << resultText(s.result) << " on tick " << s.tick << "\n";
    cout << s.events.back() << "\n";

    // same seed again
    mt19937 rng2(seed);
    Level lv2;
    Plans win2;
    int attempt2, tick2;
    generateLevel(rng2, lv2, win2, attempt2, tick2, false, false);
    cout << "\nSame seed again: attempt " << attempt2 << ", layout " << (sameLevel(lv, lv2) ? "identical" : "different") << "\n";

    // forced rejection branch
    mt19937 rng3(seed);
    Level lv3;
    Plans win3;
    int attempt3, tick3;
    if (!generateLevel(rng3, lv3, win3, attempt3, tick3, true, false))
    {
        cout << "Forced rejection: gave up after " << attempt3 << " attempts, fixed map loaded\n";
        lv3 = trainingLevel();
        printLevel(lv3);
    }
    return 0;
}
