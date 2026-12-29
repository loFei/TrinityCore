-- Emberstone Village (quest 24676 Push Them Out): remove duplicate spawns
-- 256607: duplicate Forsaken Infantry (37692) of 256541
-- 256610: duplicate Executor Cornell (37686) of 256544
DELETE FROM `creature_addon` WHERE `guid` IN (256607, 256610);
DELETE FROM `creature` WHERE `guid` IN (256607, 256610);

-- Emberstone Mine (quest 24575 Liberation Day): remove duplicate creature spawns
-- 256593/256594/256595/256596/256605: duplicate Enslaved Villager (37694)
-- 256603/256606: duplicate Forsaken Slavedriver (37701)
DELETE FROM `creature_addon` WHERE `guid` IN (256593, 256594, 256595, 256596, 256603, 256605, 256606);
DELETE FROM `creature` WHERE `guid` IN (256593, 256594, 256595, 256596, 256603, 256605, 256606);
