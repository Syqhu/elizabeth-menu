// PresentHook.cpp - D3D11 Present hook + ImGui (Win32 backend, WndProc hook).
// Uses ImGui_ImplWin32 + a subclassed WndProc so IME / Japanese text input works
// in InputText fields. While the menu is open, input is swallowed from the game;
// while closed, messages pass through to the original WndProc.
#include <Windows.h>
#include <cstring>
#include <d3d11.h>
#include <dxgi.h>
#include <imm.h>
#include <cstdio>
#include "MinHook.h"
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include "GifIcon.h"
#include "resource.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwmapi.lib")   // required by imgui_impl_win32
#pragma comment(lib, "imm32.lib")    // IME enable/disable

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

extern void OnFrame();
extern bool g_menuOpen;
extern void ToggleMenu();

typedef HRESULT(__stdcall* Present_t)(IDXGISwapChain*, UINT, UINT);
static Present_t             oPresent  = nullptr;
static bool                  g_init    = false;
static HWND                  g_hwnd    = nullptr;
static ID3D11Device*         g_device  = nullptr;
static ID3D11DeviceContext*  g_context = nullptr;
static WNDPROC               oWndProc  = nullptr;

static void L(const char* msg) {
    char path[MAX_PATH];
    DWORD n = GetTempPathA(MAX_PATH, path);
    if (n == 0 || n > MAX_PATH) return;
    strcat_s(path, "p5r_hook.txt");
    FILE* f = nullptr;
    fopen_s(&f, path, "a");
    if (f) { fprintf(f, "%s\n", msg); fclose(f); }
}

// P5R disables IME on its window (ImmAssociateContext(hwnd, NULL)) so that the
// game never pops an IME. To allow Japanese input in our menu we re-enable IME
// while the menu is open, and restore the disabled state when it closes.
static HIMC s_savedImc   = nullptr;   // saved IME context handle
static bool s_imeEnabled = false;

static void EnableImeForMenu(HWND hWnd, bool enable) {
    if (enable && !s_imeEnabled) {
        // Re-associate a fresh IME context with the window.
        ImmAssociateContextEx(hWnd, nullptr, IACE_DEFAULT);
        s_imeEnabled = true;
    } else if (!enable && s_imeEnabled) {
        // Detach IME again (back to the game's no-IME state).
        ImmAssociateContextEx(hWnd, nullptr, 0);
        s_imeEnabled = false;
    }
}

// Subclassed WndProc: feeds messages to ImGui (enables IME/JP), toggles menu
// on INSERT, and swallows input from the game while the menu is open.
static LRESULT __stdcall hkWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && wParam == VK_INSERT) {
        ToggleMenu();
        return 0;
    }

    // Feed the message to ImGui's backend first.
    if (g_init) {
        LRESULT r = ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
        if (r)
            return r;   // backend consumed it (returned non-zero)
    }

    // Menu open: handle messages the backend returned 0 for but we must not
    // forward to the game.
    if (g_menuOpen) {
        switch (msg) {
            // Mouse + raw keys: block so the game doesn't react.
            case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP:
            case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_MBUTTONDOWN:
            case WM_MBUTTONUP: case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYDOWN: case WM_SYSKEYUP:
            case WM_SETCURSOR:
                return TRUE;
            // ImGui consumed these into its text buffer but returns 0 for them.
            // Block here so the game's WndProc doesn't enter the char a 2nd time.
            case WM_CHAR: case WM_IME_CHAR: case WM_UNICHAR:
                return TRUE;
            default:
                break;
        }
    }

    return CallWindowProcW(oWndProc, hWnd, msg, wParam, lParam);
}

