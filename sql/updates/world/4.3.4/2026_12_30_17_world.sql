-- Darkshore follow-ups: enable Mottled Doe loot and point 13518 POIs at
-- the restored survivor spawns.
UPDATE `creature_template`
SET `lootid` = 33313
WHERE `entry` = 33313;

-- Keep the simplified solo finale achievable.
UPDATE `creature_template`
SET `HealthModifier` = 2
WHERE `entry` = 34485;

UPDATE `quest_poi_points`
SET `X` = 7360, `Y` = 110
WHERE `QuestID` = 13518 AND `Idx1` = 0 AND `Idx2` = 0;

UPDATE `quest_poi_points`
SET `X` = 7404, `Y` = 165
WHERE `QuestID` = 13518 AND `Idx1` = 1 AND `Idx2` = 0;

UPDATE `quest_poi_points`
SET `X` = 7280, `Y` = 232
WHERE `QuestID` = 13518 AND `Idx1` = 2 AND `Idx2` = 0;

UPDATE `quest_poi_points`
SET `X` = 7442, `Y` = 90
WHERE `QuestID` = 13518 AND `Idx1` = 3 AND `Idx2` = 0;

UPDATE `creature`
SET `position_x` = 5917.0, `position_y` = 191.0, `position_z` = 64.44
WHERE `id` = 34398 AND `map` = 1;
