-- A raised raid grows with its players: the size its health is made for (WorldTierMgr::ResizeRaid)
ALTER TABLE `world_tier_zone`
    ADD COLUMN `RaidSize` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'players the health of its creatures is made for, it grows with every one above that; 0 = always the same' AFTER `Quests`;
