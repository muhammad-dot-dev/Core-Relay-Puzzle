#include <algorithm>
#include "renderer.h"

static const int MAX_TICKS = 12;

static const Color TEXT_DARK  = {50, 54, 62, 255};
static const Color TEXT_LIGHT = {115, 121, 131, 255};
static const Color GOOD_GREEN = {46, 139, 87, 255};
static const Color BAD_RED    = {176, 48, 48, 255};
static const Color GOLD_DARK  = {214, 150, 20, 255};
static const Color GOLD_LIGHT = {255, 222, 90, 255};

// font and scale
static Font gFont;
static bool gFontIsCustom = false;
static float gScale = 1.0f;

// Loads the Required Font if not found then use default RayLIB
void loadUiFont() {
    const char* calibriPath = "C:/Windows/Fonts/calibri.ttf";

    if (FileExists(calibriPath)) {
        gFont = LoadFontEx(calibriPath, 72, 0, 0);       // loaded large, scaled down smoothly
        SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
        gFontIsCustom = true;
    }
    else {
        gFont = GetFontDefault();                        // fallback if Calibri is missing
        gFontIsCustom = false;
    }
}

void unloadUiFont() {
    if (gFontIsCustom)
        UnloadFont(gFont);
}

void updateUiScale() {
    float widthScale = GetScreenWidth() / 1280.0f;
    float heightScale = GetScreenHeight() / 720.0f;
    gScale = std::min(widthScale, heightScale);
}

float uiScale() {
    return gScale;
}

float textWidth(const std::string& text, float size) {
    return MeasureTextEx(gFont, text.c_str(), size, size * 0.03f).x;
}

void drawText(const std::string& text, float x, float y, float size, Color color) {
    Vector2 position;
    position.x = x;
    position.y = y;
    DrawTextEx(gFont, text.c_str(), position, size, size * 0.03f, color);
}

// Helper Functions
static Vector2 makePoint(float x, float y) {
    Vector2 point;
    point.x = x;
    point.y = y;
    return point;
}

static Rectangle makeRect(float x, float y, float width, float height) {
    Rectangle rect;
    rect.x = x;
    rect.y = y;
    rect.width = width;
    rect.height = height;
    return rect;
}

static std::string tileLabel(Position tile) {
    return std::string(1, (char)('A' + tile.col)) + std::to_string(tile.row + 1);
}

static void drawTextCentered(const std::string& text, float centerX, float centerY, float fontSize, Color color) {
    float width = textWidth(text, fontSize);
    drawText(text, centerX - width / 2.0f, centerY - fontSize / 2.0f, fontSize, color);
}

// Largest font size (up to largestSize) that fits inside maxWidth
static float fitFontSize(const std::string& text, float maxWidth, float largestSize) {
    float size = largestSize;
    while (size > 8.0f && textWidth(text, size) > maxWidth)
        size -= 1.0f;
    return size;
}

//  Draws terrain tiles
static void drawFloorTile(float x, float y, float tileSize) {
    // shiny grey: vertical gradient plus a glossy highlight on the upper half
    DrawRectangleGradientV((int)x, (int)y, (int)tileSize, (int)tileSize,
                           Color{238, 240, 243, 255}, Color{186, 190, 197, 255});
    DrawRectangleGradientV((int)x, (int)y, (int)tileSize, (int)(tileSize * 0.5f),
                           Fade(WHITE, 0.60f), Fade(WHITE, 0.0f));
    DrawRectangleLinesEx(makeRect(x, y, tileSize, tileSize), 1, Color{150, 154, 161, 255});
}

static void drawWallTile(float x, float y, float tileSize) {
    DrawRectangleGradientV((int)x, (int)y, (int)tileSize, (int)tileSize,
                           Color{104, 108, 116, 255}, Color{58, 61, 68, 255});
    DrawRectangleRec(makeRect(x, y, tileSize, 0.05f * tileSize), Fade(WHITE, 0.20f));
    DrawRectangleLinesEx(makeRect(x, y, tileSize, tileSize), 1, Color{40, 42, 48, 255});
}

