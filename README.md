# Hide Piercing (SKSE Plugin)

A lightweight, **purely visual** SKSE64 plugin for Skyrim Special Edition / Anniversary Edition (`1.5.x`, `1.6.x`, `1.7.104+`) that automatically hides piercings and accessory armor slots whenever clothing, armor, or underwear is equipped—**without unequipping anything**.

- **Zero ESP**: Pure C++ SKSE plugin (`HidePiercing.dll` + `HidePiercing.ini`).
- **Keeps Stats & Enchantments**: Items stay equipped in your inventory, retaining all enchantments, armor/stat bonuses, and mod integrations.
- **Instant Reveal on Undress**: Taking off clothes/underwear (e.g., in *Bathing in Skyrim*, *SexLab*, *OStim*, or manually) immediately makes piercings visible again.
- **3 Independent Rule Groups**: Separate rules for **Nipples**, **Belly**, and **Labia**—each with its own trigger slots, hide slots, and per-rule exclusions.
- **SKSE Menu Framework Support** *(optional)*: Configure everything live in-game, inspect currently equipped slots without SSEEdit, and save directly to `HidePiercing.ini`.

---

## Requirements

- **SKSE64** matching your Skyrim version
- **Address Library for SKSE Plugins** matching your Skyrim version (`1.5.x`, `1.6.x`, or `1.7.x`)
- **SKSE Menu Framework** *(optional, for the in-game settings UI & slot inspector)*

---

## Installation

1. Download the FOMOD archive from Releases and install it with **Mod Organizer 2** or **Vortex**.
2. Choose your options in the FOMOD installer:
   - **Skyrim Version**: `1.7.x (1.7.99 / 1.7.104+)`, `1.6.x (AE)`, or `1.5.x (SE)`
   - **In-Game Settings Menu**: Enable or disable SKSE Menu Framework integration
   - **Default Configuration**: Install `HidePiercing.ini` (uncheck when updating to preserve your existing config)

---

## Configuration (`Data/SKSE/Plugins/HidePiercing.ini`)

```ini
[General]
Enabled = true
ApplyToPlayer = true
ApplyToNPCs = true
ToggleHotkey = 0

[NipplesRule]
Enabled = true
TriggerSlots = 32
HideSlots = 55, 56
IgnoreTriggerKeywords =
IgnoreTriggerForms =
IgnoreHideKeywords =
IgnoreHideForms =

[BellyRule]
Enabled = true
TriggerSlots = 32
HideSlots = 48
IgnoreTriggerKeywords =
IgnoreTriggerForms =
IgnoreHideKeywords =
IgnoreHideForms =

[LabiaRule]
Enabled = true
TriggerSlots = 49
HideSlots = 58
IgnoreTriggerKeywords =
IgnoreTriggerForms =
IgnoreHideKeywords =
IgnoreHideForms =
```

### Exclusion Formats
- `IgnoreTriggerKeywords` / `IgnoreHideKeywords`: Comma-separated `BGSKeyword` EditorIDs (e.g., `ArmorTransparent`).
- `IgnoreTriggerForms` / `IgnoreHideForms`: Comma-separated `Plugin.esp|0xFormID`, full `0xFormID`, or an entire plugin name (`MyMod.esp`).

---

## Building from Source

### Prerequisites
- Visual Studio 2022/2026 (MSVC C++23)
- CMake 3.21+ & Ninja
- `vcpkg` (`VCPKG_ROOT` set)
- Submodules: `extern/CommonLibSSE-NG` (`alandtse/CommonLibSSE-NG`) and `extern/SKSEMenuFramework`

### Build Commands
```powershell
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows-static-md
cmake --build build --config Release
```

Pass `-DENABLE_SKSE_MENU=OFF` to build the headless (no-menu) variant.

---

## Nexus Mods BBCode

Copy and paste the block below directly into the **Description** field on Nexus Mods:

