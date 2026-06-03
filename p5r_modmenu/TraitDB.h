// TraitDB.h - persona trait ID <-> name (EN + JA). From P5R-main database.
// Trait ID is a u16 stored at persona slot + kOffTrait.
#pragma once
#include <cstdint>
#include <cstring>
#include <cctype>
#include <vector>
#include "Romaji.h"

#if !defined(PDB_PICK)
  #if defined(PERSONADB_EN)
    #define PDB_PICK(en, ja) en
  #else
    #define PDB_PICK(en, ja) ja
  #endif
#endif

struct TraitInfo {
    uint16_t    id;
    const char* name;
    const char* name_en;
    const char* name_ja;
};

static const TraitInfo kTraitDB[] = {
    { 6, PDB_PICK("Relentless","深追いの気質"), "Relentless", "深追いの気質" },
    { 9, PDB_PICK("Saviour Bloodline","救い手の血統"), "Saviour Bloodline", "救い手の血統" },
    { 10, PDB_PICK("Grace of Mother","母なる神の恵み"), "Grace of Mother", "母なる神の恵み" },
    { 14, PDB_PICK("Relief Bloodline","支援の血統"), "Relief Bloodline", "支援の血統" },
    { 15, PDB_PICK("Ave Maria","アヴェマリア"), "Ave Maria", "アヴェマリア" },
    { 17, PDB_PICK("Foul Stench","淀みきったオーラ"), "Foul Stench", "淀みきったオーラ" },
    { 22, PDB_PICK("Static Electricity","追い撃つ帯電体質"), "Static Electricity", "追い撃つ帯電体質" },
    { 23, PDB_PICK("Ghost Nest","汚れた霊の巣窟"), "Ghost Nest", "汚れた霊の巣窟" },
    { 24, PDB_PICK("Cold-Blooded","後追いする冷血"), "Cold-Blooded", "後追いする冷血" },
    { 30, PDB_PICK("Allure of Wisdom","知恵の誘惑"), "Allure of Wisdom", "知恵の誘惑" },
    { 38, PDB_PICK("Frenzied Bull","逆上の雄牛"), "Frenzied Bull", "逆上の雄牛" },
    { 46, PDB_PICK("Intense Focus","各個集中の眼差し"), "Intense Focus", "各個集中の眼差し" },
    { 54, PDB_PICK("Mighty Gaze","一騎当千の眼差し"), "Mighty Gaze", "一騎当千の眼差し" },
    { 57, PDB_PICK("Striking Weight","型破りの重量"), "Striking Weight", "型破りの重量" },
    { 58, PDB_PICK("Undying Fury","究極の怒髪天"), "Undying Fury", "究極の怒髪天" },
    { 62, PDB_PICK("Retaliating Body","報復する肉体"), "Retaliating Body", "報復する肉体" },
    { 63, PDB_PICK("Inviolable Beauty","不可視の美貌"), "Inviolable Beauty", "不可視の美貌" },
    { 65, PDB_PICK("Pagan Allure","異端の魅力"), "Pagan Allure", "異端の魅力" },
    { 70, PDB_PICK("Rare Antibody","並外れた抗体"), "Rare Antibody", "並外れた抗体" },
    { 71, PDB_PICK("Immunity","鉄壁の抗体"), "Immunity", "鉄壁の抗体" },
    { 73, PDB_PICK("Skilful Combo","連鎖の手管"), "Skilful Combo", "連鎖の手管" },
    { 74, PDB_PICK("Linked Bloodline","繋がれし血脈"), "Linked Bloodline", "繋がれし血脈" },
    { 78, PDB_PICK("Foul Odor","伝染する淀み臭"), "Foul Odor", "伝染する淀み臭" },
    { 79, PDB_PICK("Thermal Conduct","指先からの熱伝導"), "Thermal Conduct", "指先からの熱伝導" },
    { 86, PDB_PICK("Pinch Anchor","背水のアンカー"), "Pinch Anchor", "背水のアンカー" },
    { 87, PDB_PICK("Vitality of the Tree","松の生命力"), "Vitality of the Tree", "松の生命力" },
    { 88, PDB_PICK("Gloomy Child","悪天候の申し子"), "Gloomy Child", "悪天候の申し子" },
    { 94, PDB_PICK("Skillful Technique","妙技の手管"), "Skillful Technique", "妙技の手管" },
    { 95, PDB_PICK("Universal Law","森羅万象の理"), "Universal Law", "森羅万象の理" },
    { 97, PDB_PICK("Ailment Hunter","パンデミックの瞳"), "Ailment Hunter", "パンデミックの瞳" },
    { 98, PDB_PICK("Hollow Jester","虚無の道化師"), "Hollow Jester", "虚無の道化師" },
    { 102, PDB_PICK("Deathly lIness","断罪の宣告者"), "Deathly lIness", "断罪の宣告者" },
    { 103, PDB_PICK("Omen","断罪の宣告者"), "Omen", "断罪の宣告者" },
    { 129, PDB_PICK("Explosive Scheme","はじける演算力"), "Explosive Scheme", "はじける演算力" },
    { 131, PDB_PICK("Infinite Scheme","底しれぬ演算力"), "Infinite Scheme", "底しれぬ演算力" },
    { 132, PDB_PICK("Raging Temper","荒ぶる気性"), "Raging Temper", "荒ぶる気性" },
    { 133, PDB_PICK("Eccentric Temper","破天荒の気性"), "Eccentric Temper", "破天荒の気性" },
    { 135, PDB_PICK("Proud Presence","気高き風格"), "Proud Presence", "気高き風格" },
    { 136, PDB_PICK("Majestic Presence","威風堂々の風格"), "Majestic Presence", "威風堂々の風格" },
    { 138, PDB_PICK("Mastery of Magic","魔性の極意"), "Mastery of Magic", "魔性の極意" },
    { 139, PDB_PICK("Pinnacle of Magic","魔性の極致"), "Pinnacle of Magic", "魔性の極致" },
    { 141, PDB_PICK("Scoundrel Eyes","無類の眼力"), "Scoundrel Eyes", "無類の眼力" },
    { 142, PDB_PICK("Unparalleled Eyes","国士無双の眼力"), "Unparalleled Eyes", "国士無双の眼力" },
    { 144, PDB_PICK("Gaia Pact","万物のはからい"), "Gaia Pact", "万物のはからい" },
    { 145, PDB_PICK("Gaia Blessing","万物の恩寵"), "Gaia Blessing", "万物の恩寵" },
    { 147, PDB_PICK("Icy Glare","冷徹な気質"), "Icy Glare", "冷徹な気質" },
    { 148, PDB_PICK("Cool Customer","泰然自若の気質"), "Cool Customer", "泰然自若の気質" },
    { 150, PDB_PICK("Tactical Spirit","策士の気概"), "Tactical Spirit", "策士の気概" },
    { 151, PDB_PICK("Ingenious Spirit","謀略の気概"), "Ingenious Spirit", "謀略の気概" },
    { 152, PDB_PICK("Flawless Spirit","機略縦横の気概"), "Flawless Spirit", "機略縦横の気概" },
    { 153, PDB_PICK("Veil of Midnight","真夜中のベール"), "Veil of Midnight", "真夜中のベール" },
    { 154, PDB_PICK("Veil of Sunrise","夜明けのベール"), "Veil of Sunrise", "夜明けのベール" },
    { 156, PDB_PICK("Heated Bloodline","拝火の血統"), "Heated Bloodline", "拝火の血統" },
    { 157, PDB_PICK("Drunken Passion","酩酊必死の情熱"), "Drunken Passion", "酩酊必死の情熱" },
    { 158, PDB_PICK("Frigid Bloodline","凍てつく血統"), "Frigid Bloodline", "凍てつく血統" },
    { 159, PDB_PICK("Cocytus","コキュートス"), "Cocytus", "コキュートス" },
    { 160, PDB_PICK("Electric Bloodline","雷呼びの血統"), "Electric Bloodline", "雷呼びの血統" },
    { 161, PDB_PICK("Bargain Bolts","狩猟月の予感"), "Bargain Bolts", "狩猟月の予感" },
    { 162, PDB_PICK("Wind Bloodline","風来の血統"), "Wind Bloodline", "風来の血統" },
    { 163, PDB_PICK("Vahana's Wings","ヴァーハナの羽ばたき"), "Vahana's Wings", "ヴァーハナの羽ばたき" },
    { 164, PDB_PICK("Psychic Bloodline","念視の血統"), "Psychic Bloodline", "念視の血統" },
    { 165, PDB_PICK("Chi You's Blessing","兵主神の異能"), "Chi You's Blessing", "兵主神の異能" },
    { 166, PDB_PICK("Atomic Bloodline","熱病みの血統"), "Atomic Bloodline", "熱病みの血統" },
    { 167, PDB_PICK("Atomic Hellscape","灼熱の修羅道"), "Atomic Hellscape", "灼熱の修羅道" },
    { 168, PDB_PICK("Blessed Bloodline","祝福された血統"), "Blessed Bloodline", "祝福された血統" },
    { 169, PDB_PICK("Martyr's Gift","代理人の恩恵"), "Martyr's Gift", "代理人の恩恵" },
    { 170, PDB_PICK("Cursed Bloodline","呪われた血統"), "Cursed Bloodline", "呪われた血統" },
    { 171, PDB_PICK("Mother's Lament","豊穣神の無念"), "Mother's Lament", "豊穣神の無念" },
    { 173, PDB_PICK("Gluttonmouth","貧食の口先"), "Gluttonmouth", "貧食の口先" },
    { 174, PDB_PICK("Demon's Bite","鬼の一口"), "Demon's Bite", "鬼の一口" },
    { 175, PDB_PICK("Mouth of Savoring","味わいの口先"), "Mouth of Savoring", "味わいの口先" },
    { 176, PDB_PICK("Naranari","ナーラーナーリー"), "Naranari", "ナーラーナーリー" },
    { 177, PDB_PICK("Hallowed Spirit","聖別された魂"), "Hallowed Spirit", "聖別された魂" },
    { 178, PDB_PICK("Potent Hypnosis","卓越した暗示力"), "Potent Hypnosis", "卓越した暗示力" },
    { 179, PDB_PICK("Wealth of Lotus","蓮華がもたらす富"), "Wealth of Lotus", "蓮華がもたらす富" },
    { 180, PDB_PICK("Internal Hypnosis","無類の自己暗示力"), "Internal Hypnosis", "無類の自己暗示力" },
    { 181, PDB_PICK("Positive Thoughts","善い思考"), "Positive Thoughts", "善い思考" },
    { 182, PDB_PICK("Draining Mouth","吸い尽くす口先"), "Draining Mouth", "吸い尽くす口先" },
    { 184, PDB_PICK("Tag Team","最小手への誘い"), "Tag Team", "最小手への誘い" },
    { 185, PDB_PICK("Iron Heart","鉄の心臓"), "Iron Heart", "鉄の心臓" },
    { 186, PDB_PICK("Crisis Control","天性の危機管理"), "Crisis Control", "天性の危機管理" },
    { 187, PDB_PICK("Bloodstained Eyes","血塗られた瞳"), "Bloodstained Eyes", "血塗られた瞳" },
    { 188, PDB_PICK("Will of the Sword","剣神の念"), "Will of the Sword", "剣神の念" },
    { 190, PDB_PICK("Circle of Sadness","悲しみの輪"), "Circle of Sadness", "悲しみの輪" },
    { 191, PDB_PICK("Bolstering Force","桂の由来"), "Bolstering Force", "桂の由来" },
    { 192, PDB_PICK("God Maker","神産みが如き業"), "God Maker", "神産みが如き業" },
    { 193, PDB_PICK("Hazy Presence","無形の存在感"), "Hazy Presence", "無形の存在感" },
    { 194, PDB_PICK("Country Maker","国産みが如き業"), "Country Maker", "国産みが如き業" },
    { 195, PDB_PICK("Grace of the Olive","オリーブの加護"), "Grace of the Olive", "オリーブの加護" },
    { 196, PDB_PICK("Just Die","はやくしんでよ"), "Just Die", "はやくしんでよ" },
    { 197, PDB_PICK("Blessed Spirit","聖別された魂"), "Blessed Spirit", "聖別された魂" },
    { 281, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 282, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 283, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 284, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 285, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 286, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 287, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 288, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
    { 289, PDB_PICK("Ultimate Vessel","至極の大器"), "Ultimate Vessel", "至極の大器" },
};
static const int kTraitDBCount = 100;

inline const TraitInfo* FindTraitById(uint16_t id) {
    for (int i = 0; i < kTraitDBCount; ++i)
        if (kTraitDB[i].id == id) return &kTraitDB[i];
    return nullptr;
}

inline std::vector<const TraitInfo*> FilterTraits(const char* query) {
    std::vector<const TraitInfo*> out;
    for (int i = 0; i < kTraitDBCount; ++i) {
        const TraitInfo& t = kTraitDB[i];
        if (!query || !query[0] || Romaji::Match(t.name_en, t.name_ja, query))
            out.push_back(&t);
    }
    return out;
}
