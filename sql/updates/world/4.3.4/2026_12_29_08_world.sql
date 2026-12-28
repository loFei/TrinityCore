-- Gilneas: Take Back What's Ours (24646)
-- Horn of Tal'doren (item 50134 -> spell 71061) fires SEND_EVENT 23338, but
-- event_scripts had no handler, so blowing the horn did nothing.
-- Summon Tobias Mistmantle + ten Tal'doren Trackers near the Veteran Dark
-- Rangers at Wood's End Cabin; they charge the rangers, who are kept alive
-- by the sparring floors below.

-- The horn now summons Tobias himself, so remove the idle static copy to
-- avoid two overlapping Tobias NPCs.
DELETE FROM `creature_addon` WHERE `guid` = 256319;
DELETE FROM `creature` WHERE `guid` = 256319;

DELETE FROM `event_scripts` WHERE `id` = 23338;
INSERT INTO `event_scripts` (`id`, `delay`, `command`, `datalong`, `datalong2`, `dataint`, `x`, `y`, `z`, `o`) VALUES
(23338, 0, 10, 38029, 60000, 0, -2146.12, 1583.35, -48.8068, 1.23918),
(23338, 0, 10, 38027, 60000, 0, -2156.52, 1646.69, -39.1230, 5.42801),
(23338, 0, 10, 38027, 60000, 0, -2146.25, 1637.87, -41.3980, 5.09906),
(23338, 0, 10, 38027, 60000, 0, -2144.57, 1632.94, -42.3479, -0.855269),
(23338, 0, 10, 38027, 60000, 0, -2154.19, 1625.67, -42.7173, 5.82915),
(23338, 0, 10, 38027, 60000, 0, -2160.45, 1627.84, -41.7394, 5.96946),
(23338, 0, 10, 38027, 60000, 0, -2143.11, 1622.21, -43.3479, -0.31676),
(23338, 0, 10, 38027, 60000, 0, -2150.10, 1619.99, -43.0979, 0.0833293),
(23338, 0, 10, 38027, 60000, 0, -2128.05, 1609.34, -43.4712, 0.910575),
(23338, 0, 10, 38027, 60000, 0, -2126.95, 1574.36, -50.4436, 1.25707),
(23338, 0, 10, 38027, 60000, 0, -2078.16, 1587.95, -45.4607, 2.51294);

UPDATE `creature_template`
SET `AIName` = 'SmartAI'
WHERE `entry` IN (38027, 38029);

DELETE FROM `smart_scripts`
WHERE `source_type` = 0 AND `entryorguid` IN (38027, 38029);
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
 `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
 `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`,
 `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES
(38027, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 38022, 100, 0, 0, 0, 0, 0, 'Tal''doren Tracker - on summoned - attack nearest Veteran Dark Ranger'),
(38029, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 19, 38022, 100, 0, 0, 0, 0, 0, 'Tobias Mistmantle - on summoned - attack nearest Veteran Dark Ranger');

-- Keep the horn fight going without either side wiping: rangers stop at 5%,
-- trackers at 15%, Tobias at 100% (untouchable by NPCs).
DELETE FROM `creature_sparring_template` WHERE `CreatureID` IN (38022, 38027, 38029);
INSERT INTO `creature_sparring_template` (`CreatureID`, `HealthLimitPct`) VALUES
(38022, 5),
(38027, 15),
(38029, 100);
