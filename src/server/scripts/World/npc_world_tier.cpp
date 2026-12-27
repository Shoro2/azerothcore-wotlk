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

#include "Config.h"
#include "Creature.h"
#include "CreatureScript.h"
#include "MapMgr.h"
#include "Player.h"
#include "ScriptedGossip.h"

// Somebody in a town who takes players to the other copy of the open world
class npc_world_tier : public CreatureScript
{
public:
    npc_world_tier() : CreatureScript("npc_world_tier") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (sMapMgr->HasWorldTier(creature->GetMapId(), WORLD_TIER_HEROIC))
        {
            uint8 const other = player->GetWorldTier() ? WORLD_TIER_NORMAL : WORLD_TIER_HEROIC;
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, other ? "Show me the world as it is for heroes." : "Take me back to the world I know.",
                GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + other);
        }

        SendGossipMenuFor(player, player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF + WORLD_TIER_NORMAL && action != GOSSIP_ACTION_INFO_DEF + WORLD_TIER_HEROIC)
            return true;

        // Whoever stands before this person needs no inn; everything else RequestWorldTier has the right words for
        uint8 const tier = uint8(action - GOSSIP_ACTION_INFO_DEF);
        if ((tier && player->GetLevel() < sConfigMgr->GetOption<uint32>("WorldTier.MinLevel", 80)) || !player->SwitchWorldTier(tier))
            player->RequestWorldTier(tier);
        return true;
    }
};

void AddSC_npc_world_tier()
{
    new npc_world_tier();
}
