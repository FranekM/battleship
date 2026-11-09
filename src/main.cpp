#include <iostream>
#include <cstdlib>
#include <sstream>
#include <fstream>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>

#include "render/BasicASCII.h"
#include "game/Group.h"
#include "game/Board.h"
#include "game/Ship.h"

using namespace std;


void readConfig(string filename, vector<Ship *> &air, vector<Ship *> &sea, vector<Ship *> &und);
void writeConfig(string filename, vector<Ship *> &air, vector<Ship *> &sea, vector<Ship *> &und);
void verifyGroup(Group *group);

bool coords(string sx, string sy, int &x, int &y);

void input(string prompt, string &data);
void errorScreen(string info);
void redrawAll();


BasicASCII *basics;
Group *player1, *player2;


int main() {
    basics = new BasicASCII();

    vector<Ship *> player1_air_ships = {};
    vector<Ship *> player1_sea_ships = {};
    vector<Ship *> player1_und_ships = {};
    readConfig("player1.txt", player1_air_ships, player1_sea_ships, player1_und_ships);
    map<string, Board*> player1_boards = {
            {"AIR", new Board("AIR", 5, 25, 10, 10, player1_air_ships)},
            {"SEA", new Board("SEA", 32, 25, 10, 10, player1_sea_ships)},
            {"UNDER", new Board("UNDER", 59, 25, 10, 10, player1_und_ships)}
    };
    player1 = new Group("PLAYER", 1, 20, player1_boards);

    vector<Ship *> player2_air_ships = {};
    vector<Ship *> player2_sea_ships = {};
    vector<Ship *> player2_und_ships = {};
    readConfig("player2.txt", player2_air_ships, player2_sea_ships, player2_und_ships);
    map<string, Board*> player2_boards = {
            {"AIR", new Board("AIR", 5, 5, 10, 10, player2_air_ships)},
            {"SEA", new Board("SEA", 32, 5, 10, 10, player2_sea_ships)},
            {"UNDER", new Board("UNDER", 59, 5, 10, 10, player2_und_ships)}
    };
    player2 = new Group("OPPONENT", 1, 1, player2_boards);

    try {
        verifyGroup(player1);
        verifyGroup(player2);
    } catch (string info) {
        errorScreen(info);
    }

    string cmd;
    do {
        redrawAll();
        basics->drawText(1, 45, "cmd: ");
        cin >> cmd;

        if (cmd == "out") {
            string filename1, filename2;
            input("filename for player 1: ", filename1);
            input("filename for player 2: ", filename2);

            writeConfig(filename1, player1_air_ships, player1_sea_ships, player1_und_ships);
            writeConfig(filename2, player2_air_ships, player2_sea_ships, player2_und_ships);
        }

        if (cmd == "err") {
            string info;
            basics->drawText(1, 45, "error info: ");
            cin.ignore();
            getline(cin, info);
            errorScreen(info);
        }

        if (cmd == "fire") {
            string board, sx, sy;
            input("board: ", board);
            input("y: ", sy);
            input("x: ", sx);

            string ok;
            int x, y;
            transform(board.begin(), board.end(), board.begin(), ::toupper);
            map<string, Board *> boards = player2->getBoards();
            auto target = boards.find(board);

            ostringstream oss;
            if (target == boards.end()) {
                oss << "unknown board: " << board << " (use AIR, SEA or UNDER)";
            } else if (!coords(sx, sy, x, y)
                       || x > target->second->getCols() || y > target->second->getRows()) {
                oss << "invalid coordinates: " << sy << " " << sx;
            } else {
                int res = target->second->fire(x, y);
                redrawAll();
                oss << (res == HIT ? "HIT: " : "MISSED: ") << sy << " " << x;
            }
            basics->drawText(1, 44, oss.str());
            do {
                basics->moveTo(1, 45);
                basics->drawText(1, 45, "q = OK: ");
                cin >> ok;
            } while (ok != "q");

        }

    } while (cmd != "q");

    basics-> clear();

    return 0;
}

