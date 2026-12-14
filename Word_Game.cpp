#include"BoardGame_Framework.h"
#include "Word_Game.h"
#include "smart_ai.h"
#include <fstream>
#include <vector>


// ===================== Word Board =================

WordBoard::WordBoard() : bgf::Board<char>(3, 3, BLANK) {}

const std::unordered_set<std::string>& WordBoard::dictionary()
{
	static const std::unordered_set<std::string> words = []
	{
		std::unordered_set<std::string> result;
		std::ifstream my_file("dic.txt");
		if (my_file.is_open())
		{
			std::string line;

			while (std::getline(my_file, line))
			{
				std::string word;

				for (char ch : line)
				{
					if (std::isalpha(static_cast<unsigned char>(ch)))
					{
						word += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
					}
				}

				if (word.size() == 3)
					result.insert(word);
			}
		}

		return result;

	}();

	return words;


}

bool WordBoard::is_valid_word(const std::string& word)
{
	return dictionary().count(word) > 0;
}

bool WordBoard::update_board(const bgf::Move<char>& move)
{
	int x = move.get_x();
	int y = move.get_y();

	if (!in_bounds(x, y) || board[x][y] != BLANK)
		return false;

	board[x][y] = static_cast<char>(std::toupper(move.get_symbol()));

	++n_moves;

	return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move)
{
	int x = move.get_x();
	int y = move.get_y();

	if (!in_bounds(x, y) || board[x][y] == BLANK)
		return false;

	board[x][y] = BLANK;

	--n_moves;

	return true;
}

bool WordBoard::has_word() const
{
	static const int lines[8][3][2] =
	{
		{ { 0, 0 },{ 0,1 },{ 0,2 } },{ { 1,0 },{ 1,1 },{ 1,2 } },{ { 2,0 },{ 2,1 },{ 2,2 } },
		{ { 0, 0 },{ 1, 0 },{ 2, 0 } },{ { 0, 1 },{ 1, 1 },{ 2, 1 } },{ { 0, 2 },{ 1, 2 },{ 2,2 } },
		{ { 0,0 },{ 1,1 },{ 2,2 } },{ { 0, 2 },{ 1,1 },{ 2, 0 } }
	};

	const auto& dict = dictionary();

	for (const auto& line : lines)
	{
		char a = board[line[0][0]][line[0][1]];
		char b = board[line[1][0]][line[1][1]];
		char c = board[line[2][0]][line[2][1]];

		if (a == BLANK || b == BLANK || c == BLANK)
			continue;

		std::string forward{ a,b,c };

		if (dict.count(forward))
			return true;
		if (ALLOW_REVERESE)
		{
			std::string backward{ c,b,a };
			if (dict.count(backward))
				return true;
		}
	}

	return false;
}

bool WordBoard::is_win(const bgf::Player<char>&) const
{
	return has_word();
}

bool WordBoard::is_draw(const bgf::Player<char>&) const
{
	return n_moves == 9 && !has_word();
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const
{
	return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const
{
	std::vector<bgf::Move<char>> moves;

	moves.reserve((9 - n_moves) * 26);

	for (int i = 0; i < rows; i++)
	{
		for (int j = 0; j < columns; j++)
		{
			if (board[i][j] != BLANK)
			{
				continue;
			}

			for (char letter = 'A'; letter <= 'Z'; ++letter)
			{
				moves.emplace_back(i, j, letter);
			}
		}
	}

	return moves;
}

// ========== SMART AI PART ===============
std::shared_ptr<bgf::Player<char>> make_word_smart_player(const std::string& name, char symbol)
{
	auto ai = std::make_shared<smart_ai<char>>(name, symbol, symbol == 'X' ? 'O' : 'X', 2);

	ai->set_depth_policy([](const bgf::Board<char>& board)
		{
			const int empty_cells = 9 - board.get_n_moves();
			return empty_cells <= 3 ? empty_cells : 2;
		});

	return ai;
}


WordConsoleUI::WordConsoleUI() : bgf::ConsoleUI<char>(3){}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players()
{
	auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
		{
			std::string name = prompt_player_name(label);
			bgf::PlayerType type = prompt_player_type(label);

			switch (type)
			{
			case bgf::PlayerType::RANDOM:
				return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
				break;

			case bgf::PlayerType::AI:
				return make_word_smart_player(name, symbol);
				break;

			case bgf::PlayerType::HUMAN:

			default:
				return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
			}
		};

	return { create_player("Player 1", 'X'), create_player("Player 2", 'O') };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player)
{
	int x, y;
	char letter;
	std::cout << '\n' << player.get_name() << " (" << player.get_symbol() << "), enter row and column(0, 2) and a letter(A-Z): ";
	while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 || !std::isalpha(letter))
	{
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "invalid input. please enter two numbers between 0, 2 then a letter: ";
	}

	return bgf::Move<char>(x, y, static_cast<char>(std::toupper(static_cast<unsigned char>(letter))));
}

void play_word_game()
{
	if (WordBoard::dictionary().empty())
	{
		std::cout << "cannot loadd dic.txt.\n"
			<< "put dic.txt in the current folder then run again.\n";
		return;
	}

	std::cout << "\n === Word Tic-Tac-Toe ===\n"
		<< "place any letter in an empty cell. the first player to form a valid\n"
		<< "3-letter word in a row, column, or diagonal wins.\n";

	auto ui = std::make_shared<WordConsoleUI>();
	auto board = std::make_shared<WordBoard>();
	auto players = ui->setup_players();

	bgf::GameEngine<char> game(board, players, ui);

	game.run();
}