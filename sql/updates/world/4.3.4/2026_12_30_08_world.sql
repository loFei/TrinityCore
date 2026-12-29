-- Gilneas: Keel Harbor (24680+) - phase 189.
-- Stay active from Knee-Deep completion until leaving for Rut'theran Village (14434).
DELETE FROM `spell_area` WHERE `spell` = 70695 AND `area` = 4714;
INSERT INTO `spell_area`
(`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`)
VALUES
(70695, 4714, 24678, 14434, 0, 0, 2, 3, 106, 1);
