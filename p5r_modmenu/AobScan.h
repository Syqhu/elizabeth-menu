// AobScan.h - signature (array-of-bytes) scanning inside a module.
#pragma once
#include <cstdint>

// Pattern uses "??" for wildcards, e.g. "8B 83 98 14 00 00 ?? ?? 14".
// Returns absolute address of the first match within the given module
// (defaults to the main exe), or 0 if not found.
uintptr_t AOB_Scan(const char* pattern, const char* moduleName = nullptr);

// Helper: base address and size of a loaded module (nullptr = main exe).
uintptr_t Module_Base(const char* moduleName = nullptr);
