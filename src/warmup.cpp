#include "raylib.h"
#include <string>
using namespace std;

const int TILE = 80;
const int OX = 60, OY = 90;

bool button(Rectangle r, const char* text)
{
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? LIGHTGRAY : GRAY);
    DrawText(text, r.x + 12, r.y + 10, 20, BLACK);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

int main()
{
    InitWindow(960, 640, "Core Relay Warm-up");
    SetTargetFPS(60);

    int counter = 0;
    int selR = -1, selC = -1;
    bool running = false;
    float timer = 0;

    while (!WindowShouldClose())
    {
        // input
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            Vector2 m = GetMousePosition();
            if (m.x >= OX && m.x < OX + 5 * TILE && m.y >= OY && m.y < OY + 5 * TILE)
            {
                selC = (int)((m.x - OX) / TILE);
                selR = (int)((m.y - OY) / TILE);
            }
        }

        // update
        if (running)
        {
            timer += GetFrameTime();
            while (timer >= 0.5f)
            {
                counter++;
                timer -= 0.5f;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText(("Tick " + to_string(counter)).c_str(), OX, 32, 32, DARKGRAY);

        for (int r = 0; r < 5; r++)
            for (int c = 0; c < 5; c++)
            {
                Color col = (r == selR && c == selC) ? GOLD : SKYBLUE;
                DrawRectangle(OX + c * TILE + 2, OY + r * TILE + 2, TILE - 4, TILE - 4, col);
            }

        if (selR != -1)
            DrawText(("Selected row " + to_string(selR) + ", col " + to_string(selC)).c_str(), 520, 90, 22, DARKGRAY);
        DrawText(running ? "Running" : "Paused", 520, 130, 22, running ? DARKGREEN : MAROON);

        if (button(Rectangle{520, 200, 110, 44}, "Step") && !running) counter++;
        if (button(Rectangle{650, 200, 110, 44}, "Run")) running = true;
        if (button(Rectangle{780, 200, 110, 44}, "Pause")) running = false;
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
