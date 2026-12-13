#include "relay_game.hpp"
#include <iostream>
using namespace std;

void showPlans(const Level& lv, const Plans& p)
{
    for (int r = 0; r < 3; r++)
    {
        cout << robotName[r] << ": ";
        for (const Command& c : planOf(p, r)) cout << commandText(c) << " ";
        cout << "(ends at " << cellName(plannedEnd(lv, p, r)) << ")\n";
    }
}

int main()
{
    Level lv = trainingLevel();
    Plans p;

    // building the training plan by waypoints
    appendRoute(lv, p, ENGINEER, Cell{1, 1});
    appendWait(p, ENGINEER);
    appendWait(p, ENGINEER);
    appendRoute(lv, p, ENGINEER, Cell{1, 0});
    appendRoute(lv, p, SCOUT, Cell{3, 1});
    appendRoute(lv, p, RUNNER, Cell{2, 4});

    cout << "Editable plans:\n";
    showPlans(lv, p);

    string err = appendRoute(lv, p, RUNNER, Cell{1, 2});
    cout << "\nAppend C2 to Runner: " << err << "\n";
    err = appendRoute(lv, p, RUNNER, Cell{2, 4});
    cout << "Append E3 again to Runner: " << (err == "" ? "ok, zero moves added" : err) << "\n";
    showPlans(lv, p);

    // queue rules on a small plan
    Plans demo;
    appendWait(demo, ENGINEER);
    appendRoute(lv, demo, RUNNER, Cell{2, 2});
    Sim s;
    resetSim(s, lv);
    startRun(s, demo);

    cout << "\nQueue fronts:\n";
    cout << "Engineer front " << commandText(s.q[ENGINEER].front()) << " -> " << runFront(s, ENGINEER);
    cout << ", queue size " << s.q[ENGINEER].size() << "\n";
    cout << "Scout empty queue -> " << runFront(s, SCOUT) << " at " << cellName(s.pos[SCOUT]) << "\n";
    cout << "Runner front " << commandText(s.q[RUNNER].front()) << " -> " << runFront(s, RUNNER);
    cout << ", now at " << cellName(s.pos[RUNNER]) << ", queue size " << s.q[RUNNER].size() << "\n";
    cout << "Runner front " << commandText(s.q[RUNNER].front()) << " -> " << runFront(s, RUNNER);
    cout << ", still at " << cellName(s.pos[RUNNER]) << ", queue size " << s.q[RUNNER].size() << "\n";
    return 0;
}
