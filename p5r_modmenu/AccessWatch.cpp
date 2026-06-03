// AccessWatch.cpp - hardware-breakpoint based access watcher.
#include "AccessWatch.h"
#define NOMINMAX
#include <Windows.h>
#include <TlHelp32.h>
#include <Psapi.h>
#include <vector>
#include <mutex>
#include <atomic>
#include <algorithm>
#include <thread>

#pragma comment(lib, "psapi.lib")

namespace {

std::atomic<bool>        g_active{ false };
uintptr_t                g_target = 0;
int                      g_type   = 1;          // 1=write, 3=read/write
PVOID                    g_veh    = nullptr;
std::thread              g_rearm;
std::atomic<bool>        g_rearmRun{ false };

// --- register capture (EXECUTE breakpoint on a single instruction) ---
std::atomic<bool>        g_rcActive{ false };
std::atomic<bool>        g_rcDone{ false };
uintptr_t                g_rcAddr[3] = {0,0,0};
PVOID                    g_rcVeh  = nullptr;
std::mutex               g_rcMtx;
RegSnapshot              g_rcSnap{};
std::thread              g_rcRearm;
std::atomic<bool>        g_rcRearmRun{ false };

std::mutex               g_mtx;
std::vector<AccessHit>   g_hits;

// --- DR7 helpers ----------------------------------------------------------
// Use DR0. Set L0, condition (RW0), and length (LEN0 = 4 bytes => 0b11).
void ArmContext(CONTEXT& c, uintptr_t addr, int type) {
    c.Dr0 = addr;
    // DR7 bits: L0=bit0; RW0=bits16-17; LEN0=bits18-19
    DWORD64 dr7 = c.Dr7;
    dr7 |= (1ull << 0);                 // L0 enable
    dr7 &= ~(0b11ull << 16);
    dr7 &= ~(0b11ull << 18);
    DWORD64 rw = (type == 3) ? 0b11ull  // read/write
                             : 0b01ull; // write
    dr7 |= (rw << 16);
    dr7 |= (0b11ull << 18);             // length = 4 bytes
    c.Dr7 = dr7;
}

void DisarmContext(CONTEXT& c) {
    c.Dr0 = 0;
    c.Dr7 &= ~(1ull << 0);
}

// Apply an arm/disarm operation to every thread in this process.
void ForEachThread(bool arm) {
    DWORD pid = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    THREADENTRY32 te{}; te.dwSize = sizeof(te);
    if (Thread32First(snap, &te)) {
        do {
            if (te.th32OwnerProcessID != pid) continue;
            if (te.th32ThreadID == GetCurrentThreadId()) continue; // skip self
            HANDLE th = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT |
                                   THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
            if (!th) continue;
            SuspendThread(th);
            CONTEXT c{}; c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(th, &c)) {
                if (arm) ArmContext(c, g_target, g_type);
                else     DisarmContext(c);
                SetThreadContext(th, &c);
            }
            ResumeThread(th);
            CloseHandle(th);
        } while (Thread32Next(snap, &te));
    }
    CloseHandle(snap);
}

void FillModuleInfo(AccessHit& h) {
    h.moduleBase = 0;
    h.moduleName[0] = '\0';
    HMODULE mods[512]; DWORD needed = 0;
    HANDLE proc = GetCurrentProcess();
    if (EnumProcessModules(proc, mods, sizeof(mods), &needed)) {
        size_t n = needed / sizeof(HMODULE);
        for (size_t i = 0; i < n; ++i) {
            MODULEINFO mi{};
            if (GetModuleInformation(proc, mods[i], &mi, sizeof(mi))) {
                uintptr_t b = (uintptr_t)mi.lpBaseOfDll;
                uintptr_t e = b + mi.SizeOfImage;
                if (h.insnAddr >= b && h.insnAddr < e) {
                    h.moduleBase = b;
                    GetModuleBaseNameA(proc, mods[i], h.moduleName, sizeof(h.moduleName));
                    return;
                }
            }
        }
    }
}