//  icons (x, y = top-left corner of the tile, s = tile size) 
static void drawGateIcon(float x, float y, float s, bool open) {
    Color mainColor = open ? GOOD_GREEN : BAD_RED;

    DrawRectangleRec(makeRect(x, y, s, s), Fade(mainColor, 0.12f));

    // two posts and a top beam
    DrawRectangleRec(makeRect(x + 0.14f * s, y + 0.12f * s, 0.12f * s, 0.76f * s), mainColor);
    DrawRectangleRec(makeRect(x + 0.74f * s, y + 0.12f * s, 0.12f * s, 0.76f * s), mainColor);
    DrawRectangleRec(makeRect(x + 0.14f * s, y + 0.12f * s, 0.72f * s, 0.08f * s), mainColor);

    // If gate is open , change the gate icon 
    if (open) {
        // bars pulled up into the beam, plus a ">" showing the way is free
        for (int i = 0; i < 4; i++) {
            float barX = x + (0.31f + 0.12f * i) * s;
            DrawRectangleRec(makeRect(barX, y + 0.20f * s, 0.05f * s, 0.12f * s), mainColor);
        }
        DrawLineEx(makePoint(x + 0.42f * s, y + 0.42f * s),
                   makePoint(x + 0.60f * s, y + 0.56f * s), 0.05f * s, mainColor);
        DrawLineEx(makePoint(x + 0.60f * s, y + 0.56f * s),
                   makePoint(x + 0.42f * s, y + 0.70f * s), 0.05f * s, mainColor);
    }
    else {
        // bars down across the gap if  gate is closed
        for (int i = 0; i < 4; i++) {
            float barX = x + (0.31f + 0.12f * i) * s;
            DrawRectangleRec(makeRect(barX, y + 0.20f * s, 0.05f * s, 0.68f * s), mainColor);
        }
        // padlock
        Color shackleColor = {70, 70, 76, 255};
        DrawLineEx(makePoint(x + 0.44f * s, y + 0.41f * s),
                   makePoint(x + 0.44f * s, y + 0.50f * s), 0.03f * s, shackleColor);
        DrawLineEx(makePoint(x + 0.56f * s, y + 0.41f * s),
                   makePoint(x + 0.56f * s, y + 0.50f * s), 0.03f * s, shackleColor);
        DrawLineEx(makePoint(x + 0.44f * s, y + 0.41f * s),
                   makePoint(x + 0.56f * s, y + 0.41f * s), 0.03f * s, shackleColor);
        DrawRectangleRounded(makeRect(x + 0.40f * s, y + 0.49f * s, 0.20f * s, 0.16f * s),
                             0.3f, 6, GOLD_LIGHT);
        DrawCircleV(makePoint(x + 0.50f * s, y + 0.57f * s), 0.02f * s, shackleColor);
    }
}

static void drawPlateIcon(float x, float y, float s, bool active) {
    Color baseColor  = {55, 70, 120, 255};
    Color plateColor = active ? Color{70, 190, 115, 255} : Color{105, 145, 235, 255};
    float lift = active ? 0.0f : 0.05f * s;     // a pressed plate sits lower

    DrawRectangleRounded(makeRect(x + 0.14f * s, y + 0.14f * s, 0.72f * s, 0.72f * s),
                         0.25f, 6, baseColor);
    DrawRectangleRounded(makeRect(x + 0.18f * s, y + 0.18f * s - lift, 0.64f * s, 0.64f * s),
                         0.25f, 6, plateColor);
    DrawRectangleRounded(makeRect(x + 0.18f * s, y + 0.18f * s - lift, 0.64f * s, 0.20f * s),
                         0.5f, 6, Fade(WHITE, 0.30f));

    // down arrow
    float arrowTop = y + 0.30f * s - lift;
    DrawLineEx(makePoint(x + 0.50f * s, arrowTop),
               makePoint(x + 0.50f * s, arrowTop + 0.30f * s), 0.06f * s, WHITE);
    DrawLineEx(makePoint(x + 0.38f * s, arrowTop + 0.20f * s),
               makePoint(x + 0.50f * s, arrowTop + 0.32f * s), 0.06f * s, WHITE);
    DrawLineEx(makePoint(x + 0.62f * s, arrowTop + 0.20f * s),
               makePoint(x + 0.50f * s, arrowTop + 0.32f * s), 0.06f * s, WHITE);
}

static void drawSwitchIcon(float x, float y, float s, bool on) {
    Color knobColor = on ? Color{60, 190, 100, 255} : Color{215, 60, 60, 255};

    DrawRectangleRounded(makeRect(x + 0.20f * s, y + 0.60f * s, 0.60f * s, 0.22f * s),
                         0.4f, 6, Color{80, 84, 92, 255});

    // lever tilts right when on, left when off
    Vector2 pivot = makePoint(x + 0.50f * s, y + 0.62f * s);
    Vector2 tip = on ? makePoint(x + 0.74f * s, y + 0.28f * s)
                     : makePoint(x + 0.26f * s, y + 0.28f * s);
    DrawLineEx(pivot, tip, 0.07f * s, Color{60, 60, 66, 255});
    DrawCircleV(tip, 0.10f * s, knobColor);
    DrawCircleV(makePoint(tip.x - 0.03f * s, tip.y - 0.03f * s), 0.03f * s, Fade(WHITE, 0.6f));
    DrawCircleV(pivot, 0.05f * s, Color{150, 154, 161, 255});
}

