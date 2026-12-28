-- Gilneas: Exodus (24438)
-- The quest carriage was never implemented on this core: the visible carriages
-- are terrain doodads. Spawn an interactive Stagecoach Carriage that boards the
-- player via spellclick, rides the retail route to the crash site and completes
-- the quest there.

-- Carriage template: spellclickable SmartAI vehicle.
UPDATE `creature_template`
SET `npcflag` = 16777216, `AIName` = 'SmartAI', `VehicleId` = 959, `ScriptName` = ''
WHERE `entry` = 44928;

-- Spellclick: Ride Vehicle (46598). The old 72767 row only summoned a stray harness.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 44928;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(44928, 46598, 1, 0);

-- Carriage spawn at the stable in front of Greymane Manor; phase 183 is active
-- from Leader of the Pack until Exodus (24438) is rewarded.
DELETE FROM `creature_addon` WHERE `guid` = 219213;
DELETE FROM `creature` WHERE `guid` = 219213;
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseUseFlags`, `phaseMask`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
 `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`,
 `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `ScriptName`, `VerifiedBuild`)
VALUES
(219213, 44928, 654, 4714, 4817, 1, 0, 1, 183, 0, -1,
 0, 0, -1669.974, 2532.950, 97.848, 4.367, 300, 0, 0,
 0, 0, 0, NULL, NULL, NULL, '', 26365);

-- Quest objective: Carriage boarded (creature 44928).
UPDATE `quest_template`
SET `RequiredNpcOrGo1` = 44928, `RequiredNpcOrGoCount1` = 1, `ObjectiveText1` = 'Carriage boarded'
WHERE `ID` = 24438;

UPDATE `quest_template_locale`
SET `ObjectiveText1` = '登上马车'
WHERE `ID` = 24438 AND `locale` = 'zhCN';

-- Phase 186 (crash site / Prince Liam) is granted after The King's Observatory
-- (14466) until The Battle for Gilneas City (24904) so Liam is visible at turn-in.
DELETE FROM `spell_area` WHERE `spell` = 69484 AND `area` IN (4714, 4755);
INSERT INTO `spell_area`
(`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`)
VALUES
(69484, 4714, 14466, 24904, 0, 0, 2, 3, 74, 11),
(69484, 4755, 14466, 24904, 0, 0, 2, 3, 74, 11);

-- Route from the Greymane Manor stable to the Stagecoach Crash Site.
DELETE FROM `waypoint_data` WHERE `id` = 2443801;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`) VALUES
(2443801, 1, -1681.45, 2508.27, 97.84),
(2443801, 2, -1695.46, 2486.82, 92.64),
(2443801, 3, -1704.99, 2468.26, 84.84),
(2443801, 4, -1698.38, 2447.65, 80.77),
(2443801, 5, -1698.42, 2432.73, 76.52),
(2443801, 6, -1725.88, 2390.50, 60.80),
(2443801, 7, -1735.64, 2362.27, 63.15),
(2443801, 8, -1745.18, 2343.69, 67.34),
(2443801, 9, -1746.53, 2329.92, 69.60),
(2443801, 10, -1757.21, 2300.38, 75.77),
(2443801, 11, -1776.38, 2271.80, 82.11),
(2443801, 12, -1799.38, 2251.48, 87.64),
(2443801, 13, -1826.19, 2238.05, 89.31),
(2443801, 14, -1868.50, 2174.60, 89.31),
(2443801, 15, -1872.45, 2135.71, 89.31),
(2443801, 16, -1872.96, 2075.18, 89.31),
(2443801, 17, -1881.14, 2046.58, 89.31),
(2443801, 18, -1885.72, 2019.56, 89.31),
(2443801, 19, -1876.85, 1970.16, 89.17),
(2443801, 20, -1878.35, 1921.33, 89.13),
(2443801, 21, -1890.52, 1904.26, 89.15),
(2443801, 22, -1990.23, 1901.42, 89.28),
(2443801, 23, -2036.81, 1914.56, 83.23),
(2443801, 24, -2061.07, 1905.41, 73.95),
(2443801, 25, -2093.23, 1881.99, 53.77),
(2443801, 26, -2103.06, 1870.42, 46.52),
(2443801, 27, -2122.61, 1831.95, 29.18),
(2443801, 28, -2146.32, 1814.97, 19.03),
(2443801, 29, -2186.33, 1808.11, 12.11),
(2443801, 30, -2217.77, 1809.60, 11.78);

-- SmartAI: on board credit the quest objective and ride to the crash site;
-- when the path ends despawn the carriage (ejects the player at Liam).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 44928 AND `source_type` = 0;
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
 `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
 `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`,
 `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES
(44928, 0, 0, 0, 27, 0, 100, 0, 0, 0, 0, 0, 0, 33, 44928, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Exodus carriage - on passenger boarded - credit Carriage boarded'),
(44928, 0, 1, 0, 27, 0, 100, 0, 0, 0, 0, 0, 0, 53, 1, 2443801, 0, 24438, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Exodus carriage - on passenger boarded - start ride path and complete quest 24438'),
(44928, 0, 2, 0, 58, 0, 100, 0, 0, 0, 0, 0, 0, 41, 1500, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Exodus carriage - on waypoint path ended - despawn and eject player');
