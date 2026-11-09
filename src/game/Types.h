#pragma once

#include <optional>
#include <string>

// A board cell. x is the column and y is the row, both 1-based.
struct Cell {
    int x = 0;
    int y = 0;
};

// Horizontal ships extend right along x, vertical ships extend down along y.
enum class Direction { Horizontal, Vertical };

enum class ShotResult { Miss, Hit };

// The three boards each player has. Declaration order is drawing order.
enum class Layer { Air, Sea, Under };

inline constexpr Layer kAllLayers[] = {Layer::Air, Layer::Sea, Layer::Under};

std::string toString(Layer layer);

// Case-insensitive: "sea", "SEA" and "Sea" all give Layer::Sea.
std::optional<Layer> parseLayer(const std::string &name);
