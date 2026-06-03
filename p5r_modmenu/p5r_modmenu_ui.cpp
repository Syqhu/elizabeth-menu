// =============================================================================
//  P5R Mod Menu - Dear ImGui UI (bilingual EN/JA)
// =============================================================================
#include "imgui.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <Windows.h>
#include "AutoResolve.h"
#include "Scanner.h"
#include "GameValues.h"
#include "Lang.h"
#include "PersonaEdit.h"
#include "PersonaDB.h"
#include "ItemDB.h"
#include "EquipDB.h"
#include "MiscDB.h"
#include "GifIcon.h"
extern void RenderScannerTab();
extern void TabParty();

// Infinite toggles defined in dllmain.cpp
extern bool g_infHP;
extern bool g_infSP;

namespace Theme {
    // Velvet Room (Elizabeth / Persona 3) blue theme.
    constexpr ImVec4 kBg       = ImVec4(0.04f, 0.06f, 0.13f, 0.97f);  // deep navy
    constexpr ImVec4 kPanel    = ImVec4(0.07f, 0.10f, 0.20f, 1.00f);  // velvet blue
    constexpr ImVec4 kPanelAlt = ImVec4(0.10f, 0.14f, 0.27f, 1.00f);
    constexpr ImVec4 kAccent   = ImVec4(0.16f, 0.45f, 0.90f, 1.00f);  // bright blue
    constexpr ImVec4 kAccentHi = ImVec4(0.35f, 0.70f, 1.00f, 1.00f);  // cyan-blue glow
    constexpr ImVec4 kText     = ImVec4(0.90f, 0.93f, 1.00f, 1.00f);  // soft white-blue
    constexpr ImVec4 kTextDim  = ImVec4(0.50f, 0.58f, 0.72f, 1.00f);
}

void SetupModMenuStyle() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding=6; s.ChildRounding=5; s.FrameRounding=4; s.GrabRounding=4;
    s.PopupRounding=4; s.ScrollbarRounding=6; s.TabRounding=4;
    s.FramePadding=ImVec2(10,6); s.ItemSpacing=ImVec2(8,8);
    s.WindowBorderSize=0; s.FrameBorderSize=0; s.ScrollbarSize=10;
    ImVec4* c=s.Colors;
    c[ImGuiCol_WindowBg]=Theme::kBg; c[ImGuiCol_ChildBg]=Theme::kPanel;
    c[ImGuiCol_PopupBg]=Theme::kPanel; c[ImGuiCol_Text]=Theme::kText;
    c[ImGuiCol_TextDisabled]=Theme::kTextDim; c[ImGuiCol_FrameBg]=Theme::kPanelAlt;
    c[ImGuiCol_FrameBgHovered]=ImVec4(0.14f,0.20f,0.36f,1);
    c[ImGuiCol_FrameBgActive]=ImVec4(0.18f,0.26f,0.45f,1);
    c[ImGuiCol_CheckMark]=Theme::kAccentHi; c[ImGuiCol_SliderGrab]=Theme::kAccent;
    c[ImGuiCol_SliderGrabActive]=Theme::kAccentHi; c[ImGuiCol_Button]=Theme::kPanelAlt;
    c[ImGuiCol_ButtonHovered]=ImVec4(0.12f,0.28f,0.55f,1);
    c[ImGuiCol_ButtonActive]=Theme::kAccent; c[ImGuiCol_Header]=ImVec4(0.12f,0.28f,0.55f,1);
    c[ImGuiCol_HeaderHovered]=ImVec4(0.18f,0.38f,0.70f,1);
    c[ImGuiCol_HeaderActive]=Theme::kAccent; c[ImGuiCol_Separator]=ImVec4(0.16f,0.24f,0.42f,1);
    c[ImGuiCol_ScrollbarGrab]=ImVec4(0.18f,0.26f,0.45f,1);
}

namespace State {
    int   tab = 0;
    bool  oneHitKill = false;
    int   statValue = 99;
    float expMultiplier = 1.0f;
}

static void DrawSectionTitle(const char* label) {
    ImGui::Dummy(ImVec2(0, 4));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::kAccentHi);
    ImGui::TextUnformatted(T(label));
    ImGui::PopStyleColor();
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 4));
}