static HRESULT __stdcall hkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    static int frame = 0;

    if (!g_init) {
        L("A: enter init");
        if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_device)))
            return oPresent(sc, sync, flags);
        g_device->GetImmediateContext(&g_context);

        DXGI_SWAP_CHAIN_DESC sd{};
        sc->GetDesc(&sd);
        g_hwnd = sd.OutputWindow;

        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;

        {
            char win[MAX_PATH] = {0};
            GetWindowsDirectoryA(win, MAX_PATH);
            char fontPath[MAX_PATH] = {0};
            sprintf_s(fontPath, "%s\\Fonts\\meiryo.ttc", win);
            io.Fonts->AddFontFromFileTTF(
                fontPath, 18.0f, nullptr,
                io.Fonts->GetGlyphRangesJapanese());
            io.Fonts->AddFontDefault();
        }

        ImGui_ImplWin32_Init(g_hwnd);
        ImGui_ImplDX11_Init(g_device, g_context);

        // Load the embedded animated GIF menu icon (optional; ignored if absent).
        GifIcon_LoadFromResource(g_device, IDR_MENU_GIF);

        oWndProc = (WNDPROC)SetWindowLongPtrW(
            g_hwnd, GWLP_WNDPROC, (LONG_PTR)hkWndProc);

        L("G: DX11 + Win32 init ok");
        g_init = true;
    }

    ID3D11Texture2D* back = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    if (SUCCEEDED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back)) && back) {
        g_device->CreateRenderTargetView(back, nullptr, &rtv);
        back->Release();
    }
    if (!rtv) return oPresent(sc, sync, flags);

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGui::GetIO().MouseDrawCursor = g_menuOpen;

    // IME is intentionally NOT enabled: search works via romaji (see Romaji.h),
    // so users type ASCII and still match Japanese names. This avoids IME issues.
    // EnableImeForMenu(g_hwnd, g_menuOpen);

    OnFrame();
    // (GIF icon is drawn inside the menu in p5r_modmenu_ui.cpp)

    ImGui::Render();

    ID3D11RenderTargetView* savedRTV = nullptr;
    ID3D11DepthStencilView* savedDSV = nullptr;
    g_context->OMGetRenderTargets(1, &savedRTV, &savedDSV);
    g_context->OMSetRenderTargets(1, &rtv, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    g_context->OMSetRenderTargets(1, &savedRTV, savedDSV);
    if (savedRTV) savedRTV->Release();
    if (savedDSV) savedDSV->Release();

    rtv->Release();

    if (frame < 5) { char b[32]; sprintf_s(b, "frame %d ok", frame); L(b); }
    frame++;
    return oPresent(sc, sync, flags);
}

static void* GetPresentAddress() {
    WNDCLASSEXA wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = DefWindowProcA;
    wc.hInstance     = GetModuleHandleA(nullptr);
    wc.lpszClassName = "DXGIDummy_sekaikaeru";
    RegisterClassExA(&wc);
    HWND hwnd = CreateWindowA(wc.lpszClassName, "D", WS_POPUP,
                              0, 0, 2, 2, nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd) { UnregisterClassA(wc.lpszClassName, wc.hInstance); return nullptr; }

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount       = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow      = hwnd;
    sd.SampleDesc.Count  = 1;
    sd.Windowed          = TRUE;
    sd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL want[] = { D3D_FEATURE_LEVEL_11_0 };
    D3D_FEATURE_LEVEL    fl;
    ID3D11Device*        dev  = nullptr;
    ID3D11DeviceContext* ctx  = nullptr;
    IDXGISwapChain*      swap = nullptr;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
        want, 1, D3D11_SDK_VERSION, &sd, &swap, &dev, &fl, &ctx);

    void* addr = nullptr;
    if (SUCCEEDED(hr) && swap) {
        void** vtbl = *reinterpret_cast<void***>(swap);
        addr = vtbl[8];
        swap->Release(); dev->Release(); ctx->Release();
    }
    DestroyWindow(hwnd);
    UnregisterClassA(wc.lpszClassName, wc.hInstance);
    return addr;
}

bool Hook_Init() {
    void* present = GetPresentAddress();
    if (!present) return false;
    if (MH_Initialize() != MH_OK) return false;
    if (MH_CreateHook(present, &hkPresent, reinterpret_cast<void**>(&oPresent)) != MH_OK) return false;
    if (MH_EnableHook(present) != MH_OK) return false;
    return true;
}

void Hook_RestoreWndProc() {
    GifIcon_Release();
    if (oWndProc && g_hwnd) {
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)oWndProc);
        oWndProc = nullptr;
    }
}
