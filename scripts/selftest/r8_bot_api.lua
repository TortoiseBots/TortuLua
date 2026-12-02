-- Live selftest of Eluna mode row R8: the bot API snapshot (B1 read).
--
-- Setup: a server with the bot provider, at least one bot logged in and in the world. The snapshot
-- repeats every 15 s when the bot set changes, so logging a bot in after the script loads is fine.
--
-- Bot:GetGUID() answers the host's guidToString text (ObjectGuid::ToString), not Object:GetGUID()'s
-- 32-digit hex: "Player-<realm>-<counter in hex>", e.g. "Player-70-0000000C". The check below accepts
-- that documented form (the counter is zero-padded to at least 8 hex digits).
--
-- Expected log lines (grep "Eluna selftest R8:"):
--   Eluna selftest R8: PASS bot <name> name=... guid=... level=... class=... role=... forced=...
--       spec=... engine=... state=... alive=... combat=... valid=... master=... commander=...
--       group=... player=<name>/<level> order=... run=...
--   (one PASS bot line per online bot; the player name and level match the bot's own)
-- Nothing with FAIL. "Eluna selftest R8: WAIT no bots online" is not a failure, just a reminder.
local DUMP_MS = 15000
local last_signature = nil
local warned_empty = false

local function check(name, ok, detail)
    PrintInfo('Eluna selftest R8: ' .. (ok and 'PASS ' or 'FAIL ') .. name .. ' ' .. tostring(detail))
end

local function call(fn, ...)
    local ok, value = pcall(fn, ...)
    if not ok then
        return nil, value
    end
    return value, nil
end

-- The engine's guid string for a player: ObjectGuid::ToString writes "Player-<realm>-<counter>",
-- the counter in hex, zero-padded to at least 8 digits (ObjectGuid.cpp, FormatPlayer).
local function is_player_guid_text(guid)
    return type(guid) == 'string' and guid:match('^Player%-%d+%-%x%x%x%x%x%x%x%x+$') ~= nil
end

local function player_name(player)
    if player == nil then
        return '-', nil
    end
    local name, err = call(function() return player:GetName() end)
    if err then
        return 'ERR(' .. tostring(err) .. ')', err
    end
    if type(name) ~= 'string' or name == '' then
        return 'ERR(no name)', 'GetName returned no name'
    end
    return name, nil
end

local function run_text(bot)
    local run, err = call(function() return bot:GetRun() end)
    if err then
        return 'ERR(' .. tostring(err) .. ')', err
    end
    if run == nil then
        return '-', nil
    end
    if type(run) ~= 'table' then
        return 'ERR(not a table: ' .. type(run) .. ')', 'GetRun returned a non-table'
    end
    if type(run.state) ~= 'string' or type(run.plan) ~= 'string' or
        type(run.step) ~= 'number' or type(run.steps) ~= 'number' then
        return 'ERR(field types)', 'GetRun has wrong field types'
    end
    return run.state .. '/' .. tostring(run.step) .. '/' .. tostring(run.steps) .. '/' .. run.plan, nil
end

local function dump(reason)
    local bots, err = call(GetBots)
    if err then
        check('bot list', false, tostring(err))
        return
    end
    if #bots == 0 then
        if not warned_empty then
            PrintInfo('Eluna selftest R8: WAIT no bots online; log one in (the dump repeats every ' ..
                tostring(DUMP_MS / 1000) .. ' s)')
            warned_empty = true
        end
        return
    end
    warned_empty = false

    local signature = {}
    for _, bot in ipairs(bots) do
        local guid = call(function() return bot:GetGUID() end)
        signature[#signature + 1] = tostring(guid)
    end
    local joined = table.concat(signature, ',')
    if reason == 'tick' and joined == last_signature then
        return
    end
    last_signature = joined

    local valid_states = { ['combat'] = true, ['non-combat'] = true, ['dead'] = true }
    for _, bot in ipairs(bots) do
        local parts, failed = {}, false
        local function add(label, fn)
            local value, add_err = call(fn)
            if add_err then
                failed = true
                parts[#parts + 1] = label .. '=ERR(' .. tostring(add_err) .. ')'
                return nil
            end
            parts[#parts + 1] = label .. '=' .. tostring(value)
            return value
        end
        local function need(condition)
            if not condition then
                failed = true
            end
        end

        local name = add('name', function() return bot:GetName() end)
        local guid = add('guid', function() return bot:GetGUID() end)
        local level = add('level', function() return bot:GetLevel() end)
        local class = add('class', function() return bot:GetClass() end)
        local role = add('role', function() return bot:GetRole() end)
        local forced = add('forced', function() return bot:IsRoleForced() end)
        local spec = add('spec', function() return bot:GetSpec() end)
        local engine = add('engine', function() return bot:HasEngine() end)
        local state = add('state', function() return bot:GetEngineState() end)
        local alive = add('alive', function() return bot:IsAlive() end)
        local combat = add('combat', function() return bot:IsInCombat() end)
        local valid = add('valid', function() return bot:IsValid() end)

        need(type(name) == 'string' and #name > 0)
        need(is_player_guid_text(guid))
        need(type(level) == 'number' and level >= 1 and level <= 60)
        need(type(class) == 'number' and class >= 1 and class <= 11)
        need(type(role) == 'string')
        need(type(forced) == 'boolean')
        need(type(spec) == 'string')
        need(type(engine) == 'boolean')
        need(type(state) == 'string' and valid_states[state] == true)
        need(type(alive) == 'boolean')
        need(type(combat) == 'boolean')
        need(type(valid) == 'boolean')

        local master, master_err = call(function() return bot:GetMaster() end)
        local master_name = '-'
        if master_err then
            failed = true
            master_name = 'ERR(' .. tostring(master_err) .. ')'
        else
            local name_err
            master_name, name_err = player_name(master)
            if name_err then
                failed = true
            end
        end
        parts[#parts + 1] = 'master=' .. master_name

        local commander, commander_err = call(function() return bot:GetCommander() end)
        local commander_name = '-'
        if commander_err then
            failed = true
            commander_name = 'ERR(' .. tostring(commander_err) .. ')'
        else
            local name_err
            commander_name, name_err = player_name(commander)
            if name_err then
                failed = true
            end
        end
        parts[#parts + 1] = 'commander=' .. commander_name

        local group, group_err = call(function() return bot:GetGroup() end)
        if group_err then
            failed = true
            parts[#parts + 1] = 'group=ERR(' .. tostring(group_err) .. ')'
        elseif group ~= nil then
            local group_guid, guid_err = call(function() return group:GetGUID() end)
            if guid_err or type(group_guid) ~= 'string' or group_guid == '' then
                failed = true
                parts[#parts + 1] = 'group=ERR(' .. tostring(guid_err or 'no guid') .. ')'
            else
                parts[#parts + 1] = 'group=' .. group_guid
            end
        else
            parts[#parts + 1] = 'group=-'
        end

        local player, player_err = call(function() return bot:GetPlayer() end)
        local player_label = '-'
        if player_err then
            failed = true
            player_label = 'ERR(' .. tostring(player_err) .. ')'
        elseif player ~= nil then
            local player_name_text, name_err = player_name(player)
            local player_level, level_err = call(function() return player:GetLevel() end)
            if name_err or level_err then
                failed = true
            end
            player_label = player_name_text .. '/' ..
                (level_err and ('ERR(' .. tostring(level_err) .. ')') or tostring(player_level))
            if player_name_text ~= name or player_level ~= level then
                failed = true
            end
        else
            failed = true
        end
        parts[#parts + 1] = 'player=' .. player_label

        local order_ok, seq, verb, result = pcall(function() return bot:GetLastOrder() end)
        if not order_ok then
            failed = true
            parts[#parts + 1] = 'order=ERR(' .. tostring(seq) .. ')'
        else
            parts[#parts + 1] = 'order=' .. tostring(seq) .. '/' .. tostring(verb) .. '/' .. tostring(result)
            if type(seq) ~= 'number' or type(verb) ~= 'string' or type(result) ~= 'string' then
                failed = true
            end
        end

        local run_label, run_err = run_text(bot)
        if run_err then
            failed = true
        end
        parts[#parts + 1] = 'run=' .. run_label

        check('bot ' .. tostring(name or '?'), not failed, table.concat(parts, ' '))
    end
end

local api_ok, available = pcall(IsBotApiAvailable)
if not api_ok or not available then
    check('bot api', false, 'IsBotApiAvailable -> ' .. tostring(available))
else
    RegisterBotEvent(1, function() dump('added') end)
    RegisterBotEvent(2, function() dump('removed') end)
    dump('load')
    CreateLuaEvent(function() dump('tick') end, DUMP_MS, 0)
end
