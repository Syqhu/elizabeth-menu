// PersonaEdit.h - read/write the in-party Persona slot structure (P5R Steam 1.04).
// Slot layout (offset from slot base), confirmed from public CT:
//   +0x00  ID        (u16)
//   +0x02  Level     (u8)
//   +0x04  Traits    (u16)
//   +0x06  Exp       (u32)
//   +0x0A..+0x18  Skill 1..8 (u16 each, step 2)
//   +0x1A  St,+0x1B Ma,+0x1C En,+0x1D Ag,+0x1E Lu  (u8 each)
// Slots are 0x34 bytes apart.
#pragma once
#include <cstdint>

namespace PE {
    constexpr int      kSlotStride = 0x34;
    constexpr int      kNumSlots   = 12;

    constexpr uintptr_t oID    = 0x00;
    constexpr uintptr_t oLevel = 0x02;
    constexpr uintptr_t oTrait = 0x04;
    constexpr uintptr_t oExp   = 0x06;
    constexpr uintptr_t oSkill = 0x0A;   // +2*i for skill i (0..7)
    constexpr uintptr_t oSt    = 0x1A;
    constexpr uintptr_t oMa    = 0x1B;
    constexpr uintptr_t oEn    = 0x1C;
    constexpr uintptr_t oAg    = 0x1D;
    constexpr uintptr_t oLu    = 0x1E;

    // slotBase = base address of slot 0 (set by the user via Scanner).
    uintptr_t SlotAddr(uintptr_t slotBase, int slot);

    bool  ReadU8 (uintptr_t addr, int& out);
    bool  ReadU16(uintptr_t addr, int& out);
    bool  ReadU32(uintptr_t addr, int& out);
    bool  WriteU8 (uintptr_t addr, int v);
    bool  WriteU16(uintptr_t addr, int v);
    bool  WriteU32(uintptr_t addr, int v);
}
