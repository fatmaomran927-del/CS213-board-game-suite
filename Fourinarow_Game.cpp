#include "FourInARow_Game.h"
#include <iostream>

using namespace std;

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(ROWS, COLS, ' ') {}

int FourInARowBoard::landing_row(int col) const {
    for (int r = ROWS - 1; r >= 0; r--) {
        if (board[r][col] == ' ')
            return r;
    }
    return -1;
}


bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(0, col))
        return false;

    if (sym != 'X' && sym != 'O')
        return false;

    int row = landing_row(col);
    if (row < 0)
        return false;   

    board[row][col] = sym;
    n_moves++;

    return true;
}

bool FourInARowBoard::has_four(char s) const {
   
    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (board[r][c] != s)
                continue;

            for (int d = 0; d < 4; d++) {
                int count = 1;
                for (int k = 1; k < 4; k++) {
                    int nr = r + dr[d] * k;
                    int nc = c + dc[d] * k;
                    if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS)
                        break;
                    if (board[nr][nc] != s)
                        break;
                    count++;
                }
                if (count == 4)
                    return true;
            }
        }
    }

    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == ROWS * COLS && !is_win(player));
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();

    if (!in_bounds(0, col))
        return false;

    for (int r = 0; r < ROWS; r++) {
        if (board[r][col] != ' ') {
            board[r][col] = ' ';
            n_moves--;
            return true;
        }
    }

    return false;   
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int c = 0; c < COLS; c++) {
        if (board[0][c] == ' ') {
            moves.push_back(bgf::Move<char>(0, c, symbol));
        }
    }

    return moves;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourInARowConsoleUI::setup_players() {
    string n1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType t1 = prompt_player_type("Player 1");

    string n2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType t2 = prompt_player_type("Player 2");

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    players[0] = (t1 == bgf::PlayerType::RANDOM)
        ? make_shared<bgf::RandomPlayer<char>>(n1, 'X')
        : make_shared<bgf::Player<char>>(
            n1, 'X', bgf::PlayerType::HUMAN
        );

    players[1] = (t2 == bgf::PlayerType::RANDOM)
        ? make_shared<bgf::RandomPlayer<char>>(n2, 'O')
        : make_shared<bgf::Player<char>>(
            n2, 'O', bgf::PlayerType::HUMAN
        );

    return players;
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int col;

    cout << player.get_name() << ", enter column (0-6): ";

    if (!(cin >> col)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return std::nullopt;   
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}
