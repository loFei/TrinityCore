-- Darkshore quest line fixes (13518 through 26408)
-- Main principle: restore missing spawns/relations and use minimal event
-- completion where the original C++ zone scripts are not present.

-- ---------------------------------------------------------------------------
-- Creature template scripts / visibility
-- ---------------------------------------------------------------------------
UPDATE `creature_template`
SET `ScriptName` = 'npc_darkshore_survivor'
WHERE `entry` IN (33093, 32911, 33095, 33094);

UPDATE `creature_template`
SET `npcflag` = 1, `ScriptName` = 'npc_darkshore_grimclaw'
WHERE `entry` = 33053;

UPDATE `creature_template`
SET `ScriptName` = 'npc_darkshore_spirit_corpse'
WHERE `entry` IN (33001, 33033, 33035, 33037);

UPDATE `creature_template`
SET `ScriptName` = 'npc_darkshore_surveillance'
WHERE `entry` IN (34406, 34326);

-- Grimclaw had Generic Quest Invisibility 1 + permanent feign death.
UPDATE `creature_template_addon`
SET `auras` = ''
WHERE `entry` = 33053;

-- ---------------------------------------------------------------------------
-- Creature spawns
-- ---------------------------------------------------------------------------
DELETE FROM `creature` WHERE `id` IN
(33093, 32911, 33095, 33094, 32959, 32960, 33131, 33132, 33133, 33166, 34398, 34331, 34485);

SET @guid := (SELECT COALESCE(MAX(`guid`), 0) + 1 FROM `creature`);
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseUseFlags`, `phaseMask`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
 `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`,
 `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `ScriptName`, `VerifiedBuild`)
