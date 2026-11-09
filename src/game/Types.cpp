#include "game/Types.h"

#include <algorithm>
#include <cctype>

std::string toString(Layer layer) {
    switch (layer) {
        case Layer::Air:   return "AIR";
        case Layer::Sea:   return "SEA";
        case Layer::Under: return "UNDER";
    }
    return "";
}

std::optional<Layer> parseLayer(const std::string &name) {
    std::string upper = name;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return std::toupper(c); });

    for (Layer layer : kAllLayers) {
        if (toString(layer) == upper)
            return layer;
    }
    return std::nullopt;
}
