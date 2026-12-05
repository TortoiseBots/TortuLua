---
type: API Reference
title: Eluna Mode API
description: Clean-room Eluna-compatible globals, classes, E2-E6 extensions, and core hooks.
tags: [api, eluna, cleanroom, hooks]
status: stable
---

# Overview

`ForeverLua.Mode = "eluna"` recursively loads `*.lua` (`init.lua` first per folder), resolves `require("a.b")` under `ScriptPath`/`RequirePath`, runs event handlers synchronously on the hook thread (nested up to depth 8), and exposes a clean-room Eluna-compatible API.

Check `docs/COVERAGE.md` for the exact per-symbol compatibility matrix.

# Globals and Classes

- **Event registration:** `Register{Player,Creature,GameObject,Item,Server,PlayerGossip,CreatureGossip,GameObjectGossip,ItemGossip}Event`, `RegisterUniqueCreatureEvent`, `Register{Group,Guild,Map,Instance,Packet,BG,Spell}Event`, corresponding `Clear*Events` (no `ClearSpellEvents`), `CreateLuaEvent`, `RemoveEventById`, `RemoveEvents`.
- **World and DB globals:** `GetPlayerByName/GUID`, `GetPlayersInWorld`, `GetPlayerCount`, `SendWorldMessage`, `PerformIngameSpawn`, `GetGuildByName`, `GetGuildByLeaderGUID`, `SaveAllPlayers`, `Kick`, `Ban`, `SendMail`, `AddVendorItem`, `VendorRemoveItem`, `VendorRemoveAllItems`, `{GetActive,Is,Start,Stop}GameEvent*`, `{World,Char,Auth}DBQuery`, `{World,Char,Auth}DBExecute`, `{World,Char,Auth}DBQueryAsync`, `GetGameTime/CurrTime/TimeDiff`, `GetCoreName/Version/Expansion`, `GetLuaEngine`, `GetStateMapId/InstanceId/Map`, `GetPlayersOnMap`, `IsCompatibilityMode`, `GetGUIDLow/Type/Entry`, `GetItemLink`, `GetAreaName`, `GetMapById`, `GetQuest`, `RunCommand`, `PrintInfo/Error/Debug`, `ReloadEluna`, `bit_*`, `CreatePacket`.
- **Engine extensions:** `RegisterCommand(name, minSecurity, fn [, help])` (up to 32 GM commands; requires GM permission so `minSecurity` only raises above 1; collisions refused) and `ForeverData` (per-script JSON persistence in `characters.forever_lua_data`, 64 KB/value, 1 MB/script, byte-exact 1..255-byte keys, flushed every `DataFlushMs` and at shutdown, surviving `.lua reload`).
- **Classes:** `Object`, `WorldObject`, `Unit`, `Player`, `Creature`, `GameObject`, `Item`, `Map`, `Group`, `Guild`, `Quest`, `Spell`, `Aura`, `AuraEffect`, `ElunaProcInfo`, `SpellInfo`, `Corpse`, `BattleGround`, `ElunaQuery`, `WorldPacket`, `Vehicle` (Classic 1.60 stubs), and `Bot` (see [Bot API](bot-api.md)). A documented method the pinned core has no API for is registered as a stub that raises `<Method>: not available on this core` instead of a nil call. `RegisterSpellEvent` accepts registrations for all 23 spell events as honest stubs (logging `needs core hook C14` once per event id and never firing), so `AuraEffect` and `ElunaProcInfo` are implemented on the engine and host but remain unreachable from scripts at runtime until core spell hooks exist.

# Handles, GUIDs, and Transient Objects

- **Handle resolution:** Re-resolved on every call. Gone objects raise `"<Class> no longer exists"` (except `GetGUID/GetGUIDLow/GetEntry/GetTypeId` and `IsInWorld`). Cross-map handles raise `"object is on another map"`; access rules are checked before lookup. A bot player's handle resolves like a human's: the per-tick player table merges the core's world session list with the object accessor's player store, because a bot's session is kept by the bot module and never appears in the world session list (#24).
- **128-bit GUIDs:** `Object:GetGUID()` returns a 32-digit hex string carrying all 128 bits (type, entry, map in the high half). Lookup globals also accept integers (low counter, high half `0`).
- **Transient spell handles:** `Spell`, `Aura`, `AuraEffect` and `ElunaProcInfo` handles are valid only during the Lua call that produced them; use `SpellInfo` (`GetSpellInfo(id)`, `Spell:GetSpellInfo`, `Aura:GetSpellInfo`, `AuraEffect:GetSpellInfo`, `ElunaProcInfo:GetSpellInfo`) for non-stale core spell data.

# Core Hooks vs ScriptName Binding

