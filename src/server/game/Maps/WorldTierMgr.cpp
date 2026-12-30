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

#include "WorldTierMgr.h"
#include "CellImpl.h"
#include "Config.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "LocalLevelScaling.h"
#include "Log.h"
#include "LootMgr.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "World.h"
#include <cmath>

namespace
{
    // Rows with this map apply to every map without a row of its own
    constexpr uint32 ANY_MAP = 65535;

    constexpr char const* CREATURE_DATA = "WorldTier";
    constexpr char const* RAID_DATA = "WorldTierRaid";

    constexpr uint32 RESIZE_INTERVAL = 2 * IN_MILLISECONDS;
    constexpr uint32 PLAYERS_PER_LOOT_MODE = 5;

    struct WorldTierRaidData : public DataMap::Base
    {
        uint32 Timer = 0;
    };

    // Gives the raised creatures of a raid the health for that many players
    class RaidSizeWorker
    {
    public:
        RaidSizeWorker(WorldTierMgr const& mgr, uint32 players) : _mgr(mgr), _players(players) { }

        void Visit(std::unordered_map<ObjectGuid, Creature*>& creatures)
        {
            for (auto const& [guid, creature] : creatures)
            {
                WorldTierCreatureData const* data = WorldTierMgr::GetCreatureData(creature);
                if (!data || data->Players == _players || !creature->IsAlive() || creature->IsInCombat())
                    continue;

                float const pct = creature->GetHealthPct();
                _mgr.RaiseStats(creature);
                creature->UpdateMaxHealth();
                creature->SetHealth(std::max(1u, uint32(creature->GetMaxHealth() * pct / 100.0f)));
            }
        }

        template<class T>
        void Visit(std::unordered_map<ObjectGuid, T*>&) { }

    private:
        WorldTierMgr const& _mgr;
        uint32 _players;
    };

    // What a creature hits for with one swing before its own modifiers
    float GetSwing(CreatureBaseStats const* stats, uint8 expansion)
    {
        return stats->BaseDamage[expansion] * 1.25f + stats->AttackPower / 14.0f * 2.0f;
    }

    float Blend(float const (&range)[2], float progress)
    {
        return range[0] * std::pow(range[1] / range[0], progress);
    }

    // A place's own row, or the one for every map
    template<class Container>
    typename Container::mapped_type const* FindRow(Container const& rows, uint32 mapId, uint8 difficulty, uint32 id)
    {
        auto itr = rows.find({ mapId, difficulty, id });
        if (itr == rows.end())
            itr = rows.find({ ANY_MAP, difficulty, id });
        return itr != rows.end() ? &itr->second : nullptr;
    }
}

WorldTierMgr* WorldTierMgr::instance()
{
    static WorldTierMgr instance;
    return &instance;
}

