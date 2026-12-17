#define NOMINMAX
#include <windows.h>
#include <functional>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <random>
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
#include "smart_ai.h"

static const char* NAMES[] = {"Classic X-O","Numerical","Infinity","Misere","Diamond","4x4 Moving",
    "Pyramid","5x5","Four-in-a-Row","Memory","SUS","Word"};
static const char* HINTS[] = {
    "Three in a row wins", "Make a line that adds up to 15", "Only your latest 3 marks stay",
    "Three in a row loses", "Play on a diamond-shaped board", "Click your token, then a neighbour cell",
    "Play on a pyramid-shaped board", "Most three-in-a-rows wins", "Click a column and connect four",
    "Marks are hidden, so remember them", "Spell S-U-S to score", "Pick a letter and build a word"};
static const char* TYPES[] = {"Human","Random","Smart AI"};

// Smart AI for the two games that do not ship their own (Numerical and Infinity).
// It searches copies of the board, so the game files stay untouched.
template <class T, class B> class GuiSmart : public bgf::Player<T> {
    T opp; int depth; std::mt19937 rng{std::random_device{}()};
    int search(const B& board, T me, T other, int d, int alpha, int beta, bgf::Move<T>* best) {
        auto moves = board.get_valid_moves(me);
        if (moves.empty()) return 0;
        if (best) { std::shuffle(moves.begin(), moves.end(), rng); *best = moves.front(); }
        bgf::Player<T> probe("probe", me, bgf::PlayerType::AI);
        int top = -10000;
        for (const auto& m : moves) {
            B child = board;
            if (!child.update_board(m)) continue;
            int score = 0;
            if (child.is_win(probe)) score = 100 + d;
            else if (child.is_lose(probe)) score = -100 - d;
            else if (!child.is_draw(probe) && d > 1)
                score = -search(child, other, me, d - 1, -beta, -alpha, nullptr);
            if (score > top) { top = score; if (best) *best = m; }
            alpha = std::max(alpha, score);
            if (alpha >= beta) break;
        }
        return top;
    }
public:
    GuiSmart(const std::string& name, T symbol, T other, int depth)
        : bgf::Player<T>(name, symbol, bgf::PlayerType::AI), opp(other), depth(depth) {}
    std::optional<bgf::Move<T>> choose_move() override {
        const B* board = static_cast<const B*>(this->get_board_ptr());
        if (!board || board->get_valid_moves(this->symbol).empty()) return std::nullopt;
        bgf::Move<T> best(0, 0, this->symbol);
        search(*board, this->symbol, opp, depth, -10000, 10000, &best);
        return best;
    }
};

// The running game, hidden behind callbacks so char and int games look the same
struct Game {
    int rows, cols;
    std::function<std::string(int,int)> cell;
    std::function<bool(int,int,char,int,int)> play;
    std::function<bool()> computer, over, human;
    std::function<std::string()> status, choices;
    std::function<int()> turn;
    std::string mark[2];
};
static Game g;
static int types[2] = {0, 0};            // 0 Human, 1 Random, 2 Smart AI
static int game_id = -1, from_r = -1, from_c = -1;
static char value = '1';
static bool stuck = false;
static std::string notice;

template <class T> std::string text(T v) {
    if constexpr (std::is_same_v<T,int>) return v ? std::to_string(v) : "";
    else return v == ' ' || v == 0 ? "" : std::string(1, v);
}

