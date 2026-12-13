#include <iostream>
#include <string>
#include "raylib.h"
#include "generator.h"
#include "renderer.h"
using namespace std;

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

// Temporary added for testing : gives each robot a simple plan so you can
// watch the icons change while stepping.
static void setDemoPlans(Game& game) {
    for (int i = 0; i < 3; i++)
        game.robots[i].clearPlan();

    game.robots[0].addRoute(game.map, game.map.plate);      // Engineer to plate
    game.robots[1].addRoute(game.map, game.map.sw);         // Scout to switch
    game.robots[2].addRoute(game.map, game.map.exitPos);    // Runner to exit
}

int main() {
    SetConfigFlags(FLAG_FULLSCREEN_MODE);       // fullscreen at the monitor's resolution
    InitWindow(0, 0, "Core Relay");
    SetTargetFPS(60);

    loadUiFont();                               // Calibri (falls back to default)

    Game game(Map::fixedMap());
    string mapDescription = "Fixed training map";
    string seedText = "42";
    bool seedBoxFocused = false;
    string message = "";

    while (!WindowShouldClose()) {              // ESC closes the window
        updateUiScale();
        float scale = uiScale();
        float screenWidth = (float)GetScreenWidth();
        float screenHeight = (float)GetScreenHeight();

        // right-hand panel layout 
        float panelX = 0.66f * screenWidth;
        float panelWidth = 0.30f * screenWidth;
        float panelTop = 0.14f * screenHeight;

        Rectangle loadFixedButton = {panelX, panelTop, panelWidth, 44.0f * scale};
        Rectangle seedBox         = {panelX + 60.0f * scale, panelTop + 56.0f * scale,
                                     140.0f * scale, 44.0f * scale};
        Rectangle generateButton  = {panelX + 210.0f * scale, panelTop + 56.0f * scale,
                                     panelWidth - 190.0f * scale, 45.0f * scale};
        float messageY = panelTop + 110.0f * scale;
        float statusY  = panelTop + 150.0f * scale;
        float legendY  = statusY + 240.0f * scale;

        //  input 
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

        if (isClicked(loadFixedButton)) {
            game = Game(Map::fixedMap());
            mapDescription = "Fixed training map";
            message = "Fixed map loaded.";
        }

        if (isClicked(generateButton)) {
            if (seedText.empty())
                message = "Type a seed first.";
            else
                loadGeneratedMap(game, (unsigned int)stoul(seedText), mapDescription, message);
        }

        // TEMPORARY keys: SPACE = step one tick, R = reset
        if (!seedBoxFocused) {
            if (IsKeyPressed(KEY_SPACE)) {
                if (game.result == Result::Planning)
                    setDemoPlans(game);
                game.stepTick();
            }
            if (IsKeyPressed(KEY_R))
                game.reset();
        }

        // ---------- draw ----------
        BoardLayout layout = computeLayout(game.map);

        BeginDrawing();
        ClearBackground(WHITE);

        drawText("Core Relay", 0.04f * screenWidth, 0.03f * screenHeight, 44.0f * scale, Color{50, 54, 62, 255});
        drawBoard(game, layout);

        drawButton(loadFixedButton, "Load Fixed 5x5 Board");
        drawText("Seed", panelX, seedBox.y + 10.0f * scale, 22.0f * scale, Color{115, 121, 131, 255});
        drawTextBox(seedBox, seedText, seedBoxFocused);
        drawButton(generateButton, "Generate 7x7 Board");
        drawText(message, panelX, messageY, 18.0f * scale, Color{115, 121, 131, 255});

        drawStatusPanel(game, mapDescription, panelX, statusY);
        drawLegend(panelX, legendY);

        drawText("Temporary: SPACE = step demo plan, R = reset, F11 = fullscreen, ESC = exit",
                 0.04f * screenWidth, screenHeight - 30.0f * scale, 16.0f * scale,
                 Color{150, 154, 161, 255});
        EndDrawing();
    }

    unloadUiFont();
    CloseWindow();
    return 0;
}