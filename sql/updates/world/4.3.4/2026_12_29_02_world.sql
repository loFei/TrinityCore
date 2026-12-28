-- Gilneas: Greymane Manor upper gate (guid 236493, entry 196864)
-- Same as entry 196863: BUTTON (type 1) animates open but keeps its collision.
-- Treat it as a DOOR (type 0); Data2 stays 5000 (5s auto-close).
UPDATE `gameobject_template` SET `type` = 0 WHERE `entry` = 196864;
