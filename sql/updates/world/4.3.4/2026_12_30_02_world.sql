-- Quest 24575 Liberation Day: Slaver's Key is a quest item and must only drop
-- while the player has the quest and still needs keys (not after completion).
UPDATE `creature_loot_template`
SET `QuestRequired` = 1
WHERE `Item` = 49881;
