// AutoResolve.cpp - money via known static address (P5R Steam 1.04).
//   Source: public CT "Static Address Base (Money)[Steam]" = P5R.exe + 0x28551FC
//   Money is a 4-byte int directly at that address (offset +0).
//   No AOB / register capture needed; the static RVA is stable per game version.
#include "AutoResolve.h"
#define NOMINMAX
#include <Windows.h>
#include <cstdio>

namespace {
    const uintptr_t kMoneyRVA = 0x28551FC;   // P5R.exe + this = money (Steam 1.04)

    ResolveState g_state = ResolveState::Idle;
    uintptr_t    g_money = 0;
    char         g_status[192] = "idle";
}

void AutoResolve_Begin() {
    g_state = ResolveState::Scanning;
    g_money = 0;
    sprintf_s(g_status, "resolving static address...");
}

ResolveState AutoResolve_Poll() {
    if (g_state == ResolveState::Scanning) {
        uintptr_t base = (uintptr_t)GetModuleHandleA(nullptr);  // P5R.exe
        if (!base) {
            sprintf_s(g_status, "module base not found");
            g_state = ResolveState::Failed;
            return g_state;
        }
        uintptr_t addr = base + kMoneyRVA;

        // sanity check: the address must be readable
        int v = 0; SIZE_T got = 0;
        if (ReadProcessMemory(GetCurrentProcess(), (void*)addr, &v, 4, &got) && got == 4) {
            g_money = addr;
            sprintf_s(g_status, "OK: money @ %llX (P5R.exe+%llX) = %d",
                      (unsigned long long)addr, (unsigned long long)kMoneyRVA, v);
            g_state = ResolveState::Done;
        } else {
            sprintf_s(g_status, "address not readable - wrong game version?");
            g_state = ResolveState::Failed;
        }
    }
    return g_state;
}

// candidate API kept for ABI compatibility with the UI (single static result)
int AutoResolve_CandidateCount() { return (g_state == ResolveState::Done) ? 1 : 0; }

MoneyCandidate AutoResolve_Candidate(int i) {
    MoneyCandidate c{};
    if (i == 0 && g_money) {
        c.insn  = 0;
        c.addr  = g_money;
        c.reg   = "static";
        ReadProcessMemory(GetCurrentProcess(), (void*)g_money, &c.value, 4, nullptr);
    }
    return c;
}

void AutoResolve_Choose(int) { /* already resolved */ }

uintptr_t   AutoResolve_MoneyAddr() { return g_money; }
const char* AutoResolve_Status()    { return g_status; }
