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

#include "Chat.h"
#include "CommandScript.h"
#include "Config.h"
#include "Creature.h"
#include "GameObject.h"
#include "Group.h"
#include "MapMgr.h"
#include "Player.h"
#include "RBAC.h"
#include "WorldTierMgr.h"
#include <fstream>

using namespace Acore::ChatCommands;

// The two copies of the open world (WorldTier.h): where somebody is, moving
// somebody, and what the copies cost.
class worldtier_commandscript : public CommandScript
{
public:
    worldtier_commandscript() : CommandScript("worldtier_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable worldTierCommandTable =
        {
            { "info",  HandleInfoCommand,  rbac::RBAC_PERM_COMMAND_GPS,   Console::Yes },
            { "set",   HandleSetCommand,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "stats", HandleStatsCommand, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reset", HandleResetCommand, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "scan",  HandleScanCommand,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "load",  HandleLoadCommand,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reload", HandleReloadCommand, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "creature", HandleCreatureCommand, rbac::RBAC_PERM_COMMAND_DEBUG, Console::No },
        };
        // For every player; /fl uses them too
        static ChatCommandTable worldCommandTable =
        {
            { "heroic", HandleWorldHeroicCommand, SEC_PLAYER, Console::No },
            { "normal", HandleWorldNormalCommand, SEC_PLAYER, Console::No },
        };
        static ChatCommandTable commandTable =
        {
            { "worldtier", worldTierCommandTable },
            { "world", worldCommandTable }
        };
        return commandTable;
    }

private:
    static Player* GetTarget(Optional<PlayerIdentifier>& target, ChatHandler* handler)
    {
        if (!target)
            target = PlayerIdentifier::FromTargetOrSelf(handler);
        return target ? target->GetConnectedPlayer() : nullptr;
    }

    static bool HandleWorldHeroicCommand(ChatHandler* handler)
    {
        handler->GetPlayer()->RequestWorldTier(WORLD_TIER_HEROIC);
        return true;
    }

    static bool HandleWorldNormalCommand(ChatHandler* handler)
    {
        handler->GetPlayer()->RequestWorldTier(WORLD_TIER_NORMAL);
        return true;
    }

    static bool HandleInfoCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = GetTarget(target, handler);
        if (!player)
            return false;

