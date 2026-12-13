#include <iostream>
#include <string>
#include "raylib.h"
#include "generator.h"
#include "renderer.h"
using namespace std;

static const float TICK_SECONDS = 0.5f;          // one tick every half second while running

static string tileName(Position tile) {
    return string(1, (char)('A' + tile.col)) + to_string(tile.row + 1);
}

// Checks which robot is at this tile returns -1 if none.
static int robotAtTile(const Game& game, Position tile) {
    for (int i = 0; i < 3; i++) {
        if (game.robots[i].pos == tile)
            return i;
    }
    return -1;
}


static string endMessage(const Game& game) {
    if (game.result == Result::Won)
        return "Mission complete! Press Reset to play again.";
    if (game.result == Result::Failed)
        return "Deadline reached. Press Reset, edit the plans, try again.";
    return "";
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

    bool running = false;                        // true while the simulation clock is running
    float tickTimer = 0.0f;                      // seconds collected towards the next tick

    while (!WindowShouldClose()) {
        updateUiScale();
        float scale = uiScale();
        float screenWidth = (float)GetScreenWidth();
        float screenHeight = (float)GetScreenHeight();

        // right-hand panel layout 
        float panelX = 0.66f * screenWidth;
        float panelWidth = 0.30f * screenWidth;
        float panelTop = 0.09f * screenHeight;

        Rectangle loadFixedButton = {panelX, panelTop, panelWidth, 44.0f * scale};
        Rectangle seedBox         = {panelX + 60.0f * scale, panelTop + 56.0f * scale,
                                     140.0f * scale, 44.0f * scale};
        Rectangle generateButton  = {panelX + 210.0f * scale, panelTop + 56.0f * scale,
                                     panelWidth - 190.0f * scale, 50.0f * scale};
        float messageY = panelTop + 110.0f * scale;
        float statusY  = panelTop + 140.0f * scale;
        float legendY  = statusY + 225.0f * scale;

        // left-hand layout: board, buttons, command rows, events 
        float leftX = 0.07f * screenWidth;
        float leftWidth = 0.54f * screenWidth;
        float controlsY = 0.58f * screenHeight;
        float controlsHeight = 0.045f * screenHeight;
        float rowsY = 0.635f * screenHeight;
        float rowHeight = 0.045f * screenHeight;
        float eventsY = 0.80f * screenHeight;
        float eventsHeight = 0.185f * screenHeight;

        float buttonGap = 8.0f * scale;
        float buttonWidth = (leftWidth - 5.0f * buttonGap) / 6.0f;
        Rectangle waitButton  = {leftX + 0 * (buttonWidth + buttonGap), controlsY, buttonWidth, controlsHeight};
        Rectangle clearButton = {leftX + 1 * (buttonWidth + buttonGap), controlsY, buttonWidth, controlsHeight};
        Rectangle runButton   = {leftX + 2 * (buttonWidth + buttonGap), controlsY, buttonWidth, controlsHeight};
        Rectangle pauseButton = {leftX + 3 * (buttonWidth + buttonGap), controlsY, buttonWidth, controlsHeight};
        Rectangle stepButton  = {leftX + 4 * (buttonWidth + buttonGap), controlsY, buttonWidth, controlsHeight};
        Rectangle resetButton = {leftX + 5 * (buttonWidth + buttonGap), controlsY, buttonWidth, controlsHeight};

        BoardLayout layout = computeLayout(game.map);

        // keyboard and seed box 
        if (IsKeyPressed(KEY_F11))
            ToggleFullscreen();

        // Check mouse is on tile when clicked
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

        //  map buttons (a new Game also clears the old plans)

        if (isClicked(loadFixedButton)) {
            game = Game(Map::fixedMap());
            mapDescription = "Fixed training map";
            message = "Fixed map loaded. Plans cleared.";
            selectedRobot = -1;
            running = false;
            tickTimer = 0.0f;
        }

        if (isClicked(generateButton)) {
            if (seedText.empty()) {
                message = "Type a seed first.";
            }
            else {
                loadGeneratedMap(game, (unsigned int)stoul(seedText), mapDescription, message);
                selectedRobot = -1;
                running = false;
                tickTimer = 0.0f;
            }
        }

        // playback controls 
        bool finished = (game.result == Result::Won || game.result == Result::Failed);

        bool wantRun = isClicked(runButton);
        bool wantPause = isClicked(pauseButton);
        bool wantStep = isClicked(stepButton);
        bool wantReset = isClicked(resetButton);

        if (!seedBoxFocused) {
            if (IsKeyPressed(KEY_SPACE)) {
                if (running) wantPause = true;
                else wantRun = true;
            }
            if (IsKeyPressed(KEY_S)) wantStep = true;
            if (IsKeyPressed(KEY_R)) wantReset = true;
        }

        if (wantReset) {
            game.reset();                        // same map, tick 0, plans kept
            running = false;
            tickTimer = 0.0f;                    // clear elapsed playback time
            message = "Reset. You can edit the plans.";
        }
        else if (wantRun) {
            if (finished) {
                message = "Mission is over. Press Reset.";
            }
            else if (!running) {
                running = true;                  // start, or resume with the current queues
                message = "Running...";
            }
        }
        else if (wantPause) {
            if (running) {
                running = false;                 // the timer keeps its value
                message = "Paused. Step or Run to continue.";
            }
        }
        else if (wantStep) {
            if (finished) {
                message = "Mission is over. Press Reset.";
            }
            else {
                running = false;                 // Step always leaves the game paused
                game.stepTick();
                message = "Stepped to tick " + to_string(game.tick) + ".";
                if (!endMessage(game).empty())
                    message = endMessage(game);
            }
        }

        //  simulation clock 
        if (running) {
            tickTimer += GetFrameTime();
            while (running && tickTimer >= TICK_SECONDS) {
                tickTimer -= TICK_SECONDS;
                game.stepTick();

                if (game.result == Result::Won || game.result == Result::Failed) {
                    running = false;             // stop on victory or timeout
                    tickTimer = 0.0f;
                    message = endMessage(game);
                }
            }
        }

        //  planning: Wait, Clear Plan, mouse clicks 
        bool planning = (game.result == Result::Planning && !running);

        // Adding functions to different buttons
        if (isClicked(waitButton)) {
            if (!planning)
                message = "Press Reset to edit the plans.";
            else if (selectedRobot == -1)
                message = "Select a robot first.";
            else {
                game.robots[selectedRobot].addWait();
                message = "Wait added to " + game.robots[selectedRobot].roleName() + ".";
            }
        }

        if (isClicked(clearButton)) {
            if (!planning)
                message = "Press Reset to edit the plans.";
            else if (selectedRobot == -1)
                message = "Select a robot first.";
            else {
                game.robots[selectedRobot].clearPlan();          // only the selected robot
                message = game.robots[selectedRobot].roleName() + " plan cleared.";
            }
        }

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
                    message = "Press Reset to edit the plans.";
                }
                else {
                    int clickedRobot = robotAtTile(game, tile);

                    if (clickedRobot != -1 && clickedRobot != selectedRobot) {
                        selectedRobot = clickedRobot;
                        message = game.robots[selectedRobot].roleName() + " selected. Click a tile.";
                    }
                    else if (selectedRobot == -1) {
                        message = "Click a robot first.";
                    }
                    else {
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

        //  draw Board 
        layout = computeLayout(game.map);        // the map may have changed this frame
        bool canEdit = (game.result == Result::Planning && !running);
        bool isFinished = (game.result == Result::Won || game.result == Result::Failed);

        BeginDrawing();
        ClearBackground(WHITE);

        drawText("Core Relay", 0.04f * screenWidth, 0.02f * screenHeight, 44.0f * scale, Color{50, 54, 62, 255});
        drawOutcomeBanner(game, 0.04f * screenWidth + 270.0f * scale, 0.022f * screenHeight, 44.0f * scale);

        drawBoard(game, layout, selectedRobot);

        // buttons under the board
        drawButtonState(waitButton,  "Wait",       canEdit && selectedRobot != -1, false);
        drawButtonState(clearButton, "Clear Plan", canEdit && selectedRobot != -1, false);
        drawButtonState(runButton,   "Run",        !isFinished && !running, running);
        drawButtonState(pauseButton, "Pause",      running, !running && game.result == Result::Running);
        drawButtonState(stepButton,  "Step",       !isFinished, false);
        drawButtonState(resetButton, "Reset",      true, false);

        drawCommandRows(game, selectedRobot, leftX, rowsY, leftWidth, rowHeight);
        drawEventLog(game, leftX, eventsY, leftWidth, eventsHeight);

        // right-hand panel
        drawButton(loadFixedButton, "Load 5x5 Board");
        drawText("Seed", panelX, seedBox.y + 10.0f * scale, 22.0f * scale, Color{115, 121, 131, 255});
        drawTextBox(seedBox, seedText, seedBoxFocused);
        drawButton(generateButton, "Generate 7x7 Board");
        drawText(message, panelX, messageY, 18.0f * scale, Color{115, 121, 131, 255});

        drawStatusPanel(game, mapDescription, panelX, statusY);
        drawLegend(panelX, legendY);

        drawText("Click a robot, then tiles. Right-click = deselect.", panelX,
                 screenHeight - 50.0f * scale, 15.0f * scale, Color{150, 154, 161, 255});
        drawText("SPACE run/pause, S step, R reset, F11 full, ESC exit", panelX,
                 screenHeight - 28.0f * scale, 15.0f * scale, Color{150, 154, 161, 255});
        EndDrawing();
    }

    unloadUiFont();
    CloseWindow();
    return 0;
}