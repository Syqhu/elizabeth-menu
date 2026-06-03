// =============================================================================
//  BattleHooks.cpp  -  Battle EXP multiplier hooks (Joker / Party)
// -----------------------------------------------------------------------------
//  Mid-function hooks using a near-trampoline so a 5-byte rel32 jmp can reach
//  the asm stub even though the DLL is loaded far (>2GB) from P5R.exe.
//  Stubs live in BattleHooksAsm.asm. Logic ported from bbfox's P5R.CT.
//  Multiplier is integer x100: 100 = 1x, 500 = 5x, 1000 = 10x.
// =============================================================================
#include "AobScan.h"   // AOB_Scan
#include <cstdint>
#include <Windows.h>
#include <cstring>
#include <cstdio>
#include <cstdarg>

// --- asm stubs & shared extern vars ---
extern "C" void JokerXpStub();
extern "C" void PartyXpStub();
extern "C" int      g_jokerXpMul    = 100;
extern "C" uint64_t g_jokerXpReturn = 0;
extern "C" int      g_partyXpMul    = 100;
extern "C" uint64_t g_partyXpReturn = 0;

// --- debug log (low frequency: install events only) ---
static void BHLog(const char* fmt, ...) {
    char buf[256];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
    char path[MAX_PATH];
    DWORD n = GetTempPathA(MAX_PATH, path);
    if (n == 0 || n > MAX_PATH) return;
    strcat_s(path, "p5r_battlehook.txt");
    FILE* f = nullptr;
    fopen_s(&f, path, "a");
    if (f) { fprintf(f, "%s\n", buf); fclose(f); }
}

// =============================================================================
//  Shared helpers
// =============================================================================

// Allocate executable memory within +/-2GB of target (for rel32 trampoline).
static void* AllocNear(uintptr_t target, size_t size) {
    SYSTEM_INFO si; GetSystemInfo(&si);
    uintptr_t gran = si.dwAllocationGranularity;
    uintptr_t start = (target > 0x40000000ULL) ? (target - 0x40000000ULL) : 0x10000;
    uintptr_t endA  = target + 0x40000000ULL;
    for (uintptr_t p = (start + gran - 1) & ~(gran - 1); p < endA; p += gran) {
        void* mem = VirtualAlloc((void*)p, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (mem) return mem;
    }
    return VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
}

// Write a 5-byte rel32 jmp at 'at' to 'target', padding to 'stolen' with NOPs.
static bool WriteJmp5(uintptr_t at, void* target, size_t stolen) {
    int64_t rel = (int64_t)((uintptr_t)target) - (int64_t)(at + 5);
    if (rel > 0x7FFFFFFF || rel < -0x80000000LL) return false;
    uint8_t buf[16];
    buf[0] = 0xE9;
    *reinterpret_cast<int32_t*>(buf + 1) = (int32_t)rel;
    for (size_t i = 5; i < stolen; ++i) buf[i] = 0x90;
    DWORD old;
    VirtualProtect((void*)at, stolen, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)at, buf, stolen);
    VirtualProtect((void*)at, stolen, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)at, stolen);
    return true;
}

// Build a 14-byte absolute jmp trampoline to 'dest' at 'tramp'.
static void WriteAbsTrampoline(uint8_t* tramp, void* dest) {
    uint8_t tr[14] = { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00 };
    *reinterpret_cast<uint64_t*>(tr + 6) = (uint64_t)dest;
    memcpy(tramp, tr, sizeof(tr));
    FlushInstructionCache(GetCurrentProcess(), tramp, sizeof(tr));
}

// =============================================================================
//  Joker EXP multiplier
//  inject P5R.exe+B4BBDE: 48 8B F2 03 59 04 (mov rsi,rdx / add ebx,[rcx+04])
//  steal 6 bytes; EXP at [rcx+04].
// =============================================================================
static uintptr_t s_jokerInject = 0;
static uint8_t   s_jokerBackup[6] = {0};
static bool      s_jokerInstalled = false;
static uint8_t*  s_jokerTramp = nullptr;