// Draws the exit icon
static void drawExitIcon(float x, float y, float s) {
    DrawRectangleRec(makeRect(x, y, s, s), Fade(GOOD_GREEN, 0.12f));

    // flag: pole plus triangle
    DrawLineEx(makePoint(x + 0.32f * s, y + 0.78f * s),
               makePoint(x + 0.32f * s, y + 0.18f * s), 0.05f * s, TEXT_DARK);
    DrawTriangle(makePoint(x + 0.32f * s, y + 0.18f * s),
                 makePoint(x + 0.32f * s, y + 0.48f * s),
                 makePoint(x + 0.74f * s, y + 0.33f * s), GOOD_GREEN);

    drawTextCentered("EXIT", x + s / 2.0f, y + 0.88f * s, 0.18f * s, GOOD_GREEN);
}


// Draws the parking mark
static void drawParkingMark(float x, float y, float s) {
    DrawRectangleLinesEx(makeRect(x + 0.06f * s, y + 0.06f * s, 0.88f * s, 0.88f * s),
                         2, Color{230, 170, 30, 255});
    drawTextCentered("PARK", x + s / 2.0f, y + 0.14f * s, 0.18f * s, Color{200, 140, 20, 255});
}

// Renders the core icon
static void drawCoreIcon(float centerX, float centerY, float radius) {
    Vector2 center = makePoint(centerX, centerY);
    DrawPoly(center, 6, radius, 0.0f, GOLD_DARK);
    DrawPoly(center, 6, radius * 0.68f, 0.0f, GOLD_LIGHT);
    DrawCircleV(center, radius * 0.25f, Fade(WHITE, 0.9f));
    DrawPolyLines(center, 6, radius, 0.0f, Color{150, 100, 10, 255});
}

// render cart icon
static void drawCartIcon(float x, float y, float s, bool moving) {
    Color bodyColor = moving ? Color{240, 170, 30, 255} : Color{95, 125, 175, 255};
    Color darkColor = {60, 60, 66, 255};

    // speed lines behind a moving cart
    if (moving) {
        for (int i = 0; i < 3; i++) {
            float lineY = y + (0.44f + 0.08f * i) * s;
            DrawLineEx(makePoint(x + 0.02f * s, lineY),
                       makePoint(x + 0.14f * s, lineY), 0.025f * s, Fade(darkColor, 0.5f));
        }
    }

    // cargo box, body and handle
    DrawRectangleRounded(makeRect(x + 0.26f * s, y + 0.24f * s, 0.30f * s, 0.18f * s),
                         0.2f, 4, Color{150, 105, 60, 255});
    DrawRectangleRounded(makeRect(x + 0.16f * s, y + 0.38f * s, 0.68f * s, 0.28f * s),
                         0.3f, 6, bodyColor);
    DrawRectangleRounded(makeRect(x + 0.16f * s, y + 0.38f * s, 0.68f * s, 0.09f * s),
                         0.5f, 6, Fade(WHITE, 0.30f));
    DrawRectangleRec(makeRect(x + 0.64f * s, y + 0.26f * s, 0.06f * s, 0.14f * s), darkColor);

    // wheels
    DrawCircleV(makePoint(x + 0.32f * s, y + 0.70f * s), 0.085f * s, darkColor);
    DrawCircleV(makePoint(x + 0.68f * s, y + 0.70f * s), 0.085f * s, darkColor);
    DrawCircleV(makePoint(x + 0.32f * s, y + 0.70f * s), 0.035f * s, Color{190, 194, 200, 255});
    DrawCircleV(makePoint(x + 0.68f * s, y + 0.70f * s), 0.035f * s, Color{190, 194, 200, 255});

    // pause bars when frozen
    if (!moving) {
        DrawRectangleRec(makeRect(x + 0.42f * s, y + 0.06f * s, 0.06f * s, 0.14f * s), BAD_RED);
        DrawRectangleRec(makeRect(x + 0.53f * s, y + 0.06f * s, 0.06f * s, 0.14f * s), BAD_RED);
    }
}

// Rendering  robots using circle shape of raylib
static Color robotColor(Role role) {
    switch (role) {
        case Role::Engineer: return Color{66, 133, 244, 255};
        case Role::Scout:    return Color{52, 168, 83, 255};
        case Role::Runner:   return Color{234, 104, 40, 255};
    }
    return GRAY;
}

static void drawRobot(const Robot& robot, const BoardLayout& layout, bool carryingCore) {
    float s = (float)layout.tileSize;
    float centerX = layout.originX + robot.pos.col * s + s / 2.0f;
    float centerY = layout.originY + robot.pos.row * s + s / 2.0f;
    float radius = 0.36f * s;

    DrawCircleV(makePoint(centerX + 2, centerY + 3), radius, Fade(BLACK, 0.25f));
    DrawCircleV(makePoint(centerX, centerY), radius, robotColor(robot.role));
    DrawCircleV(makePoint(centerX - radius * 0.25f, centerY - radius * 0.30f),
                radius * 0.5f, Fade(WHITE, 0.18f));
    DrawCircleLines((int)centerX, (int)centerY, radius, Fade(BLACK, 0.5f));

    // name inside the circle (first letter only if the tile is too small)
    std::string name = robot.roleName();
    float fontSize = fitFontSize(name, radius * 1.8f, 0.30f * s);
    if (fontSize < 11.0f) {
        name = name.substr(0, 1);
        fontSize = radius * 1.1f;
    }
    drawTextCentered(name, centerX, centerY, fontSize, WHITE);

    if (carryingCore)
        drawCoreIcon(centerX + radius * 0.8f, centerY - radius * 0.8f, radius * 0.38f);
}

