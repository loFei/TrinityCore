-- Gilneas: Preparations (24628) - Moonleaf (201914) loot 27783 -> item 50017.
-- The row had LootMode = 0, so LootTemplate::Process filtered it out for the
-- default loot mode (1) and gathering the node yielded no Moonleaf.
UPDATE `gameobject_loot_template`
SET `LootMode` = 1
WHERE `Entry` = 27783 AND `Item` = 50017 AND `LootMode` = 0;
