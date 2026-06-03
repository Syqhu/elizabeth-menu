// GameValues.h - static-address game values for P5R Steam 1.04.
// All addresses are P5R.exe + RVA (stable per game version).
#pragma once
#include <cstdint>
namespace GV {
    // RVAs confirmed from public CT (P5R steam 1.04 v30).
    constexpr uintptr_t kMoneyRVA   = 0x28551FC;            // Money base (+0)
    constexpr uintptr_t kPlaytime   = 0x28551FC + 0x13C04;  // Playtime counter
    constexpr uintptr_t kPMedalsRVA = 0x28DF238;            // Thieves Den P Medals

    // --- Player (Joker) battle stats, static RVAs (Steam 1.04) ---
    // Confirmed: Current HP at P5R.exe+0x2851D3C (Set changes in-battle HP).
    // SP / Max derived from CT offset relationships; verify in-game and tweak.
    constexpr uintptr_t kCurHP_RVA  = 0x2851D3C;            // current HP (confirmed)
    constexpr uintptr_t kCurSP_RVA  = 0x2851D3C + 0x4;      // current SP (verify)
    constexpr uintptr_t kMaxHP_RVA  = 0x2851D3C + 0x290;    // max HP    (verify)
    constexpr uintptr_t kMaxSP_RVA  = 0x2851D3C + 0x294;    // max SP    (verify)

    // --- Protagonist persona slots, static RVAs (Steam 1.04) ---
    // VERIFIED against live CT addresses (module base 0x140000000):
    //   Persona 1 (equipped) ID @ 0x2851D76, stride 0x30 between slots.
    //   Slot layout: +0x00 ID(u16) +0x02 Lv(u8) +0x04 Trait +0x06 Exp
    //                +0x0A..0x18 Skills(8x u16) +0x1A.. stats(Str/Mag/End/Agi/Luck)
    //   ("Joker" @ 0x2851D48 is the protagonist's own level data, NOT the persona.)
    constexpr uintptr_t kSlot1_RVA       = 0x2851D76;       // Persona 1 = equipped persona
    constexpr uintptr_t kSlotStride      = 0x30;            // 48 bytes per persona slot
    constexpr int       kSlotCount       = 12;

    // Equipped persona = slot 1.
    constexpr uintptr_t kEquipPersona_RVA= 0x2851D76;       // equipped persona ID (u16, +0)

    // Per-slot field offsets (add to slot base = kSlot1_RVA + 0x30*(N-1)).
    constexpr uintptr_t kOffID     = 0x00;   // u16 persona ID
    constexpr uintptr_t kOffLevel  = 0x02;   // u8  level
    constexpr uintptr_t kOffTrait  = 0x04;   // u16 trait
    constexpr uintptr_t kOffExp    = 0x06;   // u32 exp
    constexpr uintptr_t kOffSkills = 0x0A;   // u16 x8 skill IDs
    constexpr uintptr_t kOffStats  = 0x1A;   // Str/Mag/End/Agi/Luck (u8 x5)
    // 個別ステータス (u8, スロット先頭からのオフセット)
    constexpr uintptr_t kOffStr    = 0x1A;   // 力
    constexpr uintptr_t kOffMag    = 0x1B;   // 魔
    constexpr uintptr_t kOffEnd    = 0x1C;   // 耐
    constexpr uintptr_t kOffAgi    = 0x1D;   // 速
    constexpr uintptr_t kOffLuck   = 0x1E;   // 運

