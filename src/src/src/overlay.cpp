#include "overlay.h"
#include "config.h"
#include <d3d11.h>
#include <dwmapi.h>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static ID3D11Device* dev; static ID3D11DeviceContext* ctx;
static IDXGISwapChain* sc; static ID3D11RenderTargetView* rtv;
HWND ovWnd = nullptr;

static LRESULT CALLBACK WP(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return 1;
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU) return 0; break;
    }
    return DefWindowProcW(h, m, w, l);
}

bool ovInit(HINSTANCE hInst) {
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = WP; wc.hInstance = hInst;
    wc.lpszClassName = L"DivResOverlayWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    ovWnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        wc.lpszClassName, L"DivResOverlay", WS_POPUP,
        0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
        nullptr, nullptr, hInst, nullptr);
    if (!ovWnd) return false;

    SetLayeredWindowAttributes(ovWnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    ShowWindow(ovWnd, SW_SHOW);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.OutputWindow = ovWnd;
    sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx))) return false;

    ID3D11Texture2D* bb = nullptr;
    sc->GetBuffer(0, IID_ID3D11Texture2D, (void**)&bb);
    if (!bb) return false;
    dev->CreateRenderTargetView(bb, nullptr, &rtv);
    bb->Release();

    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(ovWnd);
    ImGui_ImplDX11_Init(dev, ctx);
    return true;
}

void ovShutdown() {
    ImGui_ImplDX11_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext();
    if (rtv) rtv->Release(); if (sc) sc->Release();
    if (ctx) ctx->Release(); if (dev) dev->Release();
    if (ovWnd) DestroyWindow(ovWnd);
}

void ovSetClickThrough(bool on) {
    LONG_PTR ex = GetWindowLongPtrW(ovWnd, GWL_EXSTYLE);
    if (on) ex |= WS_EX_TRANSPARENT; else ex &= ~WS_EX_TRANSPARENT;
    SetWindowLongPtrW(ovWnd, GWL_EXSTYLE, ex);
}

void ovTrackGameWindow(HWND game) {
    if (!game || !ovWnd) return;
    RECT r{};
    GetClientRect(game, &r);
    POINT tl{ r.left, r.top }, br{ r.right, r.bottom };
    ClientToScreen(game, &tl); ClientToScreen(game, &br);
    SetWindowPos(ovWnd, HWND_TOPMOST, tl.x, tl.y, br.x - tl.x, br.y - tl.y,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void ovBegin() {
    ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
    const float clear[4] = { 0, 0, 0, 0 };
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    ctx->ClearRenderTargetView(rtv, clear);
}

void ovEnd() {
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    sc->Present(1, 0);
}
