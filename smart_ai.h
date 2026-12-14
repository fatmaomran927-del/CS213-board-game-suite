#pragma once
#include "BoardGame_Framework.h"
#include <functional>
#include <memory>
#include <algorithm>

template<typename T>
class smart_ai : public bgf::Player<T>
{
public:
	using Evaluator = std::function<int(const bgf::Board<T>&, T)>; // takes board and symbol parameters and returns score

	using DepthPolicy = std::function<int(const bgf::Board<T>&)>; // takes board parameter returns depth

private:
	static constexpr int WIN_SCORE = 1000000; // bigger than any heuristic score

	T opponent_symbol;
	int max_depth;
	Evaluator my_evaluator;
	DepthPolicy my_depth_policy;
	bool random_ties = true;
	mutable std::mt19937 rng{ std::random_device{}() };

	bgf::Player<T> me_probe;
	bgf::Player<T> opponent_probe;

	int search(const bgf::Board<T>& board, int depth, int limit, int alpha, int beta, bool ai_moved)
	{
		const bgf::Player<T>& mover = ai_moved ? me_probe : opponent_probe;
		const int sign = ai_moved ? 1 : -1;

		if (board.is_win(mover)) return sign * (WIN_SCORE - depth);
		if (board.is_lose(mover)) return -sign * (WIN_SCORE - depth);
		if (board.is_draw(mover)) return 0;

		if (depth >= limit) return my_evaluator(board, this->symbol);

		const bool maximizing = !ai_moved;
		const T next = maximizing ? this->symbol : opponent_symbol;
		std::vector<bgf::Move<T>> valid_moves = board.get_valid_moves(next);

		if (valid_moves.empty())
		{
			return my_evaluator(board, this->symbol);
		}

		int best = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

		for (const auto& move : valid_moves)
		{
			std::unique_ptr<bgf::Board<T>> child = board.clone();

			if (!child || !child->update_board(move))
				continue;

			int score = search(*child, depth + 1, limit, alpha, beta, maximizing);

			if (maximizing)
			{
				best = std::max(best, score);
				alpha = std::max(alpha, best);
			}
			else
			{
				best = std::min(best, score);
				beta = std::min(beta, best);
			}
			if (beta <= alpha)
				break;
		}

		return best;


	}

public:
	smart_ai(std::string name, T symbol, T opp_symbol, int max_depth, Evaluator evaluator = {}) : bgf::Player<T>(name, symbol, bgf::PlayerType::AI),
		opponent_symbol(opp_symbol), max_depth(max_depth), my_evaluator(evaluator ? std::move(evaluator) : Evaluator([](const bgf::Board<T>&, T) { return 0; })),
		me_probe(name, symbol, bgf::PlayerType::AI), opponent_probe("Opponent", opponent_symbol, bgf::PlayerType::HUMAN)
	{ }

	void set_depth_policy(DepthPolicy policy)
	{
		my_depth_policy = std::move(policy);
	}

	void set_random_ties(bool on)
	{
		random_ties = on;
	}

	std::optional<bgf::Move<T>> choose_move() override
	{
		const bgf::Board<T>* real = this->get_board_ptr();
		if (!real)
		{
			return std::nullopt;
		}

		std::vector<bgf::Move<T>> candidates = real->get_valid_moves(this->symbol);

		if (candidates.empty())
		{
			return std::nullopt;
		}

		const int limit = my_depth_policy ? my_depth_policy(*real) : max_depth;

		int best_score = std::numeric_limits<int>::min();

		std::vector<bgf::Move<T>> best_moves;

		for (const auto& move : candidates)
		{
			std::unique_ptr<bgf::Board<T>> child = real->clone();

			if (!child || !child->update_board(move))
				continue;

			int alpha = (best_score == std::numeric_limits<int>::min()) ? (best_score) : (best_score - 1);

			int score = search(*child, 1, limit, alpha, std::numeric_limits<int>::max(), true);

			if (score > best_score)
			{
				best_score = score;
				best_moves.clear();
			}

			if (score == best_score)
			{
				best_moves.push_back(move);
			}


		}

		if (best_moves.empty())
			return std::nullopt;
		if (!random_ties)
			return best_moves.front();

		std::uniform_int_distribution<size_t> pick(0, best_moves.size() - 1);
		return best_moves[pick(rng)];
	}

};