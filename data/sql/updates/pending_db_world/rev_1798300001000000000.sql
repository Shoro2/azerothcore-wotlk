-- The raised version of a place: which zones, how strong, which items (WorldTierMgr)
DROP TABLE IF EXISTS `world_tier_zone`;
CREATE TABLE `world_tier_zone` (
    `MapId` INT UNSIGNED NOT NULL,
    `Difficulty` TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT 'world tier, or the spawn mode of an instance',
    `ZoneId` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 = the whole map',
    `LevelMin` TINYINT UNSIGNED NOT NULL COMMENT 'original level of the easiest creatures',
    `LevelMax` TINYINT UNSIGNED NOT NULL,
    `HealthStart` FLOAT NOT NULL DEFAULT 1,
    `HealthEnd` FLOAT NOT NULL DEFAULT 1,
    `DamageStart` FLOAT NOT NULL DEFAULT 1,
    `DamageEnd` FLOAT NOT NULL DEFAULT 1,
    `SpellStart` FLOAT NOT NULL DEFAULT 1,
    `SpellEnd` FLOAT NOT NULL DEFAULT 1,
    `Quests` TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT 'the quests of the zone have a progress of their own',
    `Comment` VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (`MapId`, `Difficulty`, `ZoneId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TABLE IF EXISTS `world_tier_area`;
CREATE TABLE `world_tier_area` (
    `MapId` INT UNSIGNED NOT NULL,
    `Difficulty` TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `AreaId` INT UNSIGNED NOT NULL,
    `Progress` FLOAT NOT NULL DEFAULT 0 COMMENT '0 = as easy as the start of the zone, 1 = as hard as its end; without a row the original level decides',
    `Comment` VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (`MapId`, `Difficulty`, `AreaId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TABLE IF EXISTS `world_tier_rank`;
CREATE TABLE `world_tier_rank` (
    `MapId` INT UNSIGNED NOT NULL COMMENT '65535 = every map',
    `Difficulty` TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `Rank` INT UNSIGNED NOT NULL COMMENT 'creature_template.rank',
    `Level` TINYINT UNSIGNED NOT NULL DEFAULT 80,
    `Health` FLOAT NOT NULL DEFAULT 1,
    `Damage` FLOAT NOT NULL DEFAULT 1,
    `Spell` FLOAT NOT NULL DEFAULT 1,
    `Currency` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'how much of the currency the corpse holds',
    `Immunities` INT NOT NULL DEFAULT 0 COMMENT 'creature_immunities.ID in place of its own',
    `SpellShare` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the most one hit of a raised spell takes, in percent of the health of its victim; 0 = no limit',
    PRIMARY KEY (`MapId`, `Difficulty`, `Rank`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TABLE IF EXISTS `world_tier_creature`;
CREATE TABLE `world_tier_creature` (
    `MapId` INT UNSIGNED NOT NULL COMMENT '65535 = every map',
    `Difficulty` TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `Entry` INT UNSIGNED NOT NULL,
    `Level` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 = as its rank',
    `Health` FLOAT NOT NULL DEFAULT 1 COMMENT 'on top of rank and zone',
    `Damage` FLOAT NOT NULL DEFAULT 1,
    `Spell` FLOAT NOT NULL DEFAULT 1,
    `Currency` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'how much of the currency the corpse holds',
    `Immunities` INT NOT NULL DEFAULT 0 COMMENT 'creature_immunities.ID in place of its own',
    `SpellShare` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the most one hit of a raised spell takes, in percent of the health of its victim; 0 = no limit',
    `Comment` VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (`MapId`, `Difficulty`, `Entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TABLE IF EXISTS `world_tier_item`;
CREATE TABLE `world_tier_item` (
    `MapId` INT UNSIGNED NOT NULL COMMENT '65535 = every map',
    `Difficulty` TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `Item` INT UNSIGNED NOT NULL,
    `Copy` INT UNSIGNED NOT NULL,
    `Count` FLOAT NOT NULL DEFAULT 1,
    PRIMARY KEY (`MapId`, `Difficulty`, `Item`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TABLE IF EXISTS `world_tier_spell`;
CREATE TABLE `world_tier_spell` (
    `MapId` INT UNSIGNED NOT NULL COMMENT '65535 = every map',
    `Difficulty` TINYINT UNSIGNED NOT NULL DEFAULT 1,
    `SpellId` INT UNSIGNED NOT NULL,
    `Entry` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 = every caster',
    `Mode` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '0 factor, 1 percent of the victim''s health, 2 untouched',
    `Value` FLOAT NOT NULL DEFAULT 1,
    `Comment` VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (`MapId`, `Difficulty`, `SpellId`, `Entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TABLE IF EXISTS `world_tier_quest`;
CREATE TABLE `world_tier_quest` (
    `Quest` INT UNSIGNED NOT NULL,
    `Include` TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '0 = not a quest of the tiers although its zone is raised',
    `Comment` VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (`Quest`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
