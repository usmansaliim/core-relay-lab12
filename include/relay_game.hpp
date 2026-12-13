#pragma once

#include "relay_support.hpp"
#include <deque>
#include <random>
#include <string>
#include <vector>
using namespace std;
using namespace relay;

enum Robot { ENGINEER = 0, SCOUT = 1, RUNNER = 2 };
extern const string robotName[3];

// task 1 - board and bfs
bool inside(const Level& lv, Cell c);
bool isWall(const Level& lv, Cell c);
string cellName(Cell c);
vector<vector<int>> bfsDist(const Level& lv, Cell start, const vector<Cell>& blocked, vector<vector<Cell>>& parent);
bool findPath(const Level& lv, Cell start, Cell goal, vector<Cell>& path, const vector<Cell>& blocked = {});

// task 2 - plans and command queues
typedef Plans::Command Command;

struct Sim
{
    Level lv;
    Cell pos[3];
    Cell cart;
    bool cartFrozen;
    bool gateOpen;
    bool hasCore;
    int tick;
    ReplayResult result;
    deque<Command> q[3];
    vector<string> events;
    bool blocked[3];
    Cell blockedCell[3];
    string blockReason[3];
};

vector<Command>& planOf(Plans& p, int r);
const vector<Command>& planOf(const Plans& p, int r);
Cell startOf(const Level& lv, int r);
Cell plannedEnd(const Level& lv, const Plans& p, int r);
string appendRoute(const Level& lv, Plans& p, int r, Cell goal);
void appendWait(Plans& p, int r);
string commandText(const Command& c);
void resetSim(Sim& s, const Level& lv);
void startRun(Sim& s, const Plans& p);
string moveBlockReason(const Sim& s, int r, Cell target);
string runFront(Sim& s, int r);

// task 3 - one simulation tick
string resultText(ReplayResult r);
ReplayResult stepTick(Sim& s, bool print);
void printState(const Sim& s);

// task 5 - seeded maze
vector<string> carveMaze(mt19937& rng, int& rooms, int& passages);
int countFloor(const vector<string>& grid, Cell from);

// task 6 - objectives and replay check
bool generateLevel(mt19937& rng, Level& out, Plans& win, int& attempt, int& deliveryTick, bool forceReject, bool print);
