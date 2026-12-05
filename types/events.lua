---@meta

---@enum ServerEvents
ServerEvents = {
    NETWORK_START = 1,
    NETWORK_STOP = 2,
    SOCKET_OPEN = 3,
    SOCKET_CLOSE = 4,
    PACKET_RECEIVE = 5,
    ---the spec names no driving hook (section 3: none); the engine registers it and logs nothing
    PACKET_RECEIVE_UNKNOWN = 6,
    PACKET_SEND = 7,
    OPEN_STATE_CHANGE = 8,
    CONFIG_LOAD = 9,
    SHUTDOWN_INIT = 11,
    SHUTDOWN_CANCEL = 12,
    UPDATE = 13,
    STARTUP = 14,
    SHUTDOWN = 15,
    LUA_STATE_CLOSE = 16,
    ---world (continent) maps only; dungeons and raids need C11
    MAP_CREATE = 17,
    ---world (continent) maps only; dungeons and raids need C11
    MAP_DESTROY = 18,
    GRID_LOAD = 19,
    GRID_UNLOAD = 20,
    ---world (continent) maps only; dungeons and raids need C11
    MAP_PLAYER_ENTER = 21,
    ---world (continent) maps only; dungeons and raids need C11
    MAP_PLAYER_LEAVE = 22,
    ---world (continent) maps only; dungeons and raids need C11
    MAP_UPDATE = 23,
    ---0.1.41: every trigger entered, notify only (OnAreaTrigger); the forever_lua_areatrigger ScriptName can skip the core's default
    TRIGGER_ON_TRIGGER = 24,
    WEATHER_CHANGE = 25,
    AUCTION_ADD = 26,
    AUCTION_REMOVE = 27,
    AUCTION_SUCCESSFUL = 28,
    AUCTION_EXPIRE = 29,
    ADDON_ON_MESSAGE = 30,
    DELETE_CREATURE = 31,
    DELETE_GAMEOBJECT = 32,
    LUA_STATE_OPEN = 33,
    ---0.1.41: OnGameEventStart, queued to the next world update; without the hook, polled once per tick
    GAME_EVENT_START = 34,
    ---0.1.41: OnGameEventStop, queued to the next world update; without the hook, polled once per tick
    GAME_EVENT_STOP = 35,
}