// layout
BoardLayout computeLayout(const Map& map) {
    // The board lives in the upper-left part of the screen
    float screenWidth = (float)GetScreenWidth();
    float screenHeight = (float)GetScreenHeight();

    float areaX = 0.07f * screenWidth;
    float areaY = 0.12f * screenHeight;
    float areaWidth = 0.54f * screenWidth;
        float areaHeight = 0.45f * screenHeight;    

    BoardLayout layout;
    layout.tileSize = (int)std::min(areaWidth / map.cols, areaHeight / map.rows);
    layout.originX = (int)(areaX + (areaWidth - layout.tileSize * map.cols) / 2.0f);
    layout.originY = (int)(areaY + (areaHeight - layout.tileSize * map.rows) / 2.0f);
    return layout;
}

// Checking mouse position to tile
bool screenToTile(const BoardLayout& layout, const Map& map, Vector2 mouse, Position& tile) {
    //  Subtract the board origin
    float relativeX = mouse.x - layout.originX;
    float relativeY = mouse.y - layout.originY;

    // Check the click is inside the board before converting
    //    (a cast to int rounds toward zero, so negatives must be rejected first)
    if (relativeX < 0 || relativeY < 0)
        return false;

    // Divide by the tile size and round down x gives the column, y gives the row
    int column = (int)(relativeX / layout.tileSize);
    int row = (int)(relativeY / layout.tileSize);

    if (column >= map.cols || row >= map.rows)
        return false;

    tile.row = row;
    tile.col = column;
    return true;
}

// planned routes 
static Vector2 tileCenter(const BoardLayout& layout, Position tile, float offset) {
    float s = (float)layout.tileSize;
    return makePoint(layout.originX + tile.col * s + s / 2.0f + offset,
                     layout.originY + tile.row * s + s / 2.0f + offset);
}

// badgesPass false then draws the lines (under the robots).
// if badgesPass is true then draws the numbered badges for the selected robot (over the robots).
static void drawRoute(const Robot& robot, int robotIndex, const BoardLayout& layout,
                      bool selected, bool badgesPass) {
    float s = (float)layout.tileSize;
    float offset = (robotIndex - 1) * 0.07f * s;     // keeps the three routes from overlapping by giving them different heights
    Color color = robotColor(robot.role);
    if (!selected) color = Fade(color, 0.55f);
    float thickness = (selected ? 0.10f : 0.05f) * s;

    float badgeShiftX[4] = {-0.20f, 0.20f, -0.20f, 0.20f};
    float badgeShiftY[4] = {-0.20f, -0.20f, 0.20f, 0.20f};

    Position current = robot.start;
    Vector2 previousPoint = tileCenter(layout, current, offset);

    for (int i = 0; i < (int)robot.plan.size(); i++) {
        const Command& command = robot.plan[i];

        if (!command.isWait) {
            Vector2 nextPoint = tileCenter(layout, command.target, offset);
            if (!badgesPass) {
                DrawLineEx(previousPoint, nextPoint, thickness, color);
                DrawCircleV(nextPoint, thickness * 0.7f, color);
            }
            previousPoint = nextPoint;
            current = command.target;
        }

        if (badgesPass && selected) {
            Vector2 center = tileCenter(layout, current, offset);
            center.x += badgeShiftX[i % 4] * s;
            center.y += badgeShiftY[i % 4] * s;

            Color fill = command.isWait ? Color{255, 236, 170, 255} : WHITE;
            DrawCircleV(center, 0.14f * s, fill);
            DrawCircleLines((int)center.x, (int)center.y, 0.14f * s, color);
            drawTextCentered(std::to_string(i + 1), center.x, center.y, 0.18f * s, TEXT_DARK);
        }
    }
}

