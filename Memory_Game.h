#pragma once
#include "BoardGame_Framework.h"
#include <memory>
#include <vector>
#include <array>

class MemoryBoard : public bgf::Board<char>
{
	static constexpr char BLANK = ' ';

	static constexpr char HIDDEN = '*';
public:

	MemoryBoard();

	bool update_board(const bgf::Move<char>& move) override;
	bool undo_move(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;

	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

	std::vector<std::vector<char>> get_display_matrix() const override;
};

class MemoryConsole_UI : public bgf::ConsoleUI<char>
{
public:
	MemoryConsole_UI();

	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_memory_game();