---@enum PlayerEvents
PlayerEvents = {
    CHARACTER_CREATE = 1,
    CHARACTER_DELETE = 2,
    LOGIN = 3,
    LOGOUT = 4,
    SPELL_CAST = 5,
    KILL_PLAYER = 6,
    KILL_CREATURE = 7,
    KILLED_BY_CREATURE = 8,
    DUEL_REQUEST = 9,
    DUEL_START = 10,
    DUEL_END = 11,
    GIVE_XP = 12,
    LEVEL_CHANGE = 13,
    MONEY_CHANGE = 14,
    REPUTATION_CHANGE = 15,
    TALENTS_CHANGE = 16,
    TALENTS_RESET = 17,
    ---a changed message is written back; a false return cannot block it (the core's OnChat hook is void)
    CHAT = 18,
    ---a changed message is written back; a false return cannot block it (the core's OnChat hook is void)
    WHISPER = 19,
    ---a changed message is written back; a false return cannot block it (the core's OnChat hook is void)
    GROUP_CHAT = 20,
    ---a changed message is written back; a false return cannot block it (the core's OnChat hook is void)
    GUILD_CHAT = 21,
    ---a changed message is written back; a false return cannot block it (the core's OnChat hook is void)
    CHANNEL_CHAT = 22,
    ---@deprecated needs core hook C5
    EMOTE = 23,
    TEXT_EMOTE = 24,
    SAVE = 25,
    BIND_TO_INSTANCE = 26,
    UPDATE_ZONE = 27,
    MAP_CHANGE = 28,
    ---@deprecated needs core hook C5
    EQUIP = 29,
    FIRST_LOGIN = 30,
    ---@deprecated needs core hook C5
    CAN_USE_ITEM = 31,
    LOOT_ITEM = 32,
    ---@deprecated needs core hook C5
    ENTER_COMBAT = 33,
    ---@deprecated needs core hook C5
    LEAVE_COMBAT = 34,
    REPOP = 35,
    ---@deprecated needs core hook C5
    RESURRECT = 36,
    ---@deprecated needs core hook C5
    LOOT_MONEY = 37,
    ---0.1.41: the core's quest-log abandon only (no reward, no core removal); older cores need C5
    QUEST_ABANDON = 38,
    ---@deprecated needs core hook C5
    LEARN_TALENTS = 39,
    ---@deprecated needs core hook C5
    ENVIRONMENTAL_DEATH = 40,
    ---@deprecated needs core hook C5
    TRADE_ACCEPT = 41,
    COMMAND = 42,
    ---@deprecated needs core hook C5
    SKILL_CHANGE = 43,
    ---@deprecated needs core hook C5
    LEARN_SPELL = 44,
    ---@deprecated not available (no achievements on Classic 1.60)
    ACHIEVEMENT_COMPLETE = 45,
    ---@deprecated needs core hook C5
    DISCOVER_TAXI = 46,
    UPDATE_AREA = 47,
    ---@deprecated needs core hook C5
    CAN_INIT_TRADE = 48,
    ---@deprecated needs core hook C5
    CAN_SEND_MAIL = 49,
    ---@deprecated not available (no dungeon finder on Classic 1.60)
    CAN_JOIN_LFG = 50,
    ---documented by name; the spec's id table has no id for it
    QUEST_STATUS_CHANGED = 51,
}

---@enum CreatureEvents
CreatureEvents = {
    ENTER_COMBAT = 1,
    LEAVE_COMBAT = 2,
    ---fires only for creatures whose ScriptName is forever_lua
    TARGET_DIED = 3,
    DIED = 4,
    SPAWN = 5,
    ---fires only for creatures whose ScriptName is forever_lua
    REACH_WP = 6,
    ---fires only for creatures whose ScriptName is forever_lua
    AIUPDATE = 7,
    ---fires only for creatures whose ScriptName is forever_lua
    RECEIVE_EMOTE = 8,
    ---fires only for creatures whose ScriptName is forever_lua
    DAMAGE_TAKEN = 9,
    ---fires only for creatures whose ScriptName is forever_lua
    PRE_COMBAT = 10,
    ---fires only for creatures whose ScriptName is forever_lua
    OWNER_ATTACKED = 12,
    ---fires only for creatures whose ScriptName is forever_lua
    OWNER_ATTACKED_AT = 13,
    ---fires only for creatures whose ScriptName is forever_lua
    HIT_BY_SPELL = 14,
    ---fires only for creatures whose ScriptName is forever_lua
    SPELL_HIT_TARGET = 15,
    ---fires only for creatures whose ScriptName is forever_lua
    JUST_SUMMONED_CREATURE = 19,
    ---fires only for creatures whose ScriptName is forever_lua
    SUMMONED_CREATURE_DESPAWN = 20,
    ---fires only for creatures whose ScriptName is forever_lua
    SUMMONED_CREATURE_DIED = 21,
    ---fires only for creatures whose ScriptName is forever_lua
    SUMMONED = 22,
    ---fires only for creatures whose ScriptName is forever_lua
    RESET = 23,
    ---fires only for creatures whose ScriptName is forever_lua
    REACH_HOME = 24,
    ---fires only for creatures whose ScriptName is forever_lua
    CORPSE_REMOVED = 26,
    ---fires only for creatures whose ScriptName is forever_lua
    MOVE_IN_LOS = 27,
    ---implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40
    DUMMY_EFFECT = 30,
    ---fires only for creatures whose ScriptName is forever_lua
    QUEST_ACCEPT = 31,
    ---fires only for creatures whose ScriptName is forever_lua
    QUEST_REWARD = 34,
    ---fires only for creatures whose ScriptName is forever_lua
    DIALOG_STATUS = 35,
    ADD = 36,
    REMOVE = 37,
}

---@enum GameObjectEvents
GameObjectEvents = {
    ---fires only for game objects whose ScriptName is forever_lua_gameobject
    AIUPDATE = 1,
    ---fires only for game objects whose ScriptName is forever_lua_gameobject
    SPAWN = 2,
    ---implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40
    DUMMY_EFFECT = 3,
    ---fires only for game objects whose ScriptName is forever_lua_gameobject
    QUEST_ACCEPT = 4,
    ---fires only for game objects whose ScriptName is forever_lua_gameobject
    QUEST_REWARD = 5,
    ---fires only for game objects whose ScriptName is forever_lua_gameobject
    DIALOG_STATUS = 6,
    ---@deprecated not available (no destructible game objects on Classic 1.60)
    DESTROYED = 7,
    ---@deprecated not available (no destructible game objects on Classic 1.60)
    DAMAGED = 8,
    ---fires only for game objects whose ScriptName is forever_lua_gameobject
    LOOT_STATE_CHANGE = 9,
    ---fires only for game objects whose ScriptName is forever_lua_gameobject
    GO_STATE_CHANGED = 10,
    ADD = 12,
    REMOVE = 13,
    USE = 14,
}

---@enum ItemEvents
ItemEvents = {
    ---implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40
    DUMMY_EFFECT = 1,
    USE = 2,
    ---fires for items whose ScriptName is forever_lua_item
    QUEST_ACCEPT = 3,
    ---fires for items whose ScriptName is forever_lua_item
    EXPIRE = 4,
    ---fires for items whose ScriptName is forever_lua_item
    REMOVE = 5,
    ---@deprecated needs core hook C13; documented by name; the spec's id table has no id for it
    ADD = 6,
    ---@deprecated needs core hook C13; documented by name; the spec's id table has no id for it
    EQUIP = 7,
    ---@deprecated needs core hook C13; documented by name; the spec's id table has no id for it
    UNEQUIP = 8,
}

---@enum PlayerGossipEvents
PlayerGossipEvents = {
    ---the documentation says HELLO is not applicable to player gossip; the engine registers it
    HELLO = 1,
    SELECT = 2,
}

---@enum CreatureGossipEvents
CreatureGossipEvents = {
    HELLO = 1,
    SELECT = 2,
}

---@enum GameObjectGossipEvents
GameObjectGossipEvents = {
    HELLO = 1,
    SELECT = 2,
}

---@enum ItemGossipEvents
ItemGossipEvents = {
    HELLO = 1,
    SELECT = 2,
}

---@enum GroupEvents
GroupEvents = {
    MEMBER_ADD = 1,
    MEMBER_INVITE = 2,
    MEMBER_REMOVE = 3,
    LEADER_CHANGE = 4,
    DISBAND = 5,
    ---@deprecated needs core hook C10
    CREATE = 6,
    ---@deprecated needs core hook C10; documented by name; the spec's id table has no id for it
    MEMBER_ACCEPT = 7,
}

---@enum GuildEvents
GuildEvents = {
    ADD_MEMBER = 1,
    REMOVE_MEMBER = 2,
    MOTD_CHANGE = 3,
    INFO_CHANGE = 4,
    CREATE = 5,
    DISBAND = 6,
    MONEY_WITHDRAW = 7,
    MONEY_DEPOSIT = 8,
    ---@deprecated not available (no guild bank on Classic 1.60)
    ITEM_MOVE = 9,
    EVENT = 10,
    ---@deprecated not available (no guild bank on Classic 1.60)
    BANK_EVENT = 11,
}

---@enum MapEvents
MapEvents = {
    INITIALIZE = 1,
    ---implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40; dungeon and raid maps only (C11 LOAD): a world map registration is accepted but never fires
    LOAD = 2,
    UPDATE = 3,
    PLAYER_ENTER = 4,
    ---dungeon and raid maps only (C11): the C1 add hook forwards it; registering it for a world map raises
    CREATURE_CREATE = 5,
    ---dungeon and raid maps only (C11): the C2 add hook forwards it; registering it for a world map raises
    GAMEOBJECT_CREATE = 6,
    ---implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40; dungeon and raid maps only (C11 CHECK_ENCOUNTER): a world map registration is accepted but never fires; the hook never runs Lua on the asking thread, it answers the value the world update published from the handler one update earlier (the watch starts at instance LOAD and lasts until the map is gone, so a fight already running when the instance loads is visible from the first ask after that update; an ask in the same stack as the map creation, before the first update, still reads false). It is a query, so the registration takes no shot count
    CHECK_ENCOUNTER = 7,
}

---@enum InstanceEvents
InstanceEvents = {
    ---@deprecated needs core hook C11
    INITIALIZE = 1,
    ---implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40
    LOAD = 2,
    ---@deprecated needs core hook C11
    UPDATE = 3,
    ---@deprecated needs core hook C11
    PLAYER_ENTER = 4,
    ---dungeon and raid maps (C11) via the C1 add hook; the argument is the instance's own map
    CREATURE_CREATE = 5,
    ---dungeon and raid maps (C11) via the C2 add hook; the argument is the instance's own map
    GAMEOBJECT_CREATE = 6,
    ---implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40
    CHECK_ENCOUNTER = 7,
}

---@enum PacketEvents
PacketEvents = {
    ---read-only copy of the core packet (ServerScript hook): a returned false cannot change the wire packet
    PACKET_RECEIVE = 5,
    ---read-only copy of the core packet (ServerScript hook): a returned false cannot change the wire packet
    PACKET_SEND = 7,
}

---@enum BattleGroundEvents
BattleGroundEvents = {
    START = 1,
    END = 2,
    CREATE = 3,
    PRE_DESTROY = 4,
}
BGEvents = BattleGroundEvents

---@enum SpellEvents
SpellEvents = {
    ---documented by name; the spec's id table has no id for it
    CAST = 1,
    ---documented by name; the spec's id table has no id for it
    AURA_APPLICATION = 2,
    ---documented by name; the spec's id table has no id for it
    DISPEL = 3,
    ---documented by name; the spec's id table has no id for it
    PERIODIC_TICK = 4,
    ---documented by name; the spec's id table has no id for it
    PERIODIC_UPDATE = 5,
    ---documented by name; the spec's id table has no id for it
    AURA_CALC_AMOUNT = 6,
    ---documented by name; the spec's id table has no id for it
    CALC_PERIODIC = 7,
    ---documented by name; the spec's id table has no id for it
    CHECK_PROC = 8,
    ---documented by name; the spec's id table has no id for it
    PROC = 9,
    ---documented by name; the spec's id table has no id for it
    CHECK_CAST = 10,
    ---documented by name; the spec's id table has no id for it
    BEFORE_CAST = 11,
    ---documented by name; the spec's id table has no id for it
    AFTER_CAST = 12,
    ---documented by name; the spec's id table has no id for it
    OBJECT_AREA_TARGET = 13,
    ---documented by name; the spec's id table has no id for it
    OBJECT_TARGET = 14,
    ---documented by name; the spec's id table has no id for it
    DEST_TARGET = 15,
    ---documented by name; the spec's id table has no id for it
    EFFECT_LAUNCH = 16,
    ---documented by name; the spec's id table has no id for it
    EFFECT_LAUNCH_TARGET = 17,
    ---documented by name; the spec's id table has no id for it
    EFFECT_CALC_ABSORB = 18,
    ---documented by name; the spec's id table has no id for it
    EFFECT_HIT = 19,
    ---documented by name; the spec's id table has no id for it
    BEFORE_HIT = 20,
    ---documented by name; the spec's id table has no id for it
    EFFECT_HIT_TARGET = 21,
    ---documented by name; the spec's id table has no id for it
    HIT = 22,
    ---documented by name; the spec's id table has no id for it
    AFTER_HIT = 23,
}

---@enum BotEvents
---our extension
BotEvents = {
    ---our extension
    BOT_ADDED = 1,
    ---our extension
    BOT_REMOVED = 2,
    ---our extension
    ORDER_GIVEN = 3,
    ---our extension
    ORDER_DONE = 4,
    ---our extension
    ORDER_FAILED = 5,
    ---our extension
    BOT_DIED = 6,
    ---our extension
    WIPE = 7,
    ---our extension
    RUN_STEP = 8,
    ---our extension
    RUN_STOPPED = 9,
    ---our extension
    RUN_LOST = 10,
}