void WorldTierMgr::LoadFromDB()
{
    _zones.clear();
    _areas.clear();
    _ranks.clear();
    _creatures.clear();
    _items.clear();
    _spells.clear();
    _raisedInstances.clear();

    _currency = sConfigMgr->GetOption<uint32>("WorldTier.CurrencyItem", 0);
    _questMoney = sConfigMgr->GetOption<uint32>("WorldTier.QuestMoney", 50000);
    _creatureMoney = sConfigMgr->GetOption<uint32>("WorldTier.CreatureMoney", 4000);

    if (QueryResult result = WorldDatabase.Query("SELECT `MapId`, `Difficulty`, `ZoneId`, `LevelMin`, `LevelMax`, `HealthStart`, `HealthEnd`, `DamageStart`, "
        "`DamageEnd`, `SpellStart`, `SpellEnd`, `Quests`, `RaidSize`, `RaidGrowth` FROM `world_tier_zone`"))
    {
        do
        {
            Field* fields = result->Fetch();
            WorldTierZone zone;
            zone.LevelMin = fields[3].Get<uint8>();
            zone.LevelMax = std::max(fields[4].Get<uint8>(), zone.LevelMin);
            for (uint8 i = 0; i < 2; ++i)
            {
                zone.Health[i] = std::max(fields[5 + i].Get<float>(), 0.01f);
                zone.Damage[i] = std::max(fields[7 + i].Get<float>(), 0.01f);
                zone.Spell[i] = std::max(fields[9 + i].Get<float>(), 0.01f);
            }
            zone.Quests = fields[11].Get<bool>();
            zone.RaidSize = fields[12].Get<uint8>();
            zone.RaidGrowth = std::max(fields[13].Get<float>(), 0.0f);
            _zones[{ fields[0].Get<uint32>(), fields[1].Get<uint8>(), fields[2].Get<uint32>() }] = zone;
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT `MapId`, `Difficulty`, `AreaId`, `Progress` FROM `world_tier_area`"))
    {
        do
        {
            Field* fields = result->Fetch();
            _areas[{ fields[0].Get<uint32>(), fields[1].Get<uint8>(), fields[2].Get<uint32>() }] = std::clamp(fields[3].Get<float>(), 0.0f, 1.0f);
        } while (result->NextRow());
    }

    // the lowest difficulty wins, it is the one the way in from the heroic world leads to
    for (auto const& [key, zone] : _zones)
        if (MapEntry const* entry = sMapStore.LookupEntry(std::get<0>(key)); entry && entry->IsDungeon() && std::get<1>(key))
        {
            if (GetMapDifficultyData(entry->MapID, Difficulty(std::get<1>(key))))
                _raisedInstances.try_emplace(entry->MapID, std::get<1>(key));
            else
                LOG_ERROR("sql.sql", "Table `world_tier_zone` raises difficulty {} of map {}, but the map does not have it.", std::get<1>(key), entry->MapID);
        }

    auto loadStrength = [](char const* table, char const* key, auto& rows)
    {
        if (QueryResult result = WorldDatabase.Query("SELECT `MapId`, `Difficulty`, `{}`, `Level`, `Health`, `Damage`, `Spell`, `Currency`, `Immunities`, `SpellShare` FROM `{}`", key, table))
        {
            do
            {
                Field* fields = result->Fetch();
                rows[{ fields[0].Get<uint32>(), fields[1].Get<uint8>(), fields[2].Get<uint32>() }] =
                    { fields[3].Get<uint8>(), fields[4].Get<float>(), fields[5].Get<float>(), fields[6].Get<float>(),
                        fields[7].Get<uint8>(), fields[8].Get<int32>(), fields[9].Get<uint8>() };
            } while (result->NextRow());
        }
    };
    loadStrength("world_tier_rank", "Rank", _ranks);
    loadStrength("world_tier_creature", "Entry", _creatures);

    if (QueryResult result = WorldDatabase.Query("SELECT `MapId`, `Difficulty`, `Item`, `Copy`, `Count` FROM `world_tier_item`"))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 const copy = fields[3].Get<uint32>();
            if (!sObjectMgr->GetItemTemplate(copy))
            {
                LOG_ERROR("sql.sql", "Table `world_tier_item` names item {} as the copy of {}, but it does not exist.", copy, fields[2].Get<uint32>());
                continue;
            }
            _items[{ fields[0].Get<uint32>(), fields[1].Get<uint8>(), fields[2].Get<uint32>() }] = { copy, fields[4].Get<float>() };
        } while (result->NextRow());
    }

    if (QueryResult result = WorldDatabase.Query("SELECT `MapId`, `Difficulty`, `SpellId`, `Entry`, `Mode`, `Value` FROM `world_tier_spell`"))
    {
        do
        {
            Field* fields = result->Fetch();
            _spells[{ fields[0].Get<uint32>(), fields[1].Get<uint8>(), fields[2].Get<uint32>(), fields[3].Get<uint32>() }] =
                { WorldTierSpellMode(fields[4].Get<uint8>()), fields[5].Get<float>() };
        } while (result->NextRow());
    }

    LoadQuests();
    LOG_INFO("server.loading", ">> Loaded the world tier: {} zones, {} creatures, {} items, {} spells, {} quests", _zones.size(), _creatures.size(),
        _items.size(), _spells.size(), _quests.size());
}

void WorldTierMgr::LoadQuests()
{
    _quests.clear();

    std::unordered_set<int32> zones;
    for (auto const& [key, zone] : _zones)
        if (zone.Quests && std::get<2>(key))
            zones.insert(int32(std::get<2>(key)));

    // a quest may be filed under a part of its zone, a starting valley for example
    auto getZone = [](int32 sort) -> int32
    {
        AreaTableEntry const* area = sort > 0 ? sAreaTableStore.LookupEntry(sort) : nullptr;
        return area && area->zone ? int32(area->zone) : sort;
    };

    if (!zones.empty())
        for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
            // class and profession quests stay what they are, and so does what comes back by itself
            if (zones.contains(getZone(quest->GetZoneOrSort())) && !quest->GetRequiredClasses() && !quest->GetRequiredSkill() && !quest->IsRepeatable()
                && !quest->IsDailyOrWeekly() && !quest->IsMonthly() && !quest->IsSeasonal())
                _quests.insert(questId);

    if (QueryResult result = WorldDatabase.Query("SELECT `Quest`, `Include` FROM `world_tier_quest`"))
    {
        do
        {
            Field* fields = result->Fetch();
            if (fields[1].Get<bool>())
                _quests.insert(fields[0].Get<uint32>());
            else
                _quests.erase(fields[0].Get<uint32>());
        } while (result->NextRow());
    }
}

