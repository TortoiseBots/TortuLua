// ForeverLua host side, E6: the event dispatch that only exists when the core has the C1-C4 hooks of
// the maintainers' API specification, section 6. The core adapters in EluHooks.cpp are thin: they turn core objects into plain
// values and call this class, which is game-free and unit-tested on the fake world (tests/test_core_hooks.cpp). Every
// method is a no-op when the running core's Config::coreHooks lacks the hook it needs, so the same tests cover the
// fake host that has the hooks and the one that does not.
#pragma once

#include "EluRouter.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace flh
{
// C1/C2 are notify-only: the module never replaces, wraps or owns a creature or game object AI. A creature with a
// ScriptName keeps its own AI untouched, and the C1 notifications reach Lua for it too (the core calls the hooks for
// every entry); only this module's own forever_lua AI is skipped, because it fires the same events itself. A C++ script's
// AI is never hidden. ADD/REMOVE are not AI events and fire for every creature.

// RegisterCommand claims a command before the core's permission checks when C4 is present (ForeverCore 0.1.40), so the
// engine's own security check is the only one before the script runs. The effective level is max(1, minSecurity): E3
// promised that a minSecurity below 1 changes nothing because every core command slot needed the core's GM permission,
// and the hook path keeps that promise.
struct LuaCommandClaim
{
    bool mine = false;      // the first word is a registered Lua command
    bool allowed = false;   // the player's security reaches the effective level
    size_t index = 0;
    int security = 0;
    int required = 0;
    std::string name;
    std::string tail;
};

LuaCommandClaim claimLuaCommand(std::vector<fl::Engine::LuaCommand> const& commands, std::string_view command,
                                int security);

// True when the ScriptName belongs to this module's own AI: forever_lua for a creature, forever_lua_gameobject for a
// game object. Those AIs already fire the notify-only events themselves (ENTER_COMBAT, LEAVE_COMBAT, DIED, SPAWN, USE),
// so the core hook adapters skip them and nothing fires twice. Every other ScriptName (a C++ boss, npc_guard_generic)
// keeps its AI and still gets the hook events. Names are compared exactly, case-sensitively, as ObjectMgr stores them.
bool ownsNotifyEvents(std::string_view scriptName, bool gameObject);

// C11 CHECK_ENCOUNTER's published answer. The core calls OnInstanceEncounterCheck on whatever thread asks (instance
// entry, a spell check) and the answer must be ready then. Running Lua there would hand that thread the map's objects and
// take the map state's Lua lock on a thread that is not the map's. So the hook only reads a value the module published:
// the world update, where no map thread runs and the maps are idle, runs the registered CHECK handlers of every instance
// the hook has asked about and stores their answer per instance. The hook's own reads and writes are two atomic-like
// operations under this store's small mutex; the Lua handlers run outside it.
//
// One update of lag (COVERAGE documents it): the watch starts when the instance LOADs and lasts until the map is gone, so
// an ask reads the last world update that evaluated the instance; an update with no registered handler publishes false
// (the core's own answer), and the next update picks a handler up as soon as one exists. An ask the core makes in the
// same stack as the map creation (before the instance's first world update), or one for an instance that LOADed before
// the module attached, reports false. A change (an encounter starts or ends) is therefore visible from the second ask
// that follows it in the same world tick.
class InstanceEncounterStates
{
public:
    // The hook's whole interaction: record that `key` was asked (the world update keeps evaluating it from now on) and
    // answer the last published value. False when nothing was published yet.
    bool noteAsked(MapKey key);
    // Start watching `key` without asking (the instance LOAD hook): the world update evaluates its CHECK handlers from
    // this point on, so the first ask that follows reads their answer instead of a default false.
    void watch(MapKey key);
    // The world update: one snapshot of the instances it evaluates this tick.
    std::vector<MapKey> watching() const;
    bool anyWatching() const;
    // The result of one instance's CHECK handlers (`handled`: a handler returned true).
    void publish(MapKey key, bool inProgress);
    // The instance is gone, or nobody listens to its CHECK event any more: forget it.
    void drop(MapKey key);
    void clear();   // tests

private:
    mutable std::mutex _mutex;
    std::map<std::pair<uint32_t, uint32_t>, std::atomic<bool>> _states;
};

InstanceEncounterStates& instanceEncounters();

// Where in its map's life a creature/game object hook runs. EVERY hook event is queued, never run inside the hook (the core
// forbids a synchronous kill, despawn or combat end there; OnCreatureLeaveCombat can run inside the combat-end loop): the
// event waits as plain values by GUID and the map's next update (its own state when MapStates is on) or the world update
// drains it. `creating`: the core is still creating this object's map (MapManager::CreateMap holds its exclusive map lock
// while it loads grids, so the AddWorld hooks of the first creatures arrive before the map is registered): the event goes
// to the creation queue instead and is replayed at the map's first update. `nowMs` is the queues' clock.
struct HookWhen
{
    bool creating = false;
    uint64_t nowMs = 0;
    // The map the object is attached to AT HOOK TIME (the Map it is leaving for a REMOVE, entering for an ADD: a transport
    // crossing maps fires both on its own, one map each). The event is queued under this map and runs in its state; the
    // object's own idea of its map when the handle is built or when the queue drains never routes it. Empty: the handle's.
    std::optional<MapKey> map;
    // The hook-time map is an instance (dungeon or raid) map. C11 forwards its CREATURE_CREATE / GAMEOBJECT_CREATE events
    // (docs 5/6) to the Map and Instance families from the C1/C2 add hooks; a world map has ADD/REMOVE only.
    bool instanced = false;
};

class HookDispatch
{
public:
    using EngineFn = EluRouter::EngineFn;
    explicit HookDispatch(EngineFn engine) : _router(engine), _engine(std::move(engine)) { }

    // C1/C2: every creature/game object added to or removed from the world, with the docs on_add/on_remove and
    // server on_world_delete_* arguments. The hook runs on the map thread but only QUEUES the event (see HookWhen); the Lua
    // handler runs at the next drain, in the subject's map scope, one update later than the core event. The remove hooks
    // run AFTER the object left the world and the core may free it right after: the subject is only a handle (its GUID),
    // the Lua side never gets a pointer, and a handle of an object that is out of the world resolves to nothing: its
    // methods return nothing and cannot touch the object. A queued event whose object is gone at the drain is dropped
    // (except REMOVE).
    void creatureAdded(Subject const& me, HookWhen when = {}) const;
    void creatureRemoved(Subject const& me, HookWhen when = {}) const;
    void gameObjectAdded(Subject const& me, HookWhen when = {}) const;
    void gameObjectRemoved(Subject const& me, HookWhen when = {}) const;

    // C1 notifications (OnCreatureEngage/LeaveCombat/JustDied/Appear): docs ENTER_COMBAT (1), LEAVE_COMBAT (2), DIED (4)
    // and SPAWN (5) for every creature entry, with or without a ScriptName: the core adapters skip only this module's own
    // forever_lua AI, which fires them itself (flh::ownsNotifyEvents). Notify only: a script's return value changes
    // nothing.
    // LeaveCombat fires on EVERY combat end of a living creature in the world (an evade, a scripted end, a pet or
    // guardian whose combat ends, a charm ending), not only on an evade; it can arrive without a matching Engage after a
    // respawn. JustDied may run with the creature already out of the world (its AI despawned it). Appear is for a living
    // creature on spawn or respawn only (not a corpse, not on every AI reset): the docs RESET (23) has no hook and stays
    // a ScriptName event.
    void creatureEngaged(Subject const& me, fl::EventValue target, HookWhen when = {}) const;
    void creatureLeftCombat(Subject const& me, HookWhen when = {}) const;
    void creatureDied(Subject const& me, fl::EventValue killer, HookWhen when = {}) const;
    void creatureAppeared(Subject const& me, HookWhen when = {}) const;
    // C2 use (OnGameObjectUse): docs USE (14), (event, gameobject, player), for every game object except this module's
    // own forever_lua_gameobject AI; notify only, the default action still runs (a script cannot stop the use from here).
    void gameObjectUsed(Subject const& me, fl::EventValue player, HookWhen when = {}) const;

    // PLAYER_EVENT 28 (map change, also fired on a login): the core calls OnMapChanged inside Map::AddPlayerToMap, before a
    // logging-in player is in the core's player table, so no lookup of the GUID works yet (a handler's GetName raised
    // "Player no longer exists"). The event is queued like the creature ones and runs at the drain, with the player
    // resolved by GUID in the map it is in then (a player that moved on is followed to that map's queue). Not a core-hook
    // event: it needs no C1-C4 hook, only the Eluna mode.
    void playerMapChanged(fl::HandleData const& player, HookWhen when = {}) const;

    // C3: a gossip select whose source is a player or an item (ForeverCore 0.1.40). The core has no handler for either
    // source.
    // A player menu is keyed by its menu id, an item menu by the item entry; the object argument is the source.
    fl::EventResult playerGossipSelect(std::optional<MapKey> scope, uint32_t menuId, fl::EventValue player,
                                       fl::EventValue object, uint32_t sender, uint32_t intid,
                                       std::optional<std::string> const& code) const;
    fl::EventResult itemGossipSelect(std::optional<MapKey> scope, uint32_t entry, fl::EventValue player,
                                     fl::EventValue item, uint32_t sender, uint32_t intid,
                                     std::optional<std::string> const& code, uint32_t menuId) const;

    // C4: docs on_command (event, player, command); true = a handler returned false and the core must stop.
    bool playerCommand(std::optional<MapKey> scope, fl::EventValue player, std::string const& command) const;

    // C3: PlayerScript::OnItemUse for every item (ForeverCore 0.1.40): the item USE event and the item gossip HELLO,
    // docs order.
    // True = stop the item use (the core then runs neither the ItemScript nor the item's spell).
    bool itemUse(std::optional<MapKey> scope, uint32_t entry, fl::EventValue player, fl::EventValue item,
                 fl::EventValue target) const;

    // C5: PlayerScript::OnQuestAbandon (ForeverCore 0.1.41): docs QUEST_ABANDON (38), (event, player, quest id). Runs on
    // the player's thread and fires synchronously in its map scope, like OnQuestStatusChange; notify only.
    fl::EventResult questAbandoned(std::optional<MapKey> scope, fl::EventValue player, uint32_t questId) const;

    // C8: PlayerScript::OnAreaTrigger (ForeverCore 0.1.41): docs TRIGGER_ON_TRIGGER (24) for every trigger, enter
    // only (the Lua table has no leave event). Notify only, the hook is void: a trigger whose areatrigger_scripts row
    // names forever_lua_areatrigger is left to that ScriptName, which can return true and skip the core's default.
    void areaTrigger(std::optional<MapKey> scope, fl::EventValue player, uint32_t triggerId) const;
    // True when a trigger's ScriptName is the module's area trigger script (the native hook skips those triggers).
    static bool ownsAreaTriggerScript(std::string_view name);

    // C7: WorldScript::OnGameEventStart/Stop (ForeverCore 0.1.41): docs GAME_EVENT_START (34) / GAME_EVENT_STOP (35),
    // (event, game-event id). Queued for the next world update, never run inside the core hook.
    void gameEvent(uint32_t id, bool started) const;

    // C11: OnInstanceMapLoad (ForeverCore 0.1.41). The docs' LOAD event for the Map family (every instance of the map)
    // and the Instance family (that instance), in the map's scope, one update after the core created it. The instance
    // save data (or nil) is the docs' instance_data argument: this core has no generic InstanceData table, and the hook
    // hands the raw save payload. It also starts the CHECK_ENCOUNTER watch (see InstanceEncounterStates), so the first
    // ask of a loaded instance does not answer a default false for a fight that is already running. No return value.
    void instanceLoaded(uint32_t mapId, uint32_t instanceId, std::optional<std::string> const& saveData) const;
    // C11: OnInstanceEncounterCheck. True = an encounter is running (a handler returned true); false leaves the core's
    // answer (the instance script's own state, when there is one) untouched. Called on whatever thread asks (the world
    // thread, a map thread, a spell check), so it never runs Lua, never opens a MapScope and never takes a Lua lock: it
    // answers from the value the world update published (InstanceEncounterStates, one update of lag) and records the
    // instance so that update keeps evaluating it.
    bool instanceEncounter(uint32_t mapId, uint32_t instanceId) const;
    // C11: the world update (maps idle) recomputes one instance's published CHECK_ENCOUNTER answer. The CHECK handlers run
    // without a MapScope, in the state the instance's events drain in; every change they ask for is queued as usual.
    // False = nobody listens to CHECK_ENCOUNTER (or C11 is missing): the caller publishes false and keeps the instance
    // watched until its map is gone.
    bool refreshInstanceEncounter(uint32_t mapId, uint32_t instanceId) const;

private:
    bool has(fl::CoreHook hook) const;
    void object(HookWhen when, fl::EluKind kind, Subject const& me, uint32_t event, std::vector<fl::EventValue> args,
                bool gone = false) const;
    // One creature/game object add, queued as ONE notification: C11's Map create and Instance create (when the hook-time
    // map is an instance) plus the object's own ADD. The drain checks the object once, so one handler cannot suppress the
    // others by despawning it.
    void objectAdded(HookWhen when, Subject const& me, fl::EluKind kind, uint32_t addEvent, uint32_t createEvent) const;
    void serverEvent(HookWhen when, Subject const& me, uint32_t event, bool gone) const;
    EluRouter _router;
    EngineFn _engine;
};
}  // namespace flh