// the board layotu drawing
void drawBoard(const Game& game, const BoardLayout& layout, int selectedRobot) {
    const Map& map = game.map;
    float s = (float)layout.tileSize;
    int boardWidth = layout.tileSize * map.cols;
    int boardHeight = layout.tileSize * map.rows;

    // soft shadow under the board
    DrawRectangle(layout.originX + 6, layout.originY + 6, boardWidth, boardHeight,
                  Fade(BLACK, 0.15f));

    // column letters and row numbers
    float labelSize = 22.0f * gScale;
    for (int col = 0; col < map.cols; col++) {
        std::string letter(1, (char)('A' + col));
        drawTextCentered(letter, layout.originX + col * s + s / 2.0f,
                         layout.originY - 20.0f * gScale, labelSize, TEXT_LIGHT);
    }
    for (int row = 0; row < map.rows; row++) {
        drawTextCentered(std::to_string(row + 1), layout.originX - 20.0f * gScale,
                         layout.originY + row * s + s / 2.0f, labelSize, TEXT_LIGHT);
    }

    bool gateIsOpen = game.gateOpen();
    bool cartIsMoving = !game.cartFrozen;

    // terrain and its icons
    for (int row = 0; row < map.rows; row++) {
        for (int col = 0; col < map.cols; col++) {
            Position tile;
            tile.row = row;
            tile.col = col;

            float x = layout.originX + col * s;
            float y = layout.originY + row * s;
            Terrain kind = map.terrain[row][col];

            if (kind == Terrain::Wall) {
                drawWallTile(x, y, s);
                continue;
            }

            drawFloorTile(x, y, s);

            if (tile == map.cartPark)
                drawParkingMark(x, y, s);

            switch (kind) {
                case Terrain::Gate:   drawGateIcon(x, y, s, gateIsOpen);          break;
                case Terrain::Plate:  drawPlateIcon(x, y, s, gateIsOpen);         break;
                case Terrain::Switch: drawSwitchIcon(x, y, s, game.cartFrozen);   break;
                case Terrain::Exit:   drawExitIcon(x, y, s);                      break;
                default: break;
            }
        }
    }

    // frame around the board
    DrawRectangleLinesEx(makeRect((float)layout.originX - 4, (float)layout.originY - 4,
                                  (float)boardWidth + 8, (float)boardHeight + 8),
                         4, Color{120, 124, 132, 255});

    // hovered tile while a robot is selected (red over a wall)
    Position hovered;
    if (selectedRobot != -1 && screenToTile(layout, map, GetMousePosition(), hovered)) {
        Color hoverColor = map.isWall(hovered) ? BAD_RED : robotColor(game.robots[selectedRobot].role);
        Rectangle hoverRect = makeRect(layout.originX + hovered.col * s,
                                       layout.originY + hovered.row * s, s, s);
        DrawRectangleRec(hoverRect, Fade(hoverColor, 0.22f));
        DrawRectangleLinesEx(hoverRect, 3, hoverColor);
    }
    // blocked destinations from the last tick 
    for (int i = 0; i < 3; i++) {
        if (!game.blocked[i]) continue;

        Position target = game.blockedTarget[i];
        Rectangle blockedRect = makeRect(layout.originX + target.col * s,
                                         layout.originY + target.row * s, s, s);
        DrawRectangleRec(blockedRect, Fade(BAD_RED, 0.30f));
        DrawRectangleLinesEx(blockedRect, 4, BAD_RED);
    }

    // core on the floor until the Runner picks it up
    if (!game.hasCore) {
        float coreX = layout.originX + map.core.col * s + s / 2.0f;
        float coreY = layout.originY + map.core.row * s + s / 2.0f;
        drawCoreIcon(coreX, coreY, 0.22f * s);
    }

    // cart
    drawCartIcon(layout.originX + game.cart.col * s, layout.originY + game.cart.row * s,
                 s, cartIsMoving);

    // planned route lines drawn under the robots
    for (int i = 0; i < 3; i++)
        drawRoute(game.robots[i], i, layout, i == selectedRobot, false);

    // selection highlight gold tile outline and ring around the robot
    if (selectedRobot != -1) {
        const Robot& chosen = game.robots[selectedRobot];
        float tileX = layout.originX + chosen.pos.col * s;
        float tileY = layout.originY + chosen.pos.row * s;
        Color gold = {255, 196, 0, 255};

        DrawRectangleLinesEx(makeRect(tileX, tileY, s, s), 4, gold);
        DrawRing(makePoint(tileX + s / 2.0f, tileY + s / 2.0f),
                 0.37f * s, 0.45f * s, 0.0f, 360.0f, 48, gold);
    }

    // robots on top (index 2 is the runner)
    for (int i = 0; i < 3; i++)
        drawRobot(game.robots[i], layout, i == 2 && game.hasCore);

    // cause tags above the blocked tiles
    for (int i = 0; i < 3; i++) {
        if (!game.blocked[i]) continue;

        Position target = game.blockedTarget[i];
        std::string tagText = game.robots[i].roleName() + ": " + game.blockedCause[i];
        float tagSize = std::max(0.17f * s, 13.0f * gScale);
        float tagWidth = textWidth(tagText, tagSize) + 14.0f * gScale;
        float tagHeight = tagSize + 8.0f * gScale;
        float tagX = layout.originX + target.col * s + s / 2.0f - tagWidth / 2.0f;
        float tagY = layout.originY + target.row * s - tagHeight - 2.0f;

        DrawRectangleRounded(makeRect(tagX, tagY, tagWidth, tagHeight), 0.4f, 6, BAD_RED);
        drawTextCentered(tagText, tagX + tagWidth / 2.0f, tagY + tagHeight / 2.0f,
                         tagSize, WHITE);
    }

    // numbered badges for the selected robot's route
    if (selectedRobot != -1)
        drawRoute(game.robots[selectedRobot], selectedRobot, layout, true, true);
}
// status panel 
static void drawInfoLine(const std::string& label, const std::string& value,
                         float x, float y, Color valueColor) {
    float size = 20.0f * gScale;
    drawText(label, x, y, size, TEXT_LIGHT);
    drawText(value, x + 80.0f * gScale, y, size, valueColor);
}

