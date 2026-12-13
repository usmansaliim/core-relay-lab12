#pragma once

#include "relay_support.hpp"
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
