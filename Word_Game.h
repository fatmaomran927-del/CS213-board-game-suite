#pragma once
#include "BoardGame_Framework.h"
#include <unordered_set>
#include <array>
#include <memory>
class WordBoard : public bgf::Board<char>
{
	static constexpr char BLANK = ' ';

	static constexpr bool ALLOW_REVERESE = true;
public:
	WordBoard();

	bool update_board(const bgf::Move<char>& Move) override;
	bool undo_move(const bgf::Move<char>& Move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;

	std::unique_ptr<bgf::Board<char>> clone() const override;

	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

	bool has_word() const;

	static const std::unordered_set<std::string>& dictionary();

	static bool is_valid_word(const std::string& word);

};

std::shared_ptr<bgf::Player<char>> make_word_smart_player(const std::string& name, char symbol);

class WordConsoleUI : public bgf::ConsoleUI<char>
{
public:
	WordConsoleUI();

	std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

	std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_word_game();