-- Emberstone Mine (quest 24575 Liberation Day)
-- Ball and Chain is consumed on use, freeing only its paired Enslaved Villager.
UPDATE `gameobject_template`
SET `data5` = 1
WHERE `entry` = 201775;