// Forward decls for enemy-HP hook (used by One-Hit Kill checkbox here and TabBattle).
extern bool BattleHook_InstallEnemyHp();
extern void BattleHook_UninstallEnemyHp();
extern bool BattleHook_EnemyHp_IsOn();
extern "C" int g_enemyHpMode;

static void TabPlayer() {
    DrawSectionTitle(T("PLAYER"));
    ImGui::Checkbox(T("Infinite HP"), &g_infHP);
    ImGui::Checkbox(T("Infinite SP"), &g_infSP);
    if (ImGui::Checkbox(T("One-Hit Kill"), &State::oneHitKill)) {
        if (State::oneHitKill) {
            BattleHook_InstallEnemyHp();   // ensure hook is installed
            g_enemyHpMode = 1;             // 1 = enemy HP -> 1
        } else {
            g_enemyHpMode = 0;             // off (hook stays installed, harmless)
        }
    }

    // ----- HP/SP (static, Joker) -----
    DrawSectionTitle(T("HP / SP (Joker)"));
    {
        struct Row { const char* name; uintptr_t rva; };
        Row rows[] = {
            { "Current HP", GV::kCurHP_RVA },
            { "Current SP", GV::kCurSP_RVA },
        };
        static int edit[2] = {0,0};
        for (int i = 0; i < 2; ++i) {
            int v = 0; bool ok = GV::Read(rows[i].rva, v);
            ImGui::PushID(i);
            if (ok) ImGui::Text("%s = %d", T(rows[i].name), v);
            else    ImGui::Text("%s = (n/a)", T(rows[i].name));
            ImGui::SameLine(); ImGui::SetNextItemWidth(140);
            // Unique label per row; same call style as the (working) Money field.
            char id[16]; sprintf_s(id, "##e%d", i);
            ImGui::InputInt(id, &edit[i]);
            ImGui::SameLine();
            if (ImGui::Button(T("Set"))) GV::Write(rows[i].rva, edit[i]);
            ImGui::PopID();
        }
    }

    DrawSectionTitle(T("STATS"));
    ImGui::SliderInt(T("Stat value"), &State::statValue, 1, 99);
    ImGui::Button(T("Max all social stats"));   // TODO

    // ----- Money -----
    DrawSectionTitle(T("MONEY"));
    static uintptr_t s_moneyAddr = 0;
    static int s_moneyEdit = 0;
    ResolveState rs = AutoResolve_Poll();
    if (rs == ResolveState::Done && s_moneyAddr == 0)
        s_moneyAddr = AutoResolve_MoneyAddr();
    if (s_moneyAddr == 0) {
        if (ImGui::Button(T("Auto-find money address"))) AutoResolve_Begin();
        ImGui::SameLine(); ImGui::TextDisabled("%s", AutoResolve_Status());
    } else {
        int cur = 0;
        ReadProcessMemory(GetCurrentProcess(), (void*)s_moneyAddr, &cur, 4, nullptr);
        ImGui::Text("%s @ %llX = %d", T("MONEY"), (unsigned long long)s_moneyAddr, cur);
        ImGui::SetNextItemWidth(160);
        ImGui::InputInt("##moneyedit", &s_moneyEdit);
        ImGui::SameLine();
        if (ImGui::Button(T("Set Money"))) Scanner_Write(s_moneyAddr, s_moneyEdit);
        ImGui::SameLine();
        if (ImGui::Button(T("+100,000"))) Scanner_Write(s_moneyAddr, cur + 100000);
        if (ImGui::Button(T("Re-resolve"))) { s_moneyAddr = 0; AutoResolve_Begin(); }
    }

    // ----- Other static values -----
    DrawSectionTitle(T("OTHER"));
    {
        int v = 0; static int edit = 0;
        if (GV::Read(GV::kPMedalsRVA, v)) {
            ImGui::Text("P Medals = %d", v);
            ImGui::SetNextItemWidth(160);
            ImGui::InputInt("##pmed", &edit);
            ImGui::SameLine();
            if (ImGui::Button(T("Set P Medals"))) GV::Write(GV::kPMedalsRVA, edit);
        }
        if (GV::Read(GV::kPlaytime, v)) {
            long long secs = (long long)v / 30;
            ImGui::Text("Playtime = %d (~%lldh %02lldm)", v, secs/3600, (secs%3600)/60);
        }
    }
}

