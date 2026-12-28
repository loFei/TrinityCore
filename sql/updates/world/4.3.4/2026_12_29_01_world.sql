-- Gilneas: Greymane Manor gate (guid 236492, entry 196863)
-- The clickable spawn is a BUTTON (type 1), which animates open but leaves its
-- gate collision active. Treat it as a DOOR (type 0) so opening toggles collision.
-- Data2 stays 5000 (5s auto-close).
UPDATE `gameobject_template` SET `type` = 0 WHERE `entry` = 196863;
