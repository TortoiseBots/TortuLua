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

Events lacking a core hook register and log `event <family> <NAME> needs core hook Cn` once (C1-C14). ForeverCore 0.1.40 declares C1-C4 (auto-detected by CMake: detection mask 127); ForeverCore 0.1.39.1 has only C3/C4 (mask 28). On 0.1.40 creature `ADD`/`REMOVE`, creature `ENTER_COMBAT`/`LEAVE_COMBAT`/`DIED`/`SPAWN`, gameobject `ADD`/`REMOVE`/`USE`, global item use and player-command events fire for every entry, without wrapping or replacing any C++ AI. A creature or gameobject with a C++ `ScriptName` (a boss, `npc_guard_generic`) gets these events too; only the module's own `forever_lua` and `forever_lua_gameobject` entries are skipped, because those AIs fire the same events themselves, so nothing fires twice.

Chat is not a hook-gated family: `PlayerScript::OnChat` exists in both supported cores, so player `CHAT`/`WHISPER`/`GROUP_CHAT`/`GUILD_CHAT`/`CHANNEL_CHAT` fire everywhere and a changed message is written back. The hook is void, so a returned `false` cannot block a message (the engine logs that gap once). With C1/C2 on 0.1.40, dungeon and raid maps also get the Map/Instance `CREATURE_CREATE` and `GAMEOBJECT_CREATE` events (and `RegisterInstanceEvent(instance_id, 5|6, fn)`), forwarded from the add hooks; `LOAD`, `CHECK_ENCOUNTER` and an instance map's `INITIALIZE`/`UPDATE`/`PLAYER_ENTER` still need C11.

The remaining AI-only events (creature `RESET` (23), `TARGET_DIED`, waypoints, damage, summons; gameobject `AIUPDATE`/`SPAWN`/`QUEST_*`; item quest/expire/remove) still need the template `ScriptName = 'forever_lua'`, `'forever_lua_gameobject'` or `'forever_lua_item'`.

Three events fire without a core hook, through a derived path (COVERAGE marks them "implemented (approximation)"; the engine logs the limit once per event):

- **server `TRIGGER_ON_TRIGGER` (24)** is interim on the core's `AreaTriggerScript`: it reaches only triggers whose `areatrigger_scripts` row names `forever_lua_areatrigger`, e.g. `INSERT INTO areatrigger_scripts (entry, ScriptName) VALUES (1234, 'forever_lua_areatrigger');`. The module ships no such SQL, and a row replaces the trigger's own core script, so never add one for a trigger that already has a script. The handler gets `(event, player, trigger_id)`; `true` means the core skips its default (quest credit, tavern rest, criteria). Leaving a trigger fires nothing (Eluna has no leave event).
- **server `GAME_EVENT_START` / `GAME_EVENT_STOP` (34/35)** are polled from the core's active-event list once per world tick: a change fires up to one tick later, an event started and stopped inside one tick fires nothing, and events already running when the first handler registers do not fire `START`. The list is not read while nobody listens.
- **player `QUEST_ABANDON` (38)** is a status change to `NONE` reported by the core's 4-argument `OnQuestStatusChange`; a reward is reported as `REWARDED` there, so a repeatable, daily or dungeon-finder turn-in (whose status reads `NONE` afterwards) never fires it. As the documented approximation, a quest removed by a spell effect, a GM command or a script's `SetQuestStatus` also fires it.

Shutdown on 0.1.40: the core logs players out before `OnShutdown`, so player `LOGOUT` handlers run during shutdown, and server `SHUTDOWN` (15) sees no players.

Related: [Limits and Core Gaps](../architecture/limits.md), [Bot API](bot-api.md), [Build and Test](../operations/build-and-test.md).
