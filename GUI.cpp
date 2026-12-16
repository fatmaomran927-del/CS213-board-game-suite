#define NOMINMAX
#include <windows.h>
#include <functional>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <ctime>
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
static const char* TYPES[] = {"Human","Random","Smart AI"};
static bool hasSmart(int id) { return id != 1 && id != 2 && id != 5 && id != 6; }

// The running game, hidden behind callbacks so char and int games look the same
struct Game {
    int rows, cols;
    std::function<std::string(int,int)> cell;
    std::function<bool(int,int,char,int,int)> play;
    std::function<bool()> computer, over, human;
    std::function<std::string()> status;
};
static Game g;
static int types[2] = {0, 0};            // 0 Human, 1 Random, 2 Smart AI
static int game_id = -1, from_r = -1, from_c = -1;
static char value = '1';
static bool stuck = false;

template <class T> std::string text(T v) {
    if constexpr (std::is_same_v<T,int>) return v ? std::to_string(v) : "";
    else return std::string(1, v);
}

template <class T, class B, class U> void make() {
    auto board = std::make_shared<B>();
    auto ui = std::make_shared<U>();
    // Reuse each game's own setup_players() by feeding it the answers
    std::istringstream in("Player1\n" + std::to_string(types[0] + 1) +
                          "\nPlayer2\n" + std::to_string(types[1] + 1) + "\n");
    std::ostringstream out;
    auto oldIn = std::cin.rdbuf(in.rdbuf());
    auto oldOut = std::cout.rdbuf(out.rdbuf());
    auto players = ui->setup_players();
    std::cin.rdbuf(oldIn); std::cout.rdbuf(oldOut);
    if constexpr (std::is_same_v<T,char>) {
        if (game_id == 3 || game_id == 4)      // Misere and Diamond: plug in the team's smart_ai
            for (int i = 0; i < 2; ++i)
                if (types[i] == 2)
                    players[i] = std::make_shared<smart_ai<char>>(players[i]->get_name(),
                        i ? 'O' : 'X', i ? 'X' : 'O', game_id == 3 ? 9 : 3);
    }
    auto e = std::make_shared<bgf::GameEngine<T>>(board, players, ui);

    g.rows = board->get_rows(); g.cols = board->get_columns();
    g.cell = [board](int r, int c) { return text(board->get_display_matrix()[r][c]); };
    g.over = [e] { return e->get_status() != bgf::GameStatus::IN_PROGRESS; };
    g.human = [e] { return e->get_current_player().get_type() == bgf::PlayerType::HUMAN; };
    g.status = [e] {
        if (e->get_status() != bgf::GameStatus::IN_PROGRESS) return e->get_status_message();
        return "Turn: " + e->get_current_player().get_name();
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

static void start() {
    from_r = from_c = -1; stuck = false; value = game_id == 11 ? 'A' : '1';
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
}

// ---------- drawing on a 1280x720 canvas that stretches to any screen ----------
struct Button { RECT r; int id; };
static std::vector<Button> buttons;
static double sc = 1; static int ox = 0, oy = 0;
static const COLORREF BG = RGB(24,32,46), CARD = RGB(42,55,78), TEAL = RGB(45,212,191),
    CORAL = RGB(251,146,120), WHITE = RGB(236,240,247), MUTED = RGB(130,145,170), DARK = RGB(15,23,35);

static int S(double v) { return (int)(v * sc); }
static void box(HDC dc, int x, int y, int w, int h, const std::string& s, COLORREF fill,
                COLORREF fg, int size, int id = 0) {
    RECT r = {ox + S(x), oy + S(y), ox + S(x + w), oy + S(y + h)};
    HBRUSH br = CreateSolidBrush(fill); HPEN pen = CreatePen(PS_SOLID, 1, fill);
    HGDIOBJ ob = SelectObject(dc, br), op = SelectObject(dc, pen);
    if (fill != BG) RoundRect(dc, r.left, r.top, r.right, r.bottom, S(18), S(18));
    HFONT f = CreateFontA(-S(size), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                          CLEARTYPE_QUALITY, 0, "Segoe UI");
    HGDIOBJ of = SelectObject(dc, f);
    SetTextColor(dc, fg); SetBkMode(dc, TRANSPARENT);
    DrawTextA(dc, s.c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, of); SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(f); DeleteObject(br); DeleteObject(pen);
    if (id) buttons.push_back({r, id});
}

static void draw_menu(HDC dc) {
    box(dc, 0, 30, 1280, 70, "FCAI Board Games", BG, TEAL, 52);
    for (int p = 0; p < 2; ++p) {
        int y = 125 + p * 70;
        box(dc, 260, y, 170, 52, p ? "Player 2" : "Player 1", BG, p ? CORAL : TEAL, 28);
        for (int t = 0; t < 3; ++t)
            box(dc, 450 + t * 195, y, 180, 52, TYPES[t], types[p] == t ? (p ? CORAL : TEAL) : CARD,
                types[p] == t ? DARK : WHITE, 24, 200 + p * 3 + t);
    }
    box(dc, 0, 275, 1280, 40, "Choose a game", BG, MUTED, 24);
    bool smart = types[0] == 2 || types[1] == 2;
    for (int i = 0; i < 12; ++i) {
        bool off = smart && !hasSmart(i);
        box(dc, 140 + (i % 4) * 255, 330 + (i / 4) * 95, 235, 75,
            off ? std::string(NAMES[i]) + " (no AI)" : NAMES[i], CARD, off ? MUTED : WHITE,
            off ? 21 : 26, 100 + i);
    }
    box(dc, 540, 635, 200, 50, "Exit", CARD, CORAL, 24, 302);
}

static void draw_game(HDC dc) {
    box(dc, 0, 25, 1280, 60, NAMES[game_id], BG, WHITE, 40);
    box(dc, 40, 30, 180, 52, "< Menu", CARD, WHITE, 24, 300);
    box(dc, 1060, 30, 180, 52, "New game", TEAL, DARK, 24, 301);
    std::string s = g.status();
    if (from_r >= 0) s += "  (choose destination)";
    if (stuck) s = "No moves left";
    box(dc, 0, 100, 1280, 40, s, BG, g.over() ? TEAL : MUTED, g.over() ? 34 : 26);
    for (int p = 0; p < 2; ++p)
        box(dc, p ? 1060 : 40, 180, 180, 70, std::string(p ? "P2: " : "P1: ") + TYPES[types[p]],
            CARD, p ? CORAL : TEAL, 24);
    int size = std::min(520 / g.rows, 760 / g.cols);
    int x0 = 640 - g.cols * size / 2, y0 = 155 + (520 - g.rows * size) / 2;
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c) {
            std::string v = g.cell(r, c);
            bool sel = r == from_r && c == from_c;
            COLORREF fg = (v == "O" || v == "U") ? CORAL : TEAL;
            box(dc, x0 + c * size + 4, y0 + r * size + 4, size - 8, size - 8, v,
                sel ? MUTED : CARD, fg, size / 2, 500 + r * g.cols + c);
        }
    if (game_id == 1 || game_id == 11) {       // number / letter picker
        int n = game_id == 1 ? 9 : 26;
        for (int k = 0; k < n; ++k) {
            char ch = (char)((game_id == 1 ? '1' : 'A') + k);
            box(dc, 40 + (k % 4) * 46, 280 + (k / 4) * 46, 42, 42, std::string(1, ch),
                value == ch ? TEAL : CARD, value == ch ? DARK : WHITE, 22, 400 + k);
        }
    }
}

static void next_turn(HWND h) {
    KillTimer(h, 1);
    if (game_id >= 0 && !stuck && !g.over() && !g.human()) SetTimer(h, 1, 600, nullptr);
    InvalidateRect(h, nullptr, FALSE);
}

static void click(HWND h, int id) {
    if (id == 302) { DestroyWindow(h); return; }
    if (id == 300) game_id = -1;
    else if (id == 301) start();
    else if (id >= 500) {
        if (g.over() || !g.human()) return;
        int r = (id - 500) / g.cols, c = (id - 500) % g.cols;
        if (game_id == 5 && from_r < 0) { from_r = r; from_c = c; }
        else {
            bool ok = g.play(r, c, value, from_r, from_c);
            from_r = from_c = -1;
            if (!ok) MessageBoxA(h, "Invalid move", "Try again", MB_OK);
        }
    }
    else if (id >= 400) value = (char)((game_id == 1 ? '1' : 'A') + id - 400);
    else if (id >= 200) types[(id - 200) / 3] = (id - 200) % 3;
    else {
        int i = id - 100;
        if ((types[0] == 2 || types[1] == 2) && !hasSmart(i)) {
            MessageBoxA(h, "This game has no Smart AI yet.\nChoose Human or Random.", NAMES[i], MB_OK);
            return;
        }
        if (i == 11 && WordBoard::dictionary().empty()) {
            MessageBoxA(h, "Put dic.txt next to the program", "Word game", MB_OK); return;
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
    if (m == WM_LBUTTONDOWN) {
        POINT p = {(short)LOWORD(l), (short)HIWORD(l)};
        for (const Button& b : buttons)
            if (PtInRect(&b.r, p)) { click(h, b.id); break; }
        return 0;
    }
    if (m == WM_TIMER) {
        KillTimer(h, 1);
        if (game_id >= 0 && !g.over() && !g.human()) stuck = !g.computer();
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
    WNDCLASSA wc = {};
    wc.hInstance = inst; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = Proc; wc.lpszClassName = "Games"; RegisterClassA(&wc);
    CreateWindowA("Games", "FCAI Board Games", WS_POPUP | WS_VISIBLE, 0, 0,
        GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, inst, nullptr);
    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    return 0;
}
