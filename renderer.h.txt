#pragma once
#include <string>
#include "raylib.h"
#include "game.h"

struct BoardLayout {
    int originX;     // left edge of the board in pixels
    int originY;     // top edge of the board in pixels
    int tileSize;    // size of one tile in pixels
};


void loadUiFont();                 // call once, after InitWindow
void unloadUiFont();               // call once, before CloseWindow
void updateUiScale();              // call every frame (screen size can change)
float uiScale();                   // 1.0 at 1280x720, bigger on larger screens

void drawText(const std::string& text, float x, float y, float size, Color color);
float textWidth(const std::string& text, float size);

//drawing
BoardLayout computeLayout(const Map& map);
void drawBoard(const Game& game, const BoardLayout& layout);
void drawStatusPanel(const Game& game, const std::string& mapDescription, float panelX, float panelY);
void drawLegend(float legendX, float legendY);

bool isClicked(Rectangle bounds);
void drawButton(Rectangle bounds, const char* label);
void drawTextBox(Rectangle bounds, const std::string& text, bool focused);