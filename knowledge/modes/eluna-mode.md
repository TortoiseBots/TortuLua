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
- **Classes:** `Object`, `WorldObject`, `Unit`, `Player`, `Creature`, `GameObject`, `Item`, `Map`, `Group`, `Guild`, `Quest`, `Spell`, `Aura`, `AuraEffect`, `ElunaProcInfo`, `SpellInfo`, `Corpse`, `BattleGround`, `ElunaQuery`, `WorldPacket`, `Vehicle` (Classic 1.60 stubs), and `Bot` (see [Bot API](bot-api.md)). A documented method the pinned core has no API for is registered as a stub that raises `<Method>: not available on this core` instead of a nil call. Built against ForeverCore 0.1.41, `RegisterSpellEvent` runs all 23 spell events and the `AuraEffect`/`ElunaProcInfo` arguments are reachable; on 0.1.39.1 and 0.1.40 the spell loader is compiled out and the registrations log `needs core hook C14` once per event id and never fire.

# Handles, GUIDs, and Transient Objects

- **Handle resolution:** Re-resolved on every call. Gone objects raise `"<Class> no longer exists"` (except `GetGUID/GetGUIDLow/GetEntry/GetTypeId` and `IsInWorld`). Cross-map handles raise `"object is on another map"`; access rules are checked before lookup. A bot player's handle resolves like a human's: the per-tick player table merges the core's world session list with the object accessor's player store, because a bot's session is kept by the bot module and never appears in the world session list (#24).
- **128-bit GUIDs:** `Object:GetGUID()` returns a 32-digit hex string carrying all 128 bits (type, entry, map in the high half). Lookup globals also accept integers (low counter, high half `0`).
- **Transient spell handles:** `Spell`, `Aura`, `AuraEffect` and `ElunaProcInfo` handles are valid during the dispatch that produced them (every handler of one event), not after it; use `SpellInfo` (`GetSpellInfo(id)`, `Spell:GetSpellInfo`, `Aura:GetSpellInfo`, `AuraEffect:GetSpellInfo`, `ElunaProcInfo:GetSpellInfo`) for non-stale core spell data.

# Core Hooks vs ScriptName Binding

Events lacking a core hook register and log `event <family> <NAME> needs core hook Cn` once (C1-C14). ForeverCore 0.1.41 declares C1-C4, C9/C14 (GlobalSpellScriptLoader) and C11's instance load/encounter hooks (auto-detected by CMake: detection mask 511); ForeverCore 0.1.40 has C1-C4 (mask 127); ForeverCore 0.1.39.1 has only C3/C4 (mask 28). On 0.1.40 creature `ADD`/`REMOVE`, creature `ENTER_COMBAT`/`LEAVE_COMBAT`/`DIED`/`SPAWN`, gameobject `ADD`/`REMOVE`/`USE`, global item use and player-command events fire for every entry, without wrapping or replacing any C++ AI. A creature or gameobject with a C++ `ScriptName` (a boss, `npc_guard_generic`) gets these events too; only the module's own `forever_lua` and `forever_lua_gameobject` entries are skipped, because those AIs fire the same events themselves, so nothing fires twice.

## Spell, dummy effect and instance hooks (0.1.41)

Built against 0.1.41 the module registers one `GlobalSpellScriptLoader`. The loader answers from the engine's
registration mask: it returns no script at all for a spell nobody scripts (one hash lookup per spell/aura the core
creates), so an unscripted spell pays no hook object. A `RegisterSpellEvent(spell_id, event, fn)` handler receives the
documented arguments after the numeric event id:

- `on_cast`, `on_before_cast`, `on_after_cast`, `on_hit`, `on_after_hit`: `spell`. `on_cast` also gets `skipCheck`,
  which is always `false` here: the core's `SpellScript` hook does not expose `Spell::cast(bool)`.
- `on_check_cast`: `spell`; a returned number overrides the `SpellCastResult`.
- `on_object_area_target`: `spell, effIndex, targets`; the handler changes the targets table in place.
- `on_object_target`: `spell, effIndex, target`; `on_dest_target`: `spell, effIndex, mapId, x, y, z, orientation`, and
  returning those five values overrides the destination.
