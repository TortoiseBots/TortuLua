-- Live selftest of Eluna mode row R6: item use and item gossip select.
--
-- Item: 6948 (Hearthstone, Classic 1.60). Give it to the test character with `.additem 6948`.
-- Use it: the USE event cancels the hearthstone cast (the documented `return false`) and the item
-- gossip HELLO opens a one-option menu with a code box. Pick the option, type `r6-code` and
-- confirm.
-- The select needs core hook C3 (ForeverCore 0.1.40 provides it).
--
-- Expected log lines (grep "Eluna selftest R6:"):
--   Eluna selftest R6: PASS item use ...
--   Eluna selftest R6: PASS item gossip hello ...
--   Eluna selftest R6: PASS item gossip select ...
-- Nothing with FAIL.
local ENTRY = 6948
local MENU_TEXT = 100
local MENU_ID = 9002
local FIXED_CODE = 'r6-code'

local function check(name, ok, detail)
    PrintInfo('Eluna selftest R6: ' .. (ok and 'PASS ' or 'FAIL ') .. name .. ' ' .. tostring(detail))
end

PrintInfo('Eluna selftest R6: loaded; item ' .. ENTRY .. ' (give it with .additem ' .. ENTRY .. ')')

RegisterItemEvent(ENTRY, 2, function(event, player, item, target)
    local entry = item and item:GetEntry()
    check('item use', entry == ENTRY and player ~= nil,
        'event=' .. tostring(event) .. ' player=' .. tostring(player and player:GetName()) ..
        ' item=' .. tostring(item and item:GetGUIDLow()) .. ' entry=' .. tostring(entry) ..
        ' count=' .. tostring(item and item:GetCount()) .. ' target=' .. tostring(target))
    -- false stops the hearthstone spell; the menu below is what this row exercises.
    return false
end)

RegisterItemGossipEvent(ENTRY, 1, function(event, player, item)
    player:GossipClearMenu()
    player:GossipMenuAddItem(0, 'R6: type r6-code', 1, 1, true)
    player:GossipSendMenu(MENU_TEXT, item, MENU_ID)
    check('item gossip hello', item ~= nil and item:GetEntry() == ENTRY,
        'event=' .. tostring(event) .. ' player=' .. tostring(player and player:GetName()) ..
        ' item=' .. tostring(item and item:GetGUIDLow()) ..
        ' entry=' .. tostring(item and item:GetEntry()) .. ' menu=' .. MENU_ID)
end)

RegisterItemGossipEvent(ENTRY, 2, function(event, player, item, sender, intid, code, menu_id)
    check('item gossip select',
        item ~= nil and item:GetEntry() == ENTRY and sender == 1 and intid == 1 and
            code == FIXED_CODE and menu_id == MENU_ID,
        'event=' .. tostring(event) .. ' player=' .. tostring(player and player:GetName()) ..
        ' item=' .. tostring(item and item:GetGUIDLow()) ..
        ' sender=' .. tostring(sender) .. ' intid=' .. tostring(intid) ..
        ' code=' .. tostring(code) .. ' menu_id=' .. tostring(menu_id))
    if player then
        player:GossipComplete()
    end
end)
