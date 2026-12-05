#include "CoreHooks.h"

#include <cctype>
#include <chrono>
#include <utility>

namespace flh
{
using fl::EluKind;
using fl::EventResult;
using fl::EventValue;

namespace
{
bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

std::string lower(std::string_view s)
{
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}
}  // namespace

LuaCommandClaim claimLuaCommand(std::vector<fl::Engine::LuaCommand> const& commands, std::string_view command,
                                int security)
{
    LuaCommandClaim out;
    out.security = security;
    size_t begin = 0;
    while (begin < command.size() && isSpace(command[begin]))
        ++begin;
    if (begin < command.size() && (command[begin] == '.' || command[begin] == '!'))
        ++begin;   // the hook promises the text without its prefix; a forwarded line may still carry it
    size_t end = begin;
    while (end < command.size() && !isSpace(command[end]))
        ++end;
    std::string const name = lower(command.substr(begin, end - begin));
    if (name.empty())
        return out;
    for (size_t i = 0; i < commands.size(); ++i)
    {
        if (lower(commands[i].name) != name)
            continue;
        out.mine = true;
        out.index = i;
        out.name = commands[i].name;
        out.required = std::max(1, commands[i].minSecurity);
        out.allowed = security >= out.required;
        size_t tail = end;
        while (tail < command.size() && isSpace(command[tail]))
            ++tail;
        out.tail.assign(command.substr(tail));
        return out;
    }
    return out;
}

bool ownsNotifyEvents(std::string_view scriptName, bool gameObject)
{
    return scriptName == (gameObject ? "forever_lua_gameobject" : "forever_lua");
}

InstanceEncounterStates& instanceEncounters()
{
    static InstanceEncounterStates store;
    return store;
}

bool InstanceEncounterStates::noteAsked(MapKey key)
{
    std::lock_guard<std::mutex> lock(_mutex);
    // One short lookup under this store's mutex (the per-instance value is an atomic): the world update's Lua calls run
    // outside this lock, and no Lua lock is ever taken here.
    return _states.try_emplace(std::make_pair(key.map, key.instance), false).first->second.load(std::memory_order_relaxed);
}

void InstanceEncounterStates::watch(MapKey key)
{
    std::lock_guard<std::mutex> lock(_mutex);
    // The instance LOAD runs on the world thread that created the map: insert with false (an ask before the next world
    // update answers the core's default). A reused instance id starts from false too: the previous run's answer belongs
    // to a map that is gone.
    _states[std::make_pair(key.map, key.instance)].store(false, std::memory_order_relaxed);
}

std::vector<MapKey> InstanceEncounterStates::watching() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    std::vector<MapKey> out;
    out.reserve(_states.size());
    for (auto const& entry : _states)
        out.push_back(MapKey{entry.first.first, entry.first.second});
    return out;
}

bool InstanceEncounterStates::anyWatching() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return !_states.empty();
}

void InstanceEncounterStates::publish(MapKey key, bool inProgress)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _states.try_emplace(std::make_pair(key.map, key.instance), false).first->second.store(inProgress,
                                                                                          std::memory_order_relaxed);
}

void InstanceEncounterStates::drop(MapKey key)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _states.erase(std::make_pair(key.map, key.instance));
}

void InstanceEncounterStates::clear()
{
    std::lock_guard<std::mutex> lock(_mutex);
    _states.clear();
}

// The Map argument of a map event (docs: Map object), built from the queued key: the hook has no Map pointer to keep.
fl::HandleData mapArgument(MapKey const& key)
{
    fl::HandleData h;
    h.kind = fl::ObjKind::Map;
    h.mapId = key.map;
    h.instanceId = key.instance;
    return h;
}

// The subject as the hook saw it: its handle stamped with the hook-time map (HookWhen::map).
static Subject stamp(Subject s, HookWhen const& when)
{
    if (when.map)
    {
        s.handle.mapId = when.map->map;
        s.handle.instanceId = when.map->instance;
    }
    return s;
}

bool HookDispatch::has(fl::CoreHook hook) const
{
    std::shared_ptr<fl::Engine> e = _engine ? _engine(EluKind::Server, std::nullopt) : nullptr;
    // The whole dispatch is the Eluna mode's: in test mode the state has no Eluna handlers and the core must see no
    // extra work at all.
    return e && e->config().mode == fl::EngineMode::Eluna && fl::hasCoreHook(e->config(), hook);
}

