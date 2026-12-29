-- Graveyard links of the old Forgotten Land maps. AzerothCore's 2026_12_29_00.sql rebuilds the links of zones 209, 491,
-- 722, 2017 and 2037 for the stock dungeons; the maps 727, 741, 743, 744, 747 and 750 use the same zone ids.
DELETE FROM `graveyard_zone` WHERE `ID` IN (1805, 1806, 1812, 1817, 1831, 1943, 1945, 1946, 1949, 1952) AND `GhostZone` IN (209, 491, 722, 2017, 2037);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Faction`, `Comment`) VALUES
(1943, 209, 0, 'FL W18 synth: 741 Azealia Under - zone 209 Azealia Underground'),
(1805, 491, 0, 'FL W18 port (old server link)'),
(1806, 491, 0, 'FL W18 port (old server link)'),
(1812, 491, 0, 'FL W18 port (old server link)'),
(1945, 491, 0, 'FL W18 synth: 743 Hoto - zone 491 Heart of the Ocean'),
(1817, 722, 0, 'FL W18 port (old server link)'),
(1946, 722, 0, 'FL W18 synth: 744 Genetic - zone 722 The Genetic Archive'),
(1831, 2017, 0, 'FL W18 port (old server link)'),
(1949, 2017, 0, 'FL W18 synth: 747 Akleia - zone 2017 Akleia The Copper Mine'),
(1952, 2037, 0, 'FL W18 synth: 750 QuelThalas - zone 2037 Quel\'thalas (terrain-painted)');
