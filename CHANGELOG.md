# Changelog

All notable changes to **Hide Piercing** will be documented in this file.

## [1.0.2] - 2026-12-07
### Fixed
- **Equipping piercings while already wearing trigger armor:** Added deduplicated multi-frame `AddTask` retries (15 frames) on `TESEquipEvent` / `TESObjectLoadedEvent` so asynchronously loaded 3D meshes (`partClone`) are hidden automatically as soon as they attach.
- **Inventory / container menu equip timing:** Added `MenuOpenCloseEvent` listener to re-evaluate the player when closing Inventory, Container, Favorites, Barter, Gift, or RaceSex menus.

### Added
- **GitHub Actions release workflow:** Automatically builds both `with_menu` and `no_menu` Release DLLs, packages the English FOMOD installer (`HidePiercing-<tag>-FOMOD.zip`), and creates a GitHub Release on every `v*` tag.

## [1.0.1] - 2026-12-07
### Fixed
- **SexLab compatibility:** Automatically detects and ignores `SexLabNudeSuit` (`SexLab.esm`) so nipple and belly piercings stay visible during SexLab scenes.
- **False triggers from non-playable items:** Added `IgnoreNonPlayableTriggers = true` (enabled by default, configurable in INI and SKSE Menu Framework) to ignore non-playable physics, FX, and utility armors (such as *HDT SMP Object - Simple*'s `NudeArmor` on slot 32 and *iNeed*'s `Waterskin, Right` on slot 49) as well as unnamed non-playable skins.

## [1.0.0] - 2026-12-06
### Added
- Initial release of **Hide Piercing** SKSE plugin (CommonLibSSE-NG multi-version support for Skyrim SE `1.5.x`, AE `1.6.x`, and AE `1.7.99 / 1.7.104+`).
- Purely visual hiding via `NiAVObject::CullNode` (items stay equipped in inventory).
- 3 independent rule groups (`[NipplesRule]`, `[BellyRule]`, `[LabiaRule]`) with per-rule trigger slots, hide slots, and keyword/form/plugin exclusions.
- Optional **SKSE Menu Framework** integration (`Settings & Rules` and `Equipped Slots Inspector`) with live refresh and `Save to INI`.
- English FOMOD installer with Skyrim version selection, optional SKSE Menu Framework build toggle, and optional default INI installation.
