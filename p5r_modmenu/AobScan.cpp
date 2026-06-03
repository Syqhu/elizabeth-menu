// AobScan.cpp
#include "AobScan.h"
#define NOMINMAX
#include <Windows.h>
#include <Psapi.h>
#include <vector>
#include <string>
#include <cctype>

#pragma comment(lib, "psapi.lib")

namespace {

// Parse "8B 83 ?? 14" -> bytes + mask (mask false = wildcard)
bool ParsePattern(const char* pat, std::vector<uint8_t>& bytes, std::vector<bool>& mask) {
    const char* p = pat;
    while (*p) {
        if (*p == ' ') { ++p; continue; }
        if (p[0] == '?' ) {
            bytes.push_back(0);
            mask.push_back(false);
            p += (p[1] == '?') ? 2 : 1;
        } else {
            auto hexv = [](char c)->int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            int hi = hexv(p[0]);
            int lo = (p[1] && p[1] != ' ') ? hexv(p[1]) : -1;
            if (hi < 0) return false;
            uint8_t b = (lo >= 0) ? (uint8_t)((hi << 4) | lo) : (uint8_t)hi;
            bytes.push_back(b);
            mask.push_back(true);
            p += (lo >= 0) ? 2 : 1;
        }
    }
    return !bytes.empty();
}

} // namespace

uintptr_t Module_Base(const char* moduleName) {
    return (uintptr_t)GetModuleHandleA(moduleName);
}

uintptr_t AOB_Scan(const char* pattern, const char* moduleName) {
    HMODULE mod = GetModuleHandleA(moduleName);
    if (!mod) return 0;

    MODULEINFO mi{};
    if (!GetModuleInformation(GetCurrentProcess(), mod, &mi, sizeof(mi))) return 0;

    std::vector<uint8_t> pat;
    std::vector<bool>    mask;
    if (!ParsePattern(pattern, pat, mask)) return 0;

    uint8_t* base = (uint8_t*)mi.lpBaseOfDll;
    size_t   size = mi.SizeOfImage;
    size_t   plen = pat.size();
    if (size < plen) return 0;

    // scan committed readable regions only (avoid faulting on guard pages)
    HANDLE proc = GetCurrentProcess();
    uint8_t* cur = base;
    uint8_t* end = base + size;

    while (cur < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(cur, &mbi, sizeof(mbi))) break;
        uint8_t* rb = (uint8_t*)mbi.BaseAddress;
        uint8_t* re = rb + mbi.RegionSize;
        if (re > end) re = end;

        bool ok = mbi.State == MEM_COMMIT &&
                  !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS));
        if (ok && re - rb >= (long long)plen) {
            uint8_t* scanEnd = re - plen;
            for (uint8_t* s = (rb < base ? base : rb); s <= scanEnd; ++s) {
                size_t i = 0;
                for (; i < plen; ++i)
                    if (mask[i] && s[i] != pat[i]) break;
                if (i == plen) return (uintptr_t)s;
            }
        }
        cur = re;
        if (cur <= (uint8_t*)mbi.BaseAddress) break; // safety
    }
    return 0;
}
