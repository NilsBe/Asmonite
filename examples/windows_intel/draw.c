// Drawing with the mouse, cBelle with <windows.h>, Windows (x86, x64, ARM, ARM64). A window in the usual style of a
// Windows program in C: WinMain, a window class, a window procedure and the message loop. The left mouse button
// draws, the right one (or the menu Color) changes the color, Esc (or File > New) clears the picture. Every point
// is kept in a list, so WM_PAINT can draw the whole picture again whenever Windows asks for it (after the window was
// covered, resized or restored).
//
// The program in outline:
//   WinMain     registers the window class, builds the menu, creates the window and runs the message loop
//   WndProc     the window procedure (CALLBACK = __stdcall): Windows calls it for every message of the window
//                 WM_CREATE         the pens, one per color
//                 WM_LBUTTONDOWN    starts a line: the mouse is captured, so the line goes on outside the window
//                 WM_MOUSEMOVE      adds a point and draws the piece of line at once (GetDC)
//                 WM_LBUTTONUP      ends the line
//                 WM_RBUTTONDOWN    the next color
//                 WM_KEYDOWN        Esc clears
//                 WM_COMMAND        the menu: the low word of wParam is the ID of the entry
//                 WM_PAINT          draws all lines and the line of help at the bottom
//                 WM_DESTROY        deletes the pens and ends the message loop
//
// cbelle gives a program with WinMain and no main the main of C (it calls WinMain), and "#pragma subsystem windows"
// starts it without a console. Only the functions it calls are imported from the DLLs.
//
// targets: windows-x86 windows-x64 windows-arm windows-arm64

#pragma subsystem windows
#include <windows.h>

#define MAX_POINTS 20000

enum {
    ID_NEW = 1, ID_EXIT = 2, ID_COLOR = 10      // ID_COLOR + 0 .. ID_COLOR + COLORS - 1: the entries of Color
};

enum { COLORS = 4 };
const char *color_names[COLORS] = {"&Black", "&Red", "&Green", "B&lue"};
COLORREF colors[COLORS];
HPEN pens[COLORS];

// a point of the picture; start: the first one of a line
struct dot {
    short x, y;
    short color, start;
};
struct dot dots[MAX_POINTS];
int dot_count = 0;
int color = 0;
int drawing = 0;
HMENU color_menu;

// n as decimal digits into text; the length
int number_text(char *text, int n) {
    char digits[12];
    int length = 0, i = 0;
    do {
        digits[length++] = '0' + n % 10;
        n /= 10;
    } while (n > 0);
    while (length > 0) text[i++] = digits[--length];
    text[i] = 0;
    return i;
}

// the place of the mouse is in lParam: x in the low word, y in the high one, each a short (the window may have
// captured the mouse: left of or above it they are negative)
void add_dot(LPARAM lParam, int start) {
    int x = (short)LOWORD(lParam), y = (short)HIWORD(lParam);
    if (dot_count == MAX_POINTS) return;
    dots[dot_count].x = x;
    dots[dot_count].y = y;
    dots[dot_count].color = color;
    dots[dot_count].start = start;
    dot_count++;
}

// the check mark in the menu Color at the current color
void choose_color(int c) {
    CheckMenuItem(color_menu, ID_COLOR + color, MF_UNCHECKED);
    color = c;
    CheckMenuItem(color_menu, ID_COLOR + color, MF_CHECKED);
}

// all lines, then the line of help at the bottom of the window
void paint(HWND hwnd, HDC dc) {
    for (int i = 0; i < dot_count; i++) {
        if (dots[i].start) {
            SelectObject(dc, pens[dots[i].color]);
            MoveToEx(dc, dots[i].x, dots[i].y, NULL);
        }
        LineTo(dc, dots[i].x, dots[i].y);
    }
    char text[120];
    int n = number_text(text, dot_count);
    lstrcpyA(text + n, " points.  Left button: draw, right button: color, Esc: clear");
    RECT r;
    GetClientRect(hwnd, &r);
    r.left += 8;
    r.bottom -= 6;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(128, 128, 128));
    SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    DrawTextA(dc, text, -1, &r, DT_LEFT | DT_SINGLELINE | DT_BOTTOM);
}

// the line of help at the bottom shows the number of points: drawn again
void update_help(HWND hwnd) {
    RECT r;
    GetClientRect(hwnd, &r);
    r.top = r.bottom - 30;
    InvalidateRect(hwnd, &r, TRUE);
}

void clear(HWND hwnd) {
    dot_count = 0;
    InvalidateRect(hwnd, NULL, TRUE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        colors[0] = RGB(0, 0, 0);
        colors[1] = RGB(220, 30, 30);
        colors[2] = RGB(20, 150, 40);
        colors[3] = RGB(30, 80, 220);
        for (int i = 0; i < COLORS; i++) pens[i] = CreatePen(PS_SOLID, 3, colors[i]);
        return 0;
    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        drawing = 1;
        add_dot(lParam, 1);
        return 0;
    case WM_MOUSEMOVE:
        if (drawing && dot_count > 0 && dot_count < MAX_POINTS) {
            HDC dc = GetDC(hwnd);
            SelectObject(dc, pens[color]);
            MoveToEx(dc, dots[dot_count - 1].x, dots[dot_count - 1].y, NULL);
            add_dot(lParam, 0);
            LineTo(dc, dots[dot_count - 1].x, dots[dot_count - 1].y);
            ReleaseDC(hwnd, dc);
        }
        return 0;
    case WM_LBUTTONUP:
        if (drawing) {
            drawing = 0;
            ReleaseCapture();
            update_help(hwnd);
        }
        return 0;
    case WM_RBUTTONDOWN:
        choose_color((color + 1) % COLORS);
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) clear(hwnd);
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_NEW) clear(hwnd);
        else if (id == ID_EXIT) DestroyWindow(hwnd);
        else if (id >= ID_COLOR && id < ID_COLOR + COLORS) choose_color(id - ID_COLOR);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        paint(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        for (int i = 0; i < COLORS; i++) DeleteObject(pens[i]);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show) {
    (void)previous;
    (void)command_line;
    WNDCLASSA wc = {0};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursorA(NULL, IDC_CROSS);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = "cBelleDraw";
    if (!RegisterClassA(&wc)) return 1;

    HMENU file_menu = CreatePopupMenu();
    AppendMenuA(file_menu, MF_STRING, ID_NEW, "&New\tEsc");
    AppendMenuA(file_menu, MF_SEPARATOR, 0, NULL);
    AppendMenuA(file_menu, MF_STRING, ID_EXIT, "E&xit");
    color_menu = CreatePopupMenu();
    for (int i = 0; i < COLORS; i++) AppendMenuA(color_menu, MF_STRING, ID_COLOR + i, color_names[i]);
    HMENU menu = CreateMenu();
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)file_menu, "&File");
    AppendMenuA(menu, MF_POPUP, (UINT_PTR)color_menu, "&Color");
    choose_color(0);

    HWND hwnd = CreateWindowExA(0, "cBelleDraw", "Draw - cBelle", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                720, 520, NULL, menu, instance, NULL);
    if (hwnd == NULL) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
