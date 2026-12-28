-- Gilneas: To Greymane Manor (14465)
-- Fix duplicate gate at (-1817.84, 2333.37): door 196399 (guid 235520) and
-- button 196863 (guid 236492) share PhaseGroup 431 and spawn on top of each other.
-- Keep the clickable button and remove the blocking door spawn.
DELETE FROM `gameobject` WHERE `guid` = 235520 AND `id` = 196399;

-- Phase 184 is never granted; Greymane Manor door 196864 and Queen Mia (36606)
-- (both PhaseId 184) are invisible without it. Grant it from accepting
-- To Greymane Manor (14465) until The King's Observatory (14466) is rewarded.
DELETE FROM `spell_area` WHERE `spell` = 69077 AND `area` IN (4714, 4755);
INSERT INTO `spell_area`
(`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`)
VALUES
(69077, 4714, 14465, 14466, 0, 0, 2, 3, 74, 11),
(69077, 4755, 14465, 14466, 0, 0, 2, 3, 74, 11);

-- Keep Phase 183 after 14466 is rewarded so King Genn Greymane (36743)
-- stays visible for 14467 and 24438.
UPDATE `spell_area` SET `quest_end` = 24438
WHERE `spell` = 68483 AND `area` IN (4714, 4755) AND `quest_start` = 14386;