// One creature/game object event of the subject's map. It never runs Lua here: the core forbids a synchronous kill,
// despawn or combat end from these hooks, so the event is queued by GUID (HookQueue, or the creation queue while the map
// is being created) and the map's update or the world update drains it. `gone` marks an event about an object that has
// left the world (REMOVE): it fires although the GUID no longer resolves.
void HookDispatch::object(HookWhen when, EluKind kind, Subject const& me, uint32_t event, std::vector<EventValue> args,
                          bool gone) const
{
    Subject s = me;
    if (when.map)
    {
        s.handle.mapId = when.map->map;       // the hook-time map, never the handle's or the drain-time one
        s.handle.instanceId = when.map->instance;
    }
    if (gone)
        s.handle.removed = true;              // a REMOVE delivers the GUID only: the handle never resolves
    // The arguments were built from the caller's handle: rebuild the subject's own slot from the stamped one.
    for (EventValue& a : args)
        if (auto* h = std::get_if<fl::HandleData>(&a.v))
            if (h->kind == s.handle.kind && h->guid == s.handle.guid)
                *h = s.handle;
    MapKey const key{s.handle.mapId, s.handle.instanceId};
    _router.queueHook(when.creating, key, when.nowMs, kind, s.entry, event, std::move(args), s.handle, !gone);
}

// One queue entry (a part of a core callback's notification).
DeferredEvent queuedPart(EluKind kind, uint32_t entry, uint32_t event, std::vector<EventValue> args)
{
    DeferredEvent ev;
    ev.kind = kind;
    ev.entry = entry;
    ev.event = event;
    ev.args = std::move(args);
    return ev;
}

// C11: the add of a creature or game object, queued as ONE notification: the Map create (every instance of the map) and
// the Instance create (this instance only) when the hook-time map is an instance, then the object's own ADD. The parts run
// under one liveness check (DeferredEvent::extra), so a handler of one cannot suppress the others by despawning the
// object. The docs arguments of the create events are (event, instance_data, map, creature|go); instance_data is nil at
// this core (no generic instance data store). No Lua runs inside the core's add hook.
void HookDispatch::objectAdded(HookWhen when, Subject const& me, EluKind kind, uint32_t addEvent,
                               uint32_t createEvent) const
{
    MapKey const key{me.handle.mapId, me.handle.instanceId};
    std::vector<DeferredEvent> parts;
    if (when.instanced && key.instance != 0)
    {
        std::vector<EventValue> args{EventValue(), EventValue(mapArgument(key)), EventValue(me.handle)};
        if (_router.listening(EluKind::Map, key.map, createEvent, key))
            parts.push_back(queuedPart(EluKind::Map, key.map, createEvent, args));
        if (_router.listening(EluKind::Instance, key.instance, createEvent, key))
            parts.push_back(queuedPart(EluKind::Instance, key.instance, createEvent, std::move(args)));
    }
    if (_router.listening(kind, me, addEvent))
    {
        DeferredEvent add = queuedPart(kind, me.entry, addEvent, {EventValue(me.handle)});
        add.needsObject = true;
        parts.push_back(std::move(add));
    }
    if (parts.empty())
        return;
    DeferredEvent main = std::move(parts.front());
    parts.erase(parts.begin());
    _router.queueHook(when.creating, key, when.nowMs, main.kind, main.entry, main.event, std::move(main.args), me.handle,
                      main.needsObject, false, std::move(parts));
}

// A server event about this subject (on_world_delete_*): the world state, in the subject's map scope; queued the same way.
void HookDispatch::serverEvent(HookWhen when, Subject const& me, uint32_t event, bool gone) const
{
    Subject s = me;
    if (when.map)
    {
        s.handle.mapId = when.map->map;
        s.handle.instanceId = when.map->instance;
    }
    if (gone)
        s.handle.removed = true;
    MapKey const key{s.handle.mapId, s.handle.instanceId};
    _router.queueHook(when.creating, key, when.nowMs, EluKind::Server, 0, event, {EventValue(s.handle)}, std::nullopt,
                      false);
}