bool BattleHook_InstallJokerXP() {
    if (s_jokerInstalled) return true;
    uintptr_t addr = AOB_Scan("48 8B F2 03 59 04");
    if (!addr) {
        uintptr_t pre = AOB_Scan("8B 1D ?? ?? ?? ?? 48 8B F2 03 59 04");
        if (pre) addr = pre + 6;
    }
    if (!addr) { BHLog("[JokerXP] AOB not found"); return false; }
    BHLog("[JokerXP] inject @ %p", (void*)addr);

    s_jokerInject   = addr;
    g_jokerXpReturn = (uint64_t)(addr + 6);
    memcpy(s_jokerBackup, (void*)addr, 6);

    s_jokerTramp = (uint8_t*)AllocNear(addr, 32);
    if (!s_jokerTramp) { BHLog("[JokerXP] AllocNear failed"); return false; }
    WriteAbsTrampoline(s_jokerTramp, (void*)&JokerXpStub);

    if (!WriteJmp5(addr, s_jokerTramp, 6)) { BHLog("[JokerXP] WriteJmp5 FAILED"); return false; }
    s_jokerInstalled = true;
    BHLog("[JokerXP] hook installed OK");
    return true;
}

void BattleHook_UninstallJokerXP() {
    if (!s_jokerInstalled) return;
    DWORD old;
    VirtualProtect((void*)s_jokerInject, 6, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)s_jokerInject, s_jokerBackup, 6);
    VirtualProtect((void*)s_jokerInject, 6, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)s_jokerInject, 6);
    if (s_jokerTramp) { VirtualFree(s_jokerTramp, 0, MEM_RELEASE); s_jokerTramp = nullptr; }
    s_jokerInstalled = false;
}

bool BattleHook_JokerXP_IsOn() { return s_jokerInstalled; }

// =============================================================================
//  Party EXP multiplier
//  inject P5R.exe+B4BDDC: 46 01 54 02 4C (add [rdx+r8+4C],r10d)
//  steal 5 bytes; party EXP in r10d.
// =============================================================================
static uintptr_t s_partyInject = 0;
static uint8_t   s_partyBackup[5] = {0};
static bool      s_partyInstalled = false;
static uint8_t*  s_partyTramp = nullptr;

bool BattleHook_InstallPartyXP() {
    if (s_partyInstalled) return true;
    uintptr_t addr = AOB_Scan("46 01 54 02 4C");
    if (!addr) { BHLog("[PartyXP] AOB not found"); return false; }
    BHLog("[PartyXP] inject @ %p", (void*)addr);

    s_partyInject   = addr;
    g_partyXpReturn = (uint64_t)(addr + 5);
    memcpy(s_partyBackup, (void*)addr, 5);

    s_partyTramp = (uint8_t*)AllocNear(addr, 32);
    if (!s_partyTramp) { BHLog("[PartyXP] AllocNear failed"); return false; }
    WriteAbsTrampoline(s_partyTramp, (void*)&PartyXpStub);

    if (!WriteJmp5(addr, s_partyTramp, 5)) { BHLog("[PartyXP] WriteJmp5 FAILED"); return false; }
    s_partyInstalled = true;
    BHLog("[PartyXP] hook installed OK");
    return true;
}

void BattleHook_UninstallPartyXP() {
    if (!s_partyInstalled) return;
    DWORD old;
    VirtualProtect((void*)s_partyInject, 5, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)s_partyInject, s_partyBackup, 5);
    VirtualProtect((void*)s_partyInject, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)s_partyInject, 5);
    if (s_partyTramp) { VirtualFree(s_partyTramp, 0, MEM_RELEASE); s_partyTramp = nullptr; }
    s_partyInstalled = false;
}

bool BattleHook_PartyXP_IsOn() { return s_partyInstalled; }

// =============================================================================
//  Money multiplier  (inject B4BC95, steal 6, money at [rsi+08])
// =============================================================================
extern "C" void MoneyStub();
extern "C" int      g_moneyMul    = 100;
extern "C" uint64_t g_moneyReturn = 0;
static uintptr_t s_moneyInject = 0;
static uint8_t   s_moneyBackup[6] = {0};
static bool      s_moneyInstalled = false;
static uint8_t*  s_moneyTramp = nullptr;

