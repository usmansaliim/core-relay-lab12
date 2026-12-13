#include "relay_game.hpp"
#include <cstdlib>

vector<Command>& planOf(Plans& p, int r)
{
    if (r == ENGINEER) return p.engineer;
    if (r == SCOUT) return p.scout;
    return p.runner;
}

const vector<Command>& planOf(const Plans& p, int r)
{
    if (r == ENGINEER) return p.engineer;
    if (r == SCOUT) return p.scout;
    return p.runner;
}

Cell startOf(const Level& lv, int r)
{
    if (r == ENGINEER) return lv.engineer;
    if (r == SCOUT) return lv.scout;
    return lv.runner;
}

Cell plannedEnd(const Level& lv, const Plans& p, int r)
{
    Cell end = startOf(lv, r);
    for (const Command& c : planOf(p, r))
        if (c) end = *c;   // wait keeps position
    return end;
}

string appendRoute(const Level& lv, Plans& p, int r, Cell goal)
{
    if (!inside(lv, goal)) return "outside the board";
    if (isWall(lv, goal)) return cellName(goal) + " is a wall";

    vector<Cell> path;
    if (!findPath(lv, plannedEnd(lv, p, r), goal, path)) return cellName(goal) + " is unreachable";
    for (Cell c : path) planOf(p, r).push_back(c);
    return "";
}

void appendWait(Plans& p, int r)
{
    planOf(p, r).push_back(nullopt);
}

string commandText(const Command& c)
{
    if (!c) return "Wait";
    return cellName(*c);
}

void resetSim(Sim& s, const Level& lv)
{
    s.lv = lv;
    for (int r = 0; r < 3; r++)
    {
        s.pos[r] = startOf(lv, r);
        s.q[r].clear();
        s.blocked[r] = false;
        s.blockReason[r] = "";
    }
    s.cart = lv.cartParking;
    s.cartFrozen = false;
    s.gateOpen = (s.pos[ENGINEER] == lv.plate);
    s.hasCore = false;
    s.tick = 0;
    s.result = ReplayResult::Running;
    s.events.clear();
}

void startRun(Sim& s, const Plans& p)
{
    // copy the editable lists into fifo queues
    for (int r = 0; r < 3; r++)
    {
        s.q[r].clear();
        for (const Command& c : planOf(p, r)) s.q[r].push_back(c);
    }
}

string moveBlockReason(const Sim& s, int r, Cell target)
{
    if (!inside(s.lv, target)) return "board edge";
    if (isWall(s.lv, target)) return "wall";
    if (abs(target.row - s.pos[r].row) + abs(target.col - s.pos[r].col) != 1) return "not adjacent";
    if (target == s.lv.gate && !s.gateOpen) return "closed gate";
    for (int o = 0; o < 3; o++)
        if (o != r && s.pos[o] == target) return robotName[o];
    if (s.cart == target) return "cart";
    return "";
}

string runFront(Sim& s, int r)
{
    s.blocked[r] = false;
    if (s.q[r].empty()) return "no command, stays";

    Command c = s.q[r].front();
    if (!c)
    {
        s.q[r].pop_front();
        return "waits";
    }

    Cell t = *c;
    string why = moveBlockReason(s, r, t);
    if (why != "")
    {
        // keep the move for retry
        s.blocked[r] = true;
        s.blockedCell[r] = t;
        s.blockReason[r] = why;
        return cellName(t) + " blocked by " + why + " | Move retained";
    }

    s.pos[r] = t;
    s.q[r].pop_front();
    string msg = "moved";

    // tile effects right away
    if (r == ENGINEER)
    {
        bool before = s.gateOpen;
        s.gateOpen = (t == s.lv.plate);
        if (s.gateOpen && !before) msg += " | gate opened";
        if (!s.gateOpen && before) msg += " | gate closed";
    }
    if (r == SCOUT && t == s.lv.switchTile && !s.cartFrozen)
    {
        s.cartFrozen = true;
        msg += " | switch froze cart at " + cellName(s.cart);
    }
    if (r == RUNNER)
    {
        if (t == s.lv.core && !s.hasCore)
        {
            s.hasCore = true;
            msg += " | core collected";
        }
        if (t == s.lv.exit && s.hasCore)
        {
            s.result = ReplayResult::Delivered;
            msg += " | core delivered";
        }
    }
    return msg;
}
