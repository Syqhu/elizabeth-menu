# Elizabeth Menu — Persona 5 Royal Trainer

![status](https://img.shields.io/badge/status-beta-orange)
![version](https://img.shields.io/badge/version-v0.9--beta-blue)
![platform](https://img.shields.io/badge/platform-Steam%20v1.04-lightgrey)

> 🧪 **Beta software.** This is an early, experimental release. Features may be
> unstable and could change or break between versions. Use with care and keep
> save backups.

An ImGui-based DLL mod menu / trainer for **Persona 5 Royal (Steam, v1.04)**.
Velvet Room themed, bilingual (EN/JP), with romaji search so you can find
Japanese-named content without an IME.

> ⚠️ **Offline / single-player use only.** This is a memory editor for the
> Steam version. Use it on your own save, at your own risk. Always back up
> your save first.

---

## Features

### Player
- Infinite HP / SP
- One-Hit Kill toggle
- Edit current HP / SP, money, P Medals
- Max all social stats (Knowledge / Charm / Proficiency / Guts / Kindness)

### Personas
- Change any of the 12 persona slots (259 personas)
- Edit Level / EXP / 5 stats / 8 skill slots
- **Change trait** (100 traits)
- Skill database: 1030 skills

### Party
- Edit HP / SP / Level / XP for all party members

### Items / Equipment
Give any quantity of:
- Consumables (336)
- Melee / Ranged weapons, Armor, Accessories (962)
- Skill Cards, Treasure, Outfits, Key Items (1143)

### Battle (code hooks)
- Joker / Party / equipped-Persona EXP multipliers
- Money multiplier
- Infinite bullets
- Enemy HP control: 1-Hit-Kill / Tanky, enemy SP→0, ally infinite HP

### Quality of life
- **Romaji search** — type `arusenu` to find アルセーヌ, `agi` for アギ, etc.
- Full **EN / JP** language toggle (UI labels *and* database names)
- Animated GIF menu icon (embedded in the DLL)

---

## Controls

| Key | Action |
|-----|--------|
| `INSERT` | Toggle menu |
| `END` | Unload the DLL |

---

## Building

Requires **Visual Studio** (x64) with the **MASM** build customization enabled.

1. Open the solution and select **Release / x64**.
2. Enable MASM: *Project → Build Dependencies → Build Customizations → check `masm`*.
3. Set `BattleHooksAsm.asm` item type to **Microsoft Macro Assembler**.
4. Make sure these are part of the build:
   - C++ sources: `*.cpp` (including `GifIcon.cpp`, `imgui_impl_win32.cpp`, `imgui_impl_dx11.cpp`)
   - Assembler: `BattleHooksAsm.asm`
   - Resource: `resource.rc`
   - Headers (`*.h`) are include-only.
   - `menu_icon.gif` must sit next to `resource.rc` (it's embedded via the .rc).
5. Build. The output DLL is injected into the running game.

### Dependencies (vendored)
- [Dear ImGui](https://github.com/ocornut/imgui) (with `imgui_impl_win32` / `imgui_impl_dx11`)
- [MinHook](https://github.com/TsudaKageyu/minhook)
- [stb_image](https://github.com/nothings/stb) (animated GIF decode)

---

## Usage

1. Launch Persona 5 Royal (Steam, v1.04) and load a save.
2. Inject the built DLL with your injector of choice.
3. Press `INSERT` to open the menu.
4. Press `END` to unload.

---

## How it works (notes for developers)

- **Memory editing** uses static RVAs off the module base (`0x140000000`),
  most of them anchored to the "Money base" (`P5R.exe+0x28551FC`).
- **Battle features** are code-patch mid-hooks: a 5-byte rel32 jump goes to a
  near-trampoline (allocated within ±2GB) that does a 14-byte absolute jump to
  a MASM stub. This is needed because the DLL loads far from the game module.
- **Romaji search** converts katakana/hiragana DB names to romaji at query
  time (`Romaji.h`), so ASCII input matches Japanese names.
- **GIF icon** is embedded as an `RCDATA` resource, decoded with stb_image into
  per-frame D3D11 textures, and advanced by elapsed time.

---

## Credits / Data

Game data (persona / skill / item / trait names) compiled from community
references including the [Ruimusume/P5R](https://github.com/Ruimusume/P5R)
database. Battle hook offsets were derived from public Cheat Engine tables.

Persona, Persona 5 Royal, and all related characters and assets are property
of **ATLUS / SEGA**. This project is an unofficial fan tool and is not
affiliated with or endorsed by ATLUS.

---

## Disclaimer

For educational and single-player use only. Modifying game memory can corrupt
saves — **back up before use**. The authors take no responsibility for any
damage, bans, or lost progress.
