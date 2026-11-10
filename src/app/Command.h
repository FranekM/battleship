#pragma once

#include <string>

#include "game/Types.h"

// One line typed at the "cmd:" prompt.
//
//   A10, e5, C 7         Fire at that cell (row letter, column number)
//   /exit, /quit, /q     Exit
//   /anything-else       Unknown
//   blank                Empty
//   anything else        Invalid
struct Command {
    enum class Kind { Fire, Exit, Empty, Unknown, Invalid };

    Kind kind = Kind::Invalid;
    Cell cell;          // for Fire; checks the format only, so it may be off the board
    std::string text;   // the input with surrounding whitespace removed, for messages
};

Command parseCommand(const std::string &line);
