-- Emberstone Mine (quest 24575 Liberation Day)
-- Handle Ball and Chain use via client CMSG_GAMEOBJ_REPORT_USE:
-- consume Slaver's Key and invoke the goober (quest credit + 70354).
UPDATE `gameobject_template`
SET `ScriptName` = 'go_gilneas_ball_and_chain'
WHERE `entry` = 201775;

-- Remove duplicate Ball and Chain spawns of the same template/pos/phase.
DELETE FROM `gameobject_addon` WHERE `guid` IN (236676, 236677, 236678, 236679, 236683);
DELETE FROM `gameobject` WHERE `guid` IN (236676, 236677, 236678, 236679, 236683);
