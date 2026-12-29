-- Gilneas: The Battle for Gilneas City (24904)
-- Phase 187 (city battle) is granted while 24904 is active and stays until
-- 24903 is accepted (covering turn-in and The Hunt For Sylvanas 24902).
DELETE FROM `spell_area` WHERE `spell` = 69485 AND `area` IN (4714, 4755);
INSERT INTO `spell_area`
(`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`)
VALUES
(69485, 4714, 24904, 24903, 0, 0, 2, 3, 106, 1),
(69485, 4755, 24904, 24903, 0, 0, 2, 3, 106, 1);

-- Phase 190 (Greymane Court) for Vengeance or Survival (24903) and
-- Slowing the Inevitable (24920).
DELETE FROM `spell_area` WHERE `spell` = 70696 AND `area` = 4758;
INSERT INTO `spell_area`
(`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`)
VALUES
(70696, 4758, 24903, 24678, 0, 0, 2, 3, 106, 1);

-- Event scripts.
UPDATE `creature_template` SET `ScriptName` = 'npc_lorna_questgiver' WHERE `entry` = 37783;
UPDATE `creature_template` SET `ScriptName` = 'npc_krennan_battle', `npcflag` = 1 WHERE `entry` = 38553;
UPDATE `creature_template` SET `ScriptName` = 'npc_prince_liam_battle' WHERE `entry` = 38218;
UPDATE `creature_template` SET `ScriptName` = 'npc_gilnean_militia' WHERE `entry` = 38221;
UPDATE `creature_template` SET `ScriptName` = 'npc_lorna_battle' WHERE `entry` = 38426;
UPDATE `creature_template` SET `ScriptName` = 'npc_sylvanas_battle' WHERE `entry` = 38469;
UPDATE `creature_template` SET `ScriptName` = 'npc_liam_dying' WHERE `entry` = 38474;
UPDATE `creature_template` SET `ScriptName` = 'npc_soultethered_banshee' WHERE `entry` = 38473;
UPDATE `creature_template` SET `ScriptName` = 'npc_damaged_catapult' WHERE `entry` = 38377;

-- Krennan's gossip text.
REPLACE INTO `npc_text` (`ID`, `text0_0`, `text0_1`) VALUES
(900001, 'The time to take back Gilneas City is at hand.$B$BLet us take back our city!', 'The time to take back Gilneas City is at hand.$B$BLet us take back our city!');
REPLACE INTO `npc_text_locale` (`ID`, `Locale`, `Text0_0`, `Text0_1`) VALUES
(900001, 'zhCN', '是时候夺回吉尔尼斯城了。$B$B让我们夺回我们的城市！', '是时候夺回吉尔尼斯城了。$B$B让我们夺回我们的城市！');

-- Liam's last words at Greymane Square.
DELETE FROM `creature_text` WHERE `CreatureID` = 38474 AND `GroupID` IN (1, 2);
INSERT INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundType`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
(38474, 1, 0, 'We did it, father...', 14, 0, 100, 0, 0, 0, 0, 0, 0, 'Prince Liam Greymane - last words'),
(38474, 2, 0, 'We took back our city... we took back...', 14, 0, 100, 0, 0, 0, 0, 0, 0, 'Prince Liam Greymane - last words');
DELETE FROM `creature_text_locale` WHERE `CreatureID` = 38474 AND `GroupID` IN (1, 2) AND `Locale` = 'zhCN';
INSERT INTO `creature_text_locale` (`CreatureID`, `GroupID`, `ID`, `Locale`, `Text`) VALUES
(38474, 1, 0, 'zhCN', '我们做到了，父亲……'),
(38474, 2, 0, 'zhCN', '我们夺回了我们的城市……我们夺回了……');
