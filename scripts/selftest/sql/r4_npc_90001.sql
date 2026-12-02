-- Test servers only. World database only. Never apply this to a live world.
--
-- Row R4 setup: creates creature_template 90001, a gossip dummy for scripts/selftest/r4_gossip.lua.
-- It is a copy of a harmless humanoid (entry 823) with the gossip flag, no AI name and ScriptName
-- 'forever_lua'. The model and difficulty rows come from the same source creature, so the pinned core
-- can spawn it (a template with no model is refused at load).
--
-- Idempotent and non-destructive: only rows this fixture owns (entry 90001 named
-- 'Selftest Gossip Dummy' with ScriptName 'forever_lua') are replaced, and only when the source
-- creature and at least one of its model rows exist (a template without a model cannot spawn). If
-- either is missing, nothing is changed. An entry 90001 that belongs to something else is left
-- alone; the final SELECT then shows that row and you should use another entry or remove the
-- conflicting row yourself.
--
-- Apply with the world database selected, then spawn it in game with `.npc add 90001`.
-- Remove it with r4_npc_90001_remove.sql.
-- If entry 823 is missing on your data set, replace 823 in the three copies below with any harmless
-- humanoid entry. The final SELECT must show one template row and at least one model row.

DROP TEMPORARY TABLE IF EXISTS `r4_npc_90001`;
CREATE TEMPORARY TABLE `r4_npc_90001` AS
    SELECT * FROM `creature_template` WHERE `entry` = 823;

UPDATE `r4_npc_90001` SET
    `entry` = 90001,
    `name` = 'Selftest Gossip Dummy',
    `subname` = 'TortuLua selftest',
    `faction` = 35,
    `npcflag` = 1,
    `AIName` = '',
    `ScriptName` = 'forever_lua';

DROP TEMPORARY TABLE IF EXISTS `r4_npc_90001_model`;
CREATE TEMPORARY TABLE `r4_npc_90001_model` AS
    SELECT * FROM `creature_template_model` WHERE `CreatureID` = 823;

UPDATE `r4_npc_90001_model` SET `CreatureID` = 90001;

DROP TEMPORARY TABLE IF EXISTS `r4_npc_90001_difficulty`;
CREATE TEMPORARY TABLE `r4_npc_90001_difficulty` AS
    SELECT * FROM `creature_template_difficulty` WHERE `Entry` = 823;

UPDATE `r4_npc_90001_difficulty` SET `Entry` = 90001;

START TRANSACTION;

DELETE m FROM `creature_template_model` m
    JOIN `creature_template` t ON t.`entry` = m.`CreatureID`
    WHERE m.`CreatureID` = 90001
      AND t.`name` = 'Selftest Gossip Dummy'
      AND t.`ScriptName` = 'forever_lua'
      AND EXISTS (SELECT 1 FROM `r4_npc_90001`)
      AND EXISTS (SELECT 1 FROM `r4_npc_90001_model`);

DELETE d FROM `creature_template_difficulty` d
    JOIN `creature_template` t ON t.`entry` = d.`Entry`
    WHERE d.`Entry` = 90001
      AND t.`name` = 'Selftest Gossip Dummy'
      AND t.`ScriptName` = 'forever_lua'
      AND EXISTS (SELECT 1 FROM `r4_npc_90001`)
      AND EXISTS (SELECT 1 FROM `r4_npc_90001_model`);

DELETE FROM `creature_template`
    WHERE `entry` = 90001
      AND `name` = 'Selftest Gossip Dummy'
      AND `ScriptName` = 'forever_lua'
      AND EXISTS (SELECT 1 FROM `r4_npc_90001`)
      AND EXISTS (SELECT 1 FROM `r4_npc_90001_model`);

INSERT INTO `creature_template` SELECT * FROM `r4_npc_90001`
    WHERE EXISTS (SELECT 1 FROM `r4_npc_90001_model`)
    ON DUPLICATE KEY UPDATE `entry` = 90001;

INSERT INTO `creature_template_model` SELECT * FROM `r4_npc_90001_model`
    WHERE EXISTS (SELECT 1 FROM `r4_npc_90001`)
      AND EXISTS (SELECT 1 FROM `creature_template`
                  WHERE `entry` = 90001
                    AND `name` = 'Selftest Gossip Dummy'
                    AND `ScriptName` = 'forever_lua');

INSERT INTO `creature_template_difficulty` SELECT * FROM `r4_npc_90001_difficulty`
    WHERE EXISTS (SELECT 1 FROM `r4_npc_90001`)
      AND EXISTS (SELECT 1 FROM `r4_npc_90001_model`)
      AND EXISTS (SELECT 1 FROM `creature_template`
                  WHERE `entry` = 90001
                    AND `name` = 'Selftest Gossip Dummy'
                    AND `ScriptName` = 'forever_lua');

COMMIT;

SELECT (SELECT COUNT(*) FROM `r4_npc_90001`) AS source_templates,
       (SELECT COUNT(*) FROM `r4_npc_90001_model`) AS source_models,
       (SELECT COUNT(*) FROM `r4_npc_90001_difficulty`) AS source_difficulties;

DROP TEMPORARY TABLE `r4_npc_90001`;
DROP TEMPORARY TABLE `r4_npc_90001_model`;
DROP TEMPORARY TABLE `r4_npc_90001_difficulty`;

SELECT `entry`, `name`, `npcflag`, `ScriptName` FROM `creature_template` WHERE `entry` = 90001;
SELECT `CreatureID`, `Idx`, `CreatureDisplayID` FROM `creature_template_model` WHERE `CreatureID` = 90001;