// TabPersonas() は PersonaTab.cpp で実装（主人公の現在ペルソナを変更）。
// 旧パーティスロット編集版はここから削除。
extern void TabPersonas();

extern uint8_t Trainer_GetItemCount(int index);
extern void    Trainer_SetItemCount(int index, uint8_t count);
extern uint8_t Trainer_GetEquipCount(int cat, int offset);
extern void    Trainer_SetEquipCount(int cat, int offset, uint8_t count);
extern uint8_t Trainer_GetMiscCount(int cat, int offset);
extern void    Trainer_SetMiscCount(int cat, int offset, uint8_t count);

static void TabItems() {
    DrawSectionTitle(T("ITEMS / EQUIPMENT"));
    static int  catSel = 0;   // 0=Consumable,1=Melee,2=Ranged,3=Armor,4=Accessory
    static char filter[64] = "";
    static int  giveQty = 99;
    static char status[96] = "";

    const char* catNames[] = { "Consumables", "Melee Weapons", "Ranged Weapons", "Armor", "Accessories", "Skill Cards", "Treasure", "Outfits", "Key Items" };
    ImGui::SetNextItemWidth(200);
    if (ImGui::BeginCombo(T("Category"), T(catNames[catSel]))) {
        for (int i = 0; i < 9; ++i)
            if (ImGui::Selectable(T(catNames[i]), catSel==i)) { catSel=i; filter[0]='\0'; }
        ImGui::EndCombo();
    }

    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##itemfilter", T("Search (EN name)..."), filter, sizeof(filter));
    ImGui::SetNextItemWidth(120);
    ImGui::InputInt("Qty", &giveQty);
    if (giveQty < 0) giveQty = 0; if (giveQty > 99) giveQty = 99;
    ImGui::SameLine();
    if (ImGui::Button(T("Give all shown"))) {
        int n = 0;
        if (catSel == 0) {
            for (const ItemInfo* it : FilterItems(filter)) { Trainer_SetItemCount(it->index,(uint8_t)giveQty); if(++n>=800)break; }
        } else if (catSel >= 1 && catSel <= 4) {
            int cat = catSel - 1;
            for (const EquipInfo* e : FilterEquip(filter, cat)) { Trainer_SetEquipCount(e->cat,e->offset,(uint8_t)giveQty); if(++n>=800)break; }
        } else {
            int cat = catSel - 5;  // 5..8 -> MISC 0..3
            for (const MiscInfo* m : FilterMisc(filter, cat)) { Trainer_SetMiscCount(m->cat,m->offset,(uint8_t)giveQty); if(++n>=800)break; }
        }
        snprintf(status, sizeof(status), "Set %d entries to %d", n, giveQty);
    }

    ImGui::BeginChild("itemlist", ImVec2(0, 300), true);
    if (catSel == 0) {
        for (const ItemInfo* it : FilterItems(filter)) {
            uint8_t cur = Trainer_GetItemCount(it->index);
            ImGui::PushID(it->index);
            ImGui::Text("%-28s x%d", LangName(it->name_en, it->name_ja), cur);
            ImGui::SameLine(320);
            if (ImGui::SmallButton("x99")) { Trainer_SetItemCount(it->index,99); snprintf(status,sizeof(status),"%s -> 99",LangName(it->name_en, it->name_ja)); }
            ImGui::SameLine();
            if (ImGui::SmallButton("0"))   { Trainer_SetItemCount(it->index,0);  snprintf(status,sizeof(status),"%s -> 0",LangName(it->name_en, it->name_ja)); }
            ImGui::PopID();
        }
    } else if (catSel >= 1 && catSel <= 4) {
        int cat = catSel - 1;
        for (const EquipInfo* e : FilterEquip(filter, cat)) {
            uint8_t cur = Trainer_GetEquipCount(e->cat, e->offset);
            ImGui::PushID(e->offset * 4 + e->cat);
            ImGui::Text("%-28s x%d", LangName(e->name_en, e->name_ja), cur);
            ImGui::SameLine(320);
            if (ImGui::SmallButton("x99")) { Trainer_SetEquipCount(e->cat,e->offset,99); snprintf(status,sizeof(status),"%s -> 99",LangName(e->name_en, e->name_ja)); }
            ImGui::SameLine();
            if (ImGui::SmallButton("0"))   { Trainer_SetEquipCount(e->cat,e->offset,0);  snprintf(status,sizeof(status),"%s -> 0",LangName(e->name_en, e->name_ja)); }
            ImGui::PopID();
        }
    } else {
        int cat = catSel - 5;  // MISC 0..3
        for (const MiscInfo* m : FilterMisc(filter, cat)) {
            uint8_t cur = Trainer_GetMiscCount(m->cat, m->offset);
            ImGui::PushID(m->offset * 4 + m->cat + 10000);
            ImGui::Text("%-28s x%d", LangName(m->name_en, m->name_ja), cur);
            ImGui::SameLine(320);
            if (ImGui::SmallButton("x99")) { Trainer_SetMiscCount(m->cat,m->offset,99); snprintf(status,sizeof(status),"%s -> 99",LangName(m->name_en, m->name_ja)); }
            ImGui::SameLine();
            if (ImGui::SmallButton("0"))   { Trainer_SetMiscCount(m->cat,m->offset,0);  snprintf(status,sizeof(status),"%s -> 0",LangName(m->name_en, m->name_ja)); }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();

    if (status[0]) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::kAccentHi);
        ImGui::TextWrapped("%s", status);
        ImGui::PopStyleColor();
    }
}

