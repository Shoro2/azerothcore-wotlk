/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ACORE_WORLD_TIER_MGR_H
#define ACORE_WORLD_TIER_MGR_H

#include "DataMap.h"
#include "Define.h"
#include "WorldTier.h"
#include <map>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

class Creature;
class Map;
class Player;
class Quest;
class SpellInfo;
class WorldObject;
class Unit;
struct Loot;

// What the raised version of a place does with its creatures, items and
// quests. Every table is keyed by map AND difficulty: a copy of the open world
// asks with its tier, an instance with its spawn mode, so a heroic version of
// an old dungeon uses the same tables.
struct WorldTierZone
{
    uint8 LevelMin;         // original level of the easiest creatures
    uint8 LevelMax;         // and of the hardest ones
    float Health[2];        // factor at the start and at the end of the zone
    float Damage[2];
    float Spell[2];
    bool Quests;            // its quests have a progress of their own
    uint8 RaidSize;         // the players its health is made for: it grows with every one above that, and so does the loot; 0 = always the same
    float RaidGrowth;       // the share of that health each of them adds
};

struct WorldTierStrength
{
    uint8 Level = 0;
    float Health = 1.0f;
    float Damage = 1.0f;
    float Spell = 1.0f;
    uint8 Currency = 0;     // how much of the currency its corpse holds, on top of its loot
    int32 Immunities = 0;   // creature_immunities.ID in place of its own, 0 = its own
    uint8 SpellShare = 0;   // the most one hit of a raised spell takes, in percent of the victim's health (a third for areas and ticks), 0 = no limit
};

struct WorldTierItem
{
    uint32 Copy;
    float Count;
};

enum WorldTierSpellMode : uint8
{
    WORLD_TIER_SPELL_FACTOR       = 0,  // times Value, on top of the creature's factor
    WORLD_TIER_SPELL_HEALTH_SHARE = 1,  // Value percent of the victim's maximum health, a heal: of the healed one's
    WORLD_TIER_SPELL_AS_IS        = 2,  // untouched
    WORLD_TIER_SPELL_SHARED       = 3   // Value percent of the victim's maximum health for the whole blow: a script splits it and casts each part, in ten thousandths, as the spell's amount
};

struct WorldTierSpell
{
    WorldTierSpellMode Mode;
    float Value;
};

struct WorldTierCreatureData : public DataMap::Base
{
    uint8 OriginalLevel = 0;
    float SpellFactor = 1.0f;       // spells with a fixed damage
    float ScaledSpellFactor = 1.0f; // spells the core already lifts by level
    float HealFactor = 1.0f;
    float ScaledHealFactor = 1.0f;
    uint32 Players = 0;             // the raid its health is made for
};

class WorldTierMgr
{
public:
    static WorldTierMgr* instance();

    void LoadFromDB();

    // Creature::SelectLevel: the level of a raised creature, then its stats
    [[nodiscard]] uint8 RaiseLevel(Creature* creature, uint8 level) const;
    void RaiseStats(Creature* creature) const;
    // InstanceMap::Update: a bigger or smaller raid finds enemies of its size, whoever fights keeps his health
    void ResizeRaid(Map* map, uint32 diff) const;
    [[nodiscard]] int32 GetImmunities(Creature const* creature) const;
    [[nodiscard]] static WorldTierCreatureData const* GetCreatureData(Unit const* unit);

    [[nodiscard]] int32 RaiseSpellDamage(Creature const* caster, Unit const* victim, SpellInfo const* spellInfo, int32 damage, bool tick = false) const;
    [[nodiscard]] uint32 RaiseHeal(Unit const* healer, Unit const* target, SpellInfo const* spellInfo, uint32 heal) const;

    // Swaps the original pieces for their raised copies; a corpse (source) adds the currency of its rank
    void RaiseLoot(Loot& loot, Player const* owner, WorldObject const* source) const;
    [[nodiscard]] uint32 RaiseMoney(Creature const* creature, uint32 gold) const;
    [[nodiscard]] uint32 GetQuestRewardItem(Player const* player, Quest const* quest, uint32 itemId) const;
    // Money a quest pays at the maximum level instead of experience; a raised quest pays at least WorldTier.QuestMoney
    [[nodiscard]] uint32 GetQuestMoneyMaxLevel(Player const* player, Quest const* quest) const;

    // The level the client is told: that of the quest itself unless something raises or scales it
    [[nodiscard]] int32 GetShownQuestLevel(Player const* player, Quest const* quest) const;
    // The client asks for a quest once and keeps the answer on disk, but level and reward differ
    // between the tiers. So it hears them again whenever a quest of a raised zone gets into the log.
    void SendQuestInfo(Player const* player, Quest const* quest) const;

    // The difficulty of an instance that is a raised version of it, 0 = there is none
    [[nodiscard]] uint8 GetRaisedDifficulty(uint32 mapId) const;

    // Where a player may ask for the other tier
    [[nodiscard]] static bool IsInTown(Player const* player);

    // A quest of a raised zone: every tier has its own progress of it
    [[nodiscard]] bool IsTierQuest(uint32 questId) const { return _quests.contains(questId); }
    [[nodiscard]] std::unordered_set<uint32> const& GetTierQuests() const { return _quests; }

private:
    typedef std::pair<uint32, uint8> PlaceKey;              // map, difficulty

    [[nodiscard]] static bool GetPlace(Map const* map, PlaceKey& place);
    [[nodiscard]] static bool IsRaisable(Creature const* creature);
    [[nodiscard]] WorldTierZone const* GetZone(PlaceKey const& place, uint32 zoneId) const;
    // The players a raid counts for: the living and the dead without game masters, at least RaidSize; 0 where nothing grows
    [[nodiscard]] static uint32 GetPlayers(Map const* map, WorldTierZone const& zone);
    // How far into its zone a creature stands, 0 to 1
    [[nodiscard]] float GetProgress(PlaceKey const& place, WorldTierZone const& zone, Creature const* creature, uint8 originalLevel) const;
    [[nodiscard]] WorldTierStrength GetStrength(PlaceKey const& place, Creature const* creature) const;
    // The spell's own numbers: this caster's before everybody's, this map's before every map's
    [[nodiscard]] WorldTierSpell const* GetSpell(PlaceKey const& place, uint32 spellId, uint32 casterEntry) const;
    [[nodiscard]] WorldTierItem const* GetItem(PlaceKey const& place, uint32 itemId) const;
    void LoadQuests();

    std::map<std::tuple<uint32, uint8, uint32>, WorldTierZone> _zones;
    std::map<std::tuple<uint32, uint8, uint32>, float> _areas;
    std::map<std::tuple<uint32, uint8, uint32>, WorldTierStrength> _ranks;
    std::map<std::tuple<uint32, uint8, uint32>, WorldTierStrength> _creatures;
    std::map<std::tuple<uint32, uint8, uint32>, WorldTierItem> _items;
    std::map<std::tuple<uint32, uint8, uint32, uint32>, WorldTierSpell> _spells;
    std::unordered_set<uint32> _quests;
    std::unordered_map<uint32, uint8> _raisedInstances;     // map, difficulty
    uint32 _currency = 0;
    uint32 _questMoney = 0;
    uint32 _creatureMoney = 0;
};

#define sWorldTierMgr WorldTierMgr::instance()

#endif