void drawStatusPanel(const Game& game, const std::string& mapDescription, float panelX, float panelY) {
    drawText("Mission status", panelX, panelY, 28.0f * gScale, TEXT_DARK);
    DrawLineEx(makePoint(panelX, panelY + 36.0f * gScale),
               makePoint(panelX + 380.0f * gScale, panelY + 36.0f * gScale),
               1.0f, Color{200, 203, 208, 255});

    float lineY = panelY + 46.0f * gScale;
    float lineSpacing = 28.0f * gScale;

    drawInfoLine("Map", mapDescription, panelX, lineY, TEXT_DARK);
    lineY += lineSpacing;

    drawInfoLine("Tick", std::to_string(game.tick) + " / " + std::to_string(MAX_TICKS),
                 panelX, lineY, TEXT_DARK);
    lineY += lineSpacing;

    std::string resultText = "Planning";
    Color resultColor = TEXT_DARK;
    if (game.result == Result::Running) resultText = "Running";
    if (game.result == Result::Won)    { resultText = "WON";    resultColor = GOOD_GREEN; }
    if (game.result == Result::Failed) { resultText = "FAILED"; resultColor = BAD_RED; }
    drawInfoLine("Result", resultText, panelX, lineY, resultColor);
    lineY += lineSpacing;

    bool gateIsOpen = game.gateOpen();
    drawInfoLine("Gate", gateIsOpen ? "open" : "closed", panelX, lineY,
                 gateIsOpen ? GOOD_GREEN : BAD_RED);
    lineY += lineSpacing;

    std::string cartText = game.cartFrozen ? "frozen at " + tileLabel(game.cart)
                                           : "moving (at " + tileLabel(game.cart) + ")";
    drawInfoLine("Cart", cartText, panelX, lineY, game.cartFrozen ? BAD_RED : TEXT_DARK);
    lineY += lineSpacing;

    std::string coreText = "on the floor at " + tileLabel(game.map.core);
    if (game.hasCore) coreText = "carried by Runner";
    if (game.result == Result::Won) coreText = "delivered";
    drawInfoLine("Core", coreText, panelX, lineY, game.hasCore ? GOLD_DARK : TEXT_DARK);
}

//  legend Panel
void drawLegend(float legendX, float legendY) {
    drawText("Legend", legendX, legendY, 28.0f * gScale, TEXT_DARK);
    DrawLineEx(makePoint(legendX, legendY + 36.0f * gScale),
               makePoint(legendX + 380.0f * gScale, legendY + 36.0f * gScale),
               1.0f, Color{200, 203, 208, 255});

    float s = 38.0f * gScale;
    float firstRowY = legendY + 46.0f * gScale;
    float rowSpacing = 44.0f * gScale;
    float column1 = legendX;
    float column2 = legendX + 200.0f * gScale;
    float textSize = 19.0f * gScale;
    float textOffsetX = s + 10.0f * gScale;
    float textOffsetY = s / 2.0f - textSize / 2.0f;

    // column 1
    float y = firstRowY;
    drawFloorTile(column1, y, s); drawGateIcon(column1, y, s, false);
    drawText("Gate closed", column1 + textOffsetX, y + textOffsetY, textSize, TEXT_DARK);

    y += rowSpacing;
    drawFloorTile(column1, y, s); drawGateIcon(column1, y, s, true);
    drawText("Gate open", column1 + textOffsetX, y + textOffsetY, textSize, TEXT_DARK);

    y += rowSpacing;
    drawFloorTile(column1, y, s); drawPlateIcon(column1, y, s, false);
    drawText("Plate", column1 + textOffsetX, y + textOffsetY, textSize, TEXT_DARK);

    y += rowSpacing;
    drawFloorTile(column1, y, s); drawSwitchIcon(column1, y, s, false);
    drawText("Switch", column1 + textOffsetX, y + textOffsetY, textSize, TEXT_DARK);

    // column 2
    y = firstRowY;
    drawFloorTile(column2, y, s); drawCartIcon(column2, y, s, true);
    drawText("Cart", column2 + textOffsetX, y + textOffsetY, textSize, TEXT_DARK);

    y += rowSpacing;
    drawFloorTile(column2, y, s); drawCoreIcon(column2 + s / 2.0f, y + s / 2.0f, 0.3f * s);
    drawText("Core", column2 + textOffsetX, y + textOffsetY, textSize, TEXT_DARK);

    y += rowSpacing;
    drawFloorTile(column2, y, s); drawExitIcon(column2, y, s);
    drawText("Exit", column2 + textOffsetX, y + textOffsetY, textSize, TEXT_DARK);
}

