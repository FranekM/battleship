#include "game/Player.h"

#include <utility>

Player::Player(std::string name, Board board)
    : name_(std::move(name)), board_(std::move(board)) {}
