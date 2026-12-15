#include "BoardGame_Framework.h"
#include "FourInARow_Game.h"
#include "smart_ai.h"
#include <iostream>
#include <limits>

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
        return false;   l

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
    const int order[COLS] = { 3, 2, 4, 1, 5, 0, 6 };

    for (int c : order) {
        if (board[0][c] == ' ') {
            moves.push_back(bgf::Move<char>(0, c, symbol));
        }
    }

    return moves;
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

int FourInARowBoard::evaluate(const bgf::Board<char>& board, char symbol) {
    const FourInARowBoard* b = dynamic_cast<const FourInARowBoard*>(&board);
    if (!b)
        return 0;

    char opp = (symbol == 'X') ? 'O' : 'X';
    int score = 0;

    for (int r = 0; r < ROWS; r++) {
        if (b->board[r][COLS / 2] == symbol) score += 3;
        else if (b->board[r][COLS / 2] == opp) score -= 3;
    }

    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            for (int d = 0; d < 4; d++) {
                int er = r + dr[d] * 3;
                int ec = c + dc[d] * 3;
                if (er < 0 || er >= ROWS || ec < 0 || ec >= COLS)
                    continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 4; k++) {
                    char cell = b->board[r + dr[d] * k][c + dc[d] * k];
                    if (cell == symbol) mine++;
                    else if (cell == opp) theirs++;
                }

                if (theirs == 0) {
                    if (mine == 3) score += 5;
                    else if (mine == 2) score += 2;
                }
                if (mine == 0) {
                    if (theirs == 3) score -= 6;
                    else if (theirs == 2) score -= 2;
                }
            }
        }
    }

    return score;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
        {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);
            char opponent = (symbol == 'X') ? 'O' : 'X';

            switch (type)
            {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

            case bgf::PlayerType::AI:
                // depth 7: the board is large (6x7) so the AI looks 7 moves ahead (about 0.2 s per move); raise it to make the AI stronger
                return std::make_shared<smart_ai<char>>(name, symbol, opponent, 7, &FourInARowBoard::evaluate);

            case bgf::PlayerType::HUMAN:

            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            }
        };

    return { create_player("Player 1 (X)", 'X'), create_player("Player 2 (O)", 'O') };
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int col;

    std::cout << '\n' << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0-6): ";
    while (!(std::cin >> col) || col < 0 || col > 6)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "invalid input. please enter a number between 0 and 6: ";
    }

    return bgf::Move<char>(0, col, player.get_symbol());
}

void play_four_in_a_row_game()
{
    std::cout << "\n=== four-in-a-row ===\n"
        << "Choose a column (0-6) and your piece drops to the lowest empty square.\n"
        << "The first player to connect four pieces horizontally, vertically or diagonally wins\n";

    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);

    game.run();
}
