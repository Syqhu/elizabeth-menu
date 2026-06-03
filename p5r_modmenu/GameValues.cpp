// GameValues.cpp
#include "GameValues.h"
#define NOMINMAX
#include <Windows.h>
namespace GV {
uintptr_t Base() {
    return (uintptr_t)GetModuleHandleA(nullptr);   // P5R.exe
}
bool Read(uintptr_t rva, int& out) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(),
                             (void*)(b + rva), &out, 4, &got) && got == 4;
}
bool Write(uintptr_t rva, int value) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T put = 0;
    return WriteProcessMemory(GetCurrentProcess(),
                              (void*)(b + rva), &value, 4, &put) && put == 4;
}
bool ReadAbs(uintptr_t addr, int& out) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(),
                             (void*)addr, &out, 4, &got) && got == 4;
}
bool ReadU16(uintptr_t rva, uint16_t& out) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(),
                             (void*)(b + rva), &out, 2, &got) && got == 2;
}
bool WriteU16(uintptr_t rva, uint16_t value) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T put = 0;
    return WriteProcessMemory(GetCurrentProcess(),
                              (void*)(b + rva), &value, 2, &put) && put == 2;
}
bool ReadU8(uintptr_t rva, uint8_t& out) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(),
                             (void*)(b + rva), &out, 1, &got) && got == 1;
}
bool WriteU8(uintptr_t rva, uint8_t value) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T put = 0;
    return WriteProcessMemory(GetCurrentProcess(),
                              (void*)(b + rva), &value, 1, &put) && put == 1;
}
bool ReadU32(uintptr_t rva, uint32_t& out) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(),
                             (void*)(b + rva), &out, 4, &got) && got == 4;
}
bool WriteU32(uintptr_t rva, uint32_t value) {
    uintptr_t b = Base();
    if (!b) return false;
    SIZE_T put = 0;
    return WriteProcessMemory(GetCurrentProcess(),
                              (void*)(b + rva), &value, 4, &put) && put == 4;
}
} // namespace GV
