// PersonaEdit.cpp
#include "PersonaEdit.h"
#define NOMINMAX
#include <Windows.h>

namespace PE {

uintptr_t SlotAddr(uintptr_t slotBase, int slot) {
    return slotBase + (uintptr_t)slot * kSlotStride;
}

static bool R(uintptr_t a, void* buf, SIZE_T n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (void*)a, buf, n, &got) && got == n;
}
static bool W(uintptr_t a, const void* buf, SIZE_T n) {
    SIZE_T put = 0;
    return WriteProcessMemory(GetCurrentProcess(), (void*)a, buf, n, &put) && put == n;
}

bool ReadU8 (uintptr_t a, int& o){ uint8_t  v=0; if(!R(a,&v,1))return false; o=v; return true; }
bool ReadU16(uintptr_t a, int& o){ uint16_t v=0; if(!R(a,&v,2))return false; o=v; return true; }
bool ReadU32(uintptr_t a, int& o){ uint32_t v=0; if(!R(a,&v,4))return false; o=(int)v; return true; }
bool WriteU8 (uintptr_t a, int v){ uint8_t  x=(uint8_t)v;  return W(a,&x,1); }
bool WriteU16(uintptr_t a, int v){ uint16_t x=(uint16_t)v; return W(a,&x,2); }
bool WriteU32(uintptr_t a, int v){ uint32_t x=(uint32_t)v; return W(a,&x,4); }

} // namespace PE