Events lacking a core hook register and log `event <family> <NAME> needs core hook Cn` once (C1-C14). ForeverCore 0.1.41 declares C1-C4, the single C5 quest-abandon hook (`PlayerScript::OnQuestAbandon`), C7 (`WorldScript::OnGameEventStart`/`OnGameEventStop`) and C8 (`PlayerScript::OnAreaTrigger`) — auto-detected by CMake, detection mask 1023; ForeverCore 0.1.40 has C1-C4 (mask 127); ForeverCore 0.1.39.1 only C3/C4 (mask 28). On 0.1.40 and later creature `ADD`/`REMOVE`, creature `ENTER_COMBAT`/`LEAVE_COMBAT`/`DIED`/`SPAWN`, gameobject `ADD`/`REMOVE`/`USE`, global item use and player-command events fire for every entry, without wrapping or replacing any C++ AI. A creature or gameobject with a C++ `ScriptName` (a boss, `npc_guard_generic`) gets these events too; only the module's own `forever_lua` and `forever_lua_gameobject` entries are skipped, because those AIs fire the same events themselves, so nothing fires twice.

Chat is not a hook-gated family: `PlayerScript::OnChat` exists in both supported cores, so player `CHAT`/`WHISPER`/`GROUP_CHAT`/`GUILD_CHAT`/`CHANNEL_CHAT` fire everywhere and a changed message is written back. The hook is void, so a returned `false` cannot block a message (the engine logs that gap once). With C1/C2 on 0.1.40, dungeon and raid maps also get the Map/Instance `CREATURE_CREATE` and `GAMEOBJECT_CREATE` events (and `RegisterInstanceEvent(instance_id, 5|6, fn)`), forwarded from the add hooks; `LOAD`, `CHECK_ENCOUNTER` and an instance map's `INITIALIZE`/`UPDATE`/`PLAYER_ENTER` still need C11.

The remaining AI-only events (creature `RESET` (23), `TARGET_DIED`, waypoints, damage, summons; gameobject `AIUPDATE`/`SPAWN`/`QUEST_*`; item quest/expire/remove) still need the template `ScriptName = 'forever_lua'`, `'forever_lua_gameobject'` or `'forever_lua_item'`.

On ForeverCore 0.1.41 the three events that needed a derived path fire from their own hooks:

- **server `TRIGGER_ON_TRIGGER` (24)** fires for every trigger a player enters through `PlayerScript::OnAreaTrigger`, notify only (the hook is void, so the core always runs the trigger's own script and its default handling): `(event, player, trigger_id)`, `entered` is not exposed and leaving a trigger fires nothing (Eluna has no leave event). Separately, the module's `AreaTriggerScript` named `forever_lua_areatrigger` stays for the one thing the player hook cannot do: a trigger whose `areatrigger_scripts` row names it (e.g. `INSERT INTO areatrigger_scripts (entry, ScriptName) VALUES (1234, 'forever_lua_areatrigger');`) is left to that script, and its handler's `true` makes the core skip its default (quest credit, tavern rest, criteria). The player hook skips exactly those triggers, so one entry never fires 24 twice. The module ships no such SQL, and a row replaces the trigger's own core script, so never add one for a trigger that already has a script.
- **server `GAME_EVENT_START` / `GAME_EVENT_STOP` (34/35)** come from `WorldScript::OnGameEventStart`/`OnGameEventStop` (world thread, after the spawns/quests/vendors were applied or removed). The hook only queues the event id; the next world update runs the handler outside the core's game-event manager. A start and a stop inside one tick both fire, in the order the core reported them.
- **player `QUEST_ABANDON` (38)** comes from `PlayerScript::OnQuestAbandon(Player*, uint32)`, the real quest-log abandon; a reward and a quest the core removes itself do not fire it.

On ForeverCore 0.1.40 (no such hooks) `QUEST_ABANDON` stays a stub (`needs core hook C5`), and the other two keep their fallback, with the limit logged once per event and the COVERAGE note "implemented (approximation)":

- **server 24** is interim on the `AreaTriggerScript` `forever_lua_areatrigger` and reaches only triggers whose `areatrigger_scripts` row names it (its `true` skips the core's default).
- **server 34/35** are polled from the core's active-event list once per world tick: a change fires up to one tick later, an event started and stopped inside one tick fires nothing, and events already running when the first handler registers do not fire `START`. The list is not read while nobody listens.

Shutdown on 0.1.40: the core logs players out before `OnShutdown`, so player `LOGOUT` handlers run during shutdown, and server `SHUTDOWN` (15) sees no players.

Related: [Limits and Core Gaps](../architecture/limits.md), [Bot API](bot-api.md), [Build and Test](../operations/build-and-test.md).
