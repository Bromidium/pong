#define UNICODE
#define _UNICODE
#include "ui.h"
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <wchar.h>      
#include <stdbool.h>    

#define WIN_CLASS TEXT("PongWin32")
#define WIN_TITLE TEXT("Win32 Pong (C99)")
#define GAME_W    800
#define GAME_H    600

// минимально необходимые static внутри модуля
static bool    g_keys[256] = { 0 };
static HDC     g_hdcBack = NULL;
static HBITMAP g_hbmBack = NULL;
static HBITMAP g_hbmOld = NULL;

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN:
    case WM_KEYUP:
        if (wParam < 256) g_keys[wParam] = (msg == WM_KEYDOWN);
        return 0;

    case WM_SIZE: {
        // очистка старого буфера 
        if (g_hdcBack) {
            if (g_hbmOld) SelectObject(g_hdcBack, g_hbmOld);
            DeleteDC(g_hdcBack);
            g_hdcBack = NULL;
        }
        if (g_hbmBack) {
            DeleteObject(g_hbmBack);
            g_hbmBack = NULL;
        }
        g_hbmOld = NULL;

        int w = LOWORD(lParam);
        int h = HIWORD(lParam);
        HDC hdc = GetDC(hwnd);
        if (hdc) {
            g_hdcBack = CreateCompatibleDC(hdc);
            if (g_hdcBack) {
                g_hbmBack = CreateCompatibleBitmap(hdc, w, h);
                if (g_hbmBack) g_hbmOld = (HBITMAP)SelectObject(g_hdcBack, g_hbmBack);
            }
            ReleaseDC(hwnd, hdc);
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_hdcBack) {
            if (g_hbmOld) SelectObject(g_hdcBack, g_hbmOld);
            DeleteDC(g_hdcBack);
        }
        if (g_hbmBack) DeleteObject(g_hbmBack);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static void render(const GameState* state, HDC hdcDest, int w, int h) {
    // фон 
    HBRUSH hBg = CreateSolidBrush(RGB(40, 20, 35));  
    RECT rc = { 0, 0, w, h };
    FillRect(hdcDest, &rc, hBg);
    DeleteObject(hBg);

    // центральная линия 
    HPEN hLine = CreatePen(PS_DASH, 2, RGB(180, 100, 140));  
    HGDIOBJ hOldPen = SelectObject(hdcDest, hLine);
    MoveToEx(hdcDest, w / 2, 0, NULL);
    LineTo(hdcDest, w / 2, h);
    SelectObject(hdcDest, hOldPen);
    DeleteObject(hLine);

    // ракетки 
    HBRUSH hPad = CreateSolidBrush(RGB(255, 180, 210));  
    RECT r;
    r.left = 30; r.top = (LONG)state->player_y;
    r.right = r.left + 15; r.bottom = r.top + 80;
    FillRect(hdcDest, &r, hPad);
    r.left = w - 30 - 15; r.top = (LONG)state->ai_y;
    r.right = r.left + 15; r.bottom = r.top + 80;
    FillRect(hdcDest, &r, hPad);
    DeleteObject(hPad);

    // мяч 
    HBRUSH hBall = CreateSolidBrush(RGB(255, 100, 150));
    HGDIOBJ hOldBrush = SelectObject(hdcDest, hBall);
    Ellipse(hdcDest,
        (int)(state->ball_x - 8), (int)(state->ball_y - 8),
        (int)(state->ball_x + 8), (int)(state->ball_y + 8));
    SelectObject(hdcDest, hOldBrush);
    DeleteObject(hBall);

    // счёт 
    SetBkMode(hdcDest, TRANSPARENT);
    SetTextColor(hdcDest, RGB(255, 220, 235));
    HFONT hFont = CreateFontW(40, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Arial");
    HGDIOBJ hOldFont = SelectObject(hdcDest, hFont);

    wchar_t txt[16];
    swprintf(txt, sizeof(txt) / sizeof(wchar_t), L"%d", state->player_score);
    TextOutW(hdcDest, w / 4 - 10, 20, txt, (int)wcslen(txt));

    swprintf(txt, sizeof(txt) / sizeof(wchar_t), L"%d", state->ai_score);
    TextOutW(hdcDest, 3 * w / 4 - 10, 20, txt, (int)wcslen(txt));

    SelectObject(hdcDest, hOldFont);
    DeleteObject(hFont);
}

int ui_run(void) {
    srand((unsigned int)time(NULL));

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = WIN_CLASS;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    if (!RegisterClassW(&wc)) return 1;

    HWND hwnd = CreateWindowW(WIN_CLASS, WIN_TITLE,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        GAME_W, GAME_H,
        NULL, NULL, GetModuleHandle(NULL), NULL);
    if (!hwnd) return 1;

    // центрирование окна 
    RECT wr; GetWindowRect(hwnd, &wr);
    int cx = (GetSystemMetrics(SM_CXSCREEN) - (wr.right - wr.left)) / 2;
    int cy = (GetSystemMetrics(SM_CYSCREEN) - (wr.bottom - wr.top)) / 2;
    MoveWindow(hwnd, cx, cy, wr.right - wr.left, wr.bottom - wr.top, TRUE);

    GameState state = { 0 };
    core_init(&state, GAME_W, GAME_H);

    // инициализация буфера под клиентскую область 
    RECT client; GetClientRect(hwnd, &client);
    SendMessage(hwnd, WM_SIZE, 0, MAKELPARAM(client.right, client.bottom));

    // таймеры фиксированного шага 
    LARGE_INTEGER freq, prev;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    const double DT_FIXED = 1.0 / 60.0;
    double accumulator = 0.0;
    MSG msg = { 0 };
    bool running = true;

    while (running) {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (!running) break;

        // расчёт дельты времени 
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        double frame_dt = (double)(now.QuadPart - prev.QuadPart) / (double)freq.QuadPart;
        prev = now;
        if (frame_dt > 0.25) frame_dt = 0.25; // защита от "спирали смерти" 
        accumulator += frame_dt;

        // синхронизация логических размеров с реальным окном 
        GetClientRect(hwnd, &client);
        state.width = client.right;
        state.height = client.bottom;

        // фиксированный шаг физики (ТОЛЬКО ОДИН РАЗ) 
        while (accumulator >= DT_FIXED) {
            core_handle_input(&state, g_keys, (float)DT_FIXED);
            core_update(&state, (float)DT_FIXED);
            accumulator -= DT_FIXED;
        }

        // рендеринг на backbuffer      вывод на экран 
        if (g_hdcBack && g_hbmBack) {
            render(&state, g_hdcBack, client.right, client.bottom);
            HDC hdcScreen = GetDC(hwnd);
            if (hdcScreen) {
                BitBlt(hdcScreen, 0, 0, client.right, client.bottom, g_hdcBack, 0, 0, SRCCOPY);
                ReleaseDC(hwnd, hdcScreen);
            }
        }
    }
    return (int)msg.wParam;
}