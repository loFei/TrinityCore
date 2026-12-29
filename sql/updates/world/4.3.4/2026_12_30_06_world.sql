-- Gilneas: Slowing the Inevitable (24920) - phase 188 bat/catapult area.
DELETE FROM `spell_area` WHERE `spell` = 69486 AND `area` IN (4714, 4755, 4758);
INSERT INTO `spell_area`
(`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`)
VALUES
(69486, 4714, 24920, 14434, 0, 0, 2, 3, 106, 1),
(69486, 4755, 24920, 14434, 0, 0, 2, 3, 106, 1),
(69486, 4758, 24920, 14434, 0, 0, 2, 3, 106, 1);

-- Parked Captured Riding Bat: spellclick rides the bat directly and gives
-- Iron Bomb (1) / Fly Back (5).
UPDATE `creature_template`
SET `npcflag` = 16777216, `spell1` = 72246, `spell5` = 72849, `ScriptName` = 'npc_captured_bat'
WHERE `entry` = 38615;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 38615;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(38615, 43671, 1, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (72246, 72849);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(72246, 'spell_gilneas_iron_bomb'),
(72849, 'spell_gilneas_bat_fly_back');
