#include "relay_game.hpp"
#include <iostream>

string resultText(ReplayResult r)
{
    if (r == ReplayResult::Delivered) return "Delivered";
    if (r == ReplayResult::Failed) return "Failed";
    return "Running";
}

void printState(const Sim& s)
{
    cout << "  Gate: " << (s.gateOpen ? "open" : "closed");
    cout << " | Core: " << (s.hasCore ? "carried by Runner" : "not collected");
    cout << " | Result: " << resultText(s.result) << "\n";
}

ReplayResult stepTick(Sim& s, bool print)
{
    if (s.result != ReplayResult::Running) return s.result;
    s.tick++;
    int first = s.events.size();

    // engineer, scout, runner, then cart
    for (int r = 0; r < 3; r++)
    {
        string tried = s.q[r].empty() ? "none" : commandText(s.q[r].front());
        string what = runFront(s, r);
        s.events.push_back("Tick " + to_string(s.tick) + " | " + robotName[r] + " at " + cellName(s.pos[r]) + " | cmd " + tried + " | " + what);
        if (s.result == ReplayResult::Delivered) break;
    }

    if (s.result == ReplayResult::Running)
    {
        string cartMsg;
        if (s.cartFrozen) cartMsg = "frozen";
        else
        {
            Cell other = (s.cart == s.lv.cartParking) ? s.lv.exit : s.lv.cartParking;
            int who = -1;
            for (int r = 0; r < 3; r++)
                if (s.pos[r] == other) who = r;
            if (who != -1) cartMsg = cellName(other) + " occupied by " + robotName[who] + ", stays";
            else
            {
                s.cart = other;
                cartMsg = "moving";
            }
        }
        s.events.push_back("Tick " + to_string(s.tick) + " | Cart at " + cellName(s.cart) + " | " + cartMsg);
    }

    if (s.result == ReplayResult::Running && s.tick >= tickLimit) s.result = ReplayResult::Failed;

    if (print)
    {
        for (int i = first; i < (int)s.events.size(); i++) cout << s.events[i] << "\n";
        printState(s);
    }
    return s.result;
}