- `on_effect_launch`, `on_effect_launch_target`, `on_effect_hit`, `on_effect_hit_target`: `spell, effIndex, mode`
  (`mode` is the core's `SpellEffectHandleMode`); `true` prevents the default effect handling.
- `on_effect_calc_absorb`: `spell, attacker, victim, damage, absorb, resist, block, schoolMask, damageType, attackType,
  hitMask, resistAmount, absorbAmount`; returning `resistAmount, absorbAmount` overrides them.
- `on_before_hit`: `spell, missInfo`.
- `on_aura_application`: `aura, auraEff, target, mode, apply`; it fires on apply and on remove, and `true` on apply
  prevents the application. `on_dispel`: `aura, dispeller, dispellerSpellId, removedCharges`.
  `on_periodic_tick`: `aura, auraEff, target` (`true` prevents the tick); `on_periodic_update`: `aura, auraEff`.
- `on_aura_calc_amount`: `aura, auraEff, amount, canBeRecalculated`; returning those two values overrides them.
  `on_calc_periodic`: `aura, auraEff, isPeriodic, amplitude`; returning those two values overrides them.
- `on_check_proc` (`false` prevents the proc) and `on_proc` (`true` prevents default handling):
  `aura, procInfo`.

The spell events run in the state of the spell's map (a map state when `MapStates = 1`, the world state otherwise), never
in the loader. The dummy/script effect events (`SPELL_EFFECT_DUMMY` and `SPELL_EFFECT_SCRIPT_EFFECT`) fire the target's
own family with `caster, spellid, effindex, creature|go|item`: creature `DUMMY_EFFECT` (30), gameobject `DUMMY_EFFECT`
(3, returning `true` stops the default action) and item `DUMMY_EFFECT` (1). They are armed only when a handler for the
family exists, and each is armed only when the spell really has that effect type, so a spell with a dummy effect costs
nothing when nobody scripts that event.

A target-select handler cannot move a target off the spell's map: the `on_object_area_target` table is rebuilt for the
caster's own map instance, and a kept handle of another map (or a `GetPlayerByName` object) is dropped with one warning
per cast; `on_object_target` is not called with an object of another map, and `on_dest_target` refuses a destination map
id other than the caster's. Only the target-hook kinds whose selection category the core accepts are armed (the core
otherwise rejects them and logs a validation error on every cast). A `on_check_cast` number outside the core's
`SpellCastResult` range is ignored with a warning, and the numbers of `on_effect_calc_absorb` and `on_calc_periodic` are
clamped to their integer fields.

With `MapStates = 1`, the loader decides from the world state's registrations (every state loads the same script folder);
a `RegisterSpellEvent` that runs only inside a map-only branch is therefore not attached.

C11 adds `LOAD` (2) and `CHECK_ENCOUNTER` (7) for the Map and Instance families: `RegisterMapEvent(map_id, 2|7, fn)`
(instance maps) and `RegisterInstanceEvent(instance_id, 2|7, fn)`. `LOAD` is queued from the core's create call and runs
in the world update; its `instance_data` argument is the instance save payload string, or `nil` for a fresh instance.
`CHECK_ENCOUNTER` returns `true` only when a handler returned `true`; a `false` (or no handler) keeps the core's own
answer. The core may ask from any thread (instance entry, a spell check), so the hook itself never runs Lua: the world
update runs the handler with the maps idle and publishes its answer per instance, and the hook reads it. The first ask of
an instance therefore reports `false`, and later asks the answer of the last world update (one update of lag). Instance
`INITIALIZE`/`UPDATE`/`PLAYER_ENTER` still need `InstanceScript` forwarding.

Chat is not a hook-gated family: `PlayerScript::OnChat` exists in both supported cores, so player `CHAT`/`WHISPER`/`GROUP_CHAT`/`GUILD_CHAT`/`CHANNEL_CHAT` fire everywhere and a changed message is written back. The hook is void, so a returned `false` cannot block a message (the engine logs that gap once). With C1/C2 on 0.1.40, dungeon and raid maps also get the Map/Instance `CREATURE_CREATE` and `GAMEOBJECT_CREATE` events (and `RegisterInstanceEvent(instance_id, 5|6, fn)`), forwarded from the add hooks; 0.1.41 adds `LOAD` and `CHECK_ENCOUNTER` as described above, while an instance map's `INITIALIZE`/`UPDATE`/`PLAYER_ENTER` still need C11 forwarding.

The remaining AI-only events (creature `RESET` (23), `TARGET_DIED`, waypoints, damage, summons; gameobject `AIUPDATE`/`SPAWN`/`QUEST_*`; item quest/expire/remove) still need the template `ScriptName = 'forever_lua'`, `'forever_lua_gameobject'` or `'forever_lua_item'`.

Shutdown on 0.1.40: the core logs players out before `OnShutdown`, so player `LOGOUT` handlers run during shutdown, and server `SHUTDOWN` (15) sees no players.

Related: [Limits and Core Gaps](../architecture/limits.md), [Bot API](bot-api.md), [Build and Test](../operations/build-and-test.md).
