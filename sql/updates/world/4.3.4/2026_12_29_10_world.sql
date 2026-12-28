-- Gilneas: Losing Your Tail (24616) - make the trap stun compatible with
-- Belysra's Talisman (70797).
-- Spell 70794 (Freezing Trap Effect) has mechanic FREEZE (13), but 70797
-- only allows casting while stunned (mechanic STUN, 12), so the server
-- rejected the talisman while the player was frozen and the Dark Scout
-- stayed behind its non-attackable flags.
-- Use 41358 (9 sec self stun, mechanic STUN) for the trap aura and cast
-- 70795 (Summon Dark Scout) directly from the trigger.

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = -256204;
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
 `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
 `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`,
 `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES
(-256204, 0, 0, 1, 10, 0, 100, 0, 1, 25, 1000, 1000, 1, 134, 41358, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Losing Your Tail trap trigger - OOC LOS player on quest with no scout near - stun player (mechanic STUN)'),
(-256204, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 134, 70795, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Losing Your Tail trap trigger - summon Dark Scout in front of player');

UPDATE `smart_scripts`
SET `action_param1` = 41358, `comment` = 'Dark Scout - on spellhit Belysra''s Talisman - free summoner from trap stun'
WHERE `source_type` = 0 AND `entryorguid` = 37953 AND `id` = 8 AND `action_type` = 28;