VALUES
-- The Last Wave of Survivors (13518) rescued survivors on the coast
(@guid, 33093, 1, 148, 148, 1, 0, 1, 169, 0, -1, 0, 0, 7360.0, 110.0, 12.7, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
(@guid + 1, 32911, 1, 148, 148, 1, 0, 1, 169, 0, -1, 0, 0, 7404.0, 165.0, 2.6, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
(@guid + 2, 33095, 1, 148, 148, 1, 0, 1, 169, 0, -1, 0, 0, 7280.0, 232.0, -0.3, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
(@guid + 3, 33094, 1, 148, 148, 1, 0, 1, 169, 0, -1, 0, 0, 7442.0, 90.0, 1.1, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
-- Cerellean / Volcor in Lor'danel after being rescued
(@guid + 4, 32959, 1, 148, 4659, 1, 0, 1, 169, 0, -1, 0, 0, 7440.5, -327.5, 8.2, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
(@guid + 5, 32960, 1, 148, 4659, 1, 0, 1, 169, 0, -1, 0, 0, 7438.5, -332.5, 8.2, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
-- Great animal spirits for The Ritual Bond (13569)
(@guid + 6, 33131, 1, 148, 4675, 1, 0, 1, 169, 0, -1, 0, 0, 6545.5, 242.0, 7.7, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
(@guid + 7, 33132, 1, 148, 4675, 1, 0, 1, 169, 0, -1, 0, 0, 6540.0, 235.0, 7.7, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
(@guid + 8, 33133, 1, 148, 4675, 1, 0, 1, 169, 0, -1, 0, 0, 6546.0, 237.0, 7.7, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
-- Thessera and a Nightmare Guardian at the Eye of the Vortex
(@guid + 9, 33166, 1, 148, 4695, 1, 0, 1, 169, 0, -1, 0, 0, 5922.0, 196.0, 64.44, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
(@guid + 10, 34398, 1, 148, 4695, 1, 0, 1, 169, 0, -1, 0, 0, 5925.0, 190.0, 64.44, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
-- Yoth'al the Devourer (13891)
(@guid + 11, 34331, 1, 148, 148, 1, 0, 1, 169, 0, -1, 0, 0, 4809.5, 105.6, 36.0, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0),
-- Avatar of Soggoth (13897)
(@guid + 12, 34485, 1, 148, 449, 1, 0, 1, 169, 0, -1, 0, 0, 4578.0, 392.0, 19.2, 0.0, 300, 0, 0, 1, 0, 0, NULL, NULL, NULL, '', 0);

-- ---------------------------------------------------------------------------
-- Quest items / loot sources
-- ---------------------------------------------------------------------------
DELETE FROM `creature_loot_template`
WHERE `Entry` IN (33009, 33127, 33313)
  AND `Item` IN (44911, 44969, 45027, 45885);
INSERT INTO `creature_loot_template`
(`Entry`, `Item`, `Chance`, `QuestRequired`, `MinCount`, `MaxCount`) VALUES
(33009, 44911, 100, 1, 1, 1), -- 13527 Rotting Bear sample
(33127, 44969, 100, 1, 1, 1), -- 13566 Moonstalker Whisker
(33313, 45027, 100, 1, 1, 1), -- 13566 Mottled Doe Hair
(33009, 45885, 100, 1, 1, 1); -- 13566 Thistle Bear Fur

DELETE FROM `gameobject_loot_template`
WHERE `Entry` = 27237 AND `Item` IN (46354, 46355);
INSERT INTO `gameobject_loot_template`
(`Entry`, `Item`, `Chance`, `QuestRequired`, `MinCount`, `MaxCount`) VALUES
(27237, 46354, 100, 1, 1, 1), -- 13882 Seed of the Earth
(27237, 46355, 100, 1, 1, 1); -- 13882 Seed of the Sky

-- ---------------------------------------------------------------------------
-- Quest relations / gating
-- ---------------------------------------------------------------------------
UPDATE `quest_template_addon`
SET `PrevQuestID` = 13518
WHERE `ID` IN (13563, 13564, 13570);

DELETE FROM `creature_queststarter`
WHERE `quest` IN (13567, 13568, 13597);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(33048, 13567),
(33048, 13568),
(33048, 13597);

UPDATE `quest_template_addon`
SET `PrevQuestID` = 13569, `ExclusiveGroup` = 13567
WHERE `ID` IN (13567, 13568, 13597);

UPDATE `quest_template_addon`
SET `PrevQuestID` = 13569
WHERE `ID` = 13599;

-- Along for the Ride (13608)
DELETE FROM `creature_queststarter` WHERE `quest` = 13608;
DELETE FROM `creature_questender` WHERE `quest` = 13608;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (32971, 13608);
INSERT INTO `creature_questender` (`id`, `quest`) VALUES (32971, 13608);

-- The Darkscale Warlord (13899) / The Offering to Azshara (13900) /
-- The Battle for Darkshore (13897) / Ashes in Ashenvale (26408)
UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 34423, `RequiredNpcOrGoCount1` = 1
WHERE `ID` = 13899;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 34415, `RequiredNpcOrGoCount1` = 4,
    `RewardNextQuest` = 13897
WHERE `ID` = 13900;

UPDATE `quest_template`
SET `RewardNextQuest` = 26408
WHERE `ID` = 13897;

UPDATE `quest_template_addon`
SET `PrevQuestID` = 13900
WHERE `ID` = 13897;

UPDATE `quest_template_addon`
SET `PrevQuestID` = 13897
WHERE `ID` = 26408;

DELETE FROM `creature_questender` WHERE `quest` IN (13899, 13900);
DELETE FROM `creature_queststarter` WHERE `quest` IN (13900, 13897);
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(34402, 13899),
(33091, 13900);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(34402, 13900),
(33091, 13897);

-- ---------------------------------------------------------------------------
-- Minimal event completion / simplified requirements
-- ---------------------------------------------------------------------------
-- Remove COMPLETION_EVENT from quests without a remaining event script.
UPDATE `quest_template`
SET `Flags` = `Flags` & ~2
WHERE `ID` IN (13510, 13562, 13569, 13605, 13911);

UPDATE `quest_template`
SET `Flags` = 8
WHERE `ID` = 13608;

UPDATE `quest_template`
SET `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0
WHERE `ID` = 13565;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 0, `RequiredNpcOrGoCount1` = 0
WHERE `ID` = 13588;

UPDATE `quest_template`
SET `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0
WHERE `ID` = 13899; -- keep only the kill objective

-- 13885: credit objectives require the missing aerial vehicle script
UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 0, `RequiredNpcOrGoCount1` = 0,
    `RequiredNpcOrGo2` = 0, `RequiredNpcOrGoCount2` = 0,
    `RequiredNpcOrGo3` = 0, `RequiredNpcOrGoCount3` = 0
WHERE `ID` = 13885;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 0, `RequiredNpcOrGoCount1` = 0,
    `RequiredItemId2` = 0, `RequiredItemCount2` = 0
WHERE `ID` = 13925;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 0, `RequiredNpcOrGoCount1` = 0
WHERE `ID` = 13907;

UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 0, `RequiredNpcOrGoCount1` = 0,
    `RequiredItemId2` = 0, `RequiredItemCount2` = 0
WHERE `ID` = 13910;

UPDATE `quest_template`
SET `RequiredItemId1` = 0, `RequiredItemCount1` = 0,
    `RequiredItemId2` = 0, `RequiredItemCount2` = 0
WHERE `ID` = 13918;

-- Move the seven Twilight Riders from the sky to ground positions near the
-- Eye of the Vortex and shorten their respawn for The Eye of All Storms.
UPDATE `creature` SET `position_x` = 5738.10, `position_y` = 152.90, `position_z` = 25.61, `spawntimesecs` = 15 WHERE `guid` = 315960;
UPDATE `creature` SET `position_x` = 5748.96, `position_y` = 211.46, `position_z` = 25.15, `spawntimesecs` = 15 WHERE `guid` = 315961;
UPDATE `creature` SET `position_x` = 5789.41, `position_y` = 171.55, `position_z` = 32.67, `spawntimesecs` = 15 WHERE `guid` = 315962;
UPDATE `creature` SET `position_x` = 5815.18, `position_y` = 214.78, `position_z` = 27.65, `spawntimesecs` = 15 WHERE `guid` = 315963;
UPDATE `creature` SET `position_x` = 5818.77, `position_y` = 139.59, `position_z` = 26.69, `spawntimesecs` = 15 WHERE `guid` = 315964;
UPDATE `creature` SET `position_x` = 5738.10, `position_y` = 152.90, `position_z` = 25.61, `spawntimesecs` = 15 WHERE `guid` = 315965;
UPDATE `creature` SET `position_x` = 5789.41, `position_y` = 171.55, `position_z` = 32.67, `spawntimesecs` = 15 WHERE `guid` = 315966;