template <class T, class B, class U> void make() {
    auto board = std::make_shared<B>();
    auto ui = std::make_shared<U>();
    // Reuse each game's own setup_players() by feeding it the answers
    std::istringstream in("Player 1\n" + std::to_string(types[0] + 1) +
                          "\nPlayer 2\n" + std::to_string(types[1] + 1) + "\n");
    std::ostringstream out;
    auto oldIn = std::cin.rdbuf(in.rdbuf());
    auto oldOut = std::cout.rdbuf(out.rdbuf());
    auto players = ui->setup_players();
    std::cin.rdbuf(oldIn); std::cout.rdbuf(oldOut);

    if constexpr (std::is_same_v<B,NumericalBoard> || std::is_same_v<B,InfinityBoard>) {
        T a = players[0]->get_symbol(), b = players[1]->get_symbol();
        int depth = std::is_same_v<B,NumericalBoard> ? 5 : 8;
        for (int i = 0; i < 2; ++i)
            if (types[i] == 2)
                players[i] = std::make_shared<GuiSmart<T,B>>(players[i]->get_name(),
                    i ? b : a, i ? a : b, depth);
    }
    auto e = std::make_shared<bgf::GameEngine<T>>(board, players, ui);

    g.rows = board->get_rows(); g.cols = board->get_columns();
    for (int i = 0; i < 2; ++i) {
        if (game_id == 1) g.mark[i] = i ? "Even numbers" : "Odd numbers";
        else if (game_id == 11) g.mark[i] = "Any letter";
        else g.mark[i] = "Plays " + text(players[i]->get_symbol());
    }
    g.cell = [board](int r, int c) { return text(board->get_display_matrix()[r][c]); };
    g.over = [e] { return e->get_status() != bgf::GameStatus::IN_PROGRESS; };
    g.human = [e] { return e->get_current_player().get_type() == bgf::PlayerType::HUMAN; };
    g.turn = [e] { return e->get_current_player().get_name() == "Player 2" ? 1 : 0; };
    g.status = [e] {
        if (e->get_status() != bgf::GameStatus::IN_PROGRESS) return e->get_status_message();
        std::string name = e->get_current_player().get_name();
        return e->get_current_player().get_type() == bgf::PlayerType::HUMAN
            ? name + "'s turn" : name + " is thinking...";
    };
    g.choices = [e, board] {              // numbers or letters the player may pick now
        std::string s;
        if (game_id == 11) for (char c = 'A'; c <= 'Z'; ++c) s += c;
        if (game_id == 1) {
            auto moves = board->get_valid_moves(e->get_current_player().get_symbol());
            for (int n = 1; n <= 9; ++n)
                for (const auto& m : moves)
                    if (static_cast<int>(m.get_symbol()) == n) { s += (char)('0' + n); break; }
        }
        return s;
    };
    g.play = [e](int r, int c, char v, int fr, int fc) {
        T sym = e->get_current_player().get_symbol();
        if (game_id == 11) sym = static_cast<T>(v);            // Word: letter
        if (game_id == 1) sym = static_cast<T>(v - '0');       // Numerical: digit
        if (fr >= 0) return e->submit_move(bgf::Move<T>(r, c, sym, fr, fc));
        return e->submit_move(bgf::Move<T>(r, c, sym));
    };
    g.computer = [e, board] {
        if (e->step_ai()) return true;
        auto moves = board->get_valid_moves(e->get_current_player().get_symbol());
        return !moves.empty() && e->submit_move(moves[std::rand() % moves.size()]);
    };
}

static void pick_value() {
    std::string s = g.choices();
    if (!s.empty() && s.find(value) == std::string::npos) value = s[0];
}

static void start() {
    from_r = from_c = -1; stuck = false; notice.clear(); value = game_id == 11 ? 'A' : '1';
    switch (game_id) {
    case 0: make<char,XOBoard,XOConsoleUI>(); break;
    case 1: make<int,NumericalBoard,NumericalConsoleUI>(); break;
    case 2: make<char,InfinityBoard,InfinityConsoleUI>(); break;
    case 3: make<char,MisereBoard,MisereConsoleUI>(); break;
    case 4: make<char,DiamondBoard,DiamondConsoleUI>(); break;
    case 5: make<char,FourByFourBoard,FourByFourConsoleUI>(); break;
    case 6: make<char,PyramidBoard,PyramidConsoleUI>(); break;
    case 7: make<char,FiveByFiveBoard,FiveByFiveConsoleUI>(); break;
    case 8: make<char,FourInARowBoard,FourInARowConsoleUI>(); break;
    case 9: make<char,MemoryBoard,MemoryConsole_UI>(); break;
    case 10: make<char,SUSBoard,SUSConsoleUI>(); break;
    default: make<char,WordBoard,WordConsoleUI>(); break;
    }
    pick_value();
}

