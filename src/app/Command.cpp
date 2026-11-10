#include "app/Command.h"

#include <algorithm>
#include <cctype>
#include <optional>

namespace {

bool isSpace(char c) { return std::isspace(static_cast<unsigned char>(c)); }
bool isDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)); }

std::string trim(const std::string &s) {
    auto first = std::find_if_not(s.begin(), s.end(), isSpace);
    auto last = std::find_if_not(s.rbegin(), s.rend(), isSpace).base();
    return first < last ? std::string(first, last) : std::string();
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}

// "A10", "e5", "C 7" -> Cell. A row letter, optional spaces, then only digits.
std::optional<Cell> parseCell(const std::string &text) {
    if (text.empty() || !std::isalpha(static_cast<unsigned char>(text[0])))
        return std::nullopt;

    size_t digitsStart = 1;
    while (digitsStart < text.size() && isSpace(text[digitsStart]))
        ++digitsStart;
    std::string digits = text.substr(digitsStart);

    // At most 3 digits keeps stoi safe; boards are at most 26 columns anyway.
    if (digits.empty() || digits.size() > 3 || !std::all_of(digits.begin(), digits.end(), isDigit))
        return std::nullopt;

    int row = std::toupper(static_cast<unsigned char>(text[0])) - 'A' + 1;
    return Cell{std::stoi(digits), row};
}

}  // namespace

Command parseCommand(const std::string &line) {
    Command command;
    command.text = trim(line);

    if (command.text.empty()) {
        command.kind = Command::Kind::Empty;
    } else if (command.text[0] == '/') {
        std::string name = toLower(command.text);
        bool isExit = name == "/exit" || name == "/quit" || name == "/q";
        command.kind = isExit ? Command::Kind::Exit : Command::Kind::Unknown;
    } else if (std::optional<Cell> cell = parseCell(command.text)) {
        command.kind = Command::Kind::Fire;
        command.cell = *cell;
    } else {
        command.kind = Command::Kind::Invalid;
    }
    return command;
}
