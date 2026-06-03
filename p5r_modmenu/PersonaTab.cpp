// =============================================================================
//  PersonaTab.cpp  -  ペルソナ編集タブ（12枠 / ステータス / Lv / EXP / スキル）
// -----------------------------------------------------------------------------
//  ・編集対象スロット(1..12)を選択（1=装備中, 2..12=控え）
//  ・そのスロットのペルソナを名前付き表示 + 検索ピッカーで変更
//  ・レベル / EXP / ステータス(力魔耐速運) を編集
//  ・装備スキル8枠を名前表示 + 検索ピッカーで変更
// =============================================================================
#include "imgui.h"
#include "PersonaDB.h"
#include "SkillDB.h"
#include "TraitDB.h"
#include "Lang.h"
#include <cstdint>
#include <cstdio>

extern uint16_t Trainer_GetSlotPersona(int slot1based);
extern void     Trainer_SetSlotPersona(int slot1based, uint16_t personaId);
extern uint8_t  Trainer_GetSlotLevel(int slot1based);
extern uint16_t Trainer_GetSlotTrait(int slot1based);
extern void     Trainer_SetSlotTrait(int slot1based, uint16_t traitId);
extern void     Trainer_SetSlotLevel(int slot1based, uint8_t level);
extern uint32_t Trainer_GetSlotExp(int slot1based);
extern void     Trainer_SetSlotExp(int slot1based, uint32_t exp);
extern uint8_t  Trainer_GetSlotStat(int slot1based, int statIndex);
extern void     Trainer_SetSlotStat(int slot1based, int statIndex, uint8_t value);
extern uint16_t Trainer_GetSlotSkill(int slot1based, int skillSlot);
extern void     Trainer_SetSlotSkill(int slot1based, int skillSlot, uint16_t skillId);

static const ImVec4 kAccentHi = ImVec4(1.00f, 0.18f, 0.22f, 1.00f);
static const ImVec4 kDim      = ImVec4(0.55f, 0.55f, 0.58f, 1.00f);

static void SectionTitle(const char* s) {
    ImGui::Dummy(ImVec2(0, 6));
    ImGui::PushStyleColor(ImGuiCol_Text, kAccentHi);
    ImGui::TextUnformatted(s);
    ImGui::PopStyleColor();
    ImGui::Separator();
}