// ---------- drawing on a 1280x720 canvas that stretches to any screen ----------
struct Button { RECT r; int id; };
static std::vector<Button> buttons;
static double sc = 1; static int ox = 0, oy = 0;
static POINT mouse = {-1, -1};

static const COLORREF BG = RGB(245,240,232), CARD = RGB(255,253,249), LINE = RGB(226,217,204),
    SHADOW = RGB(232,224,212), INK = RGB(51,45,58), MUTED = RGB(131,122,134),
    PLUM = RGB(94,70,128), PLUM_SOFT = RGB(236,230,245),
    P1C = RGB(35,122,108), P1S = RGB(222,240,235), P2C = RGB(196,92,66), P2S = RGB(250,230,222),
    GOLD = RGB(247,214,128), WHITE = RGB(255,255,255);

static int S(double v) { return (int)(v * sc + 0.5); }
static RECT area(int x, int y, int w, int h) {
    return {ox + S(x), oy + S(y), ox + S(x + w), oy + S(y + h)};
}
static void panel(HDC dc, RECT r, COLORREF fill, COLORREF border, int radius, int thick = 1) {
    HBRUSH br = CreateSolidBrush(fill); HPEN pen = CreatePen(PS_SOLID, std::max(1, S(thick)), border);
    HGDIOBJ ob = SelectObject(dc, br), op = SelectObject(dc, pen);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, S(radius), S(radius));
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(br); DeleteObject(pen);
}
static void label(HDC dc, RECT r, const std::string& s, COLORREF color, int size,
                  int weight = FW_SEMIBOLD) {
    HFONT f = CreateFontA(-S(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                          CLEARTYPE_QUALITY, 0, "Segoe UI");
    HGDIOBJ of = SelectObject(dc, f);
    SetTextColor(dc, color); SetBkMode(dc, TRANSPARENT);
    DrawTextA(dc, s.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, of); DeleteObject(f);
}
static bool hover(const RECT& r) { return PtInRect(&r, mouse); }

static void button(HDC dc, int x, int y, int w, int h, const std::string& s, COLORREF fill,
                   COLORREF fg, COLORREF border, int size, int id) {
    RECT r = area(x, y, w, h);
    panel(dc, r, fill, hover(r) ? INK : border, 20, hover(r) ? 2 : 1);
    label(dc, r, s, fg, size);
    buttons.push_back({r, id});
}

static void draw_menu(HDC dc) {
    label(dc, area(0, 18, 1280, 62), "FCAI Board Games", PLUM, 48, FW_BOLD);
    label(dc, area(0, 80, 1280, 28), "Choose who plays, then pick a game", MUTED, 20, FW_NORMAL);
    for (int p = 0; p < 2; ++p) {
        int x = p ? 650 : 70;
        COLORREF main = p ? P2C : P1C;
        panel(dc, area(x, 122, 560, 128), p ? P2S : P1S, main, 28, 2);
        label(dc, area(x, 132, 560, 40), p ? "Player 2" : "Player 1", main, 28, FW_BOLD);
        for (int t = 0; t < 3; ++t) {
            bool on = types[p] == t;
            button(dc, x + 20 + t * 177, 182, 166, 50, TYPES[t], on ? main : CARD,
                   on ? WHITE : INK, on ? main : LINE, 22, 200 + p * 3 + t);
        }
    }
    for (int i = 0; i < 12; ++i) {
        int x = 70 + (i % 4) * 290, y = 275 + (i / 4) * 122;
        panel(dc, area(x + 3, y + 5, 270, 104), SHADOW, SHADOW, 24);
        RECT r = area(x, y, 270, 104);
        bool hot = hover(r);
        panel(dc, r, hot ? PLUM_SOFT : CARD, hot ? PLUM : LINE, 24, hot ? 3 : 1);
        label(dc, area(x, y + 16, 270, 40), NAMES[i], PLUM, 28, FW_BOLD);
        label(dc, area(x, y + 62, 270, 26), HINTS[i], MUTED, 14, FW_NORMAL);
        buttons.push_back({r, 100 + i});
    }
    button(dc, 540, 652, 200, 46, "Exit", CARD, P2C, P2C, 22, 302);
}

static void draw_game(HDC dc) {
    label(dc, area(0, 14, 1280, 54), NAMES[game_id], PLUM, 40, FW_BOLD);
    label(dc, area(0, 66, 1280, 26), HINTS[game_id], MUTED, 18, FW_NORMAL);
    button(dc, 40, 28, 170, 50, "< Menu", CARD, INK, LINE, 22, 300);
    button(dc, 1070, 28, 170, 50, "New game", PLUM, WHITE, PLUM, 22, 301);

    bool over = g.over();
    std::string s = stuck ? "No moves left" : g.status();
    if (!notice.empty()) s = notice;
    else if (from_r >= 0) s = "Now choose where to move";
    COLORREF tone = over ? INK : (g.turn() ? P2C : P1C);
    panel(dc, area(390, 102, 500, 48), over ? GOLD : (g.turn() ? P2S : P1S), over ? GOLD : tone, 48);
    label(dc, area(390, 102, 500, 48), s, tone, over ? 28 : 23, FW_BOLD);

    for (int p = 0; p < 2; ++p) {
        int x = p ? 1010 : 40;
        COLORREF main = p ? P2C : P1C;
        bool active = !over && g.turn() == p;
        panel(dc, area(x, 250, 230, 170), active ? (p ? P2S : P1S) : CARD, active ? main : LINE, 28,
              active ? 3 : 1);
        label(dc, area(x, 268, 230, 40), p ? "Player 2" : "Player 1", main, 28, FW_BOLD);
        label(dc, area(x, 318, 230, 34), TYPES[types[p]], INK, 23);
        label(dc, area(x, 362, 230, 30), g.mark[p], MUTED, 18, FW_NORMAL);
    }

    bool picker = game_id == 1 || game_id == 11;
    int height = picker ? 420 : 520;
    int size = std::min(height / g.rows, 700 / g.cols);
    int x0 = 640 - g.cols * size / 2, y0 = 168 + (height - g.rows * size) / 2;
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c) {
            std::string v = g.cell(r, c);
            if (v == "#") continue;                       // outside the diamond / pyramid
            bool sel = r == from_r && c == from_c;
            RECT rc = area(x0 + c * size + 5, y0 + r * size + 5, size - 10, size - 10);
            bool hot = !over && g.human() && hover(rc);
            panel(dc, rc, sel ? GOLD : (hot ? PLUM_SOFT : CARD), hot || sel ? PLUM : LINE, 22,
                  hot || sel ? 3 : 2);
            COLORREF fg = (v == "O" || v == "U") ? P2C : P1C;
            if (game_id == 1 && !v.empty()) fg = (v[0] - '0') % 2 ? P1C : P2C;
            if (game_id == 9 || game_id == 11) fg = PLUM;
            label(dc, rc, v, fg, size / 2, FW_BOLD);
            buttons.push_back({rc, 500 + r * g.cols + c});
        }

    if (picker && !over && g.human()) {
        std::string list = g.choices();
        int per = game_id == 1 ? (int)list.size() : 13, w = game_id == 1 ? 56 : 46;
        for (int k = 0; k < (int)list.size(); ++k) {
            int row = k / per, count = std::min(per, (int)list.size() - row * per);
            bool on = value == list[k];
            button(dc, 640 - count * (w + 6) / 2 + (k % per) * (w + 6), 602 + row * 50, w, 44,
                   std::string(1, list[k]), on ? PLUM : CARD, on ? WHITE : INK, on ? PLUM : LINE,
                   24, 400 + list[k]);
        }
    }
    label(dc, area(0, 696, 1280, 22), "Press Esc to return to the menu", MUTED, 14, FW_NORMAL);
}