bool BattleHook_InstallMoney() {
    if (s_moneyInstalled) return true;
    uintptr_t addr = AOB_Scan("8B 46 10 03 46 08");
    if (!addr) { BHLog("[Money] AOB not found"); return false; }
    BHLog("[Money] inject @ %p", (void*)addr);
    s_moneyInject = addr;
    g_moneyReturn = (uint64_t)(addr + 6);
    memcpy(s_moneyBackup, (void*)addr, 6);
    s_moneyTramp = (uint8_t*)AllocNear(addr, 32);
    if (!s_moneyTramp) { BHLog("[Money] AllocNear failed"); return false; }
    WriteAbsTrampoline(s_moneyTramp, (void*)&MoneyStub);
    if (!WriteJmp5(addr, s_moneyTramp, 6)) { BHLog("[Money] WriteJmp5 FAILED"); return false; }
    s_moneyInstalled = true;
    BHLog("[Money] hook installed OK");
    return true;
}
void BattleHook_UninstallMoney() {
    if (!s_moneyInstalled) return;
    DWORD old;
    VirtualProtect((void*)s_moneyInject, 6, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)s_moneyInject, s_moneyBackup, 6);
    VirtualProtect((void*)s_moneyInject, 6, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)s_moneyInject, 6);
    if (s_moneyTramp) { VirtualFree(s_moneyTramp, 0, MEM_RELEASE); s_moneyTramp = nullptr; }
    s_moneyInstalled = false;
}
bool BattleHook_Money_IsOn() { return s_moneyInstalled; }

// =============================================================================
//  Joker equipped Persona EXP multiplier (inject B4BD70, steal 8, EXP in r10d)
// =============================================================================
extern "C" void PersonaXpStub();
extern "C" int      g_pPersonaXpMul    = 100;
extern "C" uint64_t g_pPersonaXpReturn = 0;
static uintptr_t s_ppxInject = 0;
static uint8_t   s_ppxBackup[8] = {0};
static bool      s_ppxInstalled = false;
static uint8_t*  s_ppxTramp = nullptr;

bool BattleHook_InstallPersonaXP() {
    if (s_ppxInstalled) return true;
    uintptr_t addr = AOB_Scan("49 0F 45 C8 44 01 51 08");
    if (!addr) { BHLog("[PersonaXP] AOB not found"); return false; }
    BHLog("[PersonaXP] inject @ %p", (void*)addr);
    s_ppxInject = addr;
    g_pPersonaXpReturn = (uint64_t)(addr + 8);
    memcpy(s_ppxBackup, (void*)addr, 8);
    s_ppxTramp = (uint8_t*)AllocNear(addr, 32);
    if (!s_ppxTramp) { BHLog("[PersonaXP] AllocNear failed"); return false; }
    WriteAbsTrampoline(s_ppxTramp, (void*)&PersonaXpStub);
    if (!WriteJmp5(addr, s_ppxTramp, 8)) { BHLog("[PersonaXP] WriteJmp5 FAILED"); return false; }
    s_ppxInstalled = true;
    BHLog("[PersonaXP] hook installed OK");
    return true;
}
void BattleHook_UninstallPersonaXP() {
    if (!s_ppxInstalled) return;
    DWORD old;
    VirtualProtect((void*)s_ppxInject, 8, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)s_ppxInject, s_ppxBackup, 8);
    VirtualProtect((void*)s_ppxInject, 8, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)s_ppxInject, 8);
    if (s_ppxTramp) { VirtualFree(s_ppxTramp, 0, MEM_RELEASE); s_ppxTramp = nullptr; }
    s_ppxInstalled = false;
}
bool BattleHook_PersonaXP_IsOn() { return s_ppxInstalled; }

// =============================================================================
//  Infinite bullets (inject A49377, steal 7, ammo at [rax+294])
// =============================================================================
extern "C" void InfBulletsStub();
extern "C" int      g_infBulletsOn     = 1;   // 1=on (stub also gated by install)
extern "C" uint64_t g_infBulletsReturn = 0;
static uintptr_t s_ibInject = 0;
static uint8_t   s_ibBackup[7] = {0};
static bool      s_ibInstalled = false;
static uint8_t*  s_ibTramp = nullptr;