void TabPersonas() {
    static int  slot        = 1;
    static char search[64]  = "";
    static int  selectedId  = -1;
    static char status[96]  = "";

    SectionTitle("SLOT");
    ImGui::TextUnformatted("編集する枠:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180);
    char slotLabel[40];
    snprintf(slotLabel, sizeof(slotLabel), "%s %d",
             (slot == 1 ? "装備中 / Slot" : "Slot"), slot);
    if (ImGui::BeginCombo("##slotsel", slotLabel)) {
        for (int n = 1; n <= 12; ++n) {
            uint16_t pid = Trainer_GetSlotPersona(n);
            const PersonaInfo* pn = FindPersonaById(pid);
            char item[64];
            snprintf(item, sizeof(item), "%s%d: %s",
                     (n == 1 ? "*" : "  "), n, pn ? LangName(pn->name_en, pn->name_ja) : (pid ? "?" : "(none)"));
            if (ImGui::Selectable(item, slot == n)) slot = n;
        }
        ImGui::EndCombo();
    }

    uint16_t curId = Trainer_GetSlotPersona(slot);
    const PersonaInfo* cur = FindPersonaById(curId);
    SectionTitle("CURRENT PERSONA");
    if (cur) {
        ImGui::Text("%s", LangName(cur->name_en, cur->name_ja));
        ImGui::PushStyleColor(ImGuiCol_Text, kDim);
        ImGui::Text("Arcana: %s   /   ID: 0x%04X", cur->arcana, curId);
        ImGui::PopStyleColor();
    } else {
        ImGui::Text("ID: 0x%04X %s", curId, curId ? "(未登録)" : "(空き枠)");
    }

    SectionTitle("LEVEL / EXP / STATS");
    {
        int lv = Trainer_GetSlotLevel(slot);
        static int eLv = 0;
        ImGui::Text("Level: %d", lv);
        ImGui::SameLine(150); ImGui::SetNextItemWidth(100);
        ImGui::InputInt("##lv", &eLv);
        ImGui::SameLine();
        if (ImGui::Button("Set##lv")) {
            if (eLv < 1)  eLv = 1;
            if (eLv > 99) eLv = 99;
            Trainer_SetSlotLevel(slot, (uint8_t)eLv);
            snprintf(status, sizeof(status), "Lv -> %d", eLv);
        }

        uint32_t exp = Trainer_GetSlotExp(slot);
        static int eExp = 0;
        ImGui::Text("Exp:   %u", exp);
        ImGui::SameLine(150); ImGui::SetNextItemWidth(100);
        ImGui::InputInt("##exp", &eExp);
        ImGui::SameLine();
        if (ImGui::Button("Set##exp")) {
            if (eExp < 0) eExp = 0;
            Trainer_SetSlotExp(slot, (uint32_t)eExp);
            snprintf(status, sizeof(status), "Exp -> %d", eExp);
        }

        static const char* statNames[5] = { "力 Str", "魔 Mag", "耐 End", "速 Agi", "運 Luck" };
        static int eStat[5] = {0,0,0,0,0};
        ImGui::Dummy(ImVec2(0,2));
        for (int i = 0; i < 5; ++i) {
            ImGui::PushID(100 + i);
            int v = Trainer_GetSlotStat(slot, i);
            ImGui::Text("%s: %d", statNames[i], v);
            ImGui::SameLine(150); ImGui::SetNextItemWidth(100);
            ImGui::InputInt("##st", &eStat[i]);
            ImGui::SameLine();
            if (ImGui::Button("Set")) {
                if (eStat[i] < 1)  eStat[i] = 1;
                if (eStat[i] > 99) eStat[i] = 99;
                Trainer_SetSlotStat(slot, i, (uint8_t)eStat[i]);
                snprintf(status, sizeof(status), "%s -> %d", statNames[i], eStat[i]);
            }
            ImGui::PopID();
        }
        ImGui::Dummy(ImVec2(0,2));
        if (ImGui::Button("全ステータスを99に")) {
            for (int i = 0; i < 5; ++i) Trainer_SetSlotStat(slot, i, 99);
            snprintf(status, sizeof(status), "全ステータス -> 99");
        }
    }

    // --- TRAIT (特性) ---
    SectionTitle(T("TRAIT"));
    {
        uint16_t curTrait = Trainer_GetSlotTrait(slot);
        const TraitInfo* ti = FindTraitById(curTrait);
        ImGui::Text("%s: %s", T("Current trait"),
                    ti ? LangName(ti->name_en, ti->name_ja) : "?");

        static char traitSearch[64] = "";
        static bool traitOpen = false;
        if (ImGui::Button(T("Change trait"))) {
            traitOpen = true; traitSearch[0] = '\0';
            ImGui::OpenPopup("traitpicker");
        }
        if (ImGui::BeginPopup("traitpicker")) {
            ImGui::SetNextItemWidth(280);
            ImGui::InputTextWithHint("##tsearch", T("Search trait..."),
                                     traitSearch, sizeof(traitSearch));
            ImGui::BeginChild("tlist", ImVec2(280, 220), true);
            for (const TraitInfo* t : FilterTraits(traitSearch)) {
                char lbl[96];
                snprintf(lbl, sizeof(lbl), "%s##%d",
                         LangName(t->name_en, t->name_ja), t->id);
                if (ImGui::Selectable(lbl)) {
                    Trainer_SetSlotTrait(slot, t->id);
                    snprintf(status, sizeof(status), "%s -> %s",
                             T("Trait"), LangName(t->name_en, t->name_ja));
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::EndChild();
            ImGui::EndPopup();
        }
    }

    SectionTitle("CHANGE PERSONA");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##psearch", "名前 / アルカナで検索...", search, sizeof(search));
    ImGui::BeginChild("plist", ImVec2(0, 150), true);
    for (const PersonaInfo* p : FilterPersonas(search)) {
        char label[96];
        snprintf(label, sizeof(label), "%-16s  [%s]", LangName(p->name_en, p->name_ja), LangName(p->arcana_en, p->arcana_ja));
        bool sel = (selectedId == (int)p->id);
        if (ImGui::Selectable(label, sel)) selectedId = (int)p->id;
    }
    ImGui::EndChild();
    const PersonaInfo* selInfo = (selectedId >= 0) ? FindPersonaById((uint16_t)selectedId) : nullptr;
    ImGui::BeginDisabled(selInfo == nullptr);
    if (ImGui::Button(selInfo ? "このペルソナに変更" : "ペルソナを選択してください", ImVec2(-1, 0))) {
        Trainer_SetSlotPersona(slot, (uint16_t)selectedId);
        snprintf(status, sizeof(status), "%s: %s", T("Change"), selInfo ? LangName(selInfo->name_en, selInfo->name_ja) : "");
    }
    ImGui::EndDisabled();

    SectionTitle("SKILL SLOTS");
    static int  editSkillSlot = -1;
    static char skillSearch[64] = "";
    for (int i = 0; i < 8; ++i) {
        ImGui::PushID(200 + i);
        uint16_t sid = Trainer_GetSlotSkill(slot, i);
        const SkillInfo* si = FindSkillById(sid);

        ImGui::Text("Slot %d:", i + 1);
        ImGui::SameLine(70);
        if (sid == 0) {
            ImGui::PushStyleColor(ImGuiCol_Text, kDim);
            ImGui::TextUnformatted("(empty)");
            ImGui::PopStyleColor();
        } else if (si) {
            ImGui::Text("%s", LangName(si->name_en, si->name_ja));
        } else {
            ImGui::Text("ID 0x%04X", sid);
        }
        ImGui::SameLine(230);
        if (ImGui::SmallButton("変更")) {
            editSkillSlot = i; skillSearch[0] = '\0';
            ImGui::OpenPopup("skillpicker");
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("クリア")) Trainer_SetSlotSkill(slot, i, 0);

        if (ImGui::BeginPopup("skillpicker")) {
            ImGui::Text("Slot %d のスキルを選択", editSkillSlot + 1);
            ImGui::Separator();
            ImGui::SetNextItemWidth(260);
            ImGui::InputTextWithHint("##sksearch", "スキル名で検索...", skillSearch, sizeof(skillSearch));
            ImGui::BeginChild("sklist", ImVec2(280, 240), true);
            for (const SkillInfo* s : FilterSkills(skillSearch)) {
                char lbl[80];
                snprintf(lbl, sizeof(lbl), "%s##%d", LangName(s->name_en, s->name_ja), s->id);
                if (ImGui::Selectable(lbl)) {
                    Trainer_SetSlotSkill(slot, editSkillSlot, s->id);
                    snprintf(status, sizeof(status), "Slot %d -> %s", editSkillSlot + 1, LangName(s->name_en, s->name_ja));
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::EndChild();
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }

    if (status[0]) {
        ImGui::Dummy(ImVec2(0, 6));
        ImGui::PushStyleColor(ImGuiCol_Text, kAccentHi);
        ImGui::TextWrapped("%s", status);
        ImGui::PopStyleColor();
    }
}
