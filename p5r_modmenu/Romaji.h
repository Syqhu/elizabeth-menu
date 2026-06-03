// Romaji.h - convert Japanese (hiragana/katakana) text to romaji for searching.
// Lets users type "agi", "arusenu", "tarukaja" etc. to match JA names without IME.
// UTF-8 in, lowercase ASCII romaji out. Non-kana chars pass through (lowercased).
#pragma once
#include <string>
#include <cstdint>
#include <cctype>

namespace Romaji {

// Decode one UTF-8 codepoint starting at s[i]; advance i. Returns 0 on end.
inline uint32_t NextCp(const char* s, int& i) {
    unsigned char c = (unsigned char)s[i];
    if (c == 0) return 0;
    if (c < 0x80) { i += 1; return c; }
    if ((c >> 5) == 0x6) { uint32_t cp = ((c & 0x1F) << 6) | ((unsigned char)s[i+1] & 0x3F); i += 2; return cp; }
    if ((c >> 4) == 0xE) { uint32_t cp = ((c & 0x0F) << 12) | (((unsigned char)s[i+1] & 0x3F) << 6) | ((unsigned char)s[i+2] & 0x3F); i += 3; return cp; }
    if ((c >> 3) == 0x1E){ uint32_t cp = ((c & 0x07) << 18) | (((unsigned char)s[i+1] & 0x3F) << 12) | (((unsigned char)s[i+2] & 0x3F) << 6) | ((unsigned char)s[i+3] & 0x3F); i += 4; return cp; }
    i += 1; return c;
}

// Map a katakana codepoint to romaji. Hiragana is shifted to katakana first.
// Returns "" for codepoints we don't translate (caller handles separately).
inline const char* KanaRomaji(uint32_t cp, uint32_t prev) {
    // Hiragana (3041-3096) -> Katakana (30A1-30F6): +0x60
    if (cp >= 0x3041 && cp <= 0x3096) cp += 0x60;

    switch (cp) {
        // vowels
        case 0x30A2: return "a";  case 0x30A4: return "i";  case 0x30A6: return "u";
        case 0x30A8: return "e";  case 0x30AA: return "o";
        // small vowels
        case 0x30A1: return "a";  case 0x30A3: return "i";  case 0x30A5: return "u";
        case 0x30A7: return "e";  case 0x30A9: return "o";
        // k
        case 0x30AB: return "ka"; case 0x30AD: return "ki"; case 0x30AF: return "ku";
        case 0x30B1: return "ke"; case 0x30B3: return "ko";
        // g
        case 0x30AC: return "ga"; case 0x30AE: return "gi"; case 0x30B0: return "gu";
        case 0x30B2: return "ge"; case 0x30B4: return "go";
        // s
        case 0x30B5: return "sa"; case 0x30B7: return "shi";case 0x30B9: return "su";
        case 0x30BB: return "se"; case 0x30BD: return "so";
        // z
        case 0x30B6: return "za"; case 0x30B8: return "ji"; case 0x30BA: return "zu";
        case 0x30BC: return "ze"; case 0x30BE: return "zo";
        // t
        case 0x30BF: return "ta"; case 0x30C1: return "chi";case 0x30C4: return "tsu";
        case 0x30C6: return "te"; case 0x30C8: return "to";
        // d
        case 0x30C0: return "da"; case 0x30C2: return "ji"; case 0x30C5: return "zu";
        case 0x30C7: return "de"; case 0x30C9: return "do";
        // n-row
        case 0x30CA: return "na"; case 0x30CB: return "ni"; case 0x30CC: return "nu";
        case 0x30CD: return "ne"; case 0x30CE: return "no";
        // h
        case 0x30CF: return "ha"; case 0x30D2: return "hi"; case 0x30D5: return "fu";
        case 0x30D8: return "he"; case 0x30DB: return "ho";
        // b
        case 0x30D0: return "ba"; case 0x30D3: return "bi"; case 0x30D6: return "bu";
        case 0x30D9: return "be"; case 0x30DC: return "bo";
        // p
        case 0x30D1: return "pa"; case 0x30D4: return "pi"; case 0x30D7: return "pu";
        case 0x30DA: return "pe"; case 0x30DD: return "po";
        // m
        case 0x30DE: return "ma"; case 0x30DF: return "mi"; case 0x30E0: return "mu";
        case 0x30E1: return "me"; case 0x30E2: return "mo";
        // y
        case 0x30E4: return "ya"; case 0x30E6: return "yu"; case 0x30E8: return "yo";
        case 0x30E3: return "ya"; case 0x30E5: return "yu"; case 0x30E7: return "yo"; // small ya/yu/yo (combos handled below)
        // r
        case 0x30E9: return "ra"; case 0x30EA: return "ri"; case 0x30EB: return "ru";
        case 0x30EC: return "re"; case 0x30ED: return "ro";
        // w
        case 0x30EF: return "wa"; case 0x30F2: return "wo"; case 0x30F3: return "n";
        case 0x30F0: return "i";  case 0x30F1: return "e";
        // vu
        case 0x30F4: return "vu";
        default: return "";
    }
}

// Returns true if cp is a small ya/yu/yo (for combos like kya).
inline bool IsSmallY(uint32_t cp, char& y) {
    if (cp >= 0x3041 && cp <= 0x3096) cp += 0x60;
    if (cp == 0x30E3) { y='a'; return true; }
    if (cp == 0x30E5) { y='u'; return true; }
    if (cp == 0x30E7) { y='o'; return true; }
    return false;
}
inline bool IsSokuon(uint32_t cp) { // small tsu
    if (cp >= 0x3041 && cp <= 0x3096) cp += 0x60;
    return cp == 0x30C3;
}
inline bool IsChouon(uint32_t cp) { return cp == 0x30FC; } // long vowel mark

// Convert a UTF-8 string to lowercase romaji (kana) / lowercase ascii (others).
inline std::string ToRomaji(const char* s) {
    std::string out;
    int i = 0;
    uint32_t prev = 0;
    bool pendingSokuon = false;
    while (true) {
        uint32_t cp = NextCp(s, i);
        if (cp == 0) break;

        if (IsSokuon(cp)) { pendingSokuon = true; continue; }
        if (IsChouon(cp)) { if (!out.empty()) out += out.back(); continue; }

        char y;
        if (IsSmallY(cp, y)) {
            // combine: replace trailing 'i' of previous syllable with 'y?'
            if (!out.empty() && out.back() == 'i') {
                out.pop_back();
                // shi+ya -> sha : if previous ended 'sh'/'ch'/'j' handle roughly
                if (out.size() >= 2 && out.compare(out.size()-2, 2, "sh") == 0) { out += y; }
                else if (out.size() >= 2 && out.compare(out.size()-2, 2, "ch") == 0) { out += y; }
                else if (!out.empty() && out.back() == 'j') { out += y; }
                else { out += 'y'; out += y; }
            } else {
                out += 'y'; out += y;
            }
            prev = cp;
            continue;
        }

        const char* r = KanaRomaji(cp, prev);
        if (r[0]) {
            if (pendingSokuon) { out += r[0]; pendingSokuon = false; } // double consonant
            out += r;
        } else {
            // non-kana: lowercase ascii passthrough (ignore other unicode)
            if (cp < 0x80) out += (char)tolower((int)cp);
            pendingSokuon = false;
        }
        prev = cp;
    }
    return out;
}

// Lowercase an ASCII query.
inline std::string Lower(const char* s) {
    std::string o;
    for (int i = 0; s[i]; ++i) o += (char)tolower((unsigned char)s[i]);
    return o;
}

// Collapse consecutive duplicate vowels: "aruseenu"->"arusenu", "pikushii"->"pikushi".
// Lets users type the natural short form without doubling long vowels.
inline std::string CollapseVowels(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        bool vowel = (c=='a'||c=='i'||c=='u'||c=='e'||c=='o');
        if (vowel && !o.empty() && o.back() == c) continue; // skip repeat
        o += c;
    }
    return o;
}

// True if romaji(name_ja) contains lower(query), OR name_en contains query.
inline bool Match(const char* name_en, const char* name_ja, const char* query) {
    if (!query || !query[0]) return true;
    std::string q = Lower(query);
    // english
    std::string en = Lower(name_en);
    if (en.find(q) != std::string::npos) return true;
    // romaji of japanese (full, with long vowels doubled)
    std::string rj = ToRomaji(name_ja);
    if (rj.find(q) != std::string::npos) return true;
    // romaji with collapsed long vowels (natural typing) on both sides
    std::string rjc = CollapseVowels(rj);
    std::string qc  = CollapseVowels(q);
    if (rjc.find(qc) != std::string::npos) return true;
    // raw substring of JA (in case user pasted kana)
    std::string ja = name_ja;
    if (ja.find(query) != std::string::npos) return true;
    return false;
}

} // namespace Romaji
