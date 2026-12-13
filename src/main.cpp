#include "raylib.h"
#include "relay_game.hpp"
#include <iostream>
using namespace std;

const int OX = 40, OY = 110;
const int BOARD = 520;

enum Mode { PLANNING, RUNNING, PAUSED, DONE };

Level level;
Plans plans, winPlan;
Sim sim;
Mode mode = PLANNING;
float timer = 0;
int selected = -1;
int tileSize = 100;
string message = "";
string seedText = "250";
bool seedActive = false;
bool haveWin = false;

Color robotColor[3] = {ORANGE, PURPLE, BLUE};

bool button(Rectangle r, const char* text, bool enabled = true)
{
    bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, !enabled ? Color{220, 220, 220, 255} : (hover ? LIGHTGRAY : Color{190, 190, 190, 255}));
    DrawRectangleLinesEx(r, 1, DARKGRAY);
    DrawText(text, r.x + 10, r.y + 9, 18, enabled ? BLACK : GRAY);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void loadLevel(const Level& lv)
{
    level = lv;
    plans = Plans();   // switching levels clears plans
    int rows = lv.terrain.size(), cols = lv.terrain[0].size();
    tileSize = min(BOARD / cols, BOARD / rows);
    resetSim(sim, level);
    mode = PLANNING;
    timer = 0;
    selected = -1;
}

void doStep()
{
    stepTick(sim, true);   // also prints to console for comparing
    if (sim.result != ReplayResult::Running) mode = DONE;
}

void drawTile(Cell c, Color col, const char* label)
{
    int x = OX + c.col * tileSize, y = OY + c.row * tileSize;
    DrawRectangle(x + 1, y + 1, tileSize - 2, tileSize - 2, col);
    if (label[0]) DrawText(label, x + 4, y + 4, tileSize / 6, BLACK);
}

void drawBoard()
{
    int rows = level.terrain.size(), cols = level.terrain[0].size();
    for (int c = 0; c < cols; c++)
        DrawText(string(1, 'A' + c).c_str(), OX + c * tileSize + tileSize / 2 - 5, OY - 22, 18, DARKGRAY);
    for (int r = 0; r < rows; r++)
        DrawText(to_string(r + 1).c_str(), OX - 22, OY + r * tileSize + tileSize / 2 - 9, 18, DARKGRAY);

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
        {
            Cell cell{r, c};
            if (isWall(level, cell)) drawTile(cell, Color{60, 60, 70, 255}, "");
            else drawTile(cell, Color{235, 230, 215, 255}, "");
        }

    drawTile(level.plate, Color{255, 220, 150, 255}, "Plate");
    drawTile(level.switchTile, Color{210, 180, 240, 255}, "Switch");
    drawTile(level.cartParking, Color{200, 200, 200, 255}, "Park");
    drawTile(level.exit, Color{150, 230, 150, 255}, "Exit");
    if (!sim.hasCore) drawTile(level.core, Color{255, 240, 120, 255}, "Core");
    else drawTile(level.core, Color{235, 230, 215, 255}, "");
    if (sim.gateOpen) drawTile(level.gate, Color{120, 220, 120, 255}, "Gate OPEN");
    else drawTile(level.gate, Color{230, 90, 90, 255}, "Gate SHUT");

    // planned routes
    for (int r = 0; r < 3; r++)
    {
        Cell prev = startOf(level, r);
        for (const Command& cmd : planOf(plans, r))
        {
            if (!cmd) continue;
            Vector2 a = {OX + prev.col * tileSize + tileSize / 2.0f, OY + prev.row * tileSize + tileSize / 2.0f};
            Vector2 b = {OX + cmd->col * tileSize + tileSize / 2.0f, OY + cmd->row * tileSize + tileSize / 2.0f};
            DrawLineEx(Vector2{a.x + (r - 1) * 4, a.y + (r - 1) * 4}, Vector2{b.x + (r - 1) * 4, b.y + (r - 1) * 4}, 3, Fade(robotColor[r], 0.6f));
            prev = *cmd;
        }
    }

    // cart
    int cx = OX + sim.cart.col * tileSize, cy = OY + sim.cart.row * tileSize;
    DrawRectangle(cx + tileSize / 5, cy + tileSize / 3, tileSize * 3 / 5, tileSize / 3, sim.cartFrozen ? SKYBLUE : BROWN);
    DrawText(sim.cartFrozen ? "frozen" : "moving", cx + tileSize / 5 + 2, cy + tileSize / 3 + 2, tileSize / 7, WHITE);

    // robots
    const char* letter[3] = {"E", "S", "R"};
    for (int r = 0; r < 3; r++)
    {
        float x = OX + sim.pos[r].col * tileSize + tileSize / 2.0f;
        float y = OY + sim.pos[r].row * tileSize + tileSize / 2.0f;
        if (r == selected) DrawCircle(x, y, tileSize * 0.40f, GOLD);
        DrawCircle(x, y, tileSize * 0.30f, robotColor[r]);
        DrawText(letter[r], x - tileSize / 12, y - tileSize / 8, tileSize / 4, WHITE);
        if (r == RUNNER && sim.hasCore)
        {
            DrawCircle(x + tileSize * 0.25f, y - tileSize * 0.25f, tileSize * 0.10f, YELLOW);
            DrawText("core", x - tileSize / 6, y + tileSize / 6, tileSize / 7, BLACK);
        }
    }

    // blocked destination
    for (int r = 0; r < 3; r++)
        if (sim.blocked[r])
        {
            Cell b = sim.blockedCell[r];
            DrawRectangleLinesEx(Rectangle{(float)OX + b.col * tileSize, (float)OY + b.row * tileSize, (float)tileSize, (float)tileSize}, 5, RED);
        }
}

