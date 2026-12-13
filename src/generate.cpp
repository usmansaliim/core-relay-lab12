#include "relay_game.hpp"
#include <iostream>

bool generateLevel(mt19937& rng, Level& out, Plans& win, int& attempt, int& deliveryTick, bool forceReject, bool print)
{
    attempt = 0;
    Sim trial;
    ReplayHooks hooks;
    hooks.start = [&](const Level& l, const Plans& p) { resetSim(trial, l); startRun(trial, p); };
    hooks.step = [&]() { return stepTick(trial, false); };

    while (attempt < 100)
    {
        attempt++;
        int rooms, passages;
        vector<string> g = carveMaze(rng, rooms, passages);
        if (rooms != 9 || passages != 8 || countFloor(g, Cell{1, 1}) != 17)
        {
            if (print) cout << "attempt " << attempt << ": bad maze\n";
            continue;
        }

        Level lv;
        lv.terrain = g;
        vector<Cell> roomList;
        for (int r = 1; r <= 5; r += 2)
            for (int c = 1; c <= 5; c += 2) roomList.push_back(Cell{r, c});
        uniform_int_distribution<int> pickRoom(0, 8);
        lv.runner = roomList[pickRoom(rng)];

        // farthest tile, ties by row then column
        vector<vector<Cell>> parent;
        vector<vector<int>> dist = bfsDist(lv, lv.runner, {}, parent);
        Cell far = lv.runner;
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 7; c++)
                if (dist[r][c] > dist[far.row][far.col]) far = Cell{r, c};

        vector<Cell> route;
        findPath(lv, lv.runner, far, route);
        route.insert(route.begin(), lv.runner);
        lv.cartParking = route.back();
        route.pop_back();
        lv.exit = route.back();

        int L = route.size() - 1;
        if (L < 4)
        {
            if (print) cout << "attempt " << attempt << ": route only " << L << " moves\n";
            continue;
        }
        lv.gate = route[L / 2];
        lv.core = route[L / 2 + 1];

        // with gate blocked the core must be cut off
        vector<vector<int>> blockedDist = bfsDist(lv, lv.runner, {lv.gate}, parent);
        if (blockedDist[lv.core.row][lv.core.col] != -1)
        {
            if (print) cout << "attempt " << attempt << ": core reachable without gate\n";
            continue;
        }
        vector<Cell> reachable;
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 7; c++)
                if (blockedDist[r][c] != -1) reachable.push_back(Cell{r, c});

        vector<SupportPlacement> places = supportPlacements(reachable, route);
        if (places.empty() && print) cout << "attempt " << attempt << ": no support placement\n";

        bool firstTry = true;
        for (SupportPlacement sp : places)
        {
            if (!firstTry)
            {
                if (attempt >= 100) break;
                attempt++;
            }
            firstTry = false;

            lv.engineer = sp.engineer;
            lv.plate = sp.plate;
            lv.scout = sp.scout;
            lv.switchTile = sp.switchTile;

            Plans direct;
            vector<Cell> engPath, scoutPath;
            if (!findPath(lv, lv.engineer, lv.plate, engPath, {lv.gate}) || !findPath(lv, lv.scout, lv.switchTile, scoutPath, {lv.gate}))
            {
                if (print) cout << "attempt " << attempt << ": support robot has no route\n";
                continue;
            }
            for (Cell c : engPath) direct.engineer.push_back(c);
            for (Cell c : scoutPath) direct.scout.push_back(c);
            for (int i = 1; i < (int)route.size(); i++) direct.runner.push_back(route[i]);

            optional<WinningReplay> rep = validateReplay(lv, direct, hooks);
            if (!rep || forceReject)
            {
                if (print) cout << "attempt " << attempt << ": replay rejected\n";
                continue;
            }
            out = lv;
            win = rep->plans;
            deliveryTick = rep->deliveryTick;
            return true;
        }
    }
    return false;
}
