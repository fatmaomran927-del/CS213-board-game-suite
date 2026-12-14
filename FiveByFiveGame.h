#pragma once

#include "BoardGame_Framework.h"
#include <memory>

class FiveByFiveBoard : public bgf::Board<char>
{
public:
	static constexpr char BLANK = ' ';
	static constexpr int SIZE = 5;
	static constexpr int MAX_MOVES = 24;

	FiveByFiveBoard(); 

	bool update_board(const bgf::Move<char>& move) override;

	bool undo_move(const bgf::Move<char>& move) override;

	bool is_win(const bgf::Player<char>& player) const override;

	bool is_lose(const bgf::Player<char>& player) const override;

	bool is_draw(const bgf::Player<char>& player) const override;

	std::unique_ptr<bgf::Board<char>> clone() const override;

	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

	static int count_sequences(const std::vector<std::vector<char>>& grid, char symbol);

	static char opponent_of(char symbol);

};

int five_by_five_evaluation(const bgf::Board<char>& board, char me);

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char>
{
public:
	FiveByFiveConsoleUI();

	void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
	
	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_five_by_five();