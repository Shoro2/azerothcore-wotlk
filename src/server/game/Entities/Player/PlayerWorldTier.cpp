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

#include "Bag.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceSaveMgr.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "WorldTierMgr.h"

/*********************************************************/
/***           INSTANCES OF THE WORLD TIERS            ***/
/*********************************************************/

// From the heroic world the way into a raised instance leads into its raised version, whatever the setting at the
// portrait says. In a group the leader's world counts for everybody, or the members would end up in two versions.
Difficulty Player::GetEntryDifficulty(MapEntry const* entry) const
{
    Difficulty const chosen = GetDifficulty(entry->IsRaid());
    Difficulty const raised = Difficulty(sWorldTierMgr->GetRaisedDifficulty(entry->MapID));
    Group const* group = GetGroup();
    if (!raised || chosen == raised || (group && group->isLFGGroup()))
        return chosen;

    uint8 tier = GetWorldTier();
    if (group && group->GetLeaderGUID() != GetGUID())
    {
        ObjectGuid const leaderGuid = group->GetLeaderGUID();
        if (Player const* leader = ObjectAccessor::FindConnectedPlayer(leaderGuid))
            tier = leader->GetWorldTier();
        else if (sInstanceSaveMgr->PlayerGetBoundInstance(leaderGuid, entry->MapID, raised)) // offline: where the group has been so far
            tier = WORLD_TIER_HEROIC;
        else if (sInstanceSaveMgr->PlayerGetBoundInstance(leaderGuid, entry->MapID, chosen))
            tier = WORLD_TIER_NORMAL;
    }
    return tier != WORLD_TIER_NORMAL ? raised : chosen;
}

/*********************************************************/
/***            QUESTS OF THE WORLD TIERS              ***/
/*********************************************************/

// The quests of a raised zone have a progress per tier. m_QuestStatus and
// m_RewardedQuests always hold the set of the tier in _questTier, so scripts,
// conditions and phases need not know about it. The other sets wait in
// _worldTierQuests and in character_queststatus_tier.

namespace
{
    // Items that exist only for the quest go with it; everything a player could also buy stays in the bags
    bool IsBoundToQuest(uint32 itemId)
    {
        ItemTemplate const* itemTemplate = itemId ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
        return itemTemplate && (itemTemplate->Bonding == BIND_QUEST_ITEM || itemTemplate->Bonding == BIND_QUEST_ITEM1);
    }
}

uint32 Player::GetWorldTierQuestSlots(uint8 tier)
{
    LoadWorldTierQuests(tier);

    uint32 count = 0;
    for (auto const& [questId, data] : m_QuestStatus)
        if (data.Status != QUEST_STATUS_NONE && !sWorldTierMgr->IsTierQuest(questId))
            ++count;
    for (auto const& [questId, data] : _worldTierQuests[tier].Status)
        if (data.Status != QUEST_STATUS_NONE)
            ++count;
    return count;
}

void Player::LoadWorldTierQuests(uint8 tier)
{
    WorldTierQuests& quests = _worldTierQuests[tier];
    if (quests.Loaded || tier == _questTier)
        return;

    quests.Loaded = true;
    if (tier == WORLD_TIER_NORMAL)
        return;                                             // read with the character and set aside at once

    if (QueryResult result = CharacterDatabase.Query("SELECT `quest`, `status`, `explored`, `timer`, `mobcount1`, `mobcount2`, `mobcount3`, `mobcount4`, `itemcount1`, "
        "`itemcount2`, `itemcount3`, `itemcount4`, `itemcount5`, `itemcount6`, `playercount` FROM `character_queststatus_tier` WHERE `guid` = {} AND `tier` = {}",
        GetGUID().GetCounter(), tier))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 const questId = fields[0].Get<uint32>();
            if (!sObjectMgr->GetQuestTemplate(questId) || fields[1].Get<uint8>() >= MAX_QUEST_STATUS)
                continue;

            QuestStatusData& data = quests.Status[questId];
            data.Status = QuestStatus(fields[1].Get<uint8>());
            data.Explored = fields[2].Get<uint8>() > 0;
            time_t const end = time_t(fields[3].Get<uint32>());
            time_t const now = GameTime::GetGameTime().count();
            data.Timer = end > now ? uint32(end - now) * IN_MILLISECONDS : 1;
            for (uint32 i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
                data.CreatureOrGOCount[i] = fields[4 + i].Get<uint16>();
            for (uint32 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
                data.ItemCount[i] = fields[8 + i].Get<uint16>();
            data.PlayerCount = fields[14].Get<uint16>();
        } while (result->NextRow());
    }

    if (QueryResult result = CharacterDatabase.Query("SELECT `quest` FROM `character_queststatus_rewarded_tier` WHERE `guid` = {} AND `tier` = {}",
        GetGUID().GetCounter(), tier))
    {
        do
        {
            quests.Rewarded.insert(result->Fetch()[0].Get<uint32>());
        } while (result->NextRow());
    }
}