```bbcode
[size=5][b]Hide Piercing (SKSE Plugin)[/b][/size]

A lightweight, [b]purely visual[/b] SKSE plugin that automatically hides piercings and accessory slots whenever clothing, armor, or underwear is equipped — [b]without unequipping your items[/b].

[list]
[*][b]No ESP / ESL[/b] — Pure SKSE plugin ([i]HidePiercing.dll[/i] + [i]HidePiercing.ini[/i]), safe to install or remove anytime.
[*][b]Keeps All Stats & Enchantments[/b] — Piercings remain equipped in your inventory, keeping all enchantments and mod integrations intact.
[*][b]Instant Reveal[/b] — Undressing manually or via mods like [i]Bathing in Skyrim[/i], [i]SexLab[/i], or [i]OStim[/i] immediately restores visibility.
[*][b]3 Independent Rule Groups[/b] — Separate rules for [b]Nipples[/b], [b]Belly[/b], and [b]Labia[/b], each with custom trigger slots, hide slots, and exclusions.
[*][b]In-Game Menu (Optional)[/b] — Full [b]SKSE Menu Framework[/b] integration with live slot toggles, an [b]Equipped Slots Inspector[/b] (no SSEEdit needed!), and one-click [b]Save to INI[/b].
[*][b]Multi-Version Support[/b] — Built with CommonLibSSE-NG for [b]Skyrim SE 1.5.x[/b], [b]AE 1.6.x[/b], and [b]AE 1.7.x (1.7.99 / 1.7.104+)[/b].
[/list]

[line]
[size=4][b]Requirements[/b][/size]
[list]
[*][b]SKSE64[/b] (matching your game version)
[*][b]Address Library for SKSE Plugins[/b] (matching your game version: 1.5.x, 1.6.x, or 1.7.x)
[*][b]SKSE Menu Framework[/b] [i](Optional — required only if you want the in-game settings UI)[/i]
[/list]

[line]
[size=4][b]Installation (FOMOD)[/b][/size]
Install with [b]Mod Organizer 2[/b] or [b]Vortex[/b]. The English FOMOD installer lets you choose:
[olist]
[*][b]Skyrim Version[/b]: 1.7.x (1.7.99 / 1.7.104+), 1.6.x (AE), or 1.5.x (SE)
[*][b]In-Game Settings Menu[/b]: Enable or disable SKSE Menu Framework integration
[*][b]Default Configuration[/b]: Install default [i]HidePiercing.ini[/i] (uncheck when updating to keep your custom settings)
[/olist]

[line]
[size=4][b]Default Rules ([i]HidePiercing.ini[/i])[/b][/size]
[code]
[NipplesRule] -> Trigger: 32  | Hide: 55, 56
[BellyRule]   -> Trigger: 32  | Hide: 48
[LabiaRule]   -> Trigger: 49  | Hide: 58
[/code]
You can customize any slot (30–61), toggle Player/NPC behavior, set a DXScanCode toggle hotkey, and add per-rule exclusions by [b]Keyword EditorID[/b], [b]Plugin.esp|0xFormID[/b], [b]0xFormID[/b], or entire [b]Plugin.esp[/b].

[line]
[size=4][b]FAQ[/b][/size]
[b]Q: My piercings are on different slots. How do I find them?[/b]
A: Open [b]SKSE Menu Framework -> Hide Piercing -> Equipped Slots Inspector[/b] in-game to see every occupied slot on your character and assign them with one click.

[b]Q: Does saving settings in-game work with Mod Organizer 2?[/b]
A: Yes! Clicking [b]Save to INI[/b] updates [i]Data\SKSE\Plugins\HidePiercing.ini[/i] directly (or writes it to your MO2 [i]Overwrite[/i] folder if no INI exists yet).

[line]
[size=4][b]Source Code[/b][/size]
[url=https://github.com/ManveruPL/Skyrim-SE-AE-Hide-Piercing]GitHub Repository[/url]
```
