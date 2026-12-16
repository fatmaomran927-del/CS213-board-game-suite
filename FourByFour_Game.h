#include "BoardGame_Framework.h"
#include "smart_ai.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    bool is_adjacent_orthogonal(int from_x, int from_y, int to_x, int to_y) const;
    bool check_three_in_line(char s) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_four_by_four_game();
