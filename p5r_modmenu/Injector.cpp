// =============================================================================
//  Injector.cpp  -  スタンドアロンのDLL注入ローダー（別 .exe としてビルド）
// -----------------------------------------------------------------------------
//  Cheat Engine の "Inject DLL" と同じことを行う最小実装：
//    1. P5R.exe のプロセスを探す
//    2. プロセス内に DLL パス文字列を書き込む
//    3. CreateRemoteThread で LoadLibraryA を呼ばせて注入する
//
//  使い方: P5R を起動した状態で  Injector.exe  を実行（要・管理者権限の場合あり）
// =============================================================================
#include <Windows.h>
#include <TlHelp32.h>
#include <iostream>
#include <string>

static DWORD FindProcessId(const wchar_t* exeName) {
    DWORD pid = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName) == 0) { pid = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

int main() {
    const wchar_t* target = L"P5R.exe";

    // DLL のフルパス（Injector.exe と同じフォルダの trainer.dll を想定）
    wchar_t dllPath[MAX_PATH];
    GetFullPathNameW(L"trainer.dll", MAX_PATH, dllPath, nullptr);

    DWORD pid = FindProcessId(target);
    if (!pid) { std::wcerr << L"P5R.exe not found. Launch the game first.\n"; return 1; }

    HANDLE proc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!proc) { std::wcerr << L"OpenProcess failed: " << GetLastError() << L"\n"; return 1; }

    // DLL パス文字列を相手プロセスに確保＆書き込み
    SIZE_T sz = (wcslen(dllPath) + 1) * sizeof(wchar_t);
    LPVOID remote = VirtualAllocEx(proc, nullptr, sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) { std::wcerr << L"VirtualAllocEx failed\n"; CloseHandle(proc); return 1; }
    WriteProcessMemory(proc, remote, dllPath, sz, nullptr);

    // LoadLibraryW を相手プロセスで実行（kernel32 は全プロセス同アドレス）
    auto loadLib = (LPTHREAD_START_ROUTINE)GetProcAddress(
        GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW");

    HANDLE th = CreateRemoteThread(proc, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!th) { std::wcerr << L"CreateRemoteThread failed\n"; VirtualFreeEx(proc, remote, 0, MEM_RELEASE); CloseHandle(proc); return 1; }

    WaitForSingleObject(th, INFINITE);
    std::wcout << L"Injected trainer.dll into P5R.exe (pid " << pid << L")\n";

    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(th);
    CloseHandle(proc);
    return 0;
}