bool WorldTierMgr::GetPlace(Map const* map, PlaceKey& place)
{
    if (!map)
        return false;

    place = { map->GetId(), map->Instanceable() ? uint8(map->GetSpawnMode()) : map->GetWorldTier() };
    return place.second != 0;
}

WorldTierZone const* WorldTierMgr::GetZone(PlaceKey const& place, uint32 zoneId) const
{
    auto itr = _zones.find({ place.first, place.second, zoneId });
    if (itr == _zones.end())
        itr = _zones.find({ place.first, place.second, 0 });
    return itr != _zones.end() ? &itr->second : nullptr;
}

uint32 WorldTierMgr::GetPlayers(Map const* map, WorldTierZone const& zone)
{
    return zone.RaidSize ? std::max<uint32>(zone.RaidSize, map->GetPlayersCountExceptGMs()) : 0;
}

bool WorldTierMgr::IsRaisable(Creature const* creature)
{
    CreatureTemplate const* info = creature->GetCreatureTemplate();
    if (creature->IsPet() || creature->IsTotem() || info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_NON_COMBAT_PET
        || info->HasFlagsExtra(CREATURE_FLAG_EXTRA_TRIGGER))
        return false;

    // What a player calls keeps the strength the player gives it, also what a
    // totem or a pet of the player calls
    if (creature->IsSummon())
    {
        TempSummon const* summon = creature->ToTempSummon();
        if (summon->GetSummonerGUID().IsPlayer())
            return false;

        if (Unit* summoner = summon->GetSummonerUnit())
            if (summoner->GetCharmerOrOwnerPlayerOrPlayerItself())
                return false;
    }

    return true;
}

float WorldTierMgr::GetProgress(PlaceKey const& place, WorldTierZone const& zone, Creature const* creature, uint8 originalLevel) const
{
    if (auto itr = _areas.find({ place.first, place.second, creature->GetAreaId() }); itr != _areas.end())
        return itr->second;

    float const span = float(zone.LevelMax - zone.LevelMin);
    return span > 0.0f ? std::clamp((float(originalLevel) - float(zone.LevelMin)) / span, 0.0f, 1.0f) : 0.0f;
}

WorldTierStrength WorldTierMgr::GetStrength(PlaceKey const& place, Creature const* creature) const
{
    WorldTierStrength strength;
    strength.Level = 80;
    if (WorldTierStrength const* rank = FindRow(_ranks, place.first, place.second, creature->GetCreatureTemplate()->rank))
        strength = *rank;

    if (WorldTierStrength const* own = FindRow(_creatures, place.first, place.second, creature->GetEntry()))
    {
        if (own->Level)
            strength.Level = own->Level;
        strength.Health *= own->Health;
        strength.Damage *= own->Damage;
        strength.Spell *= own->Spell;
        if (own->Currency)
            strength.Currency = own->Currency;
        if (own->Immunities)
            strength.Immunities = own->Immunities;
        if (own->SpellShare)
            strength.SpellShare = own->SpellShare;
    }
    return strength;
}

uint8 WorldTierMgr::RaiseLevel(Creature* creature, uint8 level) const
{
    PlaceKey place;
    if (!GetPlace(creature->FindMap(), place) || !GetZone(place, creature->GetZoneId()) || !IsRaisable(creature))
    {
        creature->CustomData.Erase(CREATURE_DATA);
        return level;
    }

    creature->CustomData.GetDefault<WorldTierCreatureData>(CREATURE_DATA)->OriginalLevel = level;
    return std::max(level, GetStrength(place, creature).Level);
}

