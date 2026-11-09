#pragma once

#include <map>
#include <string>

#include "game/Board.h"
#include "game/Types.h"

// A player's name and their three boards.
class Player {
public:
    Player() = default;
    Player(std::string name, std::map<Layer, Board> boards);

    const std::string &name() const { return name_; }
    const std::map<Layer, Board> &boards() const { return boards_; }

    Board &board(Layer layer) { return boards_.at(layer); }
    const Board &board(Layer layer) const { return boards_.at(layer); }

private:
    std::string name_;
    std::map<Layer, Board> boards_;
};
