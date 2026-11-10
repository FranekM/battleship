#pragma once

#include <string>

#include "game/Board.h"

// A player's name and their board.
class Player {
public:
    Player(std::string name, Board board);

    const std::string &name() const { return name_; }
    Board &board() { return board_; }
    const Board &board() const { return board_; }

private:
    std::string name_;
    Board board_;
};
