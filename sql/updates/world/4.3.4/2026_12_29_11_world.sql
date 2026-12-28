-- Gilneas: Losing Your Tail (24616) - restore the original Freezing Trap flow.
-- 70797 (Belysra's Talisman) requires caster aura 70794 (SpellAuraRestrictions 504),
-- so the 41358 replacement from 2026_12_29_10 broke the cast with CASTER_AURASTATE.
-- Restore 70794 on the trigger and remove 70794 when the talisman hits the scout.
-- Core fix: SpellInfo.cpp allows 70797 to be cast while under MECHANIC_FREEZE.

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = -256204;
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
 `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
 `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`,
 `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES
(-256204, 0, 0, 0, 10, 0, 100, 0, 1, 25, 1000, 1000, 1, 134, 70794, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Losing Your Tail trap trigger - OOC LOS player on quest with no scout near - player casts Freezing Trap Effect');

UPDATE `smart_scripts`
SET `action_param1` = 70794, `comment` = 'Dark Scout - on spellhit Belysra''s Talisman - free summoner from Freezing Trap'
WHERE `source_type` = 0 AND `entryorguid` = 37953 AND `id` = 8 AND `action_type` = 28;
