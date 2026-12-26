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

#ifndef ACORE_WORLD_TIER_H
#define ACORE_WORLD_TIER_H

#include "Define.h"

// The open world can exist twice: the normal one and a heroic copy. A copy is
// a Map of its own with the same map id, so creatures, players, ships, ore
// and respawn times of the two never meet. Every character belongs to one
// tier (Player::GetWorldTier); MapMgr::CreateMap turns that into a map.
enum WorldTier : uint8
{
    WORLD_TIER_NORMAL = 0,
    WORLD_TIER_HEROIC = 1,
    MAX_WORLD_TIER    = 2
};

// A copy carries the instance id base + tier. The ids of dungeons count up
// from 1 and never get here, so respawn times and corpses of a copy can be
// stored in the same tables.
constexpr uint32 WORLD_TIER_INSTANCE_ID_BASE = 0x70000000;

// The ships of a copy use the guid of their `transports` row plus this, times
// the tier.
constexpr uint32 WORLD_TIER_TRANSPORT_GUID_OFFSET = 0x100000;

#endif
