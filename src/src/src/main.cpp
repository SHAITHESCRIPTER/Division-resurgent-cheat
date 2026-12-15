#include <windows.h>
#include <thread>
#include <chrono>
#include "mem.h"
#include "config.h"
#include "overlay.h"
#include "features.h"

static HWND gameWnd = nullptr;
static bool menuWasOpen = true;

static BOOL CALLBACK enumWnd(HWND h, LPARAM) {
    DWORD p = 0;
    GetWindowThreadProcessId(h, &p);
    if (p != mem::pid || !IsWindowVisible(h)) return TRUE;
    RECT r{};
    GetClientRect(h, &r);
    if (r.right - r.left < 200) return TRUE;
    gameWnd = h;
    return FALSE;
}

static void logicThread() {
    using namespace std::chrono;
    auto lastScan = steady_clock::now();
    while (true) {
        if (mem::proc) {
            if (steady_clock::now() - lastScan > milliseconds(400)) {
                feat::getLocal();
                feat::scanActors();
                lastScan = steady_clock::now();
            }
            feat::readPov();
            feat::aimbot();
            feat::autoJump();
        }
        std::this_thread::sleep_for(milliseconds(4));
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    cfgLoad("DivResOverlay.ini");
    if (!ovInit(hInst)) {
        MessageBoxW(nullptr, L"Overlay init failed", L"Error", MB_ICONERROR);
        return 1;
    }
    std::thread(logicThread).detach();

    bool resolved = false;
    MSG msg{};
    while (msg.message != WM_QUIT) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (GetAsyncKeyState(VK_INSERT) & 1) cfg.showMenu = !cfg.showMenu;
        if (GetAsyncKeyState(VK_END) & 1) break;

        if (!mem::proc) {
            if (!mem::attach(cfg.procName.c_str())) { Sleep(600); continue; }
            gameWnd = nullptr;
            EnumWindows(enumWnd, 0);
            resolved = false;
        }
        if (!resolved) resolved = feat::resolve();
        if (gameWnd) ovTrackGameWindow(gameWnd);
        if (cfg.showMenu != menuWasOpen) {
            ovSetClickThrough(!cfg.showMenu);
            menuWasOpen = cfg.showMenu;
        }

        ovBegin();
        feat::menu();
        feat::render();
        ovEnd();
    }

    cfgSave("DivResOverlay.ini");
    ovShutdown();
    return 0;
}
