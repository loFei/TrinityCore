-- Gilneas: Losing Your Tail (24616) - Dark Scout ambush.
-- The Freezing Trap is an invisible trigger creature (entry 35374, guid 256204)
-- on the road north-east of Belysra, at quest POI (-2238, 1429). The trigger
-- spawn was in phase group 372 (phases 169-178) while the player at this quest
-- is in phase 186, and none of the ambush SmartAI/conditions/text existed.

-- Match the Stormglen quest phase (Belysra and the player are in phase 186).
UPDATE `creature`
SET `PhaseId` = 186, `PhaseGroup` = 0
WHERE `guid` = 256204 AND `id` = 35374;

UPDATE `creature_template`
SET `AIName` = 'SmartAI'
WHERE `entry` IN (35374, 37953);

-- Dark Scout should be a hostile level 9 mob (was faction 35, level 1).
UPDATE `creature_template`
SET `faction` = 118, `minlevel` = 9, `maxlevel` = 9
WHERE `entry` = 37953;

DELETE FROM `smart_scripts`
WHERE `source_type` = 0 AND `entryorguid` IN (-256204, 37953);
INSERT INTO `smart_scripts`
(`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
 `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
 `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`,
 `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`)
VALUES
(-256204, 0, 0, 0, 10, 0, 100, 0, 1, 25, 1000, 1000, 1, 134, 70794, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 'Losing Your Tail trap trigger - OOC LOS player on quest with no scout near - player casts Freezing Trap Effect'),
(37953, 0, 0, 1, 54, 0, 100, 0, 0, 0, 0, 0, 0, 59, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on summoned - set run'),
(37953, 0, 1, 2, 61, 0, 100, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on summoned - say ambush line'),
(37953, 0, 2, 3, 61, 0, 100, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on summoned - show talisman hint'),
(37953, 0, 3, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 18, 898, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on summoned - set non-attackable/immune flags'),
(37953, 0, 4, 0, 60, 0, 100, 1, 3500, 3500, 0, 0, 0, 11, 70796, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - 3.5s after summon - cast Aimed Shot on summoner'),
(37953, 0, 5, 6, 8, 0, 100, 1, 70797, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on spellhit Belysra''s Talisman - say line 0'),
(37953, 0, 6, 7, 61, 0, 100, 0, 0, 0, 0, 0, 0, 92, 0, 70796, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on spellhit Belysra''s Talisman - interrupt Aimed Shot'),
(37953, 0, 7, 8, 61, 0, 100, 0, 0, 0, 0, 0, 0, 19, 898, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on spellhit Belysra''s Talisman - remove unit flags'),
(37953, 0, 8, 9, 61, 0, 100, 0, 0, 0, 0, 0, 0, 28, 70794, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on spellhit Belysra''s Talisman - free summoner from Freezing Trap'),
(37953, 0, 9, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on spellhit Belysra''s Talisman - attack summoner'),
(37953, 0, 10, 0, 7, 0, 100, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 'Dark Scout - on evade - despawn');

DELETE FROM `conditions`
WHERE (`SourceTypeOrReferenceId` = 22 AND `SourceEntry` = -256204)
   OR (`SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 70797);
INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(22, 1, -256204, 0, 0, 9, 0, 24616, 0, 0, 0, 0, 0, '', 'Losing Your Tail trap - invoker has quest 24616 taken'),
(22, 1, -256204, 0, 0, 29, 0, 37953, 30, 0, 1, 0, 0, '', 'Losing Your Tail trap - no Dark Scout within 30 yd of the invoker'),
(13, 2, 70797, 0, 0, 31, 0, 3, 37953, 0, 0, 0, 0, '', 'Belysra''s Talisman effect 1 - targets Dark Scout');

DELETE FROM `creature_text` WHERE `CreatureID` = 37953 AND `GroupID` IN (1, 2);
INSERT INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundType`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
(37953, 1, 0, 'Such easy prey.  Sylvanas will be most pleased!', 12, 0, 100, 0, 0, 0, 0, 37672, 0, 'Dark Scout - ambush'),
(37953, 2, 0, 'Use Belrysa''s Talisman to escape before the Dark Scout shoots you!', 41, 0, 100, 0, 0, 0, 0, 37674, 0, 'Dark Scout - talisman hint');

DELETE FROM `creature_text_locale` WHERE `CreatureID` = 37953 AND `GroupID` IN (1, 2) AND `Locale` = 'zhCN';
INSERT INTO `creature_text_locale`
(`CreatureID`, `GroupID`, `ID`, `Locale`, `Text`)
VALUES
(37953, 1, 0, 'zhCN', '真是轻而易举的捕猎。希尔瓦娜斯一定会非常高兴的！'),
(37953, 2, 0, 'zhCN', '在黑暗斥候击中你之前，使用贝瑞莎的护身符！');