// --- Battle hooks (BattleHooks.cpp) ---
extern bool BattleHook_InstallJokerXP();    extern void BattleHook_UninstallJokerXP();    extern bool BattleHook_JokerXP_IsOn();
extern bool BattleHook_InstallPartyXP();    extern void BattleHook_UninstallPartyXP();    extern bool BattleHook_PartyXP_IsOn();
extern bool BattleHook_InstallMoney();      extern void BattleHook_UninstallMoney();      extern bool BattleHook_Money_IsOn();
extern bool BattleHook_InstallPersonaXP();  extern void BattleHook_UninstallPersonaXP();  extern bool BattleHook_PersonaXP_IsOn();
extern bool BattleHook_InstallInfBullets(); extern void BattleHook_UninstallInfBullets(); extern bool BattleHook_InfBullets_IsOn();
extern "C" int g_jokerXpMul;
extern "C" int g_partyXpMul;
extern "C" int g_moneyMul;
extern "C" int g_pPersonaXpMul;
extern bool BattleHook_InstallEnemyHp();    extern void BattleHook_UninstallEnemyHp();    extern bool BattleHook_EnemyHp_IsOn();
extern "C" int g_enemyHpMode;
extern "C" int g_enemySpZero;
extern "C" int g_allyInfHp;

static void TabBattle() {
    DrawSectionTitle(T("BATTLE"));

    DrawSectionTitle(T("JOKER EXP MULTIPLIER"));
    // ON/OFF: フックの設置/解除
    bool on = BattleHook_JokerXP_IsOn();
    if (ImGui::Checkbox(T("Enable Joker EXP multiplier"), &on)) {
        if (on) {
            if (!BattleHook_InstallJokerXP())
                ImGui::OpenPopup("hookfail");
        } else {
            BattleHook_UninstallJokerXP();
        }
    }
    // 倍率スライダー (×1.0 ～ ×10.0 を ×100 整数で保持)
    static float mul = 1.0f;
    ImGui::SetNextItemWidth(200);
    if (ImGui::SliderFloat(T("EXP multiplier"), &mul, 1.0f, 10.0f, "%.2fx")) {
        g_jokerXpMul = (int)(mul * 100.0f + 0.5f);
        if (g_jokerXpMul < 1) g_jokerXpMul = 1;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(%d%%)", g_jokerXpMul);

    DrawSectionTitle(T("PARTY EXP MULTIPLIER"));
    bool pon = BattleHook_PartyXP_IsOn();
    if (ImGui::Checkbox(T("Enable Party EXP multiplier"), &pon)) {
        if (pon) { if (!BattleHook_InstallPartyXP()) ImGui::OpenPopup("phookfail"); }
        else     { BattleHook_UninstallPartyXP(); }
    }
    static float pmul = 1.0f;
    ImGui::SetNextItemWidth(200);
    if (ImGui::SliderFloat(T("Party EXP multiplier"), &pmul, 1.0f, 10.0f, "%.2fx")) {
        g_partyXpMul = (int)(pmul * 100.0f + 0.5f);
        if (g_partyXpMul < 1) g_partyXpMul = 1;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("(%d%%)", g_partyXpMul);
    if (ImGui::BeginPopup("phookfail")) {
        ImGui::TextUnformatted("Party hook failed (AOB not found)");
        ImGui::EndPopup();
    }

    DrawSectionTitle(T("MONEY MULTIPLIER"));
    bool mon = BattleHook_Money_IsOn();
    if (ImGui::Checkbox(T("Enable Money multiplier"), &mon)) {
        if (mon) BattleHook_InstallMoney(); else BattleHook_UninstallMoney();
    }
    static float mmul = 1.0f;
    ImGui::SetNextItemWidth(200);
    if (ImGui::SliderFloat(T("Money multiplier"), &mmul, 1.0f, 10.0f, "%.2fx")) {
        g_moneyMul = (int)(mmul * 100.0f + 0.5f); if (g_moneyMul < 1) g_moneyMul = 1;
    }
    ImGui::SameLine(); ImGui::TextDisabled("(%d%%)", g_moneyMul);

    DrawSectionTitle(T("PERSONA EXP MULTIPLIER"));
    bool ppx = BattleHook_PersonaXP_IsOn();
    if (ImGui::Checkbox(T("Enable equipped-Persona EXP multiplier"), &ppx)) {
        if (ppx) BattleHook_InstallPersonaXP(); else BattleHook_UninstallPersonaXP();
    }
    static float ppmul = 1.0f;
    ImGui::SetNextItemWidth(200);
    if (ImGui::SliderFloat(T("Persona EXP multiplier"), &ppmul, 1.0f, 10.0f, "%.2fx")) {
        g_pPersonaXpMul = (int)(ppmul * 100.0f + 0.5f); if (g_pPersonaXpMul < 1) g_pPersonaXpMul = 1;
    }
    ImGui::SameLine(); ImGui::TextDisabled("(%d%%)", g_pPersonaXpMul);

    DrawSectionTitle(T("INFINITE BULLETS"));
    bool ib = BattleHook_InfBullets_IsOn();
    if (ImGui::Checkbox(T("Infinite bullets (ammo stays >= 16)"), &ib)) {
        if (ib) BattleHook_InstallInfBullets(); else BattleHook_UninstallInfBullets();
    }

    DrawSectionTitle(T("ENEMY HP / 1-HIT-KILL"));
    // この1フックで「敵HP・敵SP0・味方無限HP」をまとめて制御
    bool eh = BattleHook_EnemyHp_IsOn();
    if (ImGui::Checkbox(T("Enable enemy/ally HP hook"), &eh)) {
        if (eh) BattleHook_InstallEnemyHp(); else BattleHook_UninstallEnemyHp();
    }
    if (eh) {
        // 敵HPモード: 0=なし, 1=1撃化, 2=HP9999
        const char* modes[] = { "None", "1-Hit-Kill (HP->1)", "Tanky (HP->9999)" };
        ImGui::SetNextItemWidth(200);
        if (ImGui::BeginCombo(T("Enemy HP mode"), T(modes[g_enemyHpMode]))) {
            for (int i = 0; i < 3; ++i)
                if (ImGui::Selectable(T(modes[i]), g_enemyHpMode==i)) g_enemyHpMode = i;
            ImGui::EndCombo();
        }
        bool spz = (g_enemySpZero != 0);
        if (ImGui::Checkbox(T("Enemy SP -> 0"), &spz)) g_enemySpZero = spz ? 1 : 0;
        bool ally = (g_allyInfHp != 0);
        if (ImGui::Checkbox(T("Ally infinite HP (>=125)"), &ally)) g_allyInfHp = ally ? 1 : 0;
    }

    ImGui::PushStyleColor(ImGuiCol_Text, Theme::kTextDim);
    ImGui::TextWrapped("%s", T("Multiplies EXP at battle end. Test with a low value first."));
    ImGui::PopStyleColor();

    if (ImGui::BeginPopup("hookfail")) {
        ImGui::TextUnformatted("フック設置に失敗 (AOB が見つかりません)");
        ImGui::EndPopup();
    }
}

extern uint16_t Trainer_GetSocial(int idx);
extern void     Trainer_SetSocial(int idx, uint16_t value);
extern void     Trainer_MaxAllSocial();
extern uint16_t Trainer_GetSocialMax(int idx);

static void TabMisc() {
    DrawSectionTitle(T("SOCIAL STATS"));
    static const char* socialNames[5] = { "Knowledge", "Charm", "Proficiency", "Guts", "Kindness" };
    for (int i = 0; i < 5; ++i) {
        ImGui::PushID(900 + i);
        uint16_t cur = Trainer_GetSocial(i);
        uint16_t mx  = Trainer_GetSocialMax(i);
        ImGui::Text("%-12s %d / %d", T(socialNames[i]), cur, mx);
        ImGui::SameLine(220);
        if (ImGui::SmallButton("MAX")) Trainer_SetSocial(i, mx);
        ImGui::PopID();
    }
    if (ImGui::Button(T("Max all social stats"))) Trainer_MaxAllSocial();

    ImGui::Dummy(ImVec2(0, 12));
    // Language toggle
    if (ImGui::Button(Lang_Get() == Lang::EN ? "Language: 日本語" : "Language: EN"))
        Lang_Toggle();
}

void RenderModMenu(bool* p_open) {
    ImGui::SetNextWindowSize(ImVec2(760, 560), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(60, 60), ImGuiCond_FirstUseEver);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##p5r_modmenu", p_open,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();
    float ww = ImGui::GetWindowWidth();
    dl->AddRectFilled(wp, ImVec2(wp.x+ww, wp.y+34),
                      ImGui::ColorConvertFloat4ToU32(Theme::kAccent), 6.0f,
                      ImDrawFlags_RoundCornersTop);
    ImGui::SetCursorPos(ImVec2(14, 8));
    ImGui::TextUnformatted("ELIZABETH MENU  v0.9 beta");
    ImGui::SetCursorPos(ImVec2(0, 34));

    const char* tabKeys[] = { "Player","Personas","Party","Items","Battle","Misc","Scanner" };
    ImGui::BeginChild("sidebar", ImVec2(150, 0), true);

    // --- Animated GIF icon at the top of the sidebar, with a framed border ---
    if (GifIcon_IsLoaded()) {
        int iw = 0, ih = 0;
        ID3D11ShaderResourceView* srv = GifIcon_CurrentFrame(&iw, &ih);
        if (srv && iw > 0 && ih > 0) {
            const float box = 120.0f;   // icon box height
            float avail = ImGui::GetContentRegionAvail().x;   // sidebar inner width
            float scale = box / (float)ih;
            float dw = iw * scale;
            if (dw > avail) { scale = avail / (float)iw; dw = avail; }
            float dh = ih * scale;

            ImVec2 p0 = ImGui::GetCursorScreenPos();
            float boxW = avail, boxH = dh + 8.0f;
            ImVec2 boxBR(p0.x + boxW, p0.y + boxH);
            ImVec2 imgPos(p0.x + (boxW - dw) * 0.5f, p0.y + 4.0f);

            ImDrawList* sdl = ImGui::GetWindowDrawList();
            sdl->AddRectFilled(p0, boxBR,
                ImGui::ColorConvertFloat4ToU32(Theme::kPanel), 6.0f);
            sdl->AddImage((ImTextureID)(intptr_t)srv, imgPos,
                          ImVec2(imgPos.x + dw, imgPos.y + dh));
            sdl->AddRect(p0, boxBR,
                ImGui::ColorConvertFloat4ToU32(Theme::kAccentHi), 6.0f, 0, 2.0f);

            ImGui::Dummy(ImVec2(boxW, boxH + 6.0f));   // reserve space, push tabs down
        }
    }

    for (int i = 0; i < IM_ARRAYSIZE(tabKeys); ++i) {
        if (ImGui::Selectable(T(tabKeys[i]), State::tab == i, 0, ImVec2(0, 28)))
            State::tab = i;
    }
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14, 12));
    ImGui::BeginChild("content", ImVec2(0, 0), true);
    switch (State::tab) {
        case 0: TabPlayer();        break;
        case 1: TabPersonas();      break;
        case 2: TabParty();         break;
        case 3: TabItems();         break;
        case 4: TabBattle();        break;
        case 5: TabMisc();          break;
        case 6: RenderScannerTab(); break;
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::End();
    ImGui::PopStyleVar();
}
