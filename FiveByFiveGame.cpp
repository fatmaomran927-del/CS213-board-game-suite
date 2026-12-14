#include "FiveByFiveGame.h"
#include "smart_ai.h"

// ===================FiveByFiveBoard================

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(SIZE, SIZE, BLANK) {}

char FiveByFiveBoard::opponent_of(char symbol)
{
	return (symbol == 'X') ? 'O' : 'X';
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move)
{
	int x = move.get_x();
	int y = move.get_y();
	char symb = move.get_symbol();

	if (n_moves >= MAX_MOVES)
		return false;
	if (symb == BLANK)
		return false;
	if (!in_bounds(x, y) || board[x][y] != BLANK)
		return false;

	board[x][y] = symb;
	++n_moves;
	return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move)
{
	int x = move.get_x();
	int y = move.get_y();

	if (!in_bounds(x, y) || board[x][y] == BLANK)
		return false;

	board[x][y] = BLANK;
	--n_moves;
	return true;

}

int FiveByFiveBoard::count_sequences(const std::vector<std::vector<char>>& grid, char symbol)
{
	const int rows = static_cast<int>(grid.size());
	if (rows == 0)
		return 0;

	const int cols = static_cast<int>(grid[0].size());

	const int dr[4] = { 0,1,1,1 };
	const int dc[4] = { 1,0,1,-1 };

	int counter{};

	for (int r = 0; r < rows; r++)
	{
		for (int c = 0; c < cols; c++)
		{
			for (int d = 0; d < 4; d++)
			{
				int r2 = r + 2 * dr[d];
				int c2 = c + 2 * dc[d];

				if (r2 < 0 || r2 >= rows || c2 < 0 || c2 >= cols)
					continue;

				if (grid[r][c] == symbol && grid[r + dr[d]][c + dc[d]] == symbol && grid[r2][c2] == symbol)
				{
					counter++;
				}
			}
		}
	}
	return counter;


}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const
{
	if (n_moves < MAX_MOVES)
		return false;

	char s = player.get_symbol();

	return count_sequences(board, s) > count_sequences(board, opponent_of(s));
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const
{
	if (n_moves < MAX_MOVES)
		return false;

	char s = player.get_symbol();

	return count_sequences(board, s) < count_sequences(board, opponent_of(s));
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const
{
	if (n_moves < MAX_MOVES)
		return false;

	char s = player.get_symbol();

	return count_sequences(board, s) == count_sequences(board, opponent_of(s));
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const
{
	return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const
{
	std::vector<bgf::Move<char>> moves;

	if (n_moves >= MAX_MOVES)
		return moves;

	moves.reserve(SIZE * SIZE - n_moves);

	for (int i = 0; i < rows; i++)
	{
		for (int j = 0; j < columns; j++)
		{
			if (board[i][j] == BLANK)
			{
				moves.emplace_back(i, j, symbol);
			}
		}
	}
	return moves;
}

int five_by_five_evaluation(const bgf::Board<char>& b, char me)
{
	const char opp = FiveByFiveBoard::opponent_of(me);
	const int rows = b.get_rows();
	const int cols = b.get_columns();

	const int dr[4] = { 0,1,1,1 };
	const int dc[4] = { 1,0,1,-1 };

	int my_seq = 0, opp_seq{}, heuristic{};

	for (int r = 0; r < rows; r++)
	{
		for (int c = 0; c < cols; c++)
		{
			for (int d = 0; d < 4; d++)
			{
				int r2 = r + 2 * dr[d];
				int c2 = c + 2 * dc[d];

				if (r2 < 0 || r2 >= rows || c2 < 0 || c2 >= cols)
					continue;

				int mine{}, theirs{};

				for (int k = 0; k < 3; k++)
				{
					char cell = b.get_cell(r + k * dr[d], c + k * dc[d]);
					if (cell == me)
					{
						++mine;
					}
					else if (cell == opp)
					{
						++theirs;
					}
				}

				if (theirs == 0)
				{
					if (mine == 3)
						++my_seq;
					else if (mine == 2) heuristic += 10;
					else if (mine == 1) heuristic += 1;

				}

				if (mine == 0)
				{
					if (theirs == 3)
						++opp_seq;
					else if (theirs == 2) heuristic -= 10;
					else if (theirs == 1) heuristic -= 1;

				}
			}
		}
	}

	if (b.get_n_moves() >= FiveByFiveBoard::MAX_MOVES)
	{
		return (my_seq - opp_seq) * 10000;
	}

	return (my_seq - opp_seq) * 100 + heuristic;

}

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

void FiveByFiveConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const
{
	bgf::ConsoleUI<char>::display_board_matrix(matrix);

	std::cout << "score (3-in-a-row-groups)  X: " << FiveByFiveBoard::count_sequences(matrix, 'X')
		<< " O: " << FiveByFiveBoard::count_sequences(matrix, 'O') << '\n';
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players()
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
				return std::make_shared<smart_ai<char>>(name, symbol, FiveByFiveBoard::opponent_of(symbol), 4, five_by_five_evaluation);
				break;

			case bgf::PlayerType::HUMAN:

			default:
				return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
			}
		};

	return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player)
{
	int x, y;

	std::cout << '\n' << player.get_name() << " (" << player.get_symbol() << "), enter row and column(0, 4): ";
	while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4)
	{
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "invalid input. please enter two numbers between 0, 4: ";
	}

	return bgf::Move<char>(x, y, player.get_symbol());
}

// ===============lancher===============

void play_five_by_five()
{
	std::cout << "\n=== 5x5 tic-tac-toe ===\n"
		<< "24 moves are allowed. each group of 3 in a row, column or diagonal scores 1 point.\n"
		<< "The player with more points wins.\n";

	auto ui = std::make_shared<FiveByFiveConsoleUI>();
	auto board = std::make_shared<FiveByFiveBoard>();
	auto players = ui->setup_players();

	bgf::GameEngine<char> game(board, players, ui);
	game.run();
}