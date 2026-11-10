#pragma once

#include <string>

#include "game/Board.h"
#include "game/Ship.h"
#include "render/Layout.h"
#include "render/Screen.h"

// Drawing for the game objects. The game classes know nothing about the screen;
// these functions decide where and how they appear.

// boardOrigin is the board's top-left corner: the row-letter column and the frame's top row.
void drawShip(Screen &screen, const Ship &ship, ScreenPos boardOrigin);

// Row letters, column numbers, a frame titled with `title`, shot markers and,
// if showShips, the ships.
void drawBoard(Screen &screen, const Board &board, const std::string &title,
               ScreenPos origin, bool showShips);