        Map* map = player->FindMap();
        Group* group = player->GetGroup();
        handler->PSendSysMessage("{}: tier {}, map {} copy {}, zone {}, players on this copy {}, group members {}, ship: {}, flying: {}",
            player->GetName(), player->GetWorldTier(), player->GetMapId(), map ? map->GetWorldTier() : 0,
            player->GetZoneId(), map ? map->GetPlayers().getSize() : 0, group ? group->GetMembersCount() : 0,
            player->GetTransport() ? "yes" : "no", player->IsInFlight() ? "yes" : "no");
        return true;
    }

    static bool HandleSetCommand(ChatHandler* handler, uint8 tier, Optional<PlayerIdentifier> target)
    {
        Player* player = GetTarget(target, handler);
        if (!player)
            return false;

        bool const moved = player->SwitchWorldTier(tier);
        handler->PSendSysMessage("{}: {} to tier {}", player->GetName(), moved ? "goes" : "cannot go", tier);
        return true;
    }

    static bool HandleStatsCommand(ChatHandler* handler, Optional<uint32> mapId)
    {
        uint64 total = 0;
        sMapMgr->DoForAllMaps([&](Map* map)
        {
            if (map->Instanceable() || (mapId && *mapId != map->GetId()))
                return;

            Map::UpdateTimeStats const& stats = map->GetUpdateTimeStats();
            total += stats.TotalMicroseconds;
            handler->PSendSysMessage("map {} copy {}: grids {} loaded {} created, creatures {}, objects {}, players {}, updates {}, average {} us, longest {} us",
                map->GetId(), map->GetWorldTier(), map->GetLoadedGridsCount(), map->GetCreatedGridsCount(),
                map->GetObjectsStore().Size<Creature>(), map->GetObjectsStore().Size<GameObject>(), map->GetPlayers().getSize(),
                stats.Count, stats.Count ? stats.TotalMicroseconds / stats.Count : 0, stats.MaxMicroseconds);
        });
        handler->PSendSysMessage("all: {} ms", total / 1000);
        return true;
    }

    static bool HandleResetCommand(ChatHandler* handler)
    {
        sMapMgr->DoForAllMaps([](Map* map) { map->ResetUpdateTimeStats(); });
        handler->SendSysMessage("update times start again");
        return true;
    }

    // Reads the tables again and gives every creature of the copies its new strength
    static bool HandleReloadCommand(ChatHandler* handler)
    {
        sWorldTierMgr->LoadFromDB();
        uint32 count = 0;
        sMapMgr->DoForAllMaps([&](Map* map)
        {
            if (!map->Instanceable() && !map->GetWorldTier())
                return;

            for (auto const& [guid, creature] : map->GetCreatureBySpawnIdStore())
                if (creature->IsAlive() && !creature->IsInCombat())
                {
                    creature->SelectLevel();
                    creature->UpdateAllStats();
                    creature->SetFullHealth();
                    ++count;
                }
        });
        handler->PSendSysMessage("world tier tables read, {} creatures raised again", count);
        return true;
    }

    static bool HandleCreatureCommand(ChatHandler* handler)
    {
        Creature* creature = handler->getSelectedCreature();
        if (!creature)
            return false;

        WorldTierCreatureData const* data = WorldTierMgr::GetCreatureData(creature);
        handler->PSendSysMessage("{} ({}): level {} (was {}), health {}, blow {:.0f}-{:.0f}, armor {}, spells x{:.1f} (scaled x{:.1f}), heals x{:.1f}",
            creature->GetName(), creature->GetEntry(), creature->GetLevel(), data ? data->OriginalLevel : creature->GetLevel(), creature->GetMaxHealth(),
            creature->GetFloatValue(UNIT_FIELD_MINDAMAGE), creature->GetFloatValue(UNIT_FIELD_MAXDAMAGE), creature->GetArmor(),
            data ? data->SpellFactor : 1.0f, data ? data->ScaledSpellFactor : 1.0f, data ? data->HealFactor : 1.0f);
        return true;
    }

    // Writes every spawned creature of a copy to a file, to check a whole world without walking it
    static bool HandleScanCommand(ChatHandler* handler, uint32 mapId, uint8 tier)
    {
        if (!sMapStore.LookupEntry(mapId) || (tier && !sMapMgr->HasWorldTier(mapId, tier)))
            return false;

        Map* map = sMapMgr->CreateWorldMap(mapId, tier);
        if (map->Instanceable())
            return false;

        std::string const path = Acore::StringFormat("{}/worldtier_scan_{}_{}.tsv", sConfigMgr->GetOption<std::string>("LogsDir", "."), mapId, tier);
        std::ofstream file(path);
        file << "spawn\tentry\tzone\tarea\toriginal\tlevel\trank\thealth\tminblow\tmaxblow\tarmor\tspell\talive\tnpcflag\tfaction\tscript\tname\n";
        uint32 count = 0;
        for (auto const& [guid, creature] : map->GetCreatureBySpawnIdStore())
        {
            WorldTierCreatureData const* data = WorldTierMgr::GetCreatureData(creature);
            CreatureTemplate const* info = creature->GetCreatureTemplate();
            file << guid << '\t' << creature->GetEntry() << '\t' << creature->GetZoneId() << '\t' << creature->GetAreaId() << '\t'
                << uint32(data ? data->OriginalLevel : 0) << '\t' << uint32(creature->GetLevel()) << '\t' << info->rank << '\t' << creature->GetMaxHealth() << '\t'
                << creature->GetFloatValue(UNIT_FIELD_MINDAMAGE) << '\t' << creature->GetFloatValue(UNIT_FIELD_MAXDAMAGE) << '\t' << creature->GetArmor() << '\t'
                << (data ? data->SpellFactor : 1.0f) << '\t' << creature->IsAlive() << '\t' << uint32(creature->GetNpcFlags()) << '\t' << creature->GetFaction() << '\t'
                << creature->GetScriptName() << '\t' << creature->GetName() << '\n';
            ++count;
        }
        handler->PSendSysMessage("{} creatures written to {}", count, path);
        return file.good();
    }

    // Loads a whole map, to measure what it costs
    static bool HandleLoadCommand(ChatHandler* handler, uint32 mapId, uint8 tier)
    {
        if (!sMapStore.LookupEntry(mapId) || (tier && !sMapMgr->HasWorldTier(mapId, tier)))
            return false;

        Map* map = sMapMgr->CreateWorldMap(mapId, tier);
        if (map->Instanceable())
            return false;

        map->LoadAllGrids();
        handler->PSendSysMessage("map {} copy {}: {} grids loaded", mapId, tier, map->GetLoadedGridsCount());
        return true;
    }
};

void AddSC_worldtier_commandscript()
{
    new worldtier_commandscript();
}
