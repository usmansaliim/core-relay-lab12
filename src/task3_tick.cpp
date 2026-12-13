#include "relay_game.hpp"
#include <iostream>
using namespace std;

int main()
{
    Level lv = trainingLevel();
    Plans p = trainingPlan();
    Sim s;

    resetSim(s, lv);
    cout << "Tick 0\n";
    printState(s);
    startRun(s, p);
    while (stepTick(s, true) == ReplayResult::Running) {}
    cout << "Outcome: " << resultText(s.result) << " on tick " << s.tick << "\n";

    // reset keeps the editable plan
    resetSim(s, lv);
    cout << "\nAfter reset: tick " << s.tick << ", events " << s.events.size();
    cout << ", Runner at " << cellName(s.pos[RUNNER]) << ", Runner plan size " << p.runner.size() << "\n";

    startRun(s, p);
    stepTick(s, true);
    return 0;
}
