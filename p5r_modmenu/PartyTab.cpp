// =============================================================================
//  PartyTab.cpp  -  パーティメンバー編集タブ（HP/SP/Lv/XP, 0x2A0 stride）
// -----------------------------------------------------------------------------
//  ★まず「現在値」を見て、各メンバーに妥当な HP 等が並んでいるか確認すること。
//   値がデタラメ(0 や巨大値ばかり)なら 0x2A0 間隔やオフセットが
//   このバージョンと違う → 書き込まないこと（GameValues.h の定数を要調整）。
// =============================================================================
#include "imgui.h"
#include <cstdint>
#include <cstdio>

extern int  Trainer_GetMemberHP(int idx);
extern int  Trainer_GetMemberSP(int idx);
extern int  Trainer_GetMemberLevel(int idx);
extern int  Trainer_GetMemberXP(int idx);
extern void Trainer_SetMemberHP(int idx, int v);
extern void Trainer_SetMemberSP(int idx, int v);
extern void Trainer_SetMemberLevel(int idx, int v);
extern void Trainer_SetMemberXP(int idx, int v);

static const ImVec4 kAccentHi = ImVec4(1.00f, 0.18f, 0.22f, 1.00f);
static const ImVec4 kDim      = ImVec4(0.55f, 0.55f, 0.58f, 1.00f);
static const ImVec4 kWarn     = ImVec4(1.00f, 0.75f, 0.20f, 1.00f);

// メンバー名（0x2A0 間隔の並び順。実機で確認して必要なら修正）
static const char* kMemberNames[] = {
    "主人公 Joker", "竜司 Ryuji", "モルガナ Morgana", "杏 Ann",
    "祐介 Yusuke", "真 Makoto", "春 Haru", "(7)", "(8)", "(9)"
};
static const int kNumMembers = 10;

void TabParty() {
    static char status[96] = "";

    ImGui::Dummy(ImVec2(0, 4));
    ImGui::PushStyleColor(ImGuiCol_Text, kWarn);
    ImGui::TextWrapped("注意: まず各メンバーの現在値を確認。HP等が妥当な値なら構造OK。"
                       "0や異常値ばかりなら書き込まないでください。");
    ImGui::PopStyleColor();
    ImGui::Separator();

    // 一括ボタン
    ImGui::Dummy(ImVec2(0, 4));
    if (ImGui::Button("全員HP/SPを999に")) {
        for (int i = 0; i < kNumMembers; ++i) {
            int hp = Trainer_GetMemberHP(i);
            if (hp > 0 && hp < 100000) {   // 妥当な範囲のメンバーだけ
                Trainer_SetMemberHP(i, 999);
                Trainer_SetMemberSP(i, 999);
            }
        }
        snprintf(status, sizeof(status), "全員HP/SP -> 999 (妥当メンバーのみ)");
    }
    ImGui::SameLine();
    if (ImGui::Button("全員XPを9999999に")) {
        for (int i = 0; i < kNumMembers; ++i) {
            int hp = Trainer_GetMemberHP(i);
            if (hp > 0 && hp < 100000)
                Trainer_SetMemberXP(i, 9999999);
        }
        snprintf(status, sizeof(status), "全員XP -> 9999999 (妥当メンバーのみ)");
    }

    ImGui::Dummy(ImVec2(0, 6));

    // テーブル: メンバーごとに HP/SP/Lv/XP 表示 + 個別編集
    if (ImGui::BeginTable("party", 6,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Member");
        ImGui::TableSetupColumn("HP");
        ImGui::TableSetupColumn("SP");
        ImGui::TableSetupColumn("Lv");
        ImGui::TableSetupColumn("XP");
        ImGui::TableSetupColumn("Edit");
        ImGui::TableHeadersRow();

        for (int i = 0; i < kNumMembers; ++i) {
            int hp = Trainer_GetMemberHP(i);
            int sp = Trainer_GetMemberSP(i);
            int lv = Trainer_GetMemberLevel(i);
            int xp = Trainer_GetMemberXP(i);

            // 妥当性ざっくり判定（HPが1..99999なら有効そう）
            bool plausible = (hp > 0 && hp < 100000 && lv >= 0 && lv <= 99);

            ImGui::TableNextRow();
            ImGui::PushID(i);

            ImGui::TableSetColumnIndex(0);
            if (plausible) ImGui::TextUnformatted(kMemberNames[i]);
            else { ImGui::PushStyleColor(ImGuiCol_Text, kDim);
                   ImGui::Text("%s ?", kMemberNames[i]);
                   ImGui::PopStyleColor(); }

            ImGui::TableSetColumnIndex(1); ImGui::Text("%d", hp);
            ImGui::TableSetColumnIndex(2); ImGui::Text("%d", sp);
            ImGui::TableSetColumnIndex(3); ImGui::Text("%d", lv);
            ImGui::TableSetColumnIndex(4); ImGui::Text("%d", xp);

            ImGui::TableSetColumnIndex(5);
            ImGui::BeginDisabled(!plausible);
            if (ImGui::SmallButton("HP/SP 999")) {
                Trainer_SetMemberHP(i, 999);
                Trainer_SetMemberSP(i, 999);
                snprintf(status, sizeof(status), "%s HP/SP -> 999", kMemberNames[i]);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Lv99")) {
                Trainer_SetMemberLevel(i, 99);
                snprintf(status, sizeof(status), "%s Lv -> 99", kMemberNames[i]);
            }
            ImGui::EndDisabled();

            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    if (status[0]) {
        ImGui::Dummy(ImVec2(0, 6));
        ImGui::PushStyleColor(ImGuiCol_Text, kAccentHi);
        ImGui::TextWrapped("%s", status);
        ImGui::PopStyleColor();
    }
}