// SEH-isolated copy (no C++ objects here, so __try is allowed)
static void SafeCopyBytes(uint8_t* dst, const void* src, size_t n) {
    __try {
        memcpy(dst, src, n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        memset(dst, 0, n);
    }
}

// Arm DR1/DR2/DR3 as EXECUTE breakpoints at g_rcAddr[0..2].
static void ArmExecContext(CONTEXT& c) {
    DWORD64 dr7 = c.Dr7;
    // slot 0 -> DR1 (L1 bit2, RW1 bits20-21, LEN1 bits22-23)
    if (g_rcAddr[0]) { c.Dr1 = g_rcAddr[0]; dr7 |= (1ull<<2);
                       dr7 &= ~(0b11ull<<20); dr7 &= ~(0b11ull<<22); }
    // slot 1 -> DR2 (L2 bit4, RW2 bits24-25, LEN2 bits26-27)
    if (g_rcAddr[1]) { c.Dr2 = g_rcAddr[1]; dr7 |= (1ull<<4);
                       dr7 &= ~(0b11ull<<24); dr7 &= ~(0b11ull<<26); }
    // slot 2 -> DR3 (L3 bit6, RW3 bits28-29, LEN3 bits30-31)
    if (g_rcAddr[2]) { c.Dr3 = g_rcAddr[2]; dr7 |= (1ull<<6);
                       dr7 &= ~(0b11ull<<28); dr7 &= ~(0b11ull<<30); }
    c.Dr7 = dr7;
}
static void DisarmExecContext(CONTEXT& c) {
    c.Dr1 = c.Dr2 = c.Dr3 = 0;
    c.Dr7 &= ~((1ull<<2) | (1ull<<4) | (1ull<<6));
}
static void ForEachThreadExec(bool arm) {
    DWORD pid = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    THREADENTRY32 te{}; te.dwSize = sizeof(te);
    if (Thread32First(snap, &te)) {
        do {
            if (te.th32OwnerProcessID != pid) continue;
            if (te.th32ThreadID == GetCurrentThreadId()) continue;
            HANDLE th = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT |
                                   THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
            if (!th) continue;
            SuspendThread(th);
            CONTEXT c{}; c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(th, &c)) {
                if (arm) ArmExecContext(c);
                else     DisarmExecContext(c);
                SetThreadContext(th, &c);
            }
            ResumeThread(th);
            CloseHandle(th);
        } while (Thread32Next(snap, &te));
    }
    CloseHandle(snap);
}

LONG CALLBACK RcHandler(EXCEPTION_POINTERS* ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP)
        return EXCEPTION_CONTINUE_SEARCH;
    if (!g_rcActive) return EXCEPTION_CONTINUE_SEARCH;

    CONTEXT* c = ep->ContextRecord;
    c->Dr6 = 0;
    uintptr_t rip = (uintptr_t)c->Rip;
    bool isOurs = (rip == g_rcAddr[0] || rip == g_rcAddr[1] || rip == g_rcAddr[2]);
    if (isOurs && !g_rcDone) {
        std::lock_guard<std::mutex> lk(g_rcMtx);
        g_rcSnap.valid = true;
        g_rcSnap.rax = c->Rax; g_rcSnap.rbx = c->Rbx; g_rcSnap.rcx = c->Rcx;
        g_rcSnap.rdx = c->Rdx; g_rcSnap.rsi = c->Rsi; g_rcSnap.rdi = c->Rdi;
        g_rcSnap.rbp = c->Rbp; g_rcSnap.rsp = c->Rsp;
        g_rcSnap.r8  = c->R8;  g_rcSnap.r9  = c->R9;  g_rcSnap.r10 = c->R10;
        g_rcSnap.r11 = c->R11; g_rcSnap.r12 = c->R12; g_rcSnap.r13 = c->R13;
        g_rcSnap.r14 = c->R14; g_rcSnap.r15 = c->R15; g_rcSnap.rip = c->Rip;
        g_rcDone = true;
        // disarm this thread immediately; rearm loop / Stop handles the rest
        DisarmExecContext(*c);
        c->EFlags |= 0x10000; // RF
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    c->EFlags |= 0x10000;
    return EXCEPTION_CONTINUE_EXECUTION;
}

