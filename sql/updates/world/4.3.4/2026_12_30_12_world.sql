-- Gilneas -> Rut'theran Village: allow players who already rewarded 14434
-- to sail to Rut'theran and continue with The Howling Oak (28517).
UPDATE `creature_template`
SET `ScriptName` = 'npc_admiral_nightwind'
WHERE `entry` = 36616;
