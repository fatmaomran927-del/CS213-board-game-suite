#include "SUS_Game.h"
#include <iostream>

using namespace std;

static const int LINES[8][3][2] = {
    {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
    {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
    {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
};

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, ' ') {}

 
int SUSBoard::player_index(const bgf::Player<char>& player) {
    return (player.get_symbol() == 'U') ? 1 : 0;
}

int SUSBoard::count_sus_at(int x, int y) const {
    int count = 0;
    for (const auto& line : LINES) {
        bool contains = false;
        for (const auto& cell : line)
            if (cell[0] == x && cell[1] == y) contains = true;
        if (!contains) continue;

        if (board[line[0][0]][line[0][1]] == 'S' &&
            board[line[1][0]][line[1][1]] == 'U' &&
            board[line[2][0]][line[2][1]] == 'S') {
            count++;
        }
    }
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ')
        return false;

    int player = n_moves % 2;
    char expected = (player == 0) ? 'S' : 'U';

    if (sym != expected)
        return false;

    board[x][y] = sym;
    n_moves++;

    int gained = count_sus_at(x, y);
    scores[player] += gained;
    records.push_back({ x, y, player, gained });

    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9)
        return false;

    int me = player_index(player);
    return scores[me] > scores[1 - me];
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && scores[0] == scores[1];
}

bool SUSBoard::undo_move(const bgf::Move<char>&) {
    if (records.empty())
        return false;

    Record rec = records.back();
    records.pop_back();

    board[rec.x][rec.y] = ' ';
    scores[rec.player] -= rec.gained;
    n_moves--;

    return true;
}
 
std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char) const {
    vector<bgf::Move<char>> moves;
    char letter = (n_moves % 2 == 0) ? 'S' : 'U';

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, letter));
            }
        }
    }

    return moves;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {
    string n1 = prompt_player_name("Player 1 (S)");
    bgf::PlayerType t1 = prompt_player_type("Player 1");

    string n2 = prompt_player_name("Player 2 (U)");
    bgf::PlayerType t2 = prompt_player_type("Player 2");

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    players[0] = (t1 == bgf::PlayerType::RANDOM)
        ? make_shared<bgf::RandomPlayer<char>>(n1, 'S')
        : make_shared<bgf::Player<char>>(
            n1, 'S', bgf::PlayerType::HUMAN
        );

    players[1] = (t2 == bgf::PlayerType::RANDOM)
        ? make_shared<bgf::RandomPlayer<char>>(n2, 'U')
        : make_shared<bgf::Player<char>>(
            n2, 'U', bgf::PlayerType::HUMAN
        );

    return players;
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int x, y;

    cout << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0-2) and col (0-2): ";

    if (!(cin >> x >> y)) {
        cin.clear();
        cin.ignore(10000, '\n');
        return std::nullopt; 
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