void handleBoardClick()
{
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    Vector2 m = GetMousePosition();
    int rows = level.terrain.size(), cols = level.terrain[0].size();
    if (m.x < OX || m.y < OY || m.x >= OX + cols * tileSize || m.y >= OY + rows * tileSize) return;   // outside board

    Cell c{(int)((m.y - OY) / tileSize), (int)((m.x - OX) / tileSize)};
    for (int r = 0; r < 3; r++)
        if (sim.pos[r] == c && r != selected)
        {
            selected = r;
            message = robotName[r] + " selected";
            return;
        }
    if (selected == -1) return;
    if (mode != PLANNING)
    {
        message = "Reset first to edit plans";
        return;
    }
    string err = appendRoute(level, plans, selected, c);
    if (err == "") message = "Route to " + cellName(c) + " added for " + robotName[selected];
    else message = "Rejected: " + err;
}

int main()
{
    InitWindow(1280, 760, "Core Relay");
    SetTargetFPS(60);
    loadLevel(trainingLevel());

    while (!WindowShouldClose())
    {
        // input and update
        handleBoardClick();

        if (seedActive)
        {
            int key = GetCharPressed();
            while (key > 0)
            {
                if (key >= '0' && key <= '9' && seedText.size() < 9) seedText += (char)key;
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !seedText.empty()) seedText.pop_back();
        }

        if (mode == RUNNING)
        {
            timer += GetFrameTime();
            while (timer >= 0.5f && mode == RUNNING)
            {
                timer -= 0.5f;
                doStep();
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        if (button(Rectangle{40, 20, 120, 38}, "Fixed Map"))
        {
            loadLevel(trainingLevel());
            haveWin = false;
            message = "Fixed training map loaded";
        }
        Rectangle seedBox = {180, 20, 130, 38};
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) seedActive = CheckCollisionPointRec(GetMousePosition(), seedBox);
        DrawRectangleRec(seedBox, WHITE);
        DrawRectangleLinesEx(seedBox, 2, seedActive ? BLUE : DARKGRAY);
        DrawText(("Seed " + seedText).c_str(), seedBox.x + 8, seedBox.y + 10, 18, BLACK);
        if (button(Rectangle{320, 20, 110, 38}, "Generate") && !seedText.empty())
        {
            mt19937 rng((unsigned)stoul(seedText));
            Level lv;
            int attempt, tick;
            if (generateLevel(rng, lv, winPlan, attempt, tick, false, false))
            {
                loadLevel(lv);
                haveWin = true;
                message = "Seed " + seedText + " accepted on attempt " + to_string(attempt);
            }
            else
            {
                loadLevel(trainingLevel());
                haveWin = false;
                message = "Generation failed after 100 attempts, fixed map loaded";
            }
        }
        if (button(Rectangle{440, 20, 150, 38}, "Winning Plan", haveWin && mode == PLANNING))
        {
            plans = winPlan;
            message = "Winning replay plan loaded";
        }

        drawBoard();

        // right panel
        int px = 620;
        DrawText(("Tick " + to_string(sim.tick) + " / 12").c_str(), px, 20, 30, BLACK);
        string modeText[4] = {"Planning", "Running", "Paused", "Finished"};
        DrawText(("Mode: " + modeText[mode] + "   Outcome: " + resultText(sim.result)).c_str(), px, 58, 20, DARKGRAY);

        int y = 100;
        for (int r = 0; r < 3; r++)
        {
            DrawCircle(px + 8, y + 10, 8, robotColor[r]);
            string row = robotName[r] + ": ";
            for (const Command& cmd : planOf(plans, r)) row += commandText(cmd) + " ";
            DrawText(row.c_str(), px + 24, y, 18, r == selected ? MAROON : BLACK);
            string next = "next: ";
            if (mode == PLANNING) next += planOf(plans, r).empty() ? "none" : commandText(planOf(plans, r)[0]);
            else next += sim.q[r].empty() ? "none" : commandText(sim.q[r].front());
            DrawText(next.c_str(), px + 24, y + 22, 16, DARKGRAY);
            y += 52;
        }

        bool plan = (mode == PLANNING);
        if (button(Rectangle{(float)px, 265, 90, 38}, "Wait", plan && selected != -1))
        {
            appendWait(plans, selected);
            message = "Wait added for " + robotName[selected];
        }
        if (button(Rectangle{(float)px + 100, 265, 120, 38}, "Clear Plan", plan && selected != -1))
        {
            planOf(plans, selected).clear();
            message = robotName[selected] + " plan cleared";
        }

        if (button(Rectangle{(float)px, 315, 90, 38}, "Run", mode != RUNNING && mode != DONE))
        {
            if (mode == PLANNING) startRun(sim, plans);
            mode = RUNNING;
        }
        if (button(Rectangle{(float)px + 100, 315, 90, 38}, "Pause", mode == RUNNING)) mode = PAUSED;
        if (button(Rectangle{(float)px + 200, 315, 90, 38}, "Step", mode == PLANNING || mode == PAUSED))
        {
            if (mode == PLANNING) startRun(sim, plans);
            mode = PAUSED;
            doStep();
        }
        if (button(Rectangle{(float)px + 300, 315, 90, 38}, "Reset"))
        {
            resetSim(sim, level);
            mode = PLANNING;
            timer = 0;
            message = "Reset, plans kept";
        }

        DrawText(message.c_str(), px, 368, 18, DARKBLUE);

        for (int r = 0; r < 3; r++)
            if (sim.blocked[r])
                DrawText((robotName[r] + " blocked at " + cellName(sim.blockedCell[r]) + " by " + sim.blockReason[r]).c_str(), px, 395, 20, RED);

        DrawText("Recent events:", px, 430, 20, BLACK);
        int start = max(0, (int)sim.events.size() - 12);
        for (int i = start, k = 0; i < (int)sim.events.size(); i++, k++)
            DrawText(sim.events[i].c_str(), px, 458 + k * 22, 15, DARKGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
