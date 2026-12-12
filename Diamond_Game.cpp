#include "Diamond_Game.h"
#include <cstdlib>
#include <iostream>
#include <limits>

DiamondBoard::DiamondBoard(char blank, char blocked)
    : bgf::Board<char>(5, 5, blank), blank_symbol(blank), blocked_symbol(blocked) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (!is_diamond_cell(r, c)) {
                board[r][c] = blocked_symbol;
            }
        }
    }
}

bool DiamondBoard::is_diamond_cell(int r, int c) const {
    if (!in_bounds(r, c)) {
        return false;
    }
    return (std::abs(r - 2) + std::abs(c - 2)) <= 2;
}

bool DiamondBoard::has_line_of_length(char sym, int length, int dir_id) const {
    int dr = 0;
    int dc = 0;

    if (dir_id == 0) {
        dr = 0;
        dc = 1;
    } else if (dir_id == 1) {
        dr = 1;
        dc = 0;
    } else if (dir_id == 2) {
        dr = 1;
        dc = 1;
    } else if (dir_id == 3) {
        dr = 1;
        dc = -1;
    } else {
        return false;
    }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            int end_r = r + dr * (length - 1);
            int end_c = c + dc * (length - 1);

            if (!is_diamond_cell(r, c) || !is_diamond_cell(end_r, end_c)) {
                continue;
            }

            bool ok = true;
            for (int step = 0; step < length; ++step) {
                int nr = r + dr * step;
                int nc = c + dc * step;
                if (!is_diamond_cell(nr, nc) || board[nr][nc] != sym) {
                    ok = false;
                    break;
                }
            }

            if (ok) {
                return true;
            }
        }
    }

    return false;
}

bool DiamondBoard::has_winning_lines(char sym) const {
    for (int d3 = 0; d3 < 4; ++d3) {
        if (!has_line_of_length(sym, 3, d3)) {
            continue;
        }
        for (int d4 = 0; d4 < 4; ++d4) {
            if (d3 == d4) {
                continue;
            }
            if (has_line_of_length(sym, 4, d4)) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!is_diamond_cell(r, c)) {
        return false;
    }

    if (board[r][c] != blank_symbol) {
        return false;
    }

    if (sym == blank_symbol || sym == blocked_symbol) {
        return false;
    }

    board[r][c] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    return has_winning_lines(player.get_symbol());
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < 13) {
        return false;
    }
    return !has_winning_lines('X') && !has_winning_lines('O');
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();

    if (!is_diamond_cell(r, c) || board[r][c] == blank_symbol) {
        return false;
    }

    board[r][c] = blank_symbol;
    if (n_moves > 0) {
        --n_moves;
    }
    return true;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_diamond_cell(r, c) && board[r][c] == blank_symbol) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(5) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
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

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r = 0;
    int c = 0;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row (0-4) and col (0-4): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}