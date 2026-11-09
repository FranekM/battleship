#include "game/Player.h"

#include <utility>

Player::Player(std::string name, std::map<Layer, Board> boards)
    : name_(std::move(name)), boards_(std::move(boards)) {}
