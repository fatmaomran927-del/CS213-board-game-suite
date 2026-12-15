#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "smart_ai.h"
#include <iostream>
#include <limits>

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

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9)
        return false;

    int me = player_index(player);
    return scores[me] < scores[1 - me];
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

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

int SUSBoard::evaluate(const bgf::Board<char>& board, char symbol) {
    const SUSBoard* b = dynamic_cast<const SUSBoard*>(&board);
    if (!b)
        return 0;

    int me = (symbol == 'U') ? 1 : 0;
    return (b->scores[me] - b->scores[1 - me]) * 10;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
        {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);
            char opponent = (symbol == 'S') ? 'U' : 'S';

            switch (type)
            {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

            case bgf::PlayerType::AI:
              
                return std::make_shared<smart_ai<char>>(name, symbol, opponent, 9, &SUSBoard::evaluate);

            case bgf::PlayerType::HUMAN:

            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            }
        };

    return { create_player("Player 1 (S)", 'S'), create_player("Player 2 (U)", 'U') };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int x, y;

    std::cout << '\n' << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0-2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "invalid input. please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void play_sus_game()
{
    std::cout << "\n=== SUS ===\n"
        << "Player 1 plays S and Player 2 plays U. Each S-U-S sequence you create scores a point.\n"
        << "The game ends when the board is full and the player with the most points wins\n";

    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();
}
