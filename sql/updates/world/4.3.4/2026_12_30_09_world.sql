-- Gilneas: Keel Harbor phase 189 must stay active after Knee-Deep (24678).
-- Do not drop the phase when Rut'theran Village (14434) is completed early.
DELETE FROM `spell_area` WHERE `spell` = 70695 AND `area` = 4714;
INSERT INTO `spell_area`
(`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`)
VALUES
(70695, 4714, 24678, 0, 0, 0, 2, 3, 106, 11);

-- Restore the Gilneas finale chain: 24681 -> 26706 (Endgame) -> 14434 (Rut'theran Village).
UPDATE `quest_template` SET `RewardNextQuest` = 26706 WHERE `ID` = 24681;
UPDATE `quest_template_addon` SET `PrevQuestID` = 24681 WHERE `ID` = 26706;
UPDATE `quest_template` SET `RewardNextQuest` = 14434 WHERE `ID` = 26706;
UPDATE `quest_template_addon` SET `PrevQuestID` = 26706 WHERE `ID` = 14434;