    // --- Party members battle stats (HP/SP/Lv/XP), 0x2A0 stride ---
    // Hypothesis from external cheat (Chizuui/persona-5-royal-cheat), adapted:
    //   Our Current HP (0x2851D3C) = member[0] HP (+0).
    //   Per-member layout (relative to member base):
    //     +0x00 HP(i32)  +0x04 SP(i32)  +0x0C Level(i32)  +0x10 XP(i32)
    //   Members laid out every 0x2A0 bytes: Joker, Ryuji, Morgana, Ann,
    //   Yusuke, Makoto, Haru, ...  *** VERIFY in-game before writing! ***
    constexpr uintptr_t kMemberBase_RVA = 0x2851D3C;   // member[0] (Joker) HP
    constexpr uintptr_t kMemberStride   = 0x2A0;
    constexpr int       kMemberCount    = 10;          // Joker + up to 9 others
    constexpr uintptr_t kMemHP    = 0x00;
    constexpr uintptr_t kMemSP    = 0x04;
    constexpr uintptr_t kMemLevel = 0x0C;
    constexpr uintptr_t kMemXP    = 0x10;

    // --- Item inventory: 1-byte count per item ID, static array ---
    // From CT: lea rcx,[P5R.exe+29EB7F4] then movzx eax,[rax+rcx] (rax=item index).
    // So item count for index i = *(u8*)(P5R.exe + 0x29EB7F4 + i).
    // Consumable items array (verified from live CT, base 0x140000000):
    //   Devil Fruit (CT array index 0) at P5R.exe + 0x2854185.
    //   ItemDB.h index is +1 (it includes a BLANK at index 0), so subtract 1.
    constexpr uintptr_t kItemArrayBase_RVA = 0x2854185;
    // Other category bases (each a 1-byte-per-id array), for future use:
    constexpr uintptr_t kMeleeBase_RVA   = 0x2853786;
    constexpr uintptr_t kRangedBase_RVA  = 0x2855094;
    constexpr uintptr_t kArmorBase_RVA   = 0x2853B86;
    constexpr uintptr_t kAccessoryBase_RVA = 0x2853F85;
    constexpr uintptr_t kKeyItemBase_RVA = 0x28545A2;
    // Misc categories (offset = DB index; verified from live CT):
    constexpr uintptr_t kSkillCardBase_RVA = 0x2854A84;  // skill cards
    constexpr uintptr_t kTreasureBase_RVA  = 0x2854684;  // treasure/sellables
    constexpr uintptr_t kOutfitBase_RVA    = 0x2854E84;  // outfits/clothes
    constexpr uintptr_t kKeyItemMiscBase_RVA = 0x28541CA; // key items & essentials

    // --- Social stats (2 bytes each), Money(0x28551FC) + 0x101E0.. ---
    //   Verified from v30 CT. Max values: Kno192/Cha132/Pro87/Gut113/Kin136.
    constexpr uintptr_t kKnowledge_RVA   = 0x28551FC + 0x101E0;  // 0x28653DC
    constexpr uintptr_t kCharm_RVA       = 0x28551FC + 0x101E2;
    constexpr uintptr_t kProficiency_RVA = 0x28551FC + 0x101E4;
    constexpr uintptr_t kGuts_RVA        = 0x28551FC + 0x101E6;
    constexpr uintptr_t kKindness_RVA    = 0x28551FC + 0x101E8;

    uintptr_t Base();                       // P5R.exe module base, 0 if not loaded
    bool Read (uintptr_t rva, int& out);    // read  4-byte int at base+rva
    bool Write(uintptr_t rva, int value);   // write 4-byte int at base+rva
    bool ReadAbs(uintptr_t addr, int& out); // read 4-byte int at ABSOLUTE address

    // 2-byte helpers (persona IDs, skill IDs are u16)
    bool ReadU16 (uintptr_t rva, uint16_t& out);
    bool WriteU16(uintptr_t rva, uint16_t value);

    // 1-byte / 4-byte helpers (level/stats are u8, exp is u32)
    bool ReadU8 (uintptr_t rva, uint8_t&  out);
    bool WriteU8(uintptr_t rva, uint8_t   value);
    bool ReadU32 (uintptr_t rva, uint32_t& out);
    bool WriteU32(uintptr_t rva, uint32_t  value);
}