void HookDispatch::playerMapChanged(fl::HandleData const& player, HookWhen when) const
{
    std::shared_ptr<fl::Engine> e = _engine ? _engine(EluKind::Server, std::nullopt) : nullptr;
    if (!e || e->config().mode != fl::EngineMode::Eluna || !_router.listening(EluKind::Player, 0, 28))
        return;
    MapKey const key{player.mapId, player.instanceId};
    _router.queueHook(when.creating, key, when.nowMs, EluKind::Player, 0, 28, {EventValue(player)}, player, true, true);   // a map change follows the player
}

void HookDispatch::creatureAdded(Subject const& meIn, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::AllCreature))
        return;
    objectAdded(when, me, EluKind::Creature, 36, 5);   // ADD 36, and C11's CREATURE_CREATE 5 on an instance map
}

void HookDispatch::creatureRemoved(Subject const& meIn, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::AllCreature))
        return;
    if (_router.listening(EluKind::Creature, me, 37))
        object(when, EluKind::Creature, me, 37, {EventValue(me.handle)}, true);
    MapKey const key{me.handle.mapId, me.handle.instanceId};
    if (_router.listening(EluKind::Server, 0, 31, key))
        serverEvent(when, me, 31, true);   // on_world_delete_creature
}

void HookDispatch::gameObjectAdded(Subject const& meIn, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::AllGameObject))
        return;
    objectAdded(when, me, EluKind::GameObject, 12, 6);   // ADD 12, and C11's GAMEOBJECT_CREATE 6 on an instance map
}

void HookDispatch::gameObjectRemoved(Subject const& meIn, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::AllGameObject))
        return;
    if (_router.listening(EluKind::GameObject, me, 13))
        object(when, EluKind::GameObject, me, 13, {EventValue(me.handle)}, true);
    MapKey const key{me.handle.mapId, me.handle.instanceId};
    if (_router.listening(EluKind::Server, 0, 32, key))
        serverEvent(when, me, 32, true);   // on_world_delete_gameobject
}

void HookDispatch::creatureEngaged(Subject const& meIn, EventValue target, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::CreatureEvents) || !_router.listening(EluKind::Creature, me, 1))
        return;
    object(when, EluKind::Creature, me, 1, {EventValue(me.handle), std::move(target)});
}

void HookDispatch::creatureLeftCombat(Subject const& meIn, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::CreatureEvents) || !_router.listening(EluKind::Creature, me, 2))
        return;
    object(when, EluKind::Creature, me, 2, {EventValue(me.handle)});
}

void HookDispatch::creatureDied(Subject const& meIn, EventValue killer, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::CreatureEvents) || !_router.listening(EluKind::Creature, me, 4))
        return;
    object(when, EluKind::Creature, me, 4, {EventValue(me.handle), std::move(killer)});
}

void HookDispatch::creatureAppeared(Subject const& meIn, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::CreatureEvents) || !_router.listening(EluKind::Creature, me, 5))
        return;
    object(when, EluKind::Creature, me, 5, {EventValue(me.handle)});
}

void HookDispatch::gameObjectUsed(Subject const& meIn, EventValue player, HookWhen when) const
{
    Subject const me = stamp(meIn, when);
    if (!has(fl::CoreHook::GameObjectUse) || !_router.listening(EluKind::GameObject, me, 14))
        return;
    object(when, EluKind::GameObject, me, 14, {EventValue(me.handle), std::move(player)});
}

EventResult HookDispatch::playerGossipSelect(std::optional<MapKey> scope, uint32_t menuId, EventValue player,
                                             EventValue object, uint32_t sender, uint32_t intid,
                                             std::optional<std::string> const& code) const
{
    if (!has(fl::CoreHook::GossipSelect))
        return EventResult();
    return _router.playerGossipSelect(scope, menuId, std::move(player), std::move(object), sender, intid, code);
}

EventResult HookDispatch::itemGossipSelect(std::optional<MapKey> scope, uint32_t entry, EventValue player,
                                           EventValue item, uint32_t sender, uint32_t intid,
                                           std::optional<std::string> const& code, uint32_t menuId) const
{
    if (!has(fl::CoreHook::GossipSelect))
        return EventResult();
    return _router.itemGossipSelect(scope, entry, std::move(player), std::move(item), sender, intid, code, menuId);
}

bool HookDispatch::playerCommand(std::optional<MapKey> scope, EventValue player, std::string const& command) const
{
    if (!has(fl::CoreHook::PlayerCommand))
        return false;
    return _router.playerCommand(scope, std::move(player), command).cancel;
}

