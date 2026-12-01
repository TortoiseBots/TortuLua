-- Live selftest of Eluna mode row R4: creature gossip HELLO and SELECT on entry 90001.
--
-- Setup (test servers only, world database only): apply sql/r4_npc_90001.sql, restart the world
-- server (templates load at startup), spawn the creature (`.npc add 90001` or any GM spawn),
-- right-click it, pick the no-code option, then reopen and type `r4-code` in the code box.
--
-- Expected log lines (grep "Eluna selftest R4:"):
--   Eluna selftest R4: PASS hello ...
--   Eluna selftest R4: PASS select option 1 ...
--   Eluna selftest R4: PASS select option 2 code box ...
-- Nothing with FAIL. The select lines carry sender, intid, code and menu_id.
local ENTRY = 90001
local MENU_TEXT = 100
local MENU_ID = 9001
local FIXED_CODE = 'r4-code'

local function check(name, ok, detail)
    PrintInfo('Eluna selftest R4: ' .. (ok and 'PASS ' or 'FAIL ') .. name .. ' ' .. tostring(detail))
end

PrintInfo('Eluna selftest R4: loaded; gossip on creature ' .. ENTRY .. ' (ScriptName forever_lua)')

-- Two options: the first has no code box, the second one does (its SELECT must carry the typed text).
RegisterCreatureGossipEvent(ENTRY, 1, function(event, player, creature)
    player:GossipClearMenu()
    local entry = creature and creature:GetEntry()
    player:GossipMenuAddItem(0, 'R4: no code box', 90, 1)
    player:GossipMenuAddItem(0, 'R4: type r4-code', 90, 2, true)
    player:GossipSendMenu(MENU_TEXT, creature, MENU_ID)
    check('hello', entry == ENTRY and player ~= nil,
        'event=' .. tostring(event) .. ' player=' .. tostring(player and player:GetName()) ..
        ' creature=' .. tostring(entry) .. ' options=2 menu=' .. MENU_ID)
end)

RegisterCreatureGossipEvent(ENTRY, 2, function(event, player, creature, sender, intid, code, menu_id)
    local detail = 'event=' .. tostring(event) .. ' player=' .. tostring(player and player:GetName()) ..
        ' creature=' .. tostring(creature and creature:GetEntry()) ..
        ' sender=' .. tostring(sender) .. ' intid=' .. tostring(intid) ..
        ' code=' .. tostring(code) .. ' menu_id=' .. tostring(menu_id)
    if intid == 1 then
        check('select option 1', sender == 90 and code == nil and menu_id == MENU_ID, detail)
    elseif intid == 2 then
        check('select option 2 code box',
            sender == 90 and code == FIXED_CODE and menu_id == MENU_ID, detail)
    else
        check('select unknown option', false, detail)
    end
    if player then
        player:GossipComplete()
    end
end)
