# Increased Stash Bag Size — VISE edition
<img width="1344" height="756" alt="image" src="https://github.com/user-attachments/assets/8bb8f408-f1c3-467d-87bd-ac8ea033b693" />

**English** | [Русский](README.ru.md)

Stash bags in GTA VI story mode hold much more loot: the capacity bar barely moves.
Loot values and drop rates are unchanged. Works for Jason and Lucia. Always on, no menu, no config.

A port of [IncreasedStashBagSize](https://github.com/Peron4TheWin/IncreasedStashBagSize) by Peron4TheWin
(a ViceHook plugin) to [VISE](https://github.com/letilav0/VISE) as a native VISE plugin.

## Requirements

- GTA VI build **1.0.2.1** (PE timestamp `1794606036`)
- [VISE](https://github.com/letilav0/VISE) with C ABI **1.6 or newer** (function hooks), Windows x64

## Installation

1. Download the zip from [Releases](../../releases).
2. Copy `00_IncreasedStashBagSize.asi` into the **`plugins/`** folder next to your runner `.exe`
   (where VISE's `vise_core.dll` is).
3. Remove the old ViceHook version (`IncreasedStashBagSize.asi` in `mods/`) if you have it.

The `00_` prefix makes VISE load this plugin first (see [ExtendedShops](#compatibility)).

Check `vise.log` or the VISE console:

| Line | Meaning |
| :--- | :--- |
| `IncreasedStashBagSize: installed: ...` | The mod is active. |
| `... no hook (status 6) ...` | Another mod patched the same function first, see [Compatibility](#compatibility). |
| `... game build timestamp ...` | Not game build 1.0.2.1. |
| `... no function hooks ...` | VISE is too old (needs ABI 1.6+). |

## Compatibility

- **ExtendedShops** hooks the same game function with MinHook. If it loads first, VISE refuses
  this mod's hook. VISE loads `plugins/` in name order, so keep the `00_` prefix: this mod then hooks
  first and ExtendedShops' hook chains on top of it.
  Tested together: VISE 0.9.8, ExtendedShops 1.2.1, game 1.0.2.1.
- Only one VISE plugin can hook a given function. Another mod that hooks the item-tag lookup
  handler through VISE makes this one log `another plugin already hooks this handler`.

## Why a port is needed

VISE's ViceHook compatibility layer reports `hookInstall`/`hookRemove` as unavailable,
so the original `.asi` cannot install its hook under VISE. This version uses VISE's own
hook API (`register_hook`), with the same detour logic.

## How it works

The stash-bag capacity is computed from item volume categories. The plugin detours the
handler of `ITEMDATABASE::_ITEMDATABASE_DOES_ITEM_HAVE_ANY_TAG` (hash `0x3B4847F6025E2FB2`,
`base + 0x03E8CA20`). For the 19-entry loot category query used by stash bags, a matching
item is reported as category 0, the smallest volume bucket. VISE removes the hook when the
plugin is unloaded.

## Build

Windows, Visual Studio 2022 or Build Tools for Visual Studio 2022 with *Desktop development with C++*.

```bat
build.bat                          rem downloads VISE into ..\VISE if needed
build.bat C:\src\VISE\sdk\include  rem or use an existing VISE checkout
```

Output: `bin\IncreasedStashBagSize.asi`. CMake (`CMakeLists.txt`) also works:
`cmake -S . -B build -A x64 -DVISE_SDK_INCLUDE_DIR=<VISE>\sdk\include`.

GitHub Actions builds every push. Pushing a `v*` tag publishes a release with the zip.

## Credits

- Original mod and research: [Peron4TheWin](https://github.com/Peron4TheWin/IncreasedStashBagSize)
- Script extender: [VISE](https://github.com/letilav0/VISE)

## License

MIT, see [LICENSE](LICENSE).
