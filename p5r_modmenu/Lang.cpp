// Lang.cpp
#include "Lang.h"
#include <cstring>

namespace {
    Lang g_lang = Lang::EN;

    struct Pair { const char* en; const char* ja; };

    // English key -> Japanese. Keep keys identical to the literals used in UI.
    const Pair kTable[] = {
        { "Player",            "プレイヤー" },
        { "Personas",          "ペルソナ" },
        { "Items",             "アイテム" },
        { "Battle",            "バトル" },
        { "Misc",              "その他" },
        { "Scanner",           "スキャナー" },

        { "PLAYER",            "プレイヤー" },
        { "Infinite HP",       "HP無限" },
        { "Infinite SP",       "SP無限" },
        { "One-Hit Kill",      "一撃必殺" },
        { "STATS",             "ステータス" },
        { "Stat value",        "ステータス値" },
        { "Max all social stats", "社会ステータス全最大" },

        { "HP / SP (Joker)",   "HP / SP (主人公)" },
        { "Current HP",        "現在HP" },
        { "Current SP",        "現在SP" },
        { "Set",               "設定" },

        { "MONEY",             "所持金" },
        { "Auto-find money address", "所持金アドレス自動検出" },
        { "Set Money",         "所持金を設定" },
        { "+100,000",          "+100,000" },
        { "Re-resolve",        "再検出" },

        { "OTHER",             "その他" },
        { "Set P Medals",      "Pメダルを設定" },

        { "PERSONAS",          "ペルソナ" },
        { "BATTLE",            "バトル" },
        { "Always battle advantage", "常に先制" },
        { "Auto-fill baton pass",    "バトンタッチ自動" },
        { "EXP multiplier",    "経験値倍率" },

        { "No random encounters", "エンカウントなし" },
        { "Instant text",      "瞬間テキスト" },

        // --- Section titles ---
        { "PLAYER",            "プレイヤー" },
        { "HP / SP (Joker)",   "HP / SP (主人公)" },
        { "STATS",             "ステータス" },
        { "MONEY",             "所持金" },
        { "OTHER",             "その他" },
        { "ITEMS / EQUIPMENT", "アイテム / 装備" },
        { "BATTLE",            "バトル" },
        { "JOKER EXP MULTIPLIER",   "主人公 経験値倍率" },
        { "PARTY EXP MULTIPLIER",   "仲間 経験値倍率" },
        { "MONEY MULTIPLIER",       "獲得マネー倍率" },
        { "PERSONA EXP MULTIPLIER", "ペルソナ 経験値倍率" },
        { "INFINITE BULLETS",       "弾数無限" },
        { "ENEMY HP / 1-HIT-KILL",  "敵HP / 一撃必殺" },
        { "MISC",              "その他" },
        { "SOCIAL STATS",      "ソーシャルステータス" },
        { "CHANGE PERSONA",    "ペルソナ変更" },
        { "SKILL SLOTS",       "スキル枠" },

        // --- Items / Equipment tab ---
        { "Category",          "カテゴリ" },
        { "Give all shown",    "表示中すべて付与" },
        { "Search (EN name)...", "検索 (英名/ローマ字)..." },
        { "Consumables",       "消費アイテム" },
        { "Melee Weapons",     "近接武器" },
        { "Ranged Weapons",    "銃" },
        { "Armor",             "防具" },
        { "Accessories",       "アクセサリ" },
        { "Skill Cards",       "スキルカード" },
        { "Treasure",          "売却品" },
        { "Outfits",           "衣装" },
        { "Key Items",         "大事なもの" },
        { "Qty",               "個数" },

        // --- Battle hooks ---
        { "Enable Joker EXP multiplier",   "主人公EXP倍率を有効化" },
        { "Enable Party EXP multiplier",   "仲間EXP倍率を有効化" },
        { "Enable Money multiplier",       "マネー倍率を有効化" },
        { "Enable equipped-Persona EXP multiplier", "装備ペルソナEXP倍率を有効化" },
        { "Infinite bullets (ammo stays >= 16)", "弾数無限 (16発以上を維持)" },
        { "Enable enemy/ally HP hook",     "敵/味方HPフックを有効化" },
        { "Enemy HP mode",                 "敵HPモード" },
        { "Enemy SP -> 0",                 "敵SPを0に" },
        { "Ally infinite HP (>=125)",      "味方HP無限 (125以上)" },
        { "Party EXP multiplier",          "仲間EXP倍率" },
        { "Money multiplier",              "マネー倍率" },
        { "Persona EXP multiplier",        "ペルソナEXP倍率" },

        // --- Persona tab ---
        { "Slot",              "枠" },
        { "Level",             "レベル" },
        { "EXP",               "経験値" },
        { "Change",            "変更" },
        { "Clear",             "クリア" },
        { "Search persona...", "ペルソナ検索..." },
        { "Search skill...",   "スキル検索..." },
        { "Set all stats to 99", "全ステータスを99に" },
        { "Select a persona",  "ペルソナを選択してください" },

        // --- Enemy HP modes ---
        { "None",              "なし" },
        { "1-Hit-Kill (HP->1)","一撃必殺 (HP1)" },
        { "Tanky (HP->9999)",  "高耐久 (HP9999)" },
        // --- Social stat names ---
        { "Knowledge",         "知識" },
        { "Charm",             "魅力" },
        { "Proficiency",       "器用さ" },
        { "Guts",              "度胸" },
        { "Kindness",          "優しさ" },
        { "Max all social stats", "全ソーシャルステMAX" },

        { "Multiplies EXP at battle end. Test with a low value first.",
          "戦闘終了時のEXPに倍率を適用。まず低い倍率で動作確認を。" },

        // --- Trait ---
        { "TRAIT",             "特性" },
        { "Current trait",     "現在の特性" },
        { "Change trait",      "特性を変更" },
        { "Search trait...",   "特性を検索..." },
        { "Trait",             "特性" },

        { "Language: EN",      "言語: 日本語" },  // toggle button label
    };
    const int kCount = (int)(sizeof(kTable)/sizeof(kTable[0]));
}

void Lang_Set(Lang l) { g_lang = l; }
Lang Lang_Get()       { return g_lang; }
void Lang_Toggle()    { g_lang = (g_lang == Lang::EN) ? Lang::JA : Lang::EN; }

const char* T(const char* key) {
    if (g_lang == Lang::EN) return key;       // EN: key is already English
    for (int i = 0; i < kCount; ++i)
        if (std::strcmp(kTable[i].en, key) == 0)
            return kTable[i].ja;
    return key;                                // no translation -> show key
}

const char* LangName(const char* en, const char* ja) {
    return (g_lang == Lang::JA) ? ja : en;
}