static void next_turn(HWND h) {
    KillTimer(h, 1);
    if (game_id >= 0 && !stuck && !g.over() && !g.human()) SetTimer(h, 1, 650, nullptr);
    InvalidateRect(h, nullptr, FALSE);
}

static void click(HWND h, int id) {
    if (id == 302) { DestroyWindow(h); return; }
    notice.clear();
    if (id == 300) game_id = -1;
    else if (id == 301) start();
    else if (id >= 500) {
        if (g.over() || !g.human()) return;
        int r = (id - 500) / g.cols, c = (id - 500) % g.cols;
        if (game_id == 5 && from_r < 0) {
            if (g.cell(r, c) == (g.turn() ? "O" : "X")) { from_r = r; from_c = c; }
            else notice = "Click one of your own tokens";
        }
        else {
            bool ok = g.play(r, c, value, from_r, from_c);
            from_r = from_c = -1;
            if (!ok) notice = "Invalid move, try again";
            else pick_value();
        }
    }
    else if (id >= 400) value = (char)(id - 400);
    else if (id >= 200) types[(id - 200) / 3] = (id - 200) % 3;
    else {
        int i = id - 100;
        if (i == 11 && WordBoard::dictionary().empty()) {
            MessageBoxA(h, "Put dic.txt next to BoardGames.exe", "Word game", MB_OK); return;
        }
        game_id = i; start();
    }
    next_turn(h);
}