void readConfig(string filename, vector<Ship *> &air, vector<Ship *> &sea, vector<Ship *> &und) {
    ifstream ifs(filename);

    int level = 3;
    string line;

    if (ifs.is_open()) {
        while (getline(ifs, line)) {
            if (line.rfind("AIR:", 0) == 0) {
                level = 3;
            } else if (line.rfind("SEA:", 0) == 0) {
                level = 2;
            } else if (line.rfind("UNDER:", 0) == 0) {
                level = 1;
            } else {
                istringstream iss(line);
                Ship *ship = new Ship();
                iss >> ship;
                switch(level) {
                    case 3: air.push_back(ship); break;
                    case 2: sea.push_back(ship); break;
                    case 1: und.push_back(ship); break;
                }
            }
        }
        ifs.close();
    }
}

void writeConfig(string filename, vector<Ship *> &air, vector<Ship *> &sea, vector<Ship *> &und) {
    ofstream ofs(filename);

    if (ofs.is_open()) {
        ofs << "AIR:" << endl;
        for (Ship *&ship : air)
            ofs << ship;
        ofs << "SEA:" << endl;
        for (Ship *&ship : sea)
            ofs << ship;
        ofs << "UNDER:" << endl;
        for (Ship *&ship : und)
            ofs << ship;

        ofs.close();
    }
}

// Row letter (A, B, ...) -> y, column number -> x, both 1-based.
// Returns false if either part is malformed; the caller checks the upper bounds.
bool coords(string sx, string sy, int &x, int &y) {
    if (sy.size() != 1 || !isalpha(static_cast<unsigned char>(sy[0])))
        return false;
    y = toupper(static_cast<unsigned char>(sy[0])) - 'A' + 1;

    istringstream iss(sx);
    char extra;
    if (!(iss >> x) || iss >> extra)
        return false;
    return x >= 1;
}

void verifyGroup(Group *group) {
    for (auto &p : group->getBoards()) {
        Board *board = p.second;
        board->draw(basics);
        for (Ship *&ship : board->getShips()) {
            if (ship->getSize() > board->getCols() || ship->getSize() > board->getRows()) {
                ostringstream oss;
                oss << "ship " << ship->getName() << " too large";
                throw (oss.str());
            }
            if (ship->getX() > board->getCols() || ship->getY() > board->getRows()) {
                ostringstream oss;
                oss << "ship " << ship->getName() << " starts beyond board";
                throw (oss.str());
            }
            if (ship->getX() <= 0 || ship->getY() <= 0) {
                ostringstream oss;
                oss << "ship " << ship->getName() << " starts beyond board";
                throw (oss.str());
            }
            if (ship->getDir() == HOR && ship->getX() + ship->getSize() - 1 > board->getCols()) {
                ostringstream oss;
                oss << "ship " << ship->getName() << " ends beyond board";
                throw (oss.str());
            }
            if (ship->getDir() == VER && ship->getY() + ship->getSize() - 1 > board->getRows()) {
                ostringstream oss;
                oss << "ship " << ship->getName() << " ends beyond board";
                throw (oss.str());
            }
        }
    }
}

void input(string prompt, string &data) {
    redrawAll();
    basics->drawText(1, 45, prompt);
    cin >> data;
}

void errorScreen(string info) {
    basics->clear();
    basics->setFgColor(FG_RED);

    int len = info.size();

    basics->drawTitledBox(4, 2, len + 10, 5, "ERROR");
    basics->drawText(4 + ((len+10) / 2) - (len/2), 5, info);
    basics->drawText(len + 3, 7, "exit with q");

    string cmd;
    do {
        basics->moveTo(1, 10);
        cin >> cmd;
    } while (cmd != "q");
    exit(EXIT_FAILURE);
}

void redrawAll() {
    basics->clear();

    player1->draw(basics);
    for (auto &p : player1->getBoards()) {
        Board *board = p.second;
        board->draw(basics);
        for (Ship *&ship : board->getShips()) {
            ship->setBoardXY(board->getX(), board->getY());
            ship->draw(basics);
        }
    }

    // Opponent ships stay hidden; only shot markers are shown on their boards.
    player2->draw(basics);
    for (auto &p : player2->getBoards()) {
        p.second->draw(basics);
    }

    basics->drawText(1, 47, "out - save positions");
    basics->drawText(1, 48, "err - show error screen");
    basics->drawText(1, 49, "q - quit the game");

    basics->redraw();
}
