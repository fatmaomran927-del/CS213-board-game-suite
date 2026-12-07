#include "Game11_Infinity.h"
#include <iostream>


Infinity_Board::Infinity_Board() : Board<char>(3, 3) {
    for (auto& row : board)
        for (auto& cell : row) cell = ' ';
}

bool Infinity_Board::update_board(Move<char>* move) {
    int x = move->get_x(), y = move->get_y();
    char sym = move->get_symbol();

    if (x < 0 || x >= 3 || y < 0 || y >= 3 || board[x][y] != ' ')
        return false;

    board[x][y] = sym;
    n_moves++;
    moveHistory[sym].push({ x, y });

    
    if (moveHistory[sym].size() > 3) {
        auto old = moveHistory[sym].front();
        board[old.first][old.second] = ' ';
        moveHistory[sym].pop();
    }
    return true;
}

bool Infinity_Board::is_win(Player<char>* player) {
    char s = player->get_symbol();

    for (int i = 0; i < 3; i++) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
    return false;
}

bool Infinity_Board::is_lose(Player<char>*) { return false; }
bool Infinity_Board::is_draw(Player<char>*) { return false; }  
bool Infinity_Board::game_is_over(Player<char>* player) { return is_win(player); }


Infinity_UI::Infinity_UI() : UI<char>("Infinity Tic-Tac-Toe", 3) {}

Move<char>* Infinity_UI::get_move(Player<char>* player) {
    int x, y;
    std::cout << player->get_name() << ", enter row and column (0-2): ";
    std::cin >> x >> y;
    return new Move<char>(x, y, player->get_symbol());
}


void runInfinityGame() {
    Infinity_Board* board = new Infinity_Board();
    Infinity_UI* ui = new Infinity_UI();

    Player<char>** players = ui->setup_players();
    GameManager<char> game(board, players, ui);
    game.run();

    delete board;
    delete ui;
    delete players[0];
    delete players[1];
    delete[] players;
}