void WorldTierMgr::RaiseStats(Creature* creature) const
{
    auto* data = creature->CustomData.Get<WorldTierCreatureData>(CREATURE_DATA);
    PlaceKey place;
    if (!data || !GetPlace(creature->FindMap(), place))
        return;

    WorldTierZone const* zone = GetZone(place, creature->GetZoneId());
    CreatureTemplate const* info = creature->GetCreatureTemplate();
    CreatureBaseStats const* stats = sObjectMgr->GetCreatureBaseStats(creature->GetLevel(), info->unit_class);
    CreatureBaseStats const* originalStats = sObjectMgr->GetCreatureBaseStats(data->OriginalLevel, info->unit_class);
    if (!zone || !stats || !originalStats)
        return;

    WorldTierStrength const strength = GetStrength(place, creature);
    float const progress = GetProgress(place, *zone, creature, data->OriginalLevel);
    float const damage = Blend(zone->Damage, progress) * strength.Damage;
    float const spell = Blend(zone->Spell, progress) * strength.Spell;

    // Loot modes: 2 for the smallest raid, one more for every five players above it
    data->Players = GetPlayers(creature->FindMap(), *zone);
    float size = 1.0f;
    if (data->Players)
    {
        size += (data->Players - zone->RaidSize) * zone->RaidGrowth;
        uint16 modes = LOOT_MODE_DEFAULT;
        for (uint32 players = zone->RaidSize, mode = LOOT_MODE_HARD_MODE_1; players <= data->Players && mode <= LOOT_MODE_HARD_MODE_4; players += PLAYERS_PER_LOOT_MODE, mode <<= 1)
            modes |= mode;
        creature->SetLootMode(modes);
    }

    float const originalHealth = std::max(1.0f, originalStats->BaseHealth[info->expansion] * info->ModHealth);
    // more than an int32 holds and every sum in a fight goes wrong
    float const health = std::clamp(stats->BaseHealth[EXPANSION_WRATH_OF_THE_LICH_KING] * info->ModHealth * Blend(zone->Health, progress) * strength.Health * size, 1.0f, 2000000000.0f);
    creature->SetCreateHealth(uint32(health));
    creature->SetMaxHealth(uint32(health));
    creature->SetHealth(uint32(health));
    creature->SetStatFlatModifier(UNIT_MOD_HEALTH, BASE_VALUE, std::floor(health));
    creature->ResetPlayerDamageReq();

    float const baseDamage = stats->BaseDamage[EXPANSION_WRATH_OF_THE_LICH_KING] * damage;
    for (WeaponAttackType attack : { BASE_ATTACK, OFF_ATTACK, RANGED_ATTACK })
    {
        creature->SetBaseWeaponDamage(attack, MINDAMAGE, baseDamage);
        creature->SetBaseWeaponDamage(attack, MAXDAMAGE, baseDamage * 1.5f);
    }
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, BASE_VALUE, stats->AttackPower * damage);
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER_RANGED, BASE_VALUE, stats->RangedAttackPower * damage);

    // A spell keeps its weight next to the creature's own blows. The core lifts spells that carry "scales with level" itself, but only
    // inside the creature's old expansion.
    data->SpellFactor = GetSwing(stats, EXPANSION_WRATH_OF_THE_LICH_KING) / std::max(0.1f, GetSwing(originalStats, info->expansion)) * spell;
    data->ScaledSpellFactor = stats->BaseDamage[EXPANSION_WRATH_OF_THE_LICH_KING] / std::max(0.1f, stats->BaseDamage[info->expansion]) * spell;
    data->HealFactor = health / originalHealth;
    data->ScaledHealFactor = data->HealFactor * std::max(0.1f, originalStats->BaseDamage[info->expansion]) / std::max(0.1f, stats->BaseDamage[info->expansion]);
}

void WorldTierMgr::ResizeRaid(Map* map, uint32 diff) const
{
    PlaceKey place;
    if (!GetPlace(map, place))
        return;

    WorldTierZone const* zone = GetZone(place, 0);
    if (!zone || !zone->RaidSize)
        return;

    auto* raid = map->CustomData.GetDefault<WorldTierRaidData>(RAID_DATA);
    raid->Timer += diff;
    if (raid->Timer < RESIZE_INTERVAL)
        return;
    raid->Timer = 0;

    RaidSizeWorker worker(*this, GetPlayers(map, *zone));
    TypeContainerVisitor<RaidSizeWorker, MapStoredObjectTypesContainer> visitor(worker);
    visitor.Visit(map->GetObjectsStore());
}

int32 WorldTierMgr::GetImmunities(Creature const* creature) const
{
    PlaceKey place;
    if (GetCreatureData(creature) && GetPlace(creature->FindMap(), place))
        if (int32 const own = GetStrength(place, creature).Immunities)
            return own;

    return creature->GetCreatureTemplate()->CreatureImmunitiesId;
}

