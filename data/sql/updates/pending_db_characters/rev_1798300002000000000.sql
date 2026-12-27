-- Quest progress of the world tiers above the normal one (PlayerWorldTier.cpp)
-- Only adds: applied a second time it must not take anybody's progress away
CREATE TABLE IF NOT EXISTS `character_queststatus_tier` (
    `guid` INT UNSIGNED NOT NULL,
    `tier` TINYINT UNSIGNED NOT NULL,
    `quest` INT UNSIGNED NOT NULL,
    `status` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `explored` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `timer` INT UNSIGNED NOT NULL DEFAULT 0,
    `mobcount1` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `mobcount2` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `mobcount3` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `mobcount4` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `itemcount1` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `itemcount2` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `itemcount3` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `itemcount4` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `itemcount5` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `itemcount6` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `playercount` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`guid`, `tier`, `quest`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `character_queststatus_rewarded_tier` (
    `guid` INT UNSIGNED NOT NULL,
    `tier` TINYINT UNSIGNED NOT NULL,
    `quest` INT UNSIGNED NOT NULL,
    PRIMARY KEY (`guid`, `tier`, `quest`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
