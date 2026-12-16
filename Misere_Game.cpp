#include "Misere_Game.h"
#include <iostream>
#include <limits>

namespace {
int misere_evaluate(const bgf::Board<char>& board, char ai_sym) {
    const auto* m_board = dynamic_cast<const MisereBoard*>(&board);
    if (!m_board) {
        return 0;
    }

    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    int score = 0;

    auto valid_ai = m_board->get_valid_moves(ai_sym).size();
    auto valid_opp = m_board->get_valid_moves(opp_sym).size();
    score += static_cast<int>(valid_ai) * 10 - static_cast<int>(valid_opp) * 5;

    return score;
}
}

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

bool MisereBoard::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_lose(player) || is_draw(player);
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
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        char opp = (symbol == 'X') ? 'O' : 'X';

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<smart_ai<char>>(name, symbol, opp, 9, misere_evaluate);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {create_player("Player 1 (X)", 'X'), create_player("Player 2 (O)", 'O')};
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

void play_misere_game() {
    std::cout << "\n=== Misere Tic-Tac-Toe ===\n"
              << "3x3 grid: avoid completing three in a row.\n";

    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
