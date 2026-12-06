#include "Numerical_Game.h"
#include <iostream>

using namespace std;

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, 0) {
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != 0)
        return false;

    if (num < 1 || num > 9 || used[num])
        return false;

    bool odd_turn = (n_moves % 2 == 0);

    if (odd_turn && num % 2 == 0)
        return false;

    if (!odd_turn && num % 2 != 0)
        return false;

    board[x][y] = num;
    used[num] = true;
    n_moves++;

    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] != 0 &&
            board[i][1] != 0 &&
            board[i][2] != 0 &&
            board[i][0] + board[i][1] + board[i][2] == 15) {
            return true;
        }

        if (board[0][i] != 0 &&
            board[1][i] != 0 &&
            board[2][i] != 0 &&
            board[0][i] + board[1][i] + board[2][i] == 15) {
            return true;
        }
    }

    if (board[0][0] != 0 &&
        board[1][1] != 0 &&
        board[2][2] != 0 &&
        board[0][0] + board[1][1] + board[2][2] == 15) {
        return true;
    }

    if (board[0][2] != 0 &&
        board[1][1] != 0 &&
        board[2][0] != 0 &&
        board[0][2] + board[1][1] + board[2][0] == 15) {
        return true;
    }

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return (n_moves == 9 && !is_win(player));
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == 0)
        return false;

    int num = board[x][y];

    if (num < 1 || num > 9)
        return false;

    board[x][y] = 0;
    used[num] = false;
    n_moves--;

    return true;
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;

    bool is_odd_turn = (n_moves % 2 == 0);

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == 0) {
                for (int num = 1; num <= 9; num++) {
                    if (!used[num] &&
                        ((is_odd_turn && num % 2 == 1) ||
                         (!is_odd_turn && num % 2 == 0))) {
                        moves.push_back(
                            bgf::Move<int>(i, j, num)
                        );
                    }
                }
            }
        }
    }

    return moves;
}

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::optional<std::array<std::unique_ptr<bgf::Player<int>>, 2>>
NumericalConsoleUI::setup_players() {
    string n1 = prompt_player_name("Player 1 (Odd: 1,3,5,7,9)");
    bgf::PlayerType t1 = prompt_player_type("Player 1");

    string n2 = prompt_player_name("Player 2 (Even: 2,4,6,8)");
    bgf::PlayerType t2 = prompt_player_type("Player 2");

    std::array<std::unique_ptr<bgf::Player<int>>, 2> players;

    players[0] = (t1 == bgf::PlayerType::RANDOM)
        ? make_unique<bgf::RandomPlayer<int>>(n1, 1)
        : make_unique<bgf::Player<int>>(
            n1, 1, bgf::PlayerType::HUMAN
        );

    players[1] = (t2 == bgf::PlayerType::RANDOM)
        ? make_unique<bgf::RandomPlayer<int>>(n2, 2)
        : make_unique<bgf::Player<int>>(
            n2, 2, bgf::PlayerType::HUMAN
        );

    return players;
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(
    const bgf::Player<int>& player) {
    int x, y, num;

    cout << player.get_name()
         << ", enter row (0-2), col (0-2), and number: ";

    cin >> x >> y >> num;

    return bgf::Move<int>(x, y, num);
}