LONG CALLBACK VehHandler(EXCEPTION_POINTERS* ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP)
        return EXCEPTION_CONTINUE_SEARCH;
    if (!g_active) return EXCEPTION_CONTINUE_SEARCH;

    CONTEXT* c = ep->ContextRecord;
    // A DR0 hit triggers a single-step exception; RIP points at the instruction.
    uintptr_t insn = (uintptr_t)c->Rip;
    c->Dr6 = 0;   // clear debug status

    {
        std::lock_guard<std::mutex> lk(g_mtx);
        auto it = std::find_if(g_hits.begin(), g_hits.end(),
                               [&](const AccessHit& a){ return a.insnAddr == insn; });
        if (it != g_hits.end()) {
            it->hitCount++;
        } else if (g_hits.size() < 64) {
            AccessHit h{};
            h.insnAddr = insn;
            h.hitCount = 1;
            SafeCopyBytes(h.bytes, (void*)insn, 16);
            FillModuleInfo(h);
            g_hits.push_back(h);
        }
    }

    // Resume execution past the breakpoint.
    // Set Resume Flag (RF) so we don't immediately re-trigger on the same insn.
    c->EFlags |= 0x10000; // RF
    return EXCEPTION_CONTINUE_EXECUTION;
}

} // namespace

bool AccessWatch_Start(uintptr_t targetAddr, int type) {
    if (g_active) AccessWatch_Stop();
    g_target = targetAddr;
    g_type   = (type == 3) ? 3 : 1;

    { std::lock_guard<std::mutex> lk(g_mtx); g_hits.clear(); }

    g_veh = AddVectoredExceptionHandler(1, VehHandler);
    if (!g_veh) return false;

    g_active = true;
    ForEachThread(true);   // arm DR0 on existing threads now

    // Continuously re-arm: catches threads created after watch start.
    g_rearmRun = true;
    g_rearm = std::thread([](){
        while (g_rearmRun) {
            ForEachThread(true);
            Sleep(400);
        }
    });
    g_rearm.detach();
    return true;
}

void AccessWatch_Stop() {
    if (!g_active) return;
    g_rearmRun = false;
    Sleep(450);            // let re-arm loop exit
    g_active = false;
    ForEachThread(false);  // disarm
    if (g_veh) { RemoveVectoredExceptionHandler(g_veh); g_veh = nullptr; }
}

bool AccessWatch_IsActive() { return g_active.load(); }

size_t AccessWatch_GetHits(AccessHit* out, size_t maxOut) {
    std::lock_guard<std::mutex> lk(g_mtx);
    size_t n = std::min(maxOut, g_hits.size());
    for (size_t i = 0; i < n; ++i) out[i] = g_hits[i];
    return n;
}

void AccessWatch_Clear() {
    std::lock_guard<std::mutex> lk(g_mtx);
    g_hits.clear();
}


bool RegCapture_Start(uintptr_t insnAddr) {
    return RegCapture_StartMulti(insnAddr, 0, 0);
}

bool RegCapture_StartMulti(uintptr_t a, uintptr_t b, uintptr_t c) {
    RegCapture_Stop();
    g_rcAddr[0] = a; g_rcAddr[1] = b; g_rcAddr[2] = c;
    { std::lock_guard<std::mutex> lk(g_rcMtx); g_rcSnap = RegSnapshot{}; }
    g_rcDone   = false;
    g_rcVeh = AddVectoredExceptionHandler(1, RcHandler);
    if (!g_rcVeh) return false;
    g_rcActive = true;
    ForEachThreadExec(true);
    g_rcRearmRun = true;
    g_rcRearm = std::thread([](){
        while (g_rcRearmRun && !g_rcDone) { ForEachThreadExec(true); Sleep(300); }
    });
    g_rcRearm.detach();
    return true;
}

void RegCapture_Stop() {
    if (!g_rcActive) return;
    g_rcRearmRun = false;
    Sleep(350);
    g_rcActive = false;
    ForEachThreadExec(false);
    if (g_rcVeh) { RemoveVectoredExceptionHandler(g_rcVeh); g_rcVeh = nullptr; }
}

bool RegCapture_Done() { return g_rcDone.load(); }

RegSnapshot RegCapture_Get() {
    std::lock_guard<std::mutex> lk(g_rcMtx);
    return g_rcSnap;
}

