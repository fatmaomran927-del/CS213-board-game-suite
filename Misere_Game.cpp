#include "Misere_Game.h"
#include <iostream>
#include <limits>

MisereBoard::MisereBoard(char blank)
    : bgf::Board<char>(3, 3, blank), blank_symbol(blank) {}

bool MisereBoard::has_three_in_a_row(char sym) const {
    for (int r = 0; r < 3; ++r) {
        if (board[r][0] == sym && board[r][1] == sym && board[r][2] == sym) {
            return true;
        }
    }

    for (int c = 0; c < 3; ++c) {
        if (board[0][c] == sym && board[1][c] == sym && board[2][c] == sym) {
            return true;
        }
    }

    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym) {
        return true;
    }

    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) {
        return true;
    }

    return false;
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(r, c)) {
        return false;
    }

    if (board[r][c] != blank_symbol) {
        return false;
    }

    if (sym == blank_symbol) {
        return false;
    }

    board[r][c] = sym;
    ++n_moves;
    return true;
}

bool MisereBoard::is_win(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return has_three_in_a_row(opp);
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    return !has_three_in_a_row('X') && !has_three_in_a_row('O');
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();

    if (!in_bounds(r, c) || board[r][c] == blank_symbol) {
        return false;
    }

    board[r][c] = blank_symbol;
    if (n_moves > 0) {
        --n_moves;
    }
    return true;
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[r][c] == blank_symbol) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

MisereConsoleUI::MisereConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    std::string name1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType type1 = prompt_player_type("Player 1 (X)");

    std::string name2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType type2 = prompt_player_type("Player 2 (O)");

    std::shared_ptr<bgf::Player<char>> p1;
    std::shared_ptr<bgf::Player<char>> p2;

    if (type1 == bgf::PlayerType::RANDOM) {
        p1 = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    } else {
        p1 = std::make_shared<bgf::Player<char>>(name1, 'X', type1);
    }

    if (type2 == bgf::PlayerType::RANDOM) {
        p2 = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>(name2, 'O', type2);
    }

    return {p1, p2};
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = 0;
    int c = 0;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row (0-2) and col (0-2): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}