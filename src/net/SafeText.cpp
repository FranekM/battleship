#include "net/SafeText.h"

#include <cstdint>

namespace {

// Decodes one UTF-8 character starting at text[i]. Returns its length in bytes and
// sets codePoint, or returns 0 if the bytes there aren't valid UTF-8.
std::size_t decodeUtf8(const std::string &text, std::size_t i, std::uint32_t &codePoint) {
    auto byte = [&](std::size_t k) { return static_cast<unsigned char>(text[k]); };
    unsigned char lead = byte(i);

    std::size_t length;
    std::uint32_t minimum;
    if (lead < 0x80) {
        codePoint = lead;
        return 1;
    } else if ((lead & 0xE0) == 0xC0) {
        length = 2, codePoint = lead & 0x1F, minimum = 0x80;
    } else if ((lead & 0xF0) == 0xE0) {
        length = 3, codePoint = lead & 0x0F, minimum = 0x800;
    } else if ((lead & 0xF8) == 0xF0) {
        length = 4, codePoint = lead & 0x07, minimum = 0x10000;
    } else {
        return 0;   // a continuation byte or an invalid lead byte
    }

    if (i + length > text.size())
        return 0;
    for (std::size_t k = 1; k < length; ++k) {
        if ((byte(i + k) & 0xC0) != 0x80)
            return 0;
        codePoint = (codePoint << 6) | (byte(i + k) & 0x3F);
    }

    bool overlong = codePoint < minimum;
    bool surrogate = codePoint >= 0xD800 && codePoint <= 0xDFFF;
    if (overlong || surrogate || codePoint > 0x10FFFF)
        return 0;
    return length;
}

bool isUnsafe(std::uint32_t c) {
    return c < 0x20 || c == 0x7F               // C0 controls, DEL
        || (c >= 0x80 && c <= 0x9F)            // C1 controls
        || (c >= 0x202A && c <= 0x202E)        // bidi embeddings and overrides
        || (c >= 0x2066 && c <= 0x2069);       // bidi isolates
}

}  // namespace

std::string safeText(const std::string &text, std::size_t maxCodePoints) {
    std::string result;
    std::size_t kept = 0;

    for (std::size_t i = 0; i < text.size() && kept < maxCodePoints;) {
        std::uint32_t codePoint = 0;
        std::size_t length = decodeUtf8(text, i, codePoint);
        if (length == 0) {
            ++i;    // skip one bad byte and resynchronise
            continue;
        }
        if (!isUnsafe(codePoint)) {
            result.append(text, i, length);
            ++kept;
        }
        i += length;
    }
    return result;
}