bool HookDispatch::itemUse(std::optional<MapKey> scope, uint32_t entry, EventValue player, EventValue item,
                           EventValue target) const
{
    if (!has(fl::CoreHook::ItemUse))
        return false;
    return _router.itemUse(scope, entry, std::move(player), std::move(item), std::move(target));
}

EventResult HookDispatch::questAbandoned(std::optional<MapKey> scope, EventValue player, uint32_t questId) const
{
    if (!has(fl::CoreHook::QuestAbandon))
        return EventResult();
    return _router.questAbandoned(scope, std::move(player), questId);
}

void HookDispatch::areaTrigger(std::optional<MapKey> scope, EventValue player, uint32_t triggerId) const
{
    if (!has(fl::CoreHook::AreaTrigger))
        return;
    _router.areaTriggerNotify(scope, std::move(player), triggerId);
}

bool HookDispatch::ownsAreaTriggerScript(std::string_view name)
{
    return name == "forever_lua_areatrigger";
}

void HookDispatch::gameEvent(uint32_t id, bool started) const
{
    if (!has(fl::CoreHook::GameEvents))
        return;
    _router.gameEvent(id, started);
}

namespace
{
uint64_t steadyNowMs()
{
    return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now().time_since_epoch()).count());
}
}  // namespace

void HookDispatch::instanceLoaded(uint32_t mapId, uint32_t instanceId, std::optional<std::string> const& saveData) const
{
    if (!has(fl::CoreHook::InstanceHooks))
        return;
    MapKey const key{mapId, instanceId};
    // Start the CHECK_ENCOUNTER watch here rather than at the first ask: an instance whose encounter is already running
    // when it loads then answers from the first world update after LOAD, not from the first ask plus one update. The
    // update forgets the key again when nobody listens to CHECK_ENCOUNTER.
    instanceEncounters().watch(key);
    // docs: (event, instance_data, map). This core has no generic instance data table; the hook's save payload is the
    // docs' instance_data (nil for a fresh instance).
    std::vector<EventValue> args{EventValue(), mapArgument(key)};
    if (saveData)
        args[0] = EventValue(*saveData);
    std::vector<DeferredEvent> parts;
    auto part = [&](EluKind kind, uint32_t entry) {
        DeferredEvent ev;
        ev.kind = kind;
        ev.entry = entry;
        ev.event = 2;   // LOAD
        ev.args = args;
        return ev;
    };
    if (_router.listening(EluKind::Map, mapId, 2, key))
        parts.push_back(part(EluKind::Map, mapId));
    if (_router.listening(EluKind::Instance, instanceId, 2, key))
        parts.push_back(part(EluKind::Instance, instanceId));
    if (parts.empty())
        return;
    // The hook runs on the world thread that created the map, inside MapManager::CreateMap: queue it, never run Lua
    // there. The world update (a map without a state of its own: every dungeon and raid) drains it; it never waits
    // behind the map's creation queue, whose replay can be postponed to the first player enter (a rejected entry would
    // hold back a CHECK_ENCOUNTER handler the LOAD registers).
    DeferredEvent main = std::move(parts.front());
    parts.erase(parts.begin());
    _router.queueHook(false, key, steadyNowMs(), main.kind, main.entry, main.event, std::move(main.args), std::nullopt,
                      false, false, std::move(parts), false);
}

bool HookDispatch::instanceEncounter(uint32_t mapId, uint32_t instanceId) const
{
    if (!has(fl::CoreHook::InstanceHooks))
        return false;
    // No Lua, no MapScope, no Lua lock: the hook may run on any thread the core asks from, so it answers with what the
    // world update published and asks that update to keep evaluating this instance (one update of lag).
    return instanceEncounters().noteAsked(MapKey{mapId, instanceId});
}

bool HookDispatch::refreshInstanceEncounter(uint32_t mapId, uint32_t instanceId) const
{
    if (!has(fl::CoreHook::InstanceHooks))
        return false;
    MapKey const key{mapId, instanceId};
    // docs: (event, instance_data, map); true = the encounter is in progress. Only a listener needs an evaluation.
    if (!_router.listeningMap(mapId, instanceId, true, 7, 0))
        return false;
    bool const inProgress = _router.mapEventNoScope(mapId, instanceId, 7, {EventValue(), mapArgument(key)}).handled;
    instanceEncounters().publish(key, inProgress);
    return true;
}
}  // namespace flh
