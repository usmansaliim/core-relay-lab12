#include "relay_game.hpp"
#include <iostream>
using namespace std;

ReplayResult runPlan(const Level& lv, const Plans& p, bool print, Sim& s)
{
    resetSim(s, lv);
    startRun(s, p);
    while (stepTick(s, print) == ReplayResult::Running) {}
    return s.result;
}

void showPlan(const Plans& p)
{
    for (int r = 0; r < 3; r++)
    {
        cout << "  " << robotName[r] << ": ";
        for (const Command& c : planOf(p, r)) cout << commandText(c) << " ";
        cout << "\n";
    }
}

int main()
{
    Level lv = trainingLevel();
    Plans good = trainingPlan();
    Sim s;

    cout << "Successful plan:\n";
    showPlan(good);
    runPlan(lv, good, true, s);
    cout << "Outcome: " << resultText(s.result) << " on tick " << s.tick << "\n\n";

    // broken plan, both waits removed
    Plans broken = good;
    broken.engineer = {Cell{1, 1}, Cell{1, 0}};
    cout << "Broken plan (no Engineer waits):\n";
    showPlan(broken);
    runPlan(lv, broken, false, s);
    for (int i = 0; i < 12; i++) cout << s.events[i] << "\n";
    cout << "...\n";
    for (int r = 0; r < 3; r++)
        if (s.blocked[r]) cout << "Front of " << robotName[r] << " queue at the end: " << commandText(s.q[r].front()) << "\n";
    cout << "Outcome: " << resultText(s.result) << " on tick " << s.tick << "\n\n";

    // fewest waits
    for (int w = 0; w <= 3; w++)
    {
        Plans fix = broken;
        fix.engineer = {Cell{1, 1}};
        for (int i = 0; i < w; i++) fix.engineer.push_back(nullopt);
        fix.engineer.push_back(Cell{1, 0});
        ReplayResult res = runPlan(lv, fix, false, s);
        cout << "Engineer waits = " << w << " -> " << resultText(res) << "\n";
        if (res == ReplayResult::Delivered)
        {
            cout << "\nRepaired plan:\n";
            showPlan(fix);
            runPlan(lv, fix, true, s);
            cout << "Outcome: " << resultText(s.result) << " on tick " << s.tick << "\n";
            break;
        }
    }

    cout << "\nAdditional checks:\n";
    Plans t1 = good;
    t1.scout.clear();
    runPlan(lv, t1, false, s);
    cout << "Clear Scout plan: expected win on tick 5, got " << resultText(s.result) << " on tick " << s.tick << "\n";
    for (string e : s.events)
        if (e.find("Tick 4 | Runner") == 0 || e.find("Tick 5 | Runner") == 0) cout << "  " << e << "\n";

    Plans t2 = good;
    t2.scout.insert(t2.scout.begin(), nullopt);
    runPlan(lv, t2, false, s);
    cout << "Delay Scout by one tick: expected fail, got " << resultText(s.result) << " on tick " << s.tick << ", cart at " << cellName(s.cart) << "\n";

    Plans t3 = good;
    string err = appendRoute(lv, t3, RUNNER, Cell{1, 2});
    cout << "Append waypoint C2: expected rejected, got \"" << err << "\", Runner plan still has " << t3.runner.size() << " moves\n";

    Sim a, b;
    runPlan(lv, good, false, a);
    runPlan(lv, good, false, b);
    cout << "Reset and repeat: expected same events, got " << (a.events == b.events && a.tick == b.tick ? "same" : "different");
    cout << " (" << a.events.size() << " events, " << resultText(a.result) << " on tick " << a.tick << ")\n";
    return 0;
}