WorldTierCreatureData const* WorldTierMgr::GetCreatureData(Unit const* unit)
{
    return unit && unit->IsCreature() ? unit->CustomData.Get<WorldTierCreatureData>(CREATURE_DATA) : nullptr;
}

WorldTierSpell const* WorldTierMgr::GetSpell(PlaceKey const& place, uint32 spellId, uint32 casterEntry) const
{
    for (uint32 mapId : { place.first, ANY_MAP })
        for (uint32 entry : { casterEntry, 0u })
            if (auto itr = _spells.find({ mapId, place.second, spellId, entry }); itr != _spells.end())
                return &itr->second;

    return nullptr;
}

int32 WorldTierMgr::RaiseSpellDamage(Creature const* caster, Unit const* victim, SpellInfo const* spellInfo, int32 damage, bool tick /*= false*/) const
{
    WorldTierCreatureData const* data = GetCreatureData(caster);
    PlaceKey place;
    if (!data || !spellInfo || damage <= 0 || !GetPlace(caster->FindMap(), place))
        return damage;

    float factor = data->SpellFactor;
    if (spellInfo->HasEffect(SPELL_EFFECT_WEAPON_DAMAGE) || spellInfo->HasEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL)
        || spellInfo->HasEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE) || spellInfo->HasEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG))
        factor = 1.0f;                                      // the blow behind it is raised already
    else if (spellInfo->HasAttribute(SPELL_ATTR0_SCALES_WITH_CREATURE_LEVEL))
        factor = data->ScaledSpellFactor;

    WorldTierSpell const* own = GetSpell(place, spellInfo->Id, caster->GetEntry());
    if (own)
    {
        if (own->Mode == WORLD_TIER_SPELL_AS_IS)
            return damage;
        if (own->Mode == WORLD_TIER_SPELL_HEALTH_SHARE)
            return victim ? int32(victim->CountPctFromMaxHealth(1) * own->Value) : damage;
        if (own->Mode == WORLD_TIER_SPELL_SHARED)
            return victim ? int32(std::min(victim->GetMaxHealth() * 0.01 * own->Value * damage / 10000.0, 2000000000.0)) : damage;
        factor *= own->Value;
    }

    double raised = std::min(double(damage) * factor, 2000000000.0);
    if (victim && !own)                                     // what was never meant to kill at once does not do so here either
        if (uint8 const share = GetStrength(place, caster).SpellShare)
        {
            // what strikes everybody around, or again and again, takes a third of that at a time
            double const most = victim->GetMaxHealth() * share / (tick || spellInfo->IsAffectingArea() ? 300.0 : 100.0);
            raised = std::min(raised, std::max(double(damage), most));
        }
    return int32(raised);
}

uint32 WorldTierMgr::RaiseHeal(Unit const* healer, Unit const* target, SpellInfo const* spellInfo, uint32 heal) const
{
    WorldTierCreatureData const* data = GetCreatureData(healer);
    if (!data || !spellInfo || spellInfo->HasEffect(SPELL_EFFECT_HEAL_PCT) || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH))
        return heal;

    bool const scaled = spellInfo->HasAttribute(SPELL_ATTR0_SCALES_WITH_CREATURE_LEVEL);
    float factor = scaled ? std::max(1.0f, data->ScaledHealFactor) : data->HealFactor;
    // What a creature drains comes from damage that is raised already: only the rest is missing, or a single tick heals it completely.
    if (spellInfo->HasAura(SPELL_AURA_PERIODIC_LEECH) || spellInfo->HasEffect(SPELL_EFFECT_HEALTH_LEECH))
        factor = std::max(1.0f, factor / std::max(1.0f, scaled ? data->ScaledSpellFactor : data->SpellFactor));
    else if (PlaceKey place; GetPlace(healer->FindMap(), place))    // for a drain the own numbers mean its damage
        if (WorldTierSpell const* own = GetSpell(place, spellInfo->Id, healer->GetEntry()))
        {
            if (own->Mode == WORLD_TIER_SPELL_AS_IS)
                return heal;
            if (own->Mode == WORLD_TIER_SPELL_HEALTH_SHARE && target)
                return uint32(target->CountPctFromMaxHealth(1) * own->Value);
            if (own->Mode == WORLD_TIER_SPELL_FACTOR)
                factor *= own->Value;
        }

    return uint32(std::min(double(heal) * factor, 2000000000.0));
}

WorldTierItem const* WorldTierMgr::GetItem(PlaceKey const& place, uint32 itemId) const
{
    return FindRow(_items, place.first, place.second, itemId);
}