//  buttons and text box 
bool isClicked(Rectangle bounds) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(GetMousePosition(), bounds);
}

void drawButton(Rectangle bounds, const char* label) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), bounds);

    Color topColor    = hover ? Color{250, 250, 252, 255} : Color{238, 240, 243, 255};
    Color bottomColor = hover ? Color{205, 210, 218, 255} : Color{186, 190, 197, 255};

    DrawRectangleGradientV((int)bounds.x, (int)bounds.y, (int)bounds.width, (int)bounds.height,
                           topColor, bottomColor);
    DrawRectangleGradientV((int)bounds.x, (int)bounds.y, (int)bounds.width,
                           (int)(bounds.height * 0.5f), Fade(WHITE, 0.5f), Fade(WHITE, 0.0f));
    DrawRectangleLinesEx(bounds, 1, Color{130, 134, 141, 255});
    drawTextCentered(label, bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f,
                     22.0f * gScale, TEXT_DARK);
}

void drawTextBox(Rectangle bounds, const std::string& text, bool focused) {
    DrawRectangleRec(bounds, WHITE);
    DrawRectangleLinesEx(bounds, 2, focused ? Color{66, 133, 244, 255} : Color{150, 154, 161, 255});

    std::string shown = text;
    if (focused && ((int)(GetTime() * 2) % 2 == 0))
        shown += "_";                                  // blinking cursor

    float size = 22.0f * gScale;
    drawText(shown, bounds.x + 10.0f * gScale, bounds.y + bounds.height / 2.0f - size / 2.0f,
             size, TEXT_DARK);
}   


//  command rows
Rectangle commandRowBounds(int robotIndex, float x, float y, float width, float rowHeight) {
    return makeRect(x, y + robotIndex * (rowHeight + 5.0f * gScale), width, rowHeight);
}

static std::string nextCommandText(const Game& game, const Robot& robot) {
    if (game.result == Result::Planning) {
        if (robot.plan.empty()) return "none";
        const Command& first = robot.plan.front();
        return first.isWait ? "Wait" : "Move " + tileLabel(first.target);
    }

    if (robot.run.empty()) return "none";
    const Command& front = robot.run.front();
    return front.isWait ? "Wait" : "Move " + tileLabel(front.target);
}

