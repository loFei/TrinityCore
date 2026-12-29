-- Gilneas: Knee-Deep (24678) - Half-Burnt Torch repels tunnel vermin.
UPDATE `creature_template`
SET `ScriptName` = 'npc_gilneas_vermin'
WHERE `entry` IN (37889, 37891, 37892);
