# azerothcore-wotlk (Fork)

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

> **Zentrales Projekt-Wiki**: Dieses Repo ist Teil eines Multi-Repo WoW-Server-Projekts. Die übergreifende Dokumentation, Zusatzinfos und Python-Tools befinden sich im [share-public](https://github.com/Shoro2/share-public) Repository:
> - [`CLAUDE.md`](https://github.com/Shoro2/share-public/blob/main/CLAUDE.md) — Gesamtarchitektur, SpellScript/DBC-Referenz, alle Custom-IDs, Modul-Übersicht, **komplette DB-Struktur (304 Tabellen)**, **DBC-Inventar (246 Dateien)**
> - [`claude_log.md`](https://github.com/Shoro2/share-public/blob/main/claude_log.md) — Änderungshistorie, Projektpläne, priorisierte TODOs
> - [`python_scripts/`](https://github.com/Shoro2/share-public/tree/main/python_scripts) — DBC-Patching-Tools (`patch_dbc.py`, `copy_spells_dbc.py`), Paragon-Spell-Generator (`add_paragon_spell.py`)
> - [`dbc/`](https://github.com/Shoro2/share-public/tree/main/dbc) — Alle 246 WoW-Client DBC-Dateien (Spell.dbc, SpellItemEnchantment.dbc, etc.)
> - [`mysqldbextracts/`](https://github.com/Shoro2/share-public/tree/main/mysqldbextracts) — Komplette DB-Spaltenstruktur (`mysql_column_list_all.txt`), CSV-Exporte (`creature_template.csv`, `item_template.csv`)
>
> The **deep reference** for AzerothCore lives in the official wiki: [azerothcore.org/wiki](https://www.azerothcore.org/wiki). This documentation is limited to what is specific to **this fork**.

## What is this fork?

This fork is based on the upstream repo [`azerothcore/azerothcore-wotlk`](https://github.com/azerothcore/azerothcore-wotlk) — an open-source server emulator for World of Warcraft 3.3.5a (Wrath of the Lich King). C++17, CMake, MySQL/MariaDB, GPL v2. Current upstream version line: 15.0.0-dev.

The fork exists because the custom module set (`mod-paragon`, `mod-paragon-itemgen`, `mod-loot-filter`, `mod-auto-loot`, `mod-endless-storage`, …) requires a small number of project-specific extensions to the core that are not (or not yet) available upstream.

## Role in the overall project

```
azerothcore-wotlk (this fork)
   ├── contains custom hooks (see below)
   ├── needs a patched Spell.dbc with custom spell IDs (100xxx, 900xxx), kept outside this repo
   ├── modules/ ← all custom modules are symlinked or cloned here
   └── delivers worldserver + authserver binaries
```

All custom modules attach to hooks provided by `ScriptMgr`. The actual module loading runs via auto-detection through CMake.

## Custom extensions beyond upstream

| Area | Extension | Consumer |
|---------|-------------|-----------|
| **Guard** | `Spell::TakeReagents()` calls `DestroyItemCount` only when `itemcount > 0` (`src/server/game/Spells/Spell.cpp:5587`). The `OnPlayerCheckReagent` / `OnPlayerConsumeReagent` hooks were reverted in `0cb0773a7` and do not exist | every reagent cast |
| **DBC** | Patched `Spell.dbc` with custom spell entries 100000-100027, 100201-100227, 900100-900116, 920920, … — **not tracked in this repo**; server and client copies: [`functions.md`](./functions.md#custom-spelldbc) | `mod-paragon`, `mod-paragon-itemgen`, `mod-custom-spells` |
| **Tools** | share-public `python_scripts/copy_spells_dbc.py` (with 6 safeguards against DBC corruption); the current record-level patches are Forgotten Land workspace scripts, see [`functions.md`](./functions.md#custom-spelldbc) | DBC maintenance |

Details of the guard and the reverted hooks: [`functions.md`](./functions.md#reagent-guard-hooks-reverted).

## Custom data

This fork brings **no** own DB schema (beyond upstream). All custom tables live in their respective modules.

| Area | What lives here |
|---------|----------------|
| `data/sql/base/db_world/` | Upstream schema — **do not edit** (CI warning, maintainer approval) |
| `data/sql/updates/pending_*` | New SQL files for custom hook migrations land here if needed |

No DBC files or DBC tools live here (there is no `share/` directory): for the patched `Spell.dbc` see [`functions.md`](./functions.md#custom-spelldbc); `copy_spells_dbc.py` and `add_paragon_spell.py` are in share-public [`python_scripts/`](https://github.com/Shoro2/share-public/tree/main/python_scripts).

**Never read world rows 980000–984999** (`quest_template`, `quest_offer_reward`, `quest_request_items`, `npc_text`, `page_text`, `gossip_menu_option`,
`creature_text`, `creature_template`, `gameobject_template`, `item_template`): they hold a writer's texts, given on the condition that no AI reads them.
No session selects, prints, dumps or searches their text columns. The rule: share-public `forgotten-land/server/36-story-quests.md`.

## Configuration

`conf/dist/` contains the templates (`worldserver.conf.dist`, `authserver.conf.dist`). Runtime configs go to `conf/` (gitignored). The custom modules bring their own `.conf.dist` files — see the respective module repo.

## What this fork does **not** change (as of 2026-05)

> **Not true on the CoA line** (`claude/coa-dummy-class-753fde25` -> `claude/coa-spell-enums-753fde25` ->
> `claude/coa-core-port-753fde25`, 2026-09-14/19): it carries class ids 12-32 and Project Ascension's CoA core delta,
> which includes per-class combat formulas and stat handling for those classes. The two bullets below describe
> `master` only. Record: `share-public` `docs/World of Warcraft/coa-classes/03-core-port.md` and
> `docs/superpowers/plans/2026-09-19-coa-core-port.md`.

- **no** custom class/race system
- **no** changes to combat formulas (crit tables, resilience, etc.)
- **no** merge conflict override at the database layer
- **no** patch to the AIO framework itself (that lives in `share-public/AIO_Server/` as an external Lua library and is loaded via Eluna)
- **no** intervention in the module loader system — that is upstream vanilla.

## Architecture notes

- **Server apps**: `authserver` (port 3724) and `worldserver` (port 8085).
- **Three databases**: `acore_auth`, `acore_characters`, `acore_world`.
- **Build default**: `cmake .. -DSCRIPTS=static -DMODULES=static && make -j`. Because of `-Werror`, warnings become errors — custom patches must be warning-clean.
- **Code style**: AzerothCore standard (`auto const&`, `Type const*`, 4 spaces, max 80 chars). Pre-commit checks via `apps/codestyle/codestyle-cpp.py` + `codestyle-sql.py`.
- **CI**: upstream runs macOS, Ubuntu (clang-15, clang-18, gcc-14) and Windows with `-Werror`, but **this fork runs none of it**: every build workflow is gated to the `azerothcore/azerothcore-wotlk` repository (e.g. `.github/workflows/core-build-pch.yml:44`). Nothing checks a fork commit automatically - build it yourself, and for anything bound for the Ubuntu host with its toolchain (Clang 18, libstdc++, `-DWITH_WARNINGS=1`).
- **Spell.dbc corruption**: occurred in the past via `copy_spells_dbc.py` — the tool has had 6 safeguards since then. If corruption is suspected, restore the server copy from the nightly host backup, not from a legacy copy: see [`functions.md`](./functions.md#custom-spelldbc).

## License

GPL v2 (upstream). All custom patches in this fork are released under the same license.
