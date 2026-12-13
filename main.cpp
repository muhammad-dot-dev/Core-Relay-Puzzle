#include <iostream>
#include <string>
#include "raylib.h"
#include "generator.h"
#include "renderer.h"
using namespace std;

static string tileName(Position tile) {
    return string(1, (char)('A' + tile.col)) + to_string(tile.row + 1);
}

// Which robot is standing on this tile? Returns -1 if none.
static int robotAtTile(const Game& game, Position tile) {
    for (int i = 0; i < 3; i++) {
        if (game.robots[i].pos == tile)
            return i;
    }
    return -1;
}

// Load a generated mission. If all 100 attempts fail, fall back to the fixed map.
static void loadGeneratedMap(Game& game, unsigned int seed,
                             string& mapDescription, string& message) {
    mt19937 rng(seed);
    Map generated;
    int acceptedAttempt = 0;

    if (generateMission(generated, rng, 100, acceptedAttempt, false)) {
        game = Game(generated);
        mapDescription = "Seed " + to_string(seed) + " / attempt " + to_string(acceptedAttempt);
        message = "Generated map loaded.";
        cout << "Seed: " << seed << " | accepted attempt: " << acceptedAttempt << endl;
    }
    else {
        game = Game(Map::fixedMap());
        mapDescription = "Fixed training map";
        message = "Generation failed. Fixed map loaded.";
        cout << "Seed: " << seed << " | generation failed after 100 attempts" << endl;
    }
}