void Player::SwapWorldTierQuests(uint8 tier, bool login)
{
    if (tier == _questTier || tier >= MAX_WORLD_TIER)
        return;

    LoadWorldTierQuests(tier);
    WorldTierQuests& leaving = _worldTierQuests[_questTier];
    WorldTierQuests& coming = _worldTierQuests[tier];
    leaving.Loaded = true;

    // 1. the items of the old set, then its rows: ItemCount says what to give back
    if (!login)
    {
        std::unordered_set<uint32> itemsToTake;
        for (auto& [questId, data] : m_QuestStatus)
        {
            Quest const* quest = sWorldTierMgr->IsTierQuest(questId) ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
            if (!quest || data.Status == QUEST_STATUS_NONE)
                continue;

            for (uint8 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
                if (IsBoundToQuest(quest->RequiredItemId[i]))
                {
                    data.ItemCount[i] = uint16(std::min(GetItemCount(quest->RequiredItemId[i], true), quest->RequiredItemCount[i]));
                    itemsToTake.insert(quest->RequiredItemId[i]);
                }
            m_QuestStatusSave[questId] = true;
        }
        _SaveQuestStatus(CharacterDatabaseTransaction(nullptr));

        // Taking the items must not count as losing them for the quest
        QuestStatusMap kept = m_QuestStatus;
        for (uint32 itemId : itemsToTake)
            DestroyItemCount(itemId, 9999, true);
        m_QuestStatus = std::move(kept);
        m_QuestStatusSave.clear();
    }

    // 2. the old set leaves
    for (auto itr = m_QuestStatus.begin(); itr != m_QuestStatus.end();)
    {
        if (!sWorldTierMgr->IsTierQuest(itr->first))
        {
            ++itr;
            continue;
        }

        if (uint16 slot = FindQuestSlot(itr->first); slot < MAX_QUEST_LOG_SIZE)
            SetQuestSlot(slot, 0);
        RemoveTimedQuest(itr->first);
        leaving.Status[itr->first] = itr->second;
        itr = m_QuestStatus.erase(itr);
    }
    for (auto itr = m_RewardedQuests.begin(); itr != m_RewardedQuests.end();)
    {
        if (!sWorldTierMgr->IsTierQuest(*itr))
        {
            ++itr;
            continue;
        }

        leaving.Rewarded.insert(*itr);
        itr = m_RewardedQuests.erase(itr);
    }

    // 3. the new one comes
    _questTier = tier;
    m_RewardedQuests.insert(coming.Rewarded.begin(), coming.Rewarded.end());
    std::vector<std::pair<uint32, uint32>> noRoom;
    for (auto const& [questId, data] : coming.Status)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            continue;

        m_QuestStatus[questId] = data;
        if (data.Status == QUEST_STATUS_NONE)
            continue;

        bool const timed = quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_TIMED);
        if (timed)
            AddTimedQuest(questId);

        if (uint16 slot = FindQuestSlot(0); slot < MAX_QUEST_LOG_SIZE)
        {
            SetQuestSlot(slot, questId, timed ? uint32(GameTime::GetGameTime().count() + data.Timer / IN_MILLISECONDS) : 0);
            if (data.Status == QUEST_STATUS_COMPLETE)
                SetQuestSlotState(slot, QUEST_STATE_COMPLETE);
            else if (data.Status == QUEST_STATUS_FAILED)
                SetQuestSlotState(slot, QUEST_STATE_FAIL);
            for (uint8 i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
                if (data.CreatureOrGOCount[i])
                    SetQuestSlotCounter(slot, i, data.CreatureOrGOCount[i]);
            if (data.PlayerCount)
                SetQuestSlotCounter(slot, QUEST_PVP_KILL_SLOT, data.PlayerCount);
        }

        if (!login)
            for (uint8 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
                if (data.ItemCount[i] && IsBoundToQuest(quest->RequiredItemId[i]))
                    noRoom.emplace_back(quest->RequiredItemId[i], data.ItemCount[i]);
    }

    // The quests know these items already, so they come back without counting again
    if (!noRoom.empty())
    {
        QuestStatusMap kept = m_QuestStatus;
        std::erase_if(noRoom, [this](std::pair<uint32, uint32> const& entry)
        {
            ItemPosCountVec dest;
            if (CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry.first, entry.second) != EQUIP_ERR_OK)
                return false;
            StoreNewItem(dest, entry.first, true);
            return true;
        });
        m_QuestStatus = std::move(kept);
        m_QuestStatusSave.clear();
        if (!noRoom.empty())
            SendItemRetrievalMail(noRoom);
    }

    coming.Status.clear();
    coming.Rewarded.clear();
}