bool BattleHook_InstallInfBullets() {
    if (s_ibInstalled) return true;
    uintptr_t addr = AOB_Scan("0F B7 B8 94 02 00 00");
    if (!addr) { BHLog("[InfBullets] AOB not found"); return false; }
    BHLog("[InfBullets] inject @ %p", (void*)addr);
    s_ibInject = addr;
    g_infBulletsReturn = (uint64_t)(addr + 7);
    g_infBulletsOn = 1;
    memcpy(s_ibBackup, (void*)addr, 7);
    s_ibTramp = (uint8_t*)AllocNear(addr, 32);
    if (!s_ibTramp) { BHLog("[InfBullets] AllocNear failed"); return false; }
    WriteAbsTrampoline(s_ibTramp, (void*)&InfBulletsStub);
    if (!WriteJmp5(addr, s_ibTramp, 7)) { BHLog("[InfBullets] WriteJmp5 FAILED"); return false; }
    s_ibInstalled = true;
    BHLog("[InfBullets] hook installed OK");
    return true;
}
void BattleHook_UninstallInfBullets() {
    if (!s_ibInstalled) return;
    DWORD old;
    VirtualProtect((void*)s_ibInject, 7, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)s_ibInject, s_ibBackup, 7);
    VirtualProtect((void*)s_ibInject, 7, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)s_ibInject, 7);
    if (s_ibTramp) { VirtualFree(s_ibTramp, 0, MEM_RELEASE); s_ibTramp = nullptr; }
    s_ibInstalled = false;
}
bool BattleHook_InfBullets_IsOn() { return s_ibInstalled; }

// =============================================================================
//  Enemy HP option + ally inf HP + enemy SP 0  (inject 8FF6E5, steal 5)
//  [r9+04]=type(1ally/2enemy), [r9+0C]=HP, [r9+10]=SP(word)
// =============================================================================
extern "C" void EnemyHpStub();
extern "C" int      g_enemyHpMode  = 0;   // 0=off, 1=HP->1 (1HK), 2=HP->9999
extern "C" int      g_enemySpZero  = 0;   // 1=enemy SP 0
extern "C" int      g_allyInfHp    = 0;   // 1=ally HP kept >=125
extern "C" uint64_t g_enemyHpReturn = 0;
static uintptr_t s_ehInject = 0;
static uint8_t   s_ehBackup[5] = {0};
static bool      s_ehInstalled = false;
static uint8_t*  s_ehTramp = nullptr;

bool BattleHook_InstallEnemyHp() {
    if (s_ehInstalled) return true;
    uintptr_t addr = AOB_Scan("41 83 79 0C 00 0F");   // include next byte for uniqueness
    if (!addr) addr = AOB_Scan("41 83 79 0C 00");
    if (!addr) { BHLog("[EnemyHP] AOB not found"); return false; }
    BHLog("[EnemyHP] inject @ %p", (void*)addr);
    s_ehInject = addr;
    g_enemyHpReturn = (uint64_t)(addr + 5);
    memcpy(s_ehBackup, (void*)addr, 5);
    s_ehTramp = (uint8_t*)AllocNear(addr, 32);
    if (!s_ehTramp) { BHLog("[EnemyHP] AllocNear failed"); return false; }
    WriteAbsTrampoline(s_ehTramp, (void*)&EnemyHpStub);
    if (!WriteJmp5(addr, s_ehTramp, 5)) { BHLog("[EnemyHP] WriteJmp5 FAILED"); return false; }
    s_ehInstalled = true;
    BHLog("[EnemyHP] hook installed OK");
    return true;
}
void BattleHook_UninstallEnemyHp() {
    if (!s_ehInstalled) return;
    DWORD old;
    VirtualProtect((void*)s_ehInject, 5, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)s_ehInject, s_ehBackup, 5);
    VirtualProtect((void*)s_ehInject, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)s_ehInject, 5);
    if (s_ehTramp) { VirtualFree(s_ehTramp, 0, MEM_RELEASE); s_ehTramp = nullptr; }
    s_ehInstalled = false;
}
bool BattleHook_EnemyHp_IsOn() { return s_ehInstalled; }