void WorldTierMgr::RaiseLoot(Loot& loot, Player const* owner, WorldObject const* source) const
{
    PlaceKey place;
    if (_items.empty() || !owner || !GetPlace(owner->FindMap(), place) || !GetZone(place, owner->GetZoneId()))
        return;

    auto raise = [&](LootItem& item)
    {
        ItemTemplate const* original = sObjectMgr->GetItemTemplate(item.itemid);
        if (!original || owner->HasQuestForItem(item.itemid))    // somebody may ask for exactly this
            return;

        if (WorldTierItem const* own = GetItem(place, item.itemid))
        {
            item.itemid = own->Copy;
            item.count = uint8(std::clamp(std::lround(item.count * own->Count), 1l, 255l));
        }
        else if (_currency && original->Quality >= ITEM_QUALITY_UNCOMMON && original->RequiredLevel < 80
            && (original->Class == ITEM_CLASS_WEAPON || original->Class == ITEM_CLASS_ARMOR))
        {
            item.itemid = _currency;
            item.count = 1;
        }
        else
            return;

        item.randomSuffix = 0;
        item.randomPropertyId = 0;
    };

    for (LootItem& item : loot.items)
        raise(item);

    if (Creature const* creature = _currency && source ? source->ToCreature() : nullptr)
        if (GetCreatureData(creature))
            if (uint8 const count = GetStrength(place, creature).Currency)
                loot.AddItem(LootStoreItem(_currency, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, count, count));
}

uint32 WorldTierMgr::RaiseMoney(Creature const* creature, uint32 gold) const
{
    if (!gold || !GetCreatureData(creature))
        return gold;

    uint32 const rank = creature->GetCreatureTemplate()->rank;
    return std::max(gold, urand(_creatureMoney / 2, _creatureMoney * 3 / 2) * (rank ? 5 : 1));
}

uint32 WorldTierMgr::GetQuestMoneyMaxLevel(Player const* player, Quest const* quest) const
{
    uint32 const money = quest->GetRewMoneyMaxLevel();
    if (!player || !player->GetWorldTier() || !IsTierQuest(quest->GetQuestId()))
        return money;

    return std::max(money, _questMoney);
}

uint32 WorldTierMgr::GetQuestRewardItem(Player const* player, Quest const* quest, uint32 itemId) const
{
    if (!itemId || !player || !player->GetWorldTier() || !IsTierQuest(quest->GetQuestId()))
        return itemId;

    // The person who takes the quest back may live on another map than the quest
    WorldTierItem const* own = GetItem({ player->GetMapId(), player->GetWorldTier() }, itemId);
    return own ? own->Copy : itemId;
}

int32 WorldTierMgr::GetShownQuestLevel(Player const* player, Quest const* quest) const
{
    if (LocalLevelScaling::QuestEnabled.load(std::memory_order_relaxed) || (player->GetWorldTier() && IsTierQuest(quest->GetQuestId())))
        return player->GetQuestLevel(quest);

    return quest->GetQuestLevel();
}

void WorldTierMgr::SendQuestInfo(Player const* player, Quest const* quest) const
{
    if (IsTierQuest(quest->GetQuestId()))
        player->PlayerTalkClass->SendQuestQueryResponse(quest);
}

uint8 WorldTierMgr::GetRaisedDifficulty(uint32 mapId) const
{
    auto itr = _raisedInstances.find(mapId);
    return itr != _raisedInstances.end() ? itr->second : 0;
}

bool WorldTierMgr::IsInTown(Player const* player)
{
    if (player->HasRestFlag(REST_FLAG_IN_CITY) || player->HasRestFlag(REST_FLAG_IN_TAVERN) || player->HasRestFlag(REST_FLAG_IN_FACTION_AREA))
        return true;

    // Resting is not enough: a city inside a larger zone (Azealia) gives no rest, and the inns there have no trigger
    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(player->GetAreaId()); area && area->flags & (AREA_FLAG_CAPITAL | AREA_FLAG_TOWN))
        return true;

    constexpr float INN_RANGE = 30.0f;
    Creature* innkeeper = nullptr;
    auto check = [player](Creature* creature) { return creature->IsAlive() && creature->IsInnkeeper() && player->IsWithinDistInMap(creature, INN_RANGE); };
    Acore::CreatureSearcher<decltype(check)> searcher(player, innkeeper, check);
    Cell::VisitObjects(player, searcher, INN_RANGE);
    return innkeeper != nullptr;
}
