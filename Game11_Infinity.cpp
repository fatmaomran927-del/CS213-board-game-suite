#include "Game11_Infinity.h"
#include <iostream>

using namespace std;

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, ' ') {}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ')
        return false;

    if (sym != 'X' && sym != 'O')
        return false;

    board[x][y] = sym;
    n_moves++;
    history[sym].push_back({ x, y });

    Record rec{ x, y, sym, false, 0, 0 };

    if (history[sym].size() > 3) {
        auto old = history[sym].front();
        history[sym].pop_front();
        board[old.first][old.second] = ' ';
        rec.removed = true;
        rec.rx = old.first;
        rec.ry = old.second;
    }

    records.push_back(rec);
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; i++) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s)
            return true;

        if (board[0][i] == s && board[1][i] == s && board[2][i] == s)
            return true;
    }

    if (board[0][0] == s && board[1][1] == s && board[2][2] == s)
        return true;

    if (board[0][2] == s && board[1][1] == s && board[2][0] == s)
        return true;

    return false;
}

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;    
}

bool InfinityBoard::undo_move(const bgf::Move<char>&) {
    if (records.empty())
        return false;

    Record rec = records.back();
    records.pop_back();

    board[rec.x][rec.y] = ' ';
    history[rec.symbol].pop_back();
    n_moves--;

    if (rec.removed) {
        board[rec.rx][rec.ry] = rec.symbol;
        history[rec.symbol].push_front({ rec.rx, rec.ry });
    }

    return true;
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }

    return moves;
}

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
InfinityConsoleUI::setup_players() {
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

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int x, y;

    cout << player.get_name()
        << ", enter row (0-2) and col (0-2): ";

    cin >> x >> y;

    return bgf::Move<char>(x, y, player.get_symbol());
}