void drawCommandRows(const Game& game, int selectedRobot,
                     float x, float y, float width, float rowHeight) {
    float textSize = rowHeight * 0.48f;
    float headerWidth = rowHeight * 0.95f + textWidth("Engineer", textSize) + 16.0f * gScale;
    float reserve = 230.0f * gScale;                 // space on the right for Next / Blocked
    bool started = (game.result != Result::Planning);
    Color gold = {255, 196, 0, 255};

    for (int i = 0; i < 3; i++) {
        const Robot& robot = game.robots[i];
        Rectangle bounds = commandRowBounds(i, x, y, width, rowHeight);
        bool selected = (i == selectedRobot);
        bool isBlocked = started && game.blocked[i];
        Color color = robotColor(robot.role);

        // row background
        DrawRectangleRec(bounds, selected ? Fade(color, 0.12f) : Color{246, 247, 249, 255});
        DrawRectangleLinesEx(bounds, selected ? 3.0f : 1.0f,
                             selected ? color : Color{200, 203, 208, 255});

        // robot dot and name
        DrawCircleV(makePoint(bounds.x + rowHeight * 0.5f, bounds.y + rowHeight / 2.0f),
                    rowHeight * 0.26f, color);
        drawText(robot.roleName(), bounds.x + rowHeight * 0.95f,
                 bounds.y + rowHeight / 2.0f - textSize / 2.0f, textSize, TEXT_DARK);

        // right side: next command, or the cause of a blocked move
        std::string rightText = "Next: " + nextCommandText(game, robot);
        Color rightColor = TEXT_DARK;
        if (isBlocked) {
            rightText = "Blocked: " + game.blockedCause[i];
            rightColor = BAD_RED;
        }
        float rightX = bounds.x + bounds.width - reserve;
        float rightSize = fitFontSize(rightText, reserve - 12.0f * gScale, textSize);
        drawText(rightText, rightX, bounds.y + bounds.height / 2.0f - rightSize / 2.0f,
                 rightSize, rightColor);

        // command chips
        float chipHeight = rowHeight * 0.64f;
        float chipY = bounds.y + (rowHeight - chipHeight) / 2.0f;
        float gap = 8.0f * gScale;
        float cursorX = bounds.x + headerWidth;
        float rightLimit = rightX - 70.0f * gScale;      // room for "+N more"

        if (robot.plan.empty()) {
            drawText("no commands", cursorX, bounds.y + rowHeight / 2.0f - textSize / 2.0f,
                     textSize, TEXT_LIGHT);
            continue;
        }

        // how many commands have already left the queue
        int done = started ? (int)robot.plan.size() - (int)robot.run.size() : 0;

        for (int j = 0; j < (int)robot.plan.size(); j++) {
            const Command& command = robot.plan[j];
            std::string label = command.isWait ? "Wait" : tileLabel(command.target);
            float chipWidth = textWidth(label, textSize) + 18.0f * gScale;

            if (cursorX + chipWidth > rightLimit) {
                int hidden = (int)robot.plan.size() - j;
                drawText("+" + std::to_string(hidden) + " more", cursorX,
                         bounds.y + rowHeight / 2.0f - textSize / 2.0f, textSize, TEXT_LIGHT);
                break;
            }

            bool isDone = (j < done);
            bool isNext = (j == done);

            Color fill = command.isWait ? Color{225, 228, 233, 255} : Fade(color, 0.90f);
            Color labelColor = command.isWait ? TEXT_DARK : WHITE;
            if (isDone) {                                 // already executed: faded
                fill = Fade(fill, 0.35f);
                labelColor = Fade(labelColor, 0.60f);
            }

            Rectangle chipRect = makeRect(cursorX, chipY, chipWidth, chipHeight);
            DrawRectangleRounded(chipRect, 0.4f, 6, fill);
            drawTextCentered(label, cursorX + chipWidth / 2.0f, chipY + chipHeight / 2.0f,
                             textSize, labelColor);

            if (isNext)                                   // next command: gold, red if blocked
                DrawRectangleLinesEx(chipRect, 3.0f, isBlocked ? BAD_RED : gold);

            cursorX += chipWidth + gap;
        }
    }
}

//  button with enabled / active states
void drawButtonState(Rectangle bounds, const char* label, bool enabled, bool active) {
    if (enabled) {
        drawButton(bounds, label);
    }
    else {
        DrawRectangleRec(bounds, Color{236, 237, 240, 255});
        DrawRectangleLinesEx(bounds, 1, Color{205, 208, 213, 255});
        drawTextCentered(label, bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f,
                         22.0f * gScale, Color{170, 174, 181, 255});
    }

    if (active)
        DrawRectangleLinesEx(bounds, 3, Color{66, 133, 244, 255});
}

// recent events 
void drawEventLog(const Game& game, float x, float y, float width, float height) {
    drawText("Recent events", x, y, 24.0f * gScale, TEXT_DARK);

    float boxY = y + 32.0f * gScale;
    float boxHeight = height - 32.0f * gScale;
    Rectangle box = makeRect(x, boxY, width, boxHeight);
    DrawRectangleRec(box, Color{246, 247, 249, 255});
    DrawRectangleLinesEx(box, 1, Color{200, 203, 208, 255});

    float textSize = 16.0f * gScale;
    float lineHeight = 20.0f * gScale;
    int maxLines = (int)((boxHeight - 10.0f * gScale) / lineHeight);
    int total = (int)game.log.size();

    if (total == 0) {
        drawText("No events yet. Press Run or Step.", x + 10.0f * gScale, boxY + 6.0f * gScale,
                 textSize, TEXT_LIGHT);
        return;
    }

    int first = std::max(0, total - maxLines);          // newest lines at the bottom
    for (int i = first; i < total; i++) {
        const std::string& line = game.log[i];
        bool isBlockedLine = (line.find("blocked") != std::string::npos);

        float size = fitFontSize(line, width - 20.0f * gScale, textSize);
        drawText(line, x + 10.0f * gScale, boxY + 6.0f * gScale + (i - first) * lineHeight,
                 size, isBlockedLine ? BAD_RED : TEXT_DARK);
    }
}

// mission outcome banner
void drawOutcomeBanner(const Game& game, float x, float y, float height) {
    bool won = (game.result == Result::Won);
    bool failed = (game.result == Result::Failed);
    if (!won && !failed) return;

    std::string text = won ? "MISSION COMPLETE - core delivered on tick " + std::to_string(game.tick)
                           : "MISSION FAILED - deadline reached at tick " + std::to_string(game.tick);

    float size = height * 0.5f;
    float width = textWidth(text, size) + 30.0f * gScale;

    DrawRectangleRounded(makeRect(x, y, width, height), 0.4f, 6, won ? GOOD_GREEN : BAD_RED);
    drawTextCentered(text, x + width / 2.0f, y + height / 2.0f, size, WHITE);
}