// Scanner.h - in-process memory scanner (CE-like) for the mod menu.
// All heavy work runs on a background worker thread; the UI only sets
// request flags and reads snapshots, so the render thread never stalls.
#pragma once
#include <cstdint>
#include <cstddef>

struct ScanResult {
    uintptr_t addr;
    int       value;   // current value (4-byte int)
};

void   Scanner_Init();                       // start worker (idempotent)
void   Scanner_RequestFirstScan(int value);  // scan all RW memory for value
void   Scanner_RequestNextScan(int value);   // filter previous results
void   Scanner_Reset();                      // clear results
bool   Scanner_IsScanning();
bool   Scanner_FirstScanDone();
size_t Scanner_ResultCount();
// Copy up to maxOut live results (re-read current values) into out[].
size_t Scanner_GetResults(ScanResult* out, size_t maxOut);

void   Scanner_Write(uintptr_t addr, int value);   // one-shot write
void   Scanner_SetFreeze(uintptr_t addr, int value, bool on); // freeze on/off
bool   Scanner_IsFrozen(uintptr_t addr);
