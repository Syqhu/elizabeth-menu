// =============================================================================
//  Trainer.cpp  -  P5R シングルプレイ用トレーナーの機能本体（静的RVA方式）
// -----------------------------------------------------------------------------
//  HP/SP/Money と同じ GV::（P5R.exe + RVA）方式で主人公ペルソナを読み書きする。
//  実機 CT アドレスで検証済み（module base 0x140000000）:
//    Persona 1 (装備中) スロット先頭 @ RVA 0x2851D76, スロット間隔 0x30, 12枠
//    スロット内: +0x00 ID(u16) +0x02 Lv(u8) +0x04 Trait(u16) +0x06 Exp(u32)
//                +0x0A.. Skills(u16x8) +0x1A.. Str/Mag/End/Agi/Luck(u8x5)
// =============================================================================
#include "GameValues.h"
#include <cstdint>

// スロット N (1..12) の先頭 RVA
static inline uintptr_t SlotRVA(int slot1based) {
    return GV::kSlot1_RVA + GV::kSlotStride * (uintptr_t)(slot1based - 1);
}

bool Trainer_ResolveBase() { return GV::Base() != 0; }

// =============================================================================
//  装備ペルソナ（= スロット1）
// =============================================================================
void Trainer_SetProtagonistPersona(uint16_t personaId) {
    GV::WriteU16(GV::kEquipPersona_RVA, personaId);
}
uint16_t Trainer_GetProtagonistPersona() {
    uint16_t id = 0;
    GV::ReadU16(GV::kEquipPersona_RVA, id);
    return id;
}
void Trainer_SetPersonaSkill(int slot, uint16_t skillId) {
    if (slot < 0 || slot > 7) return;
    GV::WriteU16(GV::kSlot1_RVA + GV::kOffSkills + slot * sizeof(uint16_t), skillId);
}
uint16_t Trainer_GetPersonaSkill(int slot) {
    if (slot < 0 || slot > 7) return 0;
    uint16_t v = 0;
    GV::ReadU16(GV::kSlot1_RVA + GV::kOffSkills + slot * sizeof(uint16_t), v);
    return v;
}

// =============================================================================
//  控えペルソナ枠 (slot 1..12) の汎用編集
//  slot1based = 1 が装備中ペルソナ。2..12 が控え。
// =============================================================================

// --- ペルソナ ID ---
uint16_t Trainer_GetSlotPersona(int slot1based) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return 0;
    uint16_t id = 0;
    GV::ReadU16(SlotRVA(slot1based) + GV::kOffID, id);
    return id;
}
void Trainer_SetSlotPersona(int slot1based, uint16_t personaId) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return;
    GV::WriteU16(SlotRVA(slot1based) + GV::kOffID, personaId);
}

// --- レベル (u8) ---
uint8_t Trainer_GetSlotLevel(int slot1based) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return 0;
    uint8_t v = 0;
    GV::ReadU8(SlotRVA(slot1based) + GV::kOffLevel, v);
    return v;
}
void Trainer_SetSlotLevel(int slot1based, uint8_t level) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return;
    GV::WriteU8(SlotRVA(slot1based) + GV::kOffLevel, level);
}

// --- 特性 Trait (u16) ---
uint16_t Trainer_GetSlotTrait(int slot1based) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return 0;
    uint16_t v = 0;
    GV::ReadU16(SlotRVA(slot1based) + GV::kOffTrait, v);
    return v;
}
void Trainer_SetSlotTrait(int slot1based, uint16_t traitId) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return;
    GV::WriteU16(SlotRVA(slot1based) + GV::kOffTrait, traitId);
}

// --- EXP (u32) ---
uint32_t Trainer_GetSlotExp(int slot1based) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return 0;
    uint32_t v = 0;
    GV::ReadU32(SlotRVA(slot1based) + GV::kOffExp, v);
    return v;
}
void Trainer_SetSlotExp(int slot1based, uint32_t exp) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return;
    GV::WriteU32(SlotRVA(slot1based) + GV::kOffExp, exp);
}

