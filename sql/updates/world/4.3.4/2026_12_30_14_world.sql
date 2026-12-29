-- Gilneas: Breaking Waves of Change (26385) - make Vesprystus easy to reach
-- at Rut'theran Village and offer a direct flight to Lor'danel.
UPDATE `creature_template`
SET `ScriptName` = 'npc_vesprystus'
WHERE `entry` = 3838;

UPDATE `creature`
SET `position_x` = 8358.0, `position_y` = 988.0, `position_z` = 21.9
WHERE `guid` = 340084 AND `id` = 3838;
