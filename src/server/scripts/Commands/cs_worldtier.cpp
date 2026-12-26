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
#include "Creature.h"
#include "GameObject.h"
#include "Group.h"
#include "MapMgr.h"
#include "Player.h"
#include "RBAC.h"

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
            { "load",  HandleLoadCommand,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "worldtier", worldTierCommandTable }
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
