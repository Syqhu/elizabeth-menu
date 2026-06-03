// Scanner.cpp - background memory scanner + value freezer.
#define NOMINMAX  
#include "Scanner.h"
#include <Windows.h>
#include <vector>
#include <mutex>
#include <atomic>
#include <thread>
#include <algorithm>

namespace {

std::thread                 g_worker;
std::atomic<bool>           g_running{ false };
std::atomic<bool>           g_scanning{ false };
std::atomic<bool>           g_firstDone{ false };

// requests from UI thread
std::atomic<bool>           g_reqFirst{ false };
std::atomic<bool>           g_reqNext{ false };
std::atomic<int>            g_reqValue{ 0 };

std::mutex                  g_resMtx;
std::vector<uintptr_t>      g_results;          // matching addresses

std::mutex                  g_freezeMtx;
std::vector<std::pair<uintptr_t, int>> g_freeze;

const size_t CHUNK    = 4 * 1024 * 1024;        // 4 MB read chunks
const size_t MAX_HITS = 8'000'000;              // safety cap on first scan

void DoFirstScan(int value) {
    std::vector<uintptr_t> found;
    HANDLE proc = GetCurrentProcess();
    std::vector<uint8_t> buf(CHUNK);

    MEMORY_BASIC_INFORMATION mbi{};
    uintptr_t addr = 0;
    while (VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof(mbi))) {
        uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        uintptr_t next = base + mbi.RegionSize;

        bool readable =
            mbi.State == MEM_COMMIT &&
            (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY)) &&
            !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS));

        if (readable) {
            for (size_t off = 0; off < mbi.RegionSize; off += CHUNK) {
                size_t want = std::min(CHUNK, mbi.RegionSize - off);
                SIZE_T got = 0;
                if (ReadProcessMemory(proc, reinterpret_cast<void*>(base + off),
                                      buf.data(), want, &got) && got >= 4) {
                    for (size_t i = 0; i + 4 <= got; i += 4) {
                        if (*reinterpret_cast<int*>(buf.data() + i) == value) {
                            found.push_back(base + off + i);
                            if (found.size() >= MAX_HITS) goto done;
                        }
                    }
                }
            }
        }
        if (next <= addr) break;   // overflow / end
        addr = next;
    }
done:
    {
        std::lock_guard<std::mutex> lk(g_resMtx);
        g_results.swap(found);
    }
    g_firstDone = true;
}

void DoNextScan(int value) {
    std::vector<uintptr_t> prev;
    {
        std::lock_guard<std::mutex> lk(g_resMtx);
        prev = g_results;
    }
    std::vector<uintptr_t> kept;
    kept.reserve(prev.size());
    HANDLE proc = GetCurrentProcess();
    for (uintptr_t a : prev) {
        int v = 0; SIZE_T got = 0;
        if (ReadProcessMemory(proc, reinterpret_cast<void*>(a), &v, 4, &got)
            && got == 4 && v == value)
            kept.push_back(a);
    }
    std::lock_guard<std::mutex> lk(g_resMtx);
    g_results.swap(kept);
}

void WorkerLoop() {
    HANDLE proc = GetCurrentProcess();
    while (g_running) {
        if (g_reqFirst.exchange(false)) {
            g_scanning = true;
            DoFirstScan(g_reqValue.load());
            g_scanning = false;
        } else if (g_reqNext.exchange(false)) {
            g_scanning = true;
            DoNextScan(g_reqValue.load());
            g_scanning = false;
        } else {
            // idle: re-apply frozen values
            {
                std::lock_guard<std::mutex> lk(g_freezeMtx);
                for (auto& f : g_freeze)
                    WriteProcessMemory(proc, reinterpret_cast<void*>(f.first),
                                       &f.second, 4, nullptr);
            }
            Sleep(30);
        }
    }
}

} // namespace

void Scanner_Init() {
    if (g_running.exchange(true)) return;       // already running
    g_worker = std::thread(WorkerLoop);
    g_worker.detach();
}

void Scanner_RequestFirstScan(int value) {
    if (g_scanning) return;
    g_reqValue = value;
    g_firstDone = false;
    g_reqFirst = true;
}

void Scanner_RequestNextScan(int value) {
    if (g_scanning || !g_firstDone) return;
    g_reqValue = value;
    g_reqNext = true;
}

void Scanner_Reset() {
    std::lock_guard<std::mutex> lk(g_resMtx);
    g_results.clear();
    g_firstDone = false;
}

bool   Scanner_IsScanning()    { return g_scanning.load(); }
bool   Scanner_FirstScanDone() { return g_firstDone.load(); }

size_t Scanner_ResultCount() {
    std::lock_guard<std::mutex> lk(g_resMtx);
    return g_results.size();
}

size_t Scanner_GetResults(ScanResult* out, size_t maxOut) {
    std::vector<uintptr_t> snap;
    {
        std::lock_guard<std::mutex> lk(g_resMtx);
        size_t n = std::min(maxOut, g_results.size());
        snap.assign(g_results.begin(), g_results.begin() + n);
    }
    HANDLE proc = GetCurrentProcess();
    size_t n = 0;
    for (uintptr_t a : snap) {
        int v = 0; SIZE_T got = 0;
        ReadProcessMemory(proc, reinterpret_cast<void*>(a), &v, 4, &got);
        out[n].addr  = a;
        out[n].value = v;
        ++n;
    }
    return n;
}

void Scanner_Write(uintptr_t addr, int value) {
    WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(addr),
                       &value, 4, nullptr);
}

void Scanner_SetFreeze(uintptr_t addr, int value, bool on) {
    std::lock_guard<std::mutex> lk(g_freezeMtx);
    auto it = std::find_if(g_freeze.begin(), g_freeze.end(),
                           [&](auto& p){ return p.first == addr; });
    if (on) {
        if (it == g_freeze.end()) g_freeze.push_back({ addr, value });
        else                      it->second = value;
    } else if (it != g_freeze.end()) {
        g_freeze.erase(it);
    }
}

bool Scanner_IsFrozen(uintptr_t addr) {
    std::lock_guard<std::mutex> lk(g_freezeMtx);
    return std::any_of(g_freeze.begin(), g_freeze.end(),
                       [&](auto& p){ return p.first == addr; });
}
