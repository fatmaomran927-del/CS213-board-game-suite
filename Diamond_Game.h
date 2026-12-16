#pragma once
#include "BoardGame_Framework.h"
#include "smart_ai.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
private:
    char blank_symbol;
    char blocked_symbol;

    bool is_diamond_cell(int r, int c) const;
    bool has_line_of_length(char sym, int length, int dir_id) const;
    bool has_winning_lines(char sym) const;

public:
    explicit DiamondBoard(char blank = ' ', char blocked = '#');

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_diamond_game();
