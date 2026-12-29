-- Gilneas: They Have Allies, But So Do We (24681) - usable Glaive Thrower.
UPDATE `creature_template`
SET `npcflag` = 1, `ScriptName` = 'npc_gilneas_glaive_launcher'
WHERE `entry` = 38150;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 38150;

UPDATE `creature_template`
SET `VehicleId` = 447, `faction` = 80, `ScriptName` = 'npc_gilneas_glaive_vehicle'
WHERE `entry` = 37927;

-- Launchers are needed during 24681 (phase 189), not the tunnel phase 188.
UPDATE `creature` SET `PhaseId` = 189 WHERE `map` = 654 AND `id` = 38150;

-- Only 3 Wolfmaw Outriders exist while the quest requires 8 kills.
UPDATE `creature` SET `spawntimesecs` = 15 WHERE `map` = 654 AND `id` = 37938 AND `PhaseId` = 189;

-- Gilneas: Endgame (26706) - usable Hippogryph.
UPDATE `creature_template`
SET `npcflag` = 1, `ScriptName` = 'npc_gilneas_hippogryph_endgame'
WHERE `entry` = 43747;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 43747;

UPDATE `creature_template`
SET `VehicleId` = 641, `ScriptName` = 'npc_gilneas_hippogryph_flight'
WHERE `entry` = 43751;
