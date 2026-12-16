#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Numerical_Game.h"
#include "Game11_Infinity.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "FiveByFiveGame.h"
#include "Fourinarow_Game.h"
#include "Memory_Game.h"
#include "SUS_Game.h"
#include "Word_Game.h"
#include <iostream>
#include <limits>
#include <memory>

// Classic X-O (symbols are characters)
void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Numerical Tic-Tac-Toe (symbols are integers)
void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

// Infinity Tic-Tac-Toe
void play_infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Generic launcher for games that have no play_ function
template <typename BoardT, typename UIT>
void play_game() {
    auto ui = std::make_shared<UIT>();
    auto board = std::make_shared<BoardT>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Numerical Tic-Tac-Toe\n"
            << "3. Infinity Tic-Tac-Toe\n"
            << "4. Misere Tic-Tac-Toe\n"
            << "5. Diamond Tic-Tac-Toe\n"
            << "6. 4x4 Tic-Tac-Toe\n"
            << "7. Pyramid Tic-Tac-Toe\n"
            << "8. 5x5 Tic-Tac-Toe\n"
            << "9. Four-in-a-Row\n"
            << "10. Memory Tic-Tac-Toe\n"
            << "11. SUS\n"
            << "12. Word Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            // Non-numeric input: reset cin and show the menu again
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_numerical();
            break;
        case 3:
            play_infinity();
            break;
        case 4:
            play_game<MisereBoard, MisereConsoleUI>();
            break;
        case 5:
            play_game<DiamondBoard, DiamondConsoleUI>();
            break;
        case 6:
            play_game<FourByFourBoard, FourByFourConsoleUI>();
            break;
        case 7:
            play_game<PyramidBoard, PyramidConsoleUI>();
            break;
        case 8:
            play_five_by_five();
            break;
        case 9:
            play_four_in_a_row_game();
            break;
        case 10:
            play_memory_game();
            break;
        case 11:
            play_sus_game();
            break;
        case 12:
            play_word_game();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}