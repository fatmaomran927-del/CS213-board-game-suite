#ifndef FOUR_IN_A_ROW_GAME_H
#define FOUR_IN_A_ROW_GAME_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr int ROWS = 6;
    static constexpr int COLS = 7;

    int landing_row(int col) const;

    bool has_four(char symbol) const;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;

    bool is_draw(const bgf::Player<char>& player) const override;

    bool undo_move(const bgf::Move<char>& move) override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

   
    static int evaluate(const bgf::Board<char>& board, char symbol);
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_four_in_a_row_game();

#endif
