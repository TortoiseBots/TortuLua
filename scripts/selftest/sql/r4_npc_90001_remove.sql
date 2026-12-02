-- Test servers only. World database only. Never apply this to a live world.
--
-- Row R4 teardown: removes creature_template 90001 and its model and difficulty rows, plus any spawn
-- that `.npc add 90001` saved for it. Only rows this fixture owns are touched: the template must be
-- named 'Selftest Gossip Dummy' with ScriptName 'forever_lua'.
-- If the template is already gone, the joins match nothing and the script is a no-op.

START TRANSACTION;

DELETE c FROM `creature` c
    JOIN `creature_template` t ON t.`entry` = c.`id`
    WHERE c.`id` = 90001
      AND t.`name` = 'Selftest Gossip Dummy'
      AND t.`ScriptName` = 'forever_lua';

DELETE m FROM `creature_template_model` m
    JOIN `creature_template` t ON t.`entry` = m.`CreatureID`
    WHERE m.`CreatureID` = 90001
      AND t.`name` = 'Selftest Gossip Dummy'
      AND t.`ScriptName` = 'forever_lua';

DELETE d FROM `creature_template_difficulty` d
    JOIN `creature_template` t ON t.`entry` = d.`Entry`
    WHERE d.`Entry` = 90001
      AND t.`name` = 'Selftest Gossip Dummy'
      AND t.`ScriptName` = 'forever_lua';

DELETE FROM `creature_template`
    WHERE `entry` = 90001
      AND `name` = 'Selftest Gossip Dummy'
      AND `ScriptName` = 'forever_lua';

COMMIT;

SELECT (SELECT COUNT(*) FROM `creature_template` WHERE `entry` = 90001) AS templates,
       (SELECT COUNT(*) FROM `creature_template_model` WHERE `CreatureID` = 90001) AS models,
       (SELECT COUNT(*) FROM `creature_template_difficulty` WHERE `Entry` = 90001) AS difficulties,
       (SELECT COUNT(*) FROM `creature` WHERE `id` = 90001) AS spawns;
