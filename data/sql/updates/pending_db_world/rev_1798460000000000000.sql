-- A raised raid grows with its players: the size its health is made for (WorldTierMgr::ResizeRaid)
ALTER TABLE `world_tier_zone`
    ADD COLUMN `RaidSize` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'players the health of its creatures is made for, it grows with every one above that; 0 = always the same' AFTER `Quests`,
    ADD COLUMN `RaidGrowth` FLOAT NOT NULL DEFAULT 0.16 COMMENT 'share of that health each player above RaidSize adds: a bigger raid brings no more tanks, so its damage grows faster than its number' AFTER `RaidSize`;

-- mode 3: a blow that is split by all who stand together (WORLD_TIER_SPELL_SHARED)
ALTER TABLE `world_tier_spell`
    MODIFY COLUMN `Mode` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 factor, 1 percent of the victim''s health (a heal: of the healed one''s), 2 untouched, 3 percent of the health for a blow that is shared';
