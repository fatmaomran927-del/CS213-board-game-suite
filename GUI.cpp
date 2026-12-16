#define NOMINMAX
#include <windows.h>
#include <functional>
#include <sstream>
#include <cstdlib>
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

static const char* NAMES[] = {"Classic X-O","Numerical","Infinity","Misere","Diamond","4x4 Moving",
    "Pyramid","5x5","Four-in-a-Row","Memory","SUS","Word"};

// The running game, hidden behind callbacks so char and int games look the same
struct Game {
    int rows, cols;
    std::function<std::string(int,int)> cell;
    std::function<bool(int,int,char,int,int)> play;   // row, col, typed value, from row, from col
    std::function<void()> computer;
    std::function<std::string()> status;
    std::function<bool()> over;
};
static Game g;
static HWND mainWnd, gameWnd, modeBox, valueBox;
static int game_id, from_r = -1, from_c = -1;

template <class T> std::string text(T v) {
    if constexpr (std::is_same_v<T,int>) return v ? std::to_string(v) : "";
    else return std::string(1, v);
}

template <class T, class B, class U> void make(int mode) {
    auto board = std::make_shared<B>();
    auto ui = std::make_shared<U>();
    // Reuse each game's own setup_players() by feeding it the answers
    std::istringstream in("Player1\n1\nPlayer2\n" + std::to_string(mode) + "\n");
    std::ostringstream out;
    auto oldIn = std::cin.rdbuf(in.rdbuf());
    auto oldOut = std::cout.rdbuf(out.rdbuf());
    auto players = ui->setup_players();
    std::cin.rdbuf(oldIn); std::cout.rdbuf(oldOut);
    auto e = std::make_shared<bgf::GameEngine<T>>(board, players, ui);

    g.rows = board->get_rows(); g.cols = board->get_columns();
    g.cell = [board](int r, int c) { return text(board->get_display_matrix()[r][c]); };
    g.over = [e] { return e->get_status() != bgf::GameStatus::IN_PROGRESS; };
    g.status = [e, board] {
        if (e->get_status() != bgf::GameStatus::IN_PROGRESS) return e->get_status_message();
        return "Turn: " + e->get_current_player().get_name();
    };
    g.play = [e](int r, int c, char v, int fr, int fc) {
        T sym = e->get_current_player().get_symbol();
        if (game_id == 11) sym = static_cast<T>(v);                  // Word: letter
        if (game_id == 1) sym = static_cast<T>(v - '0');             // Numerical: digit
        if (fr >= 0) return e->submit_move(bgf::Move<T>(r, c, sym, fr, fc));
        return e->submit_move(bgf::Move<T>(r, c, sym));
    };
    g.computer = [e, board] {
        if (e->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (e->get_current_player().get_type() == bgf::PlayerType::HUMAN) return;
        if (e->step_ai()) return;
        auto moves = board->get_valid_moves(e->get_current_player().get_symbol()); // no AI: random
        if (!moves.empty()) e->submit_move(moves[std::rand() % moves.size()]);
    };
}

static void start(int id, int mode) {
    switch (id) {
    case 0: make<char,XOBoard,XOConsoleUI>(mode); break;
    case 1: make<int,NumericalBoard,NumericalConsoleUI>(mode); break;
    case 2: make<char,InfinityBoard,InfinityConsoleUI>(mode); break;
    case 3: make<char,MisereBoard,MisereConsoleUI>(mode); break;
    case 4: make<char,DiamondBoard,DiamondConsoleUI>(mode); break;
    case 5: make<char,FourByFourBoard,FourByFourConsoleUI>(mode); break;
    case 6: make<char,PyramidBoard,PyramidConsoleUI>(mode); break;
    case 7: make<char,FiveByFiveBoard,FiveByFiveConsoleUI>(mode); break;
    case 8: make<char,FourInARowBoard,FourInARowConsoleUI>(mode); break;
    case 9: make<char,MemoryBoard,MemoryConsole_UI>(mode); break;
    case 10: make<char,SUSBoard,SUSConsoleUI>(mode); break;
    default: make<char,WordBoard,WordConsoleUI>(mode); break;
    }
}

static void refresh() {
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c)
            SetWindowTextA(GetDlgItem(gameWnd, 100 + r * g.cols + c), g.cell(r, c).c_str());
    std::string s = g.status();
    if (from_r >= 0) s += " (choose destination)";
    SetWindowTextA(GetDlgItem(gameWnd, 1), s.c_str());
    UpdateWindow(gameWnd);
}

