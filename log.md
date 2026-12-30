# Change Log — azerothcore-wotlk (Fork)

> This repo is a **fork** of `azerothcore/azerothcore-wotlk`. The majority of commits are upstream sync merges.
> Only **project-specific / custom changes** are noted here (hooks, DBC patches). Standard upstream fixes can be extracted from the GitHub UI or via `git log master..HEAD`.

## Custom changes (project-specific)

- 2026-12-29 — fix(Core/Gossip): options of an object's menu work at the distance at which the menu opens (`a101d01ee`; upstream #28731 measures from the model's box); a pet's aura is checked before its owner is looked up (`11c28ac59`); two upstream tests fitted to our hooks and class ids (`ca12116d3`)
- 2026-12-28/29 — feat(Core/WorldTier): the heroic world's second round — Mirelle Twainpath opens the Shard shop (`5a4ad3e92`), an instance entered from the heroic world opens in its raised version where one exists (`a8f71987c`), helpers a creature calls by a spell are raised (`f4bec42ab`), drained life is raised once (`b9d600894`), world bosses may be led 200 yards (`3af9851f2`; a script can allow more, `e1db00668`; the normal Taerar 200 from his patrol, `37e3ffab2`)
- 2026-12-27 — feat(Core/Maps, Core/WorldTier): **the heroic world**, a second copy of the open-world maps for level 80 inside the same server (`302915f73`, `6af8ad6f6`, `ed3a22656`, `5b2e54304`, `ad749cf7d`, `cd08f40a1`, `5916fea0a`, `1fbc80573`, `5f81e7a1f`, `7aed8f01e`, `291252ce3`, `56c25a114`). Off by default (`WorldTier.Enable`). How it works: [`functions.md`](./functions.md#heroic-world-tier), share-public `docs/World of Warcraft/forgotten-land/server/35-heroic-world.md`
- 2026-12-27 — fix(Core/Movement, Core/Creature): a creature beside its victim no longer goes home healed: a tiny step over a polygon border counts as arrived (`872aa5a56`) and a path that bounces around a near corner is given up (`9ead4da37`); the leg of a patrol ends when a chase begins (`b076c4d99`), and a patrol's leash counts from where the fight began (`bcbe667d7`)
- 2026-12-29 — AzerothCore merged up to `61e466c6e` (2026-12-29 10:53 UTC; `2fb41af60`, 57 conflicting files). Our spell charges, the global cooldown rule and the school-lockout hook live in upstream's `SpellHistory` now; scripts can register pet auras by spell id and effect index (`37b5f7e8f`); ten graveyard links upstream deletes come back in `rev_1798300003000000000.sql`. Decision, tests, way back: share-public `docs/World of Warcraft/forgotten-land/records/deployments/2026-12-29-core-upstream-sync-61e466c6e.md`; the CoA pet check asks for the aura before the owner (`11c28ac59`) and two of upstream's unit tests know our hook and class ids (`ca12116d3`): all 8,064 that run pass
- 2026-10-28 — CoA catch-up round 6, the core picks (CU6-WP5, branch `claude/coa-round6-a1576d86`, 29 code commits on `c73724228`; plan `share-public/docs/World of Warcraft/coa-classes/records/cu6/cu6-plan-report-20261028.md` §3) — 29 CoA commits of `4670ac25..29f4e9fe` that fix our classes or close a crash of ours, each with the CoA commit and PR in its message. Lines marked `// FL:` limit a CoA rule to the Ascension classes (or the objects they own), so the ten stock classes keep stock behaviour; CoA's `m_caster`-as-Unit reads `unitCaster` (AzerothCore #27627). Deliberate stock fixes: `504b9a31`, `c33ccf28`, `81c265ae`, `53780b5d`, `22fa71fd`. Not taken: the optional stock fixes of plan §3, the RA session rewrite and config-log dedupe of `c33ccf28`, the Hero/Wildcard/Freepick parts, `EffectAscensionModifyFamilyCooldown` (third hunk of `e249293b`, function from skipped `3aa92879`). `DealsDamage` needs no core pick (`AscensionPrimalistWildheart.cpp` defines its own).
  - `504b9a31` (#8194): **crash fix** - a gossip menu past 32 options drops the option and logs instead of the `ASSERT` (stock)
  - `c33ccf28` (#8408): **crash guards** - `GetSpellWithRank` past a chain end, Death Grip without a base target / destination, Master of Elements past Living Bomb's last rank (stock)
  - `81c265ae` (#8869, part 3): **crash fix** - `.reset spells <offline character>` no longer dereferences a null player (stock)
  - `53780b5d` (#8938): **crash/OOB fix** - Hex Lord reads a valid ability row for classes 12-32 (`GetLegacyClassForCustomClass`); shadow priests get row 12 instead of the druid row 11 (stock)
  - `e374bb25` (#7779): Pyromancer Draconic Aspect (802117) mounts/dismounts - FL: the mountable display-form rule only for players of classes 12-32
  - `b93210e7` (#8054): Ranger Waterskin cooldown (`ItemTemplate::UsesSharedPotionCooldown`, category 5004 - no stock item carries it) and passive `SPELL_AURA_ASCENSION_IGNORE_MIN_RANGE` sent to the client
  - `4bcd0946` (#8079): Chronomancer in Incarnation of Chaos (570067) casts Chromatic Shard while moving
  - `56a68f2a` (#8168): a lingering channeled aura (Ignis Ultimatus) can be cancelled - FL: only classes 12-32
  - `4937e8ba` (#8334): `UpdateMaxPower` after a shapeshift to another power type - FL: only classes 12-32 (druid forms unchanged)
  - `4fda95da` (#8405): `Unit::HasDurationShorteningPeriodicHaste` - Weaver Form (804981) hastes ticks without shortening the aura; otherwise identical to the old lookup
  - `11232674`, `3a66a484` (#8443, #8442): pet bars for the pets of classes 12-32 (`Pet::IsPermanentPetFor`, `SummonPet`, Tinker mechanicals); the pet spell list re-send in `EffectSummonPet` only for classes 12-32
  - `3b20cb56` (#8623): Ranger Skinning takes no primary profession slot (class 21)
  - `23d0fbca` (#8647): non-totem summons of classes 12-32 in a totem slot are not announced with `SMSG_TOTEM_CREATED` - FL: stock owners always announce
  - `2ca36c94` (#8685): a spell without its own category cooldown is not locked by a category mate - FL: only classes 12-32
  - `1221b742` (#8750): `Player::LoadActions(result, send = true)`
  - `922482c0` (#9026, hand placement): a CoA-class player's leap at a target ends facing it (`JumpLandingFacingEvent`) - FL: only classes 12-32
  - `2a290352` (#9050): Dungeon Finder Need rules use the best armor skill / Shield skill of classes 12-32
  - `22fa71fd` (#9048): permanent positive auras of a pet are saved at logout (stock pets gain it too)
  - `6b6d0bfa` (#9341): `Unit::CanDefendDuringCast` (Bloodmage with 801955) via `IsNonMeleeSpellCast(..., skipGeneric)`
  - `354ec4d6` (#9428): `TrainerProficiencyFilter` hook (null resolver = no effect) in `Trainer::SendSpells` / `GetSpellState`
  - `d1f995fd` (#9504, hand placement): Flame Throwing 11100/12353 range for every damaging spell - FL: only when the modifier's aura belongs to a player of classes 12-32 (the stock Mage talent has the same ids)
  - `1146fb20` (#9514): `UpdateArmor` on a Strength change (no stock aura-182 row takes a Strength term)
  - `adc021ba` (#9535, hand placement): `ALLSPELLHOOK_ON_GUARDIAN_SUMMONED` / `ScriptMgr::OnGuardianSummoned` (additive), Venomancer (class 29) mounts from Beetle/Spider stance, Rockbiter table only below spell id 100000
  - `0fe1385a` (#9532): weapon damage in feral forms that keep weapon speed - FL: only classes 12-32 (Ghost Wolf has no attack-speed override); Shadra's Lair 804978 in the TargetA ally exception
  - `7c9bfc87` (#9558): Valkyr's Grip (Sun Cleric) removes the Titan's Grip penalty aura
  - `7648c32d` (#9562): the Tinker Mechsuit exemption also covers consumable item casts
  - `0110e6fb` (#9632, hand placement): Sun Stride 680700 starts its cooldown on cast (`SPELL_ATTR0_COOLDOWN_ON_EVENT` cleared)
  - `e249293b` (#9609, hand placement, 2 of 3 hunks): `ModifyAscensionCooldown` walks the rank chain
  - affected files: `Entities/Creature/GossipDef.cpp`, `Entities/Creature/Trainer.cpp`, `Entities/Creature/TrainerProficiencyFilter.h` (new), `Entities/Item/ItemTemplate.h`, `Entities/Pet/Pet.cpp`, `Entities/Player/Player.cpp`, `Entities/Player/Player.h`, `Entities/Player/PlayerStorage.cpp`, `Entities/Player/PlayerUpdates.cpp`, `Entities/Totem/Totem.cpp`, `Entities/Unit/StatSystem.cpp`, `Entities/Unit/Unit.cpp`, `Entities/Unit/Unit.h`, `Handlers/SpellHandler.cpp`, `Scripting/ScriptDefines/AllSpellScript.cpp`, `Scripting/ScriptDefines/AllSpellScript.h`, `Scripting/ScriptMgr.h`, `Spells/Auras/SpellAuraEffects.cpp`, `Spells/Auras/SpellAuras.cpp`, `Spells/Spell.cpp`, `Spells/SpellEffects.cpp`, `Spells/SpellInfo.cpp`, `Spells/SpellInfoCorrections.cpp`, `Spells/SpellMgr.cpp`, `scripts/Commands/cs_reset.cpp`, `scripts/EasternKingdoms/ZulAman/boss_hexlord.cpp`, `scripts/Spells/spell_dk.cpp`, `scripts/Spells/spell_mage.cpp`
- 2026-10-15 — CoA catch-up round 5, the core picks (CU5-WP5, branch `claude/coa-round5-f111171c`, 11 code commits on `8a87913f5`; plan `ForgottenLand2.0/tools/coa-program/cu5-plan-report.md` §3) — 11 CoA commits of `fc359be9..4670ac25` that the kept class code needs or that close a hole of ours
  - `ccd9a553` (#7644): **crash fix** - Flask of the North (script spell 67019) for a non-stock class no longer reads an empty list out of bounds (stock cases untouched)
  - `7da8a544` (#5580): **64-bit form masks** - `SpellEntryfmt` loads Spell.dbc fields 13/15, `SpellInfo::Stances`/`StancesNot` are `uint64`, every stance test shifts in 64 bits; forms above 32 (113 CoA spells) are enforced now, closing "DBG-2 gap (2)". Stock-neutral (no stock-range row has a high word, no `spell_dbc` row either); FL keeps the old `1 << 31` result of "no form to go on to" in `HandleShapeshiftBoosts`, so priest/druid self-buffs survive leaving a form
  - `231b9958` (#7260): achievement statistics guard a missing criteria/category record (stock null guard)
  - `d3acf17f` (#7265): item cooldowns of category 5004 (Ranger waterskins, potions) are shared across spell families
  - `95298680` (#7270): a CoA form above 32 no longer counts as dead in battlegrounds/arenas (`GetShapeshiftForm() != FORM_SPIRITOFREDEMPTION`)
  - `b7c6b6dd` (#7164, hand port): `SetTemporarySpellReplacement(original, replacement, redirect = true)` + `Player::GetCastReplacement` on our own OI-7 machinery; `redirect = false` leaves a cast request for the original alone (Witch Doctor Reclamation while Spirit Volley is ready); the flag follows the map entry (clear, turn back, forget, rank hand-on)
  - `873ed641` (#6971): `MotionMaster::MoveJumpFixedFacing` (Witch Hunter Vault)
  - `a936cec1` (#7085): Tinker shots (family 34, first ranks 500549/500235) keep their cast time - united with our rule that limits the 500 ms to the Ascension families
  - `0192c98c` (#7254): the Ascension aura-duration effect finds ranked auras (`GetAuraOfRankedSpell`; A Quick Demise, Taldaram's Torment)
  - `240d032a` (#7703, hand port): percentage Energy costs are charged from base Energy - FL: only for players of classes 12-32 (stock row 62522 Electroshock would change)
  - `b493c5b8` (#7774): a custom class whose legacy fallback has no parry cap uses the Hunter curve (stock classes map to themselves)
  - affected files: `Achievements/AchievementMgr.cpp`, `Battlegrounds/Battleground.cpp`, `Entities/Player/Player.cpp`, `Entities/Player/Player.h`, `Entities/Unit/StatSystem.cpp`, `Handlers/SpellHandler.cpp`, `Movement/MotionMaster.cpp`, `Movement/MotionMaster.h`, `Spells/Auras/SpellAuraEffects.cpp`, `Spells/SpellEffects.cpp`, `Spells/SpellInfo.cpp`, `Spells/SpellInfo.h`, `shared/DataStores/DBCStructure.h`, `shared/DataStores/DBCfmt.h`, `scripts/Spells/spell_item.cpp`
- 2026-10-09 — CoA catch-up round 4, the core picks (CU4-WP5, branch `claude/coa-round4-ad93e862`, 22 code commits on `f793ad439` up to `ee8b8a3ec`, 20 files +288/−47, then this entry; plan `ForgottenLand2.0/tools/coa-program/cu4-plan-report.md` §3) — the `UnitScript` hook `OnBeforeHealAbsorb` plus 21 CoA commits of `10fa1627f6..fc359be9` that the kept class code needs or that fix our classes, each with the CoA commit and PR in its message. Lines marked `// FL:` limit a CoA rule to the Ascension classes (or the units they own or charm), so the ten stock classes keep stock behaviour; CoA's `m_caster`-as-Unit reads `unitCaster` (AzerothCore #27627). Deliberate stock fixes: `d1b95282`, `f212136d`, `c34555c4` (Pet.cpp), `cbf82dc0` (summon decline). Not taken: the optional `b71e5b58`, every Hero/Wildcard/Paths part, CoA's silent-swap machinery. Host: vault MIG entry of round 4's core pull (WP-10).
  - `cbf82dc0` (#6949): Pulverize Reset 802895 also clears Ram's category; a declined summon always clears the pending request (stock fix)
  - `44409572` (#6884, hand port): a Sun Cleric's off-hand two-hander is unequipped when Valkyr's Grip 707072 goes; the Hero Titan's Grip parts cut
  - `feaef178` (#6919, SpellInfo.cpp only): the Artificer's Wand 561284/561354-561357 keeps its data cast time, united with our NPC Volley limit
  - `340294d3` (#6773): a mechanical under Control Mechanical 807846 uses pet AI
  - `80361ef4` (#6808, lock hunk only): Smash Lock 570122 and Melt Lock 804662 keep their lock bonus after Lockpicking is learned
  - `c34555c4` (#6822, Pet.cpp only): an abandoned pet is deleted from the database even while it loads (stock fix)
  - `58323f05` (#6811, Spell.cpp only): the open-lock bonus scales from the caster - FL: only for an Ascension class
  - `20451dd9` (#6793, hand port): Hellknight 800703 movement per stack in `Unit::UpdateSpeed`
  - `36a3d8b5` (#6608, core half): a charged spell (`MaxCharges`, families 18-38 only) recovers through its charges, not its DBC category cooldown
  - `341e49df` (#6526, core half): Dark Frenzy's GCD rule, deferred extra attacks at a named victim, `RuntimeExcludeCasterAuraSpell` - FL: the GCD and extra-attack rules only for the Ascension classes
  - `9bf73a95` (#6436): Wind Surge 805750 adds jump targets to Air Engraving's copy 653226
  - `eb9959e6` (#6413): a friendly target that only receives positive effects cannot miss - FL: only for Ascension-class casters
  - `4b0adf33` (#6015, helper only): `Unit::IsImmuneToForcedMovement`; `KnockbackFrom` stays stock
  - `f212136d` (#6157): `RemoveAppliedAuras` removes each applied aura once (stock safety fix)
  - `ae10c347` (#6209), `8493cbf7` (#5986): the periodic-heal multiplier exempts 680693 and 561231
  - `d1b95282` (#6148): a dead player keeps 0 health through power resets and health auras (stock fix, AzerothCore #27885)
  - `7498750f` (#5964): a two-hander in the off-hand satisfies an off-hand weapon spell (Valkyr's Grip)
  - `8037cdbf` (#5908, core part): `MoveJump` with an optional final orientation, `Spell::SetJumpFinalOrientation`
  - `57410f0e` (#5901): Gatling Gun shoots the gun inside the Mechsuit; `FORM_TINKER_MECHSUIT`
  - `0540151f` (#5891): the Mechsuit helper 803451 passes a no-mount instance
  - `70f8774c` (#4542, hook only): `UNITHOOK_ON_BEFORE_HEAL_ABSORB` / `OnBeforeHealAbsorb` at the top of `Unit::CalcHealAbsorb` (Infuse in the kept Bloodmage Talents)
  - affected files: `Entities/Item/Item.cpp`, `Entities/Pet/Pet.cpp`, `Entities/Player/Player.cpp`, `Entities/Unit/StatSystem.cpp`, `Entities/Unit/Unit.cpp`, `Entities/Unit/Unit.h`, `Entities/Unit/UnitDefines.h`, `Handlers/MovementHandler.cpp`, `Movement/MotionMaster.cpp`, `Movement/MotionMaster.h`, `Scripting/ScriptDefines/UnitScript.cpp`, `Scripting/ScriptDefines/UnitScript.h`, `Scripting/ScriptMgr.h`, `Spells/AscensionPooledVitality.h`, `Spells/Auras/SpellAuraEffects.cpp`, `Spells/Spell.cpp`, `Spells/Spell.h`, `Spells/SpellEffects.cpp`, `Spells/SpellInfo.cpp`, `Spells/SpellInfoCorrections.cpp` (all under `src/server/game/`)

- 2026-10-09 — fix(Core/Vmaps): a BIH ray traversal stops at the size of its node stack — taken from the CoA fork (`7c283aa5`, CoA #6687), the bug is stock AzerothCore. A ray with a zero direction component whose origin lies on a split plane gives NaN split distances; `BIH::intersectRay` then pushed the same node forever and wrote past its 64-entry stack array until the thread stack ended. Host: vault MIG entry of the CoA crash fixes.
  - affected files: `src/common/Collision/BoundingIntervalHierarchy.h`

- 2026-10-08 — refactor(DB/Tickets): Player reports no longer write GM tickets (operator decision). Removed the 2026-10-04 TicketMgr pending-write lease and every guard it needed (ticket handlers, `.ticket` commands, `Player::DeleteFromDB`, character delete opcode, `.character erase`, `AccountMgr::DeleteAccount` order): those files match upstream again, except the `.ticket delete` fix (`7dab1a844`). `CHAR_INS_FL_PLAYER_REPORT` writes the ticket link as 0 (24 parameters); `CHAR_SEL_FL_PLAYER_REPORT_RECEIPT` returns only the unsigned report Id. The checked START/COMMIT boundaries stay. Companion `mod-fl-player-reports` change required (vault MIG-095).

- 2026-10-08 — fix(Core/Unit): `Unit::Kill` runs only once per victim at a time (`3559bb45e`). The victim keeps its health until `setDeathState`, so a KILL/KILLED/DEATH proc that damages the dying unit re-entered `Kill` through `DealDamage` - loot, rewards and procs again, without end when the proc cannot miss. Forgotten Talents 120830 → 120831 did this: the production crash of 2026-10-04 (stack overflow on the map thread). A thread-local set of victims in `Kill` returns the nested call. T1: bot runs 383 (unfixed: 7 re-entries until a miss), 384 (unfixed: crash at the killing blow), 385 (fixed: PASS) - share-public `python_scripts/fl_content/tests/core_kill_reentry.tbs`. Host: vault MIG-088.

- 2026-10-08 — fix(Core/Tickets): `.ticket delete` read the ticket after `TicketMgr::RemoveTicket` deleted it (`UpdateLastChange` → `OnTicketUpdateLastChange`, which mod-ale pushes into Lua, and `GetPlayer`). The player is read and the hook runs first, then the ticket is removed (`7dab1a844`, `cs_ticket.cpp`). Still in upstream. T1: bot run 370 `core_ticket_delete` (share-public `python_scripts/fl_content/tests`). Host: vault MIG-088.

- 2026-10-04 — fix(DB/Tickets): Explicit unsigned binary integer results for all four player-report receipt fields. MySQL's mixed unsigned BIGINT/signed COALESCE returns NEWDECIMAL; interpreting its prepared ASCII zero as uint64 falsely acknowledges an absent report. Actual native run338 failed6/3 with no new report/ticket rows; preserve that result. Companion module uses uint64 getters and validates stored ticket identity before narrowing. Isolated real MySQL prepared-result metadata/value proof; corrected native acceptance remains pending.

- 2026-10-04 — fix(Core/Accounts): Refuse account deletion before hooks/kicks/character or auth-row removal if any account character has a pending linked report; guard explicit character erase before kick/success message. Reuse the existing character query/result, no added queries/API. Prevent account deletion from continuing after central void DeleteFromDB deferral. Source-derived isolated lifecycle proof and syntax checks; no existing test account/character deletion fixture.

- 2026-10-04 — feat(Core/Tickets): Provide asynchronous linked player-report persistence: world-thread per-character pending leases guard native ticket/character mutations; committed tickets publish in place; two characters-DB statements support the additive module schema. Check transaction START/COMMIT results and suppress single-statement reconnect/replay within ExecuteTransaction. Companion mod-fl-player-reports required; isolated fault/protocol/UI checks pass, shared build/native/client acceptance pending (MIG-079).

- 2026-10-03 — fix(DB): Add Paragon allocation deletion statement — async `CHAR_DEL_PARAGON_POINTS` for mod-paragon's permanent-deletion hook; T1 isolated Windows worldserver build and native deletion fixture; companion mod-paragon change required, full-fleet integration/deployment pending (vault MIG-068)
> As of: 2026-09-17. Add a line here for every new custom commit.

### Custom classes (CoA port)

- 2026-09-19 — feat(Core): CoA's core delta ported onto the synced base (branch `claude/coa-core-port-753fde25`: `765f90c3d` mechanical port of CoA's 83-file delta against upstream 084c9e2 with 8 conflict resolutions, `6b048046e` Ascension protocol branches removed, `440b4c178` module-owned racial test out, `8505ea911` stock behaviour kept for quest-level packets (behind `LocalLevelScaling::QuestEnabled`), aura amount broadcasts, projectile display ids and Mithril Spurs). Excluded: the Ascension launcher login (`AuthSession`, `SRP6`), the `WorldSocket` protocol, the class-10 mapping, the 11-byte spell-modifier layout, the Manastorm statements. Plan and hunk inventory: `share-public` `docs/superpowers/plans/2026-09-19-coa-core-port.md`, `docs/World of Warcraft/coa-classes/evidence/core-port-hunk-inventory.md`. Not on master: the workbench blockers are listed there (FT spell 120856 on aura 313, a host-toolchain build, T2 of the general changes).
  - affected files: 74 net (CoA's 83 minus E1/E2's 6, `enuminfo_SharedDefines.cpp` already equal, E7's test and G15's `spell_item.cpp` back to stock) - `Spells/*`, `Entities/Unit|Player|Creature|Item|Totem`, `Scripting/ScriptDefines/*`, `Handlers/*`, `Maps/*`, `SharedDefines.h`, `DBCStore(s)`, `CharacterDatabase`, `LoginDatabase`, `WorldSession.h`, 5 tests
- 2026-09-19 — feat(Core/Spells): spell effect and aura enums widened for the CoA spell package, Phase 3 "must widen to load" (spike branch `claude/coa-spell-enums-753fde25`; spec: `share-public` `docs/World of Warcraft/coa-classes/evidence/spell-package-spec.md` §2) — `TOTAL_SPELL_EFFECTS` 165→199 and `TOTAL_AURAS` 317→367 with CoA's names plus `SPELL_EFFECT_ASCENSION_<id>` / `SPELL_AURA_ASCENSION_<id>` placeholder names; every new effect is `EffectNULL`, every new aura `HandleNULL`, every new `SpellEffectInfo::_data` row a no-implicit-target placeholder, so such spells load and do nothing on those effects until the handlers are ported. Both handler tables and `_data` are length-checked at compile time (a short list no longer leaves a nullptr tail); the aura dispatch falls back to `HandleNoImmediateEffect` on a nullptr slot.
  - affected files: `SharedDefines.h`, `SpellAuraDefines.h`, `SpellEffects.cpp`, `SpellInfo.cpp`, `SpellAuraEffects.cpp`, `Spell.cpp`
- 2026-09-14 — feat(Core): class ids 12-32 foundation, CoA Tier 0 port (spike branch `claude/coa-dummy-class-753fde25`; documented in `share-public` PR #65, `docs/World of Warcraft/coa-classes/04-dummy-class-spike.md`) — `MAX_CLASSES` 12→33, the 21 CoA class enum members + `IsAscensionClass()` / `GetLegacyClassForCustomClass()` / `ExpandLegacyClassMask()`, per-class dodge/miss/parry arrays indexed through the legacy class, who-list shift guard.
  - affected files: `SharedDefines.h`, `enuminfo_SharedDefines.cpp`, `Player.cpp`, `StatSystem.cpp`, `MiscHandler.cpp`

### Core hardening

- 2026-09-17 — fix(Core/DataStores): size overlay by index field (`0d7371ffd`, branch `claude/core-upstream-sync-753fde25`; documented in `share-public/docs/World of Warcraft/forgotten-land/18-core-upstream-sync-084c9e2.md`) — since upstream `5af99dc39` the DB overlay of `currencytypes_dbc`, `scalingstatvalues_dbc` and `worldmaparea_dbc` is indexed by the format's index field, but `DBCDatabaseLoader` sized the index table from the first row of `ORDER BY ID DESC`; a later row with a higher index value wrote out of bounds at boot. Now the loader tracks the maximum over all rows, sizes once after the loop, and logs and skips an out-of-range row. Next sync: upstream `90bccf4fa` edits the same loop — read its old entry only when `indexValue < records`.
  - affected files: `src/server/shared/DataStores/DBCDatabaseLoader.cpp`
- 2026-07-11 — fix(Core/Globals): no crash on missing display id (documented in `share-public/claude_log.md`) — `ObjectMgr::LoadCreatureModelInfo` dereferenced a null `CreatureDisplayInfoEntry` when `creature_model_info` references a display id absent from `CreatureDisplayInfo.dbc`, killing the worldserver at startup; now guarded warn-and-continue.
  - affected files: `src/server/game/Globals/ObjectMgr.cpp`

### Hooks for external modules

- 2026-03-22 — revert: reagent hooks removed again (`0cb0773a7`) — `OnPlayerCheckReagent` / `OnPlayerConsumeReagent` and both call sites are gone; only the `Spell::TakeReagents()` `itemcount > 0` guard remains. The entry below is history. (Logged 2026-09-17; the fork docs described the hooks until then.)
- 2026-03-22 — feat: reagent hooks for External Storage (documented in `share-public/claude_log.md`) — added `OnPlayerCheckReagent` and `OnPlayerConsumeReagent` PlayerScript hooks. Call sites: `Spell::CheckItems()` and `Spell::TakeReagents()`. Used by **mod-endless-storage** (now replaced via the Lua path — but hooks remain in the core in case they are needed again in the future).
  - affected files: `src/server/game/Scripting/ScriptDefines/PlayerScript.{h,cpp}`, `src/server/game/Scripting/ScriptMgr.h`, `src/server/game/Spells/Spell.cpp`
  - ~45 lines of custom code

### DBC

- 2026-03-18 — fix: Spell.dbc corruption resolved + validation built in (in `share-public/claude_log.md`) — `share/dbc/Spell.dbc` and `share/copy_spells_dbc.py` with 6 safeguards (size check, string table, duplicate detection, format consistency, source≠target, post-write verify).

## Latest upstream syncs (for orientation)

- 2026-09-14 — Merge upstream `084c9e2` (CoA base, 2026-08-24; merge `acc41b16`, branch `claude/core-upstream-sync-753fde25`, not yet on `master`; rehearsal, T2 runbook and deploy plan in `share-public/docs/World of Warcraft/forgotten-land/18-core-upstream-sync-084c9e2.md`)
- Conflicts: `CharacterDatabase.h/.cpp` (kept both: upstream `CHAR_NO_OP_PROVIDE_REALM_CONTEXT`, then our 39 statements), `AGENTS.md` / `CLAUDE.md` (kept ours). All fork customs intact.
- Upstream highlights from this merge:
  - mmap format v20 (`MMAP_VERSION`, `src/common/Collision/Maps/MapDefines.h:29`): every map's mmaps must be regenerated
  - 208 SQL updates (auth 6, characters 4, world 198); 2024/2025 update files moved to `data/sql/archive`
  - DBC DB overlays indexed by the format's index field (`5af99dc39`)
  - clustering groundwork (`deps/libsidecar` stub, `Cluster.*` config keys, off by default)
  - creature text options (`creature_text_option_sets`, `creature_text_options`)
- 2026-04-06 — Merge upstream/master ([67375a7](https://github.com/Shoro2/azerothcore-wotlk/commit/67375a7ca6c583f339d7f628c4f1f2ee91b76fbf))
- Upstream highlights from this merge:
  - fix(Core/Movement): prevent PvP flag and backwards movement on taxi login (#25153)
  - fix(Scripts/Magtheridon): scheduler update before UpdateVictim (#25379)
  - fix(Core/Unit): prevent creature evade when on threat list (#25328)
  - fix(Core/OutdoorPvP): use-after-free in DelCapturePoint (#25229)
  - fix(Core/Groups): pass actual loot count to OnPlayerGroupRollRewardItem (#25312)
  - fix(Core/Loot): restore hide quest starter item conditions (#25355)

## Convention

Append new custom entries at the top under "Custom changes". Bundle upstream sync merges into a single entry per sync date, without listing every individual upstream PR.

Detailed descriptions of custom changes belong alongside in `share-public/claude_log.md`.
