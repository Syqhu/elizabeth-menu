// Lang.h - simple bilingual (EN/JA) string table + language toggle.
#pragma once

enum class Lang { EN, JA };

void        Lang_Set(Lang l);
Lang        Lang_Get();
void        Lang_Toggle();

// Returns the string for the current language. `key` is the English text,
// which doubles as the lookup key. Unknown keys fall back to the key itself.
const char* T(const char* key);

// Pick a DB name by the current language (for persona/skill/item names etc.).
// Both names live in the DB structs; this chooses at display time so the
// language toggle works at runtime.
const char* LangName(const char* en, const char* ja);
