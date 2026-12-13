#include "relay_game.hpp"
#include <iostream>
using namespace std;

int main()
{
    unsigned int seed;
    cout << "Enter seed: ";
    cin >> seed;
    mt19937 rng(seed);

    for (int t = 1; t <= 2; t++)
    {
        int rooms, passages;
        vector<string> g = carveMaze(rng, rooms, passages);
        int floors = countFloor(g, Cell{1, 1});

        cout << "\nMaze " << t << " (same rng reused):\n";
        for (string row : g)
        {
            for (char ch : row) cout << ch << " ";
            cout << "\n";
        }
        cout << "Visited rooms: " << rooms << " (need 9)\n";
        cout << "Carved passages: " << passages << " (need 8)\n";
        cout << "Floor tiles reachable by BFS: " << floors << " (need 17)\n";
        cout << "Check: " << (rooms == 9 && passages == 8 && floors == 17 ? "passed" : "failed") << "\n";
    }
    return 0;
}
