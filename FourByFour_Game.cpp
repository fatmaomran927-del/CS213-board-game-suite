#include "FourByFour_Game.h"
#include <cmath>
#include <iostream>
#include <limits>

namespace {
int four_by_four_evaluate(const bgf::Board<char>& board, char ai_sym) {
    const auto* f_board = dynamic_cast<const FourByFourBoard*>(&board);
    if (!f_board) {
        return 0;
    }

    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    int score = 0;

    auto valid_ai = f_board->get_valid_moves(ai_sym).size();
    auto valid_opp = f_board->get_valid_moves(opp_sym).size();
    score += static_cast<int>(valid_ai) * 10 - static_cast<int>(valid_opp) * 10;

    return score;
}
}

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    board[0][0] = 'O'; board[0][1] = 'X'; board[0][2] = 'O'; board[0][3] = 'X';
    board[3][0] = 'X'; board[3][1] = 'O'; board[3][2] = 'X'; board[3][3] = 'O';
}

bool FourByFourBoard::is_adjacent_orthogonal(int from_x, int from_y, int to_x, int to_y) const {
    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    int dx = std::abs(to_x - from_x);
    int dy = std::abs(to_y - from_y);
    return (dx + dy == 1);
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    if (board[from_x][from_y] != sym) return false;
    if (board[to_x][to_y] != BLANK) return false;
    if (!is_adjacent_orthogonal(from_x, from_y, to_x, to_y)) return false;

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::check_three_in_line(char s) const {
    for (int r = 0; r < 4; ++r) {
        if (board[r][0] == s && board[r][1] == s && board[r][2] == s) return true;
        if (board[r][1] == s && board[r][2] == s && board[r][3] == s) return true;
    }

    for (int c = 0; c < 4; ++c) {
        if (board[0][c] == s && board[1][c] == s && board[2][c] == s) return true;
        if (board[1][c] == s && board[2][c] == s && board[3][c] == s) return true;
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c <= 3; ++c) {
            if (board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s) {
                return true;
            }
        }
    }

    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return check_three_in_line(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    return !is_win(player) && get_valid_moves('X').empty() && get_valid_moves('O').empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];
                    if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                        moves.emplace_back(nr, nc, symbol, r, c);
                    }
                }
            }
        }
    }
    return moves;
}

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        char opp = (symbol == 'X') ? 'O' : 'X';

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<smart_ai<char>>(name, symbol, opp, 5, four_by_four_evaluate);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter FROM (row col) and TO (row col) [4 values, 0-3]: ";

    while (!(std::cin >> from_x >> from_y >> to_x >> to_y) ||
           from_x < 0 || from_x > 3 || from_y < 0 || from_y > 3 ||
           to_x < 0 || to_x > 3 || to_y < 0 || to_y > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter 4 numbers (0-3): from_row from_col to_row to_col: ";
    }

    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}

void play_four_by_four_game() {
    std::cout << "\n=== 4x4 Tic-Tac-Toe ===\n"
              << "4x4 grid: slide a token orthogonally to an adjacent blank cell to align three.\n";

    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