int main() {
    SetConfigFlags(FLAG_FULLSCREEN_MODE);
    InitWindow(0, 0, "Core Relay");
    SetTargetFPS(60);

    loadUiFont();

    Game game(Map::fixedMap());
    string mapDescription = "Fixed training map";
    string seedText = "42";
    bool seedBoxFocused = false;
    string message = "Click a robot to start planning.";
    int selectedRobot = -1;                      // 0 Engineer, 1 Scout, 2 Runner, -1 none

    while (!WindowShouldClose()) {
        updateUiScale();
        float scale = uiScale();
        float screenWidth = (float)GetScreenWidth();
        float screenHeight = (float)GetScreenHeight();

        // ---------- right-hand panel layout ----------
        float panelX = 0.66f * screenWidth;
        float panelWidth = 0.30f * screenWidth;
        float panelTop = 0.09f * screenHeight;

        Rectangle loadFixedButton = {panelX, panelTop, panelWidth, 44.0f * scale};
        Rectangle seedBox         = {panelX + 70.0f * scale, panelTop + 56.0f * scale,
                                     140.0f * scale, 44.0f * scale};
        Rectangle generateButton  = {panelX + 224.0f * scale, panelTop + 56.0f * scale,
                                     panelWidth - 224.0f * scale, 44.0f * scale};
        float messageY = panelTop + 110.0f * scale;
        float statusY  = panelTop + 140.0f * scale;
        float legendY  = statusY + 225.0f * scale;

        // ---------- left-hand planning layout ----------
        float leftX = 0.07f * screenWidth;
        float leftWidth = 0.54f * screenWidth;
        float buttonY = 0.695f * screenHeight;
        float buttonHeight = 0.055f * screenHeight;
        float rowsY = 0.765f * screenHeight;
        float rowHeight = 0.055f * screenHeight;

        Rectangle waitButton  = {leftX, buttonY, 120.0f * scale, buttonHeight};
        Rectangle clearButton = {leftX + 134.0f * scale, buttonY, 170.0f * scale, buttonHeight};

        BoardLayout layout = computeLayout(game.map);
        bool planning = (game.result == Result::Planning);

        // ---------- input ----------
        if (IsKeyPressed(KEY_F11))
            ToggleFullscreen();

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            seedBoxFocused = CheckCollisionPointRec(GetMousePosition(), seedBox);

        if (seedBoxFocused) {
            int typedKey = GetCharPressed();
            while (typedKey > 0) {
                if (typedKey >= '0' && typedKey <= '9' && seedText.size() < 9)
                    seedText.push_back((char)typedKey);
                typedKey = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !seedText.empty())
                seedText.pop_back();
        }

        // map buttons (a new Game also clears the old plans)
        if (isClicked(loadFixedButton)) {
            game = Game(Map::fixedMap());
            mapDescription = "Fixed training map";
            message = "Fixed map loaded. Plans cleared.";
            selectedRobot = -1;
        }

        if (isClicked(generateButton)) {
            if (seedText.empty()) {
                message = "Type a seed first.";
            }
            else {
                loadGeneratedMap(game, (unsigned int)stoul(seedText), mapDescription, message);
                selectedRobot = -1;
            }
        }

        // Wait and Clear Plan
        if (isClicked(waitButton)) {
            if (!planning)
                message = "Press R to reset before editing.";
            else if (selectedRobot == -1)
                message = "Select a robot first.";
            else {
                game.robots[selectedRobot].addWait();
                message = "Wait added to " + game.robots[selectedRobot].roleName() + ".";
            }
        }

        if (isClicked(clearButton)) {
            if (!planning)
                message = "Press R to reset before editing.";
            else if (selectedRobot == -1)
                message = "Select a robot first.";
            else {
                game.robots[selectedRobot].clearPlan();          // only the selected robot
                message = game.robots[selectedRobot].roleName() + " plan cleared.";
            }
        }

        // mouse clicks on the command rows and on the board
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();

            for (int i = 0; i < 3; i++) {
                if (CheckCollisionPointRec(mouse, commandRowBounds(i, leftX, rowsY, leftWidth, rowHeight))) {
                    selectedRobot = i;
                    message = game.robots[i].roleName() + " selected.";
                }
            }

            Position tile;
            if (screenToTile(layout, game.map, mouse, tile)) {   // clicks outside the board are ignored
                if (!planning) {
                    message = "Press R to reset before editing.";
                }
                else {
                    int clickedRobot = robotAtTile(game, tile);

                    if (clickedRobot != -1 && clickedRobot != selectedRobot) {
                        // click on a robot = select it
                        selectedRobot = clickedRobot;
                        message = game.robots[selectedRobot].roleName() + " selected. Click a tile.";
                    }
                    else if (selectedRobot == -1) {
                        message = "Click a robot first.";
                    }
                    else {
                        // click on a tile = destination
                        Robot& robot = game.robots[selectedRobot];
                        int commandsBefore = (int)robot.plan.size();

                        if (!robot.addRoute(game.map, tile)) {
                            if (game.map.isWall(tile))
                                message = tileName(tile) + " is a wall. Plan unchanged.";
                            else
                                message = tileName(tile) + " is unreachable. Plan unchanged.";
                        }
                        else {
                            int added = (int)robot.plan.size() - commandsBefore;
                            if (added == 0)
                                message = "Plan already ends at " + tileName(tile) + ".";
                            else
                                message = "Added " + to_string(added) + " moves to " + tileName(tile) + ".";
                        }
                    }
                }
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
            selectedRobot = -1;

        // TEMPORARY keys until Task 9: SPACE = step one tick, R = reset
        if (!seedBoxFocused) {
            if (IsKeyPressed(KEY_SPACE))
                game.stepTick();                 // starts the run from the plans if still planning
            if (IsKeyPressed(KEY_R)) {
                game.reset();                    // plans are kept
                message = "Reset. You can edit the plans.";
            }
        }

        // ---------- draw ----------
        layout = computeLayout(game.map);        // the map may have changed this frame

        BeginDrawing();
        ClearBackground(WHITE);

        drawText("Core Relay", 0.04f * screenWidth, 0.02f * screenHeight, 44.0f * scale,
                 Color{50, 54, 62, 255});
        drawBoard(game, layout, selectedRobot);

        // planning controls and command rows
        drawButton(waitButton, "Wait");
        drawButton(clearButton, "Clear Plan");
        string selectedText = "Selected: ";
        selectedText += (selectedRobot == -1) ? "none" : game.robots[selectedRobot].roleName();
        drawText(selectedText, leftX + 330.0f * scale,
                 buttonY + buttonHeight / 2.0f - 11.0f * scale, 22.0f * scale, Color{50, 54, 62, 255});
        drawCommandRows(game, selectedRobot, leftX, rowsY, leftWidth, rowHeight);

        // right-hand panel
        drawButton(loadFixedButton, "Load Fixed Map");
        drawText("Seed", panelX, seedBox.y + 10.0f * scale, 22.0f * scale, Color{115, 121, 131, 255});
        drawTextBox(seedBox, seedText, seedBoxFocused);
        drawButton(generateButton, "Generate");
        drawText(message, panelX, messageY, 18.0f * scale, Color{115, 121, 131, 255});

        drawStatusPanel(game, mapDescription, panelX, statusY);
        drawLegend(panelX, legendY);

        drawText("Click a robot, then tiles. Right-click = deselect.", panelX,
                 screenHeight - 50.0f * scale, 15.0f * scale, Color{150, 154, 161, 255});
        drawText("Temp: SPACE step, R reset, F11 full, ESC exit", panelX,
                 screenHeight - 28.0f * scale, 15.0f * scale, Color{150, 154, 161, 255});
        EndDrawing();
    }

    unloadUiFont();
    CloseWindow();
    return 0;
}