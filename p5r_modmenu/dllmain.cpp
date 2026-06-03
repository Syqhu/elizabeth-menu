// dllmain.cpp - production build with Infinite HP/SP tick
#include <Windows.h>
#include "GameValues.h"

extern void SetupModMenuStyle();
extern void RenderModMenu(bool* p_open);
extern bool Trainer_ResolveBase();
extern bool Hook_Init();
extern void Hook_RestoreWndProc();   // PresentHook.cpp

bool g_menuOpen = false;
static bool g_styleReady = false;

// Infinite toggles (set from the UI in p5r_modmenu_ui.cpp)
bool g_infHP = false;
bool g_infSP = false;

// Called from the WndProc hook (INSERT) to toggle the menu.
void ToggleMenu() {
    g_menuOpen = !g_menuOpen;
}

// Called every frame from the Present hook.
void OnFrame() {
    if (!g_styleReady) { SetupModMenuStyle(); g_styleReady = true; }

    if (g_infHP) {
        int v = 0;
        if (GV::Read(GV::kCurHP_RVA, v) && v >= 0)
            GV::Write(GV::kCurHP_RVA, 9999);
    }
    if (g_infSP) {
        int v = 0;
        if (GV::Read(GV::kCurSP_RVA, v) && v >= 0)
            GV::Write(GV::kCurSP_RVA, 999);
    }

    if (g_menuOpen) RenderModMenu(&g_menuOpen);
}

DWORD WINAPI MainThread(LPVOID hModule) {
    if (!Hook_Init()) {
        FreeLibraryAndExitThread(reinterpret_cast<HMODULE>(hModule), 0);
        return 0;
    }
    Trainer_ResolveBase();

    // INSERT is now handled in the WndProc hook (ToggleMenu).
    // This thread only watches END to unload.
    while (true) {
        if (GetAsyncKeyState(VK_END) & 1)
            break;
        Sleep(10);
    }
    Hook_RestoreWndProc();   // restore game's WndProc before unload
    FreeLibraryAndExitThread(reinterpret_cast<HMODULE>(hModule), 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
    }
    return TRUE;
}
