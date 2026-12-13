#pragma once
#include <string>
#include "raylib.h"
#include "game.h"

struct BoardLayout {
    int originX;     // left edge of the board in pixels
    int originY;     // top edge of the board in pixels
    int tileSize;    // size of one tile in pixels
};

// font and scaling 
void loadUiFont();
void unloadUiFont();
void updateUiScale();
float uiScale();

void drawText(const std::string& text, float x, float y, float size, Color color);
float textWidth(const std::string& text, float size);

// board 
BoardLayout computeLayout(const Map& map);

// Converts a mouse position to a tile. Returns false if the click is outside the board.
bool screenToTile(const BoardLayout& layout, const Map& map, Vector2 mouse, Position& tile);

// selectedRobot: 0, 1, 2, or -1 for none
void drawBoard(const Game& game, const BoardLayout& layout, int selectedRobot);

// command rows 
Rectangle commandRowBounds(int robotIndex, float x, float y, float width, float rowHeight);
void drawCommandRows(const Game& game, int selectedRobot,
                     float x, float y, float width, float rowHeight);

//  panels and widgets 
void drawStatusPanel(const Game& game, const std::string& mapDescription, float panelX, float panelY);
void drawLegend(float legendX, float legendY);

bool isClicked(Rectangle bounds);
void drawButton(Rectangle bounds, const char* label);
void drawTextBox(Rectangle bounds, const std::string& text, bool focused);
void drawButtonState(Rectangle bounds, const char* label, bool enabled, bool active);
void drawEventLog(const Game& game, float x, float y, float width, float height);
void drawOutcomeBanner(const Game& game, float x, float y, float height);