static HWND add(HWND p, const char* cls, const char* t, DWORD style, int x, int y, int w, int h, int id) {
    return CreateWindowA(cls, t, WS_CHILD | WS_VISIBLE | style, x, y, w, h, p, (HMENU)(INT_PTR)id, nullptr, nullptr);
}

static LRESULT CALLBACK GameProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    int id = LOWORD(w);
    if (m == WM_COMMAND && id >= 100 && !g.over()) {
        int r = (id - 100) / g.cols, c = (id - 100) % g.cols;
        if (game_id == 5 && from_r < 0) { from_r = r; from_c = c; refresh(); return 0; }
        char v = 0;
        if (valueBox) { char buf[4] = ""; GetWindowTextA(valueBox, buf, 4); v = buf[0]; }
        bool ok = g.play(r, c, v, from_r, from_c);
        from_r = from_c = -1;
        refresh();
        if (!ok) { MessageBoxA(h, "Invalid move", "Try again", MB_OK); return 0; }
        g.computer();
        refresh();
        if (g.over()) MessageBoxA(h, g.status().c_str(), "Game Over", MB_OK);
        return 0;
    }
    if (m == WM_DESTROY) { ShowWindow(mainWnd, SW_SHOW); return 0; }
    return DefWindowProcA(h, m, w, l);
}

static void open_game(int id) {
    if (id == 11 && WordBoard::dictionary().empty()) {
        MessageBoxA(mainWnd, "Put dic.txt next to the program", "Word game", MB_OK); return;
    }
    game_id = id; from_r = from_c = -1; valueBox = nullptr;
    start(id, 1 + (int)SendMessageA(modeBox, CB_GETCURSEL, 0, 0));
    int width = g.cols * 70 + 40; if (width < 360) width = 360;
    gameWnd = CreateWindowA("Game", NAMES[id], WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        150, 80, width, g.rows * 70 + 150, nullptr, nullptr, nullptr, nullptr);
    add(gameWnd, "STATIC", "", SS_CENTER, 10, 10, width - 40, 22, 1);
    if (id == 1 || id == 11) {
        valueBox = add(gameWnd, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL, 140, 36, 70, 300, 2);
        for (char ch = id == 1 ? '1' : 'A'; ch <= (id == 1 ? '9' : 'Z'); ++ch) {
            char s[2] = {ch, 0}; SendMessageA(valueBox, CB_ADDSTRING, 0, (LPARAM)s);
        }
        SendMessageA(valueBox, CB_SETCURSEL, 0, 0);
    }
    for (int r = 0; r < g.rows; ++r)
        for (int c = 0; c < g.cols; ++c)
            add(gameWnd, "BUTTON", "", 0, 10 + c * 70, 75 + r * 70, 66, 66, 100 + r * g.cols + c);
    ShowWindow(mainWnd, SW_HIDE);
    refresh();
}

static LRESULT CALLBACK MainProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_COMMAND && LOWORD(w) >= 100) { open_game(LOWORD(w) - 100); return 0; }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    WNDCLASSA wc = {};
    wc.hInstance = inst; wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = MainProc; wc.lpszClassName = "Menu"; RegisterClassA(&wc);
    wc.lpfnWndProc = GameProc; wc.lpszClassName = "Game"; RegisterClassA(&wc);
    mainWnd = CreateWindowA("Menu", "FCAI Board Games", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        200, 100, 400, 390, nullptr, nullptr, inst, nullptr);
    add(mainWnd, "STATIC", "Opponent:", 0, 20, 18, 80, 20, 1);
    modeBox = add(mainWnd, "COMBOBOX", "", CBS_DROPDOWNLIST, 110, 14, 240, 150, 2);
    for (const char* s : {"Human", "Random computer", "Smart AI"}) SendMessageA(modeBox, CB_ADDSTRING, 0, (LPARAM)s);
    SendMessageA(modeBox, CB_SETCURSEL, 0, 0);
    for (int i = 0; i < 12; ++i)
        add(mainWnd, "BUTTON", NAMES[i], 0, 20 + (i % 2) * 175, 55 + (i / 2) * 47, 165, 40, 100 + i);
    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    return 0;
}
