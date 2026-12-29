-- Gilneas: The Howling Oak (28517) - Genn Greymane (48736) spawn in Darnassus.
SET @guid = (SELECT COALESCE(MAX(`guid`), 0) + 1 FROM `creature`);
INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseUseFlags`, `phaseMask`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`,
 `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`,
 `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `ScriptName`, `VerifiedBuild`)
SELECT
@guid, 48736, 1, 1657, 5687, 1, 0, 1, 169, 0, -1,
0, 0, 10316.0, 2447.0, 1330.1, 3.54302, 300, 0, 0,
1, 0, 0, NULL, NULL, NULL, '', 0
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `id` = 48736 AND `map` = 1 AND `PhaseId` = 169);
