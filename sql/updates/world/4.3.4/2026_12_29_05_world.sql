-- Gilneas: Exodus (24438) - give the stagecoach its two horses.
-- Harness 43336 (model 33314) becomes the moving root vehicle:
--   seat 0/1 = Stagecoach Horse (43338)
--   seat 2   = Stagecoach Carriage (44928)
-- The carriage is auto-attached by vehicle_template_accessory and stays
-- spellclickable; boarding it signals the harness to start the route.

UPDATE `creature_template`
SET `VehicleId` = 958, `AIName` = 'SmartAI', `ScriptName` = ''
WHERE `entry` = 43336;

-- Harness needs spellclick data so vehicle_template_accessory can install
-- its accessories (the accessory casts 46598 on the harness).
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (43336, 44928);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(43336, 46598, 1, 0),
(44928, 46598, 1, 0);

DELETE FROM `vehicle_template_accessory` WHERE `entry` = 43336;
INSERT INTO `vehicle_template_accessory`
(`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(43336, 43338, 0, 1, 'Stagecoach Harness - Horse', 8, 0),
(43336, 43338, 1, 1, 'Stagecoach Harness - Horse', 8, 0),
(43336, 44928, 2, 1, 'Stagecoach Harness - Carriage', 8, 0);

-- Replace the lone static carriage spawn with the harness rig at the same spot;
-- phase 183 is inherited by the auto-installed horses and carriage.
UPDATE `creature`
SET `id` = 43336, `modelid` = 0, `equipment_id` = 0
WHERE `guid` = 219213;

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (43336, 44928);
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
 `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
 `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`,
 `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES
(44928, 0, 0, 0, 27, 0, 100, 0, 0, 0, 0, 0, 0, 33, 44928, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Exodus carriage - on passenger boarded - credit Carriage boarded'),
(44928, 0, 1, 0, 27, 0, 100, 0, 0, 0, 0, 0, 0, 45, 1, 1, 0, 0, 0, 0, 19, 43336, 50, 0, 0, 0, 0, 0, 'Exodus carriage - on passenger boarded - signal harness to drive'),
(43336, 0, 0, 0, 38, 0, 100, 0, 1, 1, 0, 0, 0, 53, 1, 2443801, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Exodus harness - on carriage signal - start ride path'),
(43336, 0, 1, 0, 58, 0, 100, 0, 0, 0, 0, 0, 0, 41, 1500, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Exodus harness - on waypoint path ended - despawn and eject player');
