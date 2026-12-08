#ifndef GAME11_INFINITY_H
#define GAME11_INFINITY_H

#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
private:
   
    std::map<char, std::deque<std::pair<int, int>>> history;

    
    struct Record {
        int x, y;
        char symbol;
        bool removed;
        int rx, ry;
    };
    std::vector<Record> records;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;

    bool is_draw(const bgf::Player<char>& player) const override;

    bool undo_move(const bgf::Move<char>& move) override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif
