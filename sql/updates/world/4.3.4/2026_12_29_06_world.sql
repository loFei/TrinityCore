-- Gilneas: remove duplicate TDB creature spawns.
-- 37045 Rygna (quest 24501 "Queen-Sized Troubles"):
--   guid 256318 duplicates guid 256209 at the exact same position/orientation/phase.
-- 36813 Vilebrood Skitterer (quest 24484 "Something's Amiss"):
--   guids 256314,256315,256316,256317,256320,256321,256322 are near-duplicates
--   (0.6-3.6 yards) of existing spawns in 256178-256208; keep the 18 original spawns.
-- Note: 256319 (38029 Tobias Mistmantle) is a legitimate unique spawn and is kept.

DELETE FROM `creature_addon`
WHERE `guid` IN (256314, 256315, 256316, 256317, 256318, 256320, 256321, 256322);

DELETE FROM `creature`
WHERE `guid` IN (256314, 256315, 256316, 256317, 256318, 256320, 256321, 256322);
