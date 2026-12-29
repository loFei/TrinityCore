-- Gilneas/Darkshore: remove Generic Quest Invisibility 1 (49414) from
-- Lor'danel quest NPCs so Dentaria Silverglade and others are visible.
UPDATE `creature_template_addon`
SET `auras` = ''
WHERE `entry` IN (32971, 32972, 32973);
