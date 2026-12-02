-- Live selftest of Eluna mode row R5: packet events and battleground events.
--
-- Config: ForeverLua.Mode = "eluna", ForeverLua.MapStates = 0 (the default).
-- Packet row: the load line prints a one-run marker; type `/say <marker>`. CMSG_CHAT_MESSAGE_SAY goes
-- in (PACKET_RECEIVE) and SMSG_CHAT comes back to the same player (PACKET_SEND). Both PASS lines
-- appear only when the two packets name the same player GUID, both carry the marker text, and the
-- receive is at most 30 s old, so another player's chat cannot satisfy the row. The two opcode
-- constants below are the pinned core's; if your core numbers chat differently, change them.
-- BG row: queue a bot battleground with the server's usual tooling. Its start prints once and its
-- end prints once with the winner.
--
-- Expected log lines (grep "Eluna selftest R5:"):
--   Eluna selftest R5: PASS packet receive ...
--   Eluna selftest R5: PASS packet send ...
--   Eluna selftest R5: PASS battleground start ...
--   Eluna selftest R5: PASS battleground end ...
local OPCODE_RECEIVE = 0x2C0023   -- CMSG_CHAT_MESSAGE_SAY (ForeverCore 0.1.40)
local OPCODE_SEND = 0x4A0001      -- SMSG_CHAT (ForeverCore 0.1.40)
local MARKER = 'r5-' .. tostring(GetCurrTime())
local WINDOW_SECONDS = 30
local receive_seen, send_seen, start_seen, end_seen = 0, 0, 0, 0
local received, paired = {}, {}
local started = {}

local function check(name, ok, detail)
    PrintInfo('Eluna selftest R5: ' .. (ok and 'PASS ' or 'FAIL ') .. name .. ' ' .. tostring(detail))
end

local function hex(value)
    return string.format('0x%X', value or 0)
end

-- The callback carries a Team id (ALLIANCE 469, HORDE 67, TEAM_OTHER 0); BattleGround:GetWinner()
-- carries a PvPTeamId (ALLIANCE 1, HORDE 0, NEUTRAL 2).
local function winner_team(team)
    if team == 469 then
        return 1
    elseif team == 67 then
        return 0
    elseif team == 0 then
        return 2
    end
    return nil
end

PrintInfo('Eluna selftest R5: loaded; packet opcodes ' .. hex(OPCODE_RECEIVE) .. ' in and ' ..
    hex(OPCODE_SEND) .. ' out; type /say ' .. MARKER .. ' for the packet row, then queue a battleground')

local function player_key(player)
    if player == nil then
        return nil
    end
    local ok, guid = pcall(function() return player:GetGUID() end)
    if not ok or guid == nil then
        return nil
    end
    return tostring(guid)
end

local function detail(event, packet, player, key)
    return 'event=' .. tostring(event) .. ' opcode=' .. hex(packet:GetOpcode()) ..
        ' size=' .. tostring(packet:GetSize()) .. ' player=' .. tostring(player and player:GetName()) ..
        ' guid=' .. tostring(key)
end

-- The payload layout is core-owned; scan every byte for the marker instead of assuming a layout.
local function carries_marker(packet)
    local bytes = {}
    local ok = pcall(function()
        for _ = 1, packet:GetSize() do
            bytes[#bytes + 1] = string.char(packet:ReadUByte())
        end
    end)
    if not ok then
        return false
    end
    return string.find(table.concat(bytes), MARKER, 1, true) ~= nil
end

RegisterPacketEvent(OPCODE_RECEIVE, 5, function(event, packet, player)
    receive_seen = receive_seen + 1
    local key = player_key(player)
    if key ~= nil and packet:GetOpcode() == OPCODE_RECEIVE and packet:GetSize() > 0 and
        carries_marker(packet) then
        received[key] = { detail = detail(event, packet, player, key), at = GetCurrTime() }
    end
end)

RegisterPacketEvent(OPCODE_SEND, 7, function(event, packet, player)
    send_seen = send_seen + 1
    local key = player_key(player)
    local pending = nil
    if key ~= nil then
        pending = received[key]
    end
    if pending ~= nil and GetCurrTime() - pending.at > WINDOW_SECONDS then
        received[key] = nil
        pending = nil
    end
    if pending ~= nil and packet:GetOpcode() == OPCODE_SEND and packet:GetSize() > 0 and
        carries_marker(packet) and not paired[key] then
        paired[key] = true
        received[key] = nil
        check('packet receive', true, pending.detail)
        check('packet send', true, detail(event, packet, player, key))
    end
end)

RegisterBGEvent(1, function(event, bg, bgId, instanceId)
    start_seen = start_seen + 1
    local ok = bg ~= nil and bgId == bg:GetTypeId() and instanceId == bg:GetInstanceId()
    if ok then
        started[instanceId] = true
    end
    check('battleground start', ok,
        'event=' .. tostring(event) .. ' name=' .. tostring(bg and bg:GetName()) ..
        ' map=' .. tostring(bg and bg:GetMapId()) .. ' instance=' .. tostring(bg and bg:GetInstanceId()) ..
        ' status=' .. tostring(bg and bg:GetStatus()) .. ' typeId=' .. tostring(bg and bg:GetTypeId()) ..
        ' bgId=' .. tostring(bgId) .. ' instanceId=' .. tostring(instanceId))
end)

RegisterBGEvent(2, function(event, bg, bgId, instanceId, winner)
    end_seen = end_seen + 1
    local mapped = winner_team(winner)
    local ok = bg ~= nil and mapped ~= nil and started[instanceId] == true and
        bgId == bg:GetTypeId() and instanceId == bg:GetInstanceId() and mapped == bg:GetWinner()
    check('battleground end', ok,
        'event=' .. tostring(event) .. ' name=' .. tostring(bg and bg:GetName()) ..
        ' map=' .. tostring(bg and bg:GetMapId()) .. ' instance=' .. tostring(bg and bg:GetInstanceId()) ..
        ' winner=' .. tostring(winner) .. ' pvpTeam=' .. tostring(mapped) ..
        ' handleWinner=' .. tostring(bg and bg:GetWinner()) ..
        ' started=' .. tostring(started[instanceId] == true) ..
        ' bgId=' .. tostring(bgId) .. ' instanceId=' .. tostring(instanceId))
end)
