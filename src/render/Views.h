#pragma once

#include <string>

#include "game/Board.h"
#include "game/TrackingGrid.h"
#include "render/Layout.h"
#include "render/Screen.h"

// Drawing for the game objects. The game classes know nothing about the screen;
// these functions decide where and how they appear.
//
// Colours: ships green, sunk ships magenta, hits red, misses a cyan light shade.
// `origin` is a board's top-left corner: its row-letter column and its frame's top row.

// A board with its ships and the shots fired at it: your own board, or the
// opponent's once the game is over.
void drawBoard(Screen &screen, const Board &board, const std::string &title, ScreenPos origin);

// What you know about the opponent's board: your hits, misses and the ships you sank.
void drawTrackingGrid(Screen &screen, const TrackingGrid &grid, const std::string &title,
                      ScreenPos origin);
