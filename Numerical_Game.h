#ifndef NUMERICAL_GAME_H
#define NUMERICAL_GAME_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    bool used[10] = {false};

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;

    bool is_win(const bgf::Player<int>& player) const override;

    bool is_draw(const bgf::Player<int>& player) const override;

    bool undo_move(const bgf::Move<int>& move) override;

    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    std::optional<std::array<std::unique_ptr<bgf::Player<int>>, 2>> setup_players() override;

    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};

#endif