// --- ステータス (u8 x5: 0=力 1=魔 2=耐 3=速 4=運) ---
uint8_t Trainer_GetSlotStat(int slot1based, int statIndex) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return 0;
    if (statIndex < 0 || statIndex > 4) return 0;
    uint8_t v = 0;
    GV::ReadU8(SlotRVA(slot1based) + GV::kOffStats + statIndex, v);
    return v;
}
void Trainer_SetSlotStat(int slot1based, int statIndex, uint8_t value) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return;
    if (statIndex < 0 || statIndex > 4) return;
    GV::WriteU8(SlotRVA(slot1based) + GV::kOffStats + statIndex, value);
}

// --- スロット単位のスキル (slot 2..12 の控えペルソナのスキルも編集可) ---
uint16_t Trainer_GetSlotSkill(int slot1based, int skillSlot) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return 0;
    if (skillSlot < 0 || skillSlot > 7) return 0;
    uint16_t v = 0;
    GV::ReadU16(SlotRVA(slot1based) + GV::kOffSkills + skillSlot * sizeof(uint16_t), v);
    return v;
}
void Trainer_SetSlotSkill(int slot1based, int skillSlot, uint16_t skillId) {
    if (slot1based < 1 || slot1based > GV::kSlotCount) return;
    if (skillSlot < 0 || skillSlot > 7) return;
    GV::WriteU16(SlotRVA(slot1based) + GV::kOffSkills + skillSlot * sizeof(uint16_t), skillId);
}

// =============================================================================
//  パーティメンバー バトルステータス (HP/SP/Lv/XP), 0x2A0 stride
//  member 0 = Joker, 1 = Ryuji, ... ※構造は実機で要検証
// =============================================================================
static inline uintptr_t MemberRVA(int idx) {
    return GV::kMemberBase_RVA + GV::kMemberStride * (uintptr_t)idx;
}
int  Trainer_GetMemberHP(int idx)    { int v=0; GV::Read(MemberRVA(idx)+GV::kMemHP, v);    return v; }
int  Trainer_GetMemberSP(int idx)    { int v=0; GV::Read(MemberRVA(idx)+GV::kMemSP, v);    return v; }
int  Trainer_GetMemberLevel(int idx) { int v=0; GV::Read(MemberRVA(idx)+GV::kMemLevel, v); return v; }
int  Trainer_GetMemberXP(int idx)    { int v=0; GV::Read(MemberRVA(idx)+GV::kMemXP, v);    return v; }
void Trainer_SetMemberHP(int idx, int v)    { GV::Write(MemberRVA(idx)+GV::kMemHP, v); }
void Trainer_SetMemberSP(int idx, int v)    { GV::Write(MemberRVA(idx)+GV::kMemSP, v); }
void Trainer_SetMemberLevel(int idx, int v) { GV::Write(MemberRVA(idx)+GV::kMemLevel, v); }
void Trainer_SetMemberXP(int idx, int v)    { GV::Write(MemberRVA(idx)+GV::kMemXP, v); }

// =============================================================================
//  Item inventory (1-byte count per item index)
//  count[i] = *(u8*)(P5R.exe + kItemArrayBase_RVA + i)
// =============================================================================
// ItemDB.h index includes a BLANK at 0; CT array starts at Devil Fruit (DB index 1).
// So array offset = index - 1.
uint8_t Trainer_GetItemCount(int index) {
    if (index < 1) return 0;
    uint8_t v = 0;
    GV::ReadU8(GV::kItemArrayBase_RVA + (index - 1), v);
    return v;
}
void Trainer_SetItemCount(int index, uint8_t count) {
    if (index < 1) return;
    if (count > 99) count = 99;
    GV::WriteU8(GV::kItemArrayBase_RVA + (index - 1), count);
}