static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(mem, bmp);
        HBRUSH bg = CreateSolidBrush(BG); FillRect(mem, &rc, bg); DeleteObject(bg);
        sc = std::min(rc.right / 1280.0, rc.bottom / 720.0);
        ox = (rc.right - S(1280)) / 2; oy = (rc.bottom - S(720)) / 2;
        buttons.clear();
        if (game_id < 0) draw_menu(mem); else draw_game(mem);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem);
        EndPaint(h, &ps); return 0;
    }
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_MOUSEMOVE || m == WM_LBUTTONDOWN) {
        POINT p = {(short)LOWORD(l), (short)HIWORD(l)};
        if (m == WM_LBUTTONDOWN) {
            for (const Button& b : buttons)
                if (PtInRect(&b.r, p)) { click(h, b.id); break; }
        } else {
            int before = -1, after = -1;
            for (const Button& b : buttons) {
                if (PtInRect(&b.r, mouse)) before = b.id;
                if (PtInRect(&b.r, p)) after = b.id;
            }
            mouse = p;
            if (before != after) InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    }
    if (m == WM_TIMER) {
        KillTimer(h, 1);
        if (game_id >= 0 && !g.over() && !g.human()) { stuck = !g.computer(); pick_value(); }
        next_turn(h); return 0;
    }
    if (m == WM_KEYDOWN && w == VK_ESCAPE) {
        if (game_id < 0) DestroyWindow(h); else { game_id = -1; next_turn(h); }
        return 0;
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    std::srand((unsigned)std::time(nullptr));
    SetProcessDPIAware();
    char path[MAX_PATH];                       // look for dic.txt next to the .exe
    if (GetModuleFileNameA(nullptr, path, MAX_PATH)) {
        std::string dir(path);
        SetCurrentDirectoryA(dir.substr(0, dir.find_last_of("\\/")).c_str());
    }
    WNDCLASSA wc = {};
    wc.hInstance = inst; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = Proc; wc.lpszClassName = "Games"; RegisterClassA(&wc);
    CreateWindowA("Games", "FCAI Board Games", WS_POPUP | WS_VISIBLE, 0, 0,
        GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, inst, nullptr);
    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    return 0;
}