// =============================================================================
//  Equipment (weapons / armor / accessories), 1-byte count per offset.
//  Base RVA per category is in GameValues.h. EquipDB.h gives cat + offset.
// =============================================================================
static uintptr_t EquipBaseRVA(int cat) {
    switch (cat) {
        case 0: return GV::kMeleeBase_RVA;      // CAT_MELEE
        case 1: return GV::kRangedBase_RVA;     // CAT_RANGED
        case 2: return GV::kArmorBase_RVA;      // CAT_ARMOR
        case 3: return GV::kAccessoryBase_RVA;  // CAT_ACCESSORY
        default: return 0;
    }
}
uint8_t Trainer_GetEquipCount(int cat, int offset) {
    uintptr_t b = EquipBaseRVA(cat);
    if (!b || offset < 0) return 0;
    uint8_t v = 0;
    GV::ReadU8(b + offset, v);
    return v;
}
void Trainer_SetEquipCount(int cat, int offset, uint8_t count) {
    uintptr_t b = EquipBaseRVA(cat);
    if (!b || offset < 0) return;
    if (count > 99) count = 99;
    GV::WriteU8(b + offset, count);
}

// =============================================================================
//  Misc categories: skill cards / treasure / outfits / key items.
//  offset = DB index. Base RVA per category in GameValues.h.
// =============================================================================
static uintptr_t MiscBaseRVA(int cat) {
    switch (cat) {
        case 0: return GV::kSkillCardBase_RVA;    // MISC_SKILLCARD
        case 1: return GV::kTreasureBase_RVA;     // MISC_TREASURE
        case 2: return GV::kOutfitBase_RVA;       // MISC_OUTFIT
        case 3: return GV::kKeyItemMiscBase_RVA;  // MISC_KEYITEM
        default: return 0;
    }
}
uint8_t Trainer_GetMiscCount(int cat, int offset) {
    uintptr_t b = MiscBaseRVA(cat);
    if (!b || offset < 0) return 0;
    uint8_t v = 0;
    GV::ReadU8(b + offset, v);
    return v;
}
void Trainer_SetMiscCount(int cat, int offset, uint8_t count) {
    uintptr_t b = MiscBaseRVA(cat);
    if (!b || offset < 0) return;
    if (count > 99) count = 99;
    GV::WriteU8(b + offset, count);
}

// =============================================================================
//  Social stats (Knowledge/Charm/Proficiency/Guts/Kindness), u16 each.
//  index 0..4. Max values per stat from CT.
// =============================================================================
static uintptr_t SocialRVA(int idx) {
    switch (idx) {
        case 0: return GV::kKnowledge_RVA;
        case 1: return GV::kCharm_RVA;
        case 2: return GV::kProficiency_RVA;
        case 3: return GV::kGuts_RVA;
        case 4: return GV::kKindness_RVA;
        default: return 0;
    }
}
static const uint16_t kSocialMax[5] = { 192, 132, 87, 113, 136 };

uint16_t Trainer_GetSocial(int idx) {
    uintptr_t r = SocialRVA(idx);
    if (!r) return 0;
    uint16_t v = 0; GV::ReadU16(r, v); return v;
}
void Trainer_SetSocial(int idx, uint16_t value) {
    uintptr_t r = SocialRVA(idx);
    if (!r) return;
    if (idx >= 0 && idx < 5 && value > kSocialMax[idx]) value = kSocialMax[idx];
    GV::WriteU16(r, value);
}
void Trainer_MaxAllSocial() {
    for (int i = 0; i < 5; ++i) {
        uintptr_t r = SocialRVA(i);
        if (r) GV::WriteU16(r, kSocialMax[i]);
    }
}
uint16_t Trainer_GetSocialMax(int idx) {
    return (idx >= 0 && idx < 5) ? kSocialMax[idx] : 0;
}
