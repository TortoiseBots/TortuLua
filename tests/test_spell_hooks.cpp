// C9/C11/C14 (ForeverCore 0.1.41): the game-free half of the spell loader, the dummy effect events and the instance
// LOAD/CHECK_ENCOUNTER hooks. The core adapters are compiled only against the core; these tests drive the dispatch on
// the fake world, exactly as tests/test_core_hooks.cpp does for C1-C4.
#include "Support.h"

#include "CoreHooks.h"
#include "HookQueue.h"
#include "SpellHooks.h"
#include "engine/GuidText.h"
#include "engine/StateSet.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <future>
#include <limits>
#include <mutex>
#include <optional>
#include <thread>

using namespace fltest;

namespace
{
unsigned const kC1 = static_cast<unsigned>(fl::CoreHook::AllCreature);
unsigned const kC2 = static_cast<unsigned>(fl::CoreHook::AllGameObject);
unsigned const kC1e = static_cast<unsigned>(fl::CoreHook::CreatureEvents);
unsigned const kC2u = static_cast<unsigned>(fl::CoreHook::GameObjectUse);
unsigned const kSpell = static_cast<unsigned>(fl::CoreHook::SpellScripts);
unsigned const kInstance = static_cast<unsigned>(fl::CoreHook::InstanceHooks);

struct SpellRig : Rig
{
    flh::SpellDispatch dispatch;
    flh::EluRouter router;

    explicit SpellRig(unsigned hooks)
        : Rig([hooks](fl::Config& c) {
              c.mode = fl::EngineMode::Eluna;
              c.eventBudget = {0, 0};
              c.commandBudget = {0, 0};
              c.loadBudget = {0, 0};
              c.tickBudgetMs = 0;
              c.coreHooks = hooks;
          }),
          dispatch([this](fl::EluKind, std::optional<flh::MapKey>) { return unowned(e()); }),
          router([this](fl::EluKind, std::optional<flh::MapKey>) { return unowned(e()); })
    {
        flh::hookQueue().clear();
        flh::creationQueue().clear();
        flh::instanceEncounters().clear();
    }
};

fl::HandleData spellHandle(uint32_t instanceId, uint32_t spellId)
{
    fl::HandleData h;
    h.kind = fl::ObjKind::Spell;
    h.mapId = spellId;
    h.instanceId = instanceId;
    return h;
}

fl::HandleData auraHandle(uint32_t instanceId, uint32_t spellId)
{
    fl::HandleData h;
    h.kind = fl::ObjKind::Aura;
    h.mapId = spellId;
    h.instanceId = instanceId;
    return h;
}

fl::HandleData procHandle(uint32_t instanceId, uint32_t spellId)
{
    fl::HandleData h;
    h.kind = fl::ObjKind::ElunaProcInfo;
    h.mapId = spellId;
    h.instanceId = instanceId;
    return h;
}

flh::MapKey const kMap{1, 0};
}  // namespace

TEST_CASE("C14: the loader mask is zero for a spell nobody scripts and names exactly the registered events")
{
    SpellRig rig(kSpell);
    CHECK(rig.dispatch.spellMask(100) == 0);
    CHECK_FALSE(rig.dispatch.anyDummy());

    rig.ok("RegisterSpellEvent(100, 1, function() end)\n"
           "RegisterSpellEvent(100, 6, function() end)\n"
           "RegisterSpellEvent(100, 22, function() end)");
    uint32_t const mask = rig.dispatch.spellMask(100);
    CHECK((mask & (1u << 1)) != 0);
    CHECK((mask & (1u << 6)) != 0);
    CHECK((mask & (1u << 22)) != 0);
    CHECK((mask & (1u << 2)) == 0);
    CHECK(rig.dispatch.spellMask(101) == 0);   // a different spell pays nothing

    // A core without the loader bit (0.1.40) still registers, but the adapter is compiled out; the engine mask itself
    // is only what the loader reads.
    SpellRig old(kC1 | kC2);
    old.ok("RegisterSpellEvent(100, 1, function() end)");
    CHECK(old.dispatch.spellMask(100) != 0);   // the registry is engine-side; the adapter is what is compiled out
}

TEST_CASE("C14: event arguments, casts and transient objects across two handlers of one dispatch")
{
    SpellRig rig(kSpell);
    rig.host.spellInfo(100);
    fl::HandleData const spell = spellHandle(1, 100);
    rig.ok("log = {} kept = nil\n"
           "RegisterSpellEvent(100, 1, function(e, s, skip) kept = s log[#log+1] = e .. ':' .. s:GetEntry() .. ':' .. "
           "tostring(skip) end)\n"
           "RegisterSpellEvent(100, 1, function(e, s) log[#log+1] = e .. ':' .. kept:GetEntry() end)");

    rig.host.spells[1].id = 100;   // the registering chunk's endLuaCall clears the fake's transient store
    std::vector<fl::EventValue> args{fl::EventValue(spell), fl::EventValue(false)};
    fl::EventResult r = rig.dispatch.spell(100, 1, args, kMap);
    CHECK(r.calls == 2);
    // The second handler sees the object the first handler kept: the transient store lives for the whole dispatch, not
    // for one handler.
    CHECK(rig.ok("return table.concat(log, ',')") == "1:100:false,1:100");

    // After the dispatch the handle is stale, as the docs promise for transient objects.
    rig.host.spells.clear();   // the fake clears its store in endLuaCall; the real store was cleared by our dispatch
    CHECK(rig.run("return kept:GetEntry()").ok == false);
}

TEST_CASE("C14: the documented return conventions reach the hook result")
{
    SpellRig rig(kSpell);
    rig.ok("RegisterSpellEvent(100, 8, function() return false end)\n"    // CHECK_PROC: false prevents
           "RegisterSpellEvent(100, 10, function() return 42 end)\n"    // CHECK_CAST: a SpellCastResult
           "RegisterSpellEvent(100, 6, function() return 70, true end)\n"   // AURA_CALC_AMOUNT: two values
           "RegisterSpellEvent(100, 9, function() return true end)");   // PROC: true prevents the default
    std::vector<fl::EventValue> args;
    CHECK(rig.dispatch.spell(100, 8, args, kMap).cancel);
    CHECK(rig.dispatch.spell(100, 10, args, kMap).hasValue);
    CHECK(rig.dispatch.spell(100, 10, args, kMap).value == 42);
    fl::EventResult calc = rig.dispatch.spell(100, 6, args, kMap);
    REQUIRE(calc.values.size() == 2);
    CHECK(std::get<int64_t>(calc.values[0].v) == 70);
    CHECK(std::get<bool>(calc.values[1].v));
    CHECK(rig.dispatch.spell(100, 9, args, kMap).handled);
}

TEST_CASE("C14: a target-select handler changes the targets table in place")
{
    SpellRig rig(kSpell);
    fl::HandleData const first = FakeHost::creature(1, 1);
    fl::HandleData const second = FakeHost::creature(2, 1);
    rig.host.add(first, fl::ObjectInfo());
    rig.host.add(second, fl::ObjectInfo());
    rig.ok("RegisterSpellEvent(100, 13, function(e, s, eff, targets) table.remove(targets, 1) end)");

    auto targets = std::make_shared<fl::EventList>();
    targets->items = {fl::EventValue(first), fl::EventValue(second)};
    std::vector<fl::EventValue> args{fl::EventValue(spellHandle(1, 100)), fl::EventValue(0), fl::EventValue(targets)};
    rig.dispatch.spell(100, 13, args, kMap);
    auto const* after = std::get_if<std::shared_ptr<fl::EventList>>(&args[2].v);
    REQUIRE(after != nullptr);
    REQUIRE((*after)->items.size() == 1);
    auto const* kept = std::get_if<fl::HandleData>(&(*after)->items[0].v);
    REQUIRE(kept != nullptr);
    CHECK(kept->guid == second.guid);
}

TEST_CASE("C14: a target list keeps only live objects of the spell's own map instance")
{
    fl::HandleData const here = FakeHost::creature(1, 4, 7);
    fl::HandleData const otherInstance = FakeHost::creature(2, 4, 8);
    fl::HandleData const otherMap = FakeHost::creature(3, 5, 7);
    fl::HandleData const gone = FakeHost::creature(4, 4, 7);
    std::vector<fl::EventValue> const items{fl::EventValue(here), fl::EventValue(int64_t(42)),
                                            fl::EventValue(otherInstance), fl::EventValue(otherMap),
                                            fl::EventValue(gone), fl::EventValue(here)};
    auto resolve = [&gone](fl::HandleData const& h) -> std::optional<flh::MapKey> {
        if (h == gone)
            return std::nullopt;   // out of the world
        return flh::MapKey{h.mapId, h.instanceId};
    };
    flh::SpellTargets const kept = flh::spellTargetsOnMap(items, flh::MapKey{4, 7}, resolve);
    REQUIRE(kept.kept.size() == 2);   // the same object twice is kept twice, in order
    CHECK(kept.kept[0] == here);
    CHECK(kept.kept[1] == here);
    CHECK(kept.dropped == 4);   // the number, the other instance, the other map and the gone object
    // A spell whose caster is not in the world has no map: nothing survives.
    flh::SpellTargets const none = flh::spellTargetsOnMap(items, std::nullopt, resolve);
    CHECK(none.kept.empty());
    CHECK(none.dropped == items.size());
}

TEST_CASE("C14: the final area-target list re-checks the map after the handler ran (a player may have moved)")
{
    fl::HandleData const stayed = FakeHost::creature(1, 4, 7);
    fl::HandleData const player = FakeHost::player(2, 4, 7);
    fl::HandleData const gone = FakeHost::creature(3, 4, 7);
    // The handler ran between the two checks: the player was teleported to another instance of the same map.
    auto current = [&](fl::HandleData const& h) -> std::optional<flh::MapKey> {
        if (h == player)
            return flh::MapKey{4, 8};
        if (h == gone)
            return std::nullopt;   // despawned while the handler ran
        return flh::MapKey{h.mapId, h.instanceId};
    };
    flh::SpellTargets const live = flh::recheckTargets({stayed, player, gone}, flh::MapKey{4, 7}, current);
    REQUIRE(live.kept.size() == 1);
    CHECK(live.kept[0] == stayed);
    CHECK(live.dropped == 2);
    // A spell whose caster left the world has no map: nothing survives, whatever the handles say.
    flh::SpellTargets const none = flh::recheckTargets({stayed}, std::nullopt, current);
    CHECK(none.kept.empty());
    CHECK(none.dropped == 1);
    // A non-player handle of another map never gets here, but the check is safe on any list.
    fl::HandleData const foreign = FakeHost::creature(4, 5, 7);
    flh::SpellTargets const mixed = flh::recheckTargets({foreign, stayed}, flh::MapKey{4, 7}, current);
    REQUIRE(mixed.kept.size() == 1);
    CHECK(mixed.kept[0] == stayed);
    CHECK(mixed.dropped == 1);
}

TEST_CASE("C14: a foreign-map target handle never reaches the resolver")
{
    // The spy stands in for the host's store lookup (findMap + the map's object store): a handle that names another
    // map must be refused from the handle alone, before the resolver runs on this thread.
    fl::HandleData const here = FakeHost::creature(1, 4, 7);
    fl::HandleData const otherInstance = FakeHost::creature(2, 4, 8);
    fl::HandleData const otherMap = FakeHost::creature(3, 5, 7);
    fl::HandleData const otherObject = FakeHost::gameObject(4, 5, 7);
    fl::HandleData const otherCorpse = FakeHost::corpse(5, 6, 9);
    fl::HandleData const player = FakeHost::player(6, 9, 9);   // a player handle may be stale: always asked
    std::vector<fl::HandleData> asked;
    auto spy = [&asked](fl::HandleData const& h) -> std::optional<flh::MapKey> {
        asked.push_back(h);
        return flh::MapKey{h.mapId, h.instanceId};
    };
    std::vector<fl::EventValue> const items{fl::EventValue(otherInstance), fl::EventValue(otherMap),
                                            fl::EventValue(otherObject), fl::EventValue(otherCorpse),
                                            fl::EventValue(player), fl::EventValue(here)};
    flh::SpellTargets const kept = flh::spellTargetsOnMap(items, flh::MapKey{4, 7}, spy);
    // Only the object of the spell's map and the player were resolved; the player's own map refuses it afterwards.
    REQUIRE(asked.size() == 2);
    CHECK(asked[0] == player);
    CHECK(asked[1] == here);
    REQUIRE(kept.kept.size() == 1);
    CHECK(kept.kept[0] == here);
    CHECK(kept.dropped == items.size() - 1);

    // A player the host's record places on the spell's map is kept, even though its handle was made on another map.
    std::vector<fl::HandleData> moved;
    auto record = [&moved](fl::HandleData const& h) -> std::optional<flh::MapKey> {
        moved.push_back(h);
        if (h.kind == fl::ObjKind::Player)
            return flh::MapKey{4, 7};
        return flh::MapKey{h.mapId, h.instanceId};
    };
    std::vector<fl::EventValue> const withPlayer{fl::EventValue(player), fl::EventValue(otherMap)};
    flh::SpellTargets const joined = flh::spellTargetsOnMap(withPlayer, flh::MapKey{4, 7}, record);
    REQUIRE(joined.kept.size() == 1);
    CHECK(joined.kept[0] == player);
    CHECK(joined.dropped == 1);
    REQUIRE(moved.size() == 1);   // only the player: the foreign creature never reached the record lookup
    CHECK(moved[0] == player);
}

TEST_CASE("C14: the target-hook kinds mirror the core's selection-category rules")
{
    using flh::TargetCategory;
    using flh::TargetHookKind;
    using flh::TargetObject;
    using flh::TargetReference;
    auto fits = [](TargetCategory category, TargetObject object, TargetReference reference, TargetHookKind kind) {
        return flh::targetHookFits(category, object, reference, kind);
    };
    // CHANNEL (SINGLE): the object and destination hooks, never the area hook.
    CHECK(fits(TargetCategory::Channel, TargetObject::Other, TargetReference::Other, TargetHookKind::Object));
    CHECK(fits(TargetCategory::Channel, TargetObject::Other, TargetReference::Other, TargetHookKind::Destination));
    CHECK_FALSE(fits(TargetCategory::Channel, TargetObject::Other, TargetReference::Other, TargetHookKind::Area));
    // NEARBY (BOTH): every kind.
    for (TargetHookKind kind : {TargetHookKind::Area, TargetHookKind::Object, TargetHookKind::Destination})
        CHECK(fits(TargetCategory::Nearby, TargetObject::Other, TargetReference::Other, kind));
    // CONE and RECT: the area hook only.
    for (TargetCategory category : {TargetCategory::Cone, TargetCategory::Rect})
    {
        CHECK(fits(category, TargetObject::Other, TargetReference::Other, TargetHookKind::Area));
        CHECK_FALSE(fits(category, TargetObject::Other, TargetReference::Other, TargetHookKind::Object));
        CHECK_FALSE(fits(category, TargetObject::Other, TargetReference::Other, TargetHookKind::Destination));
    }
    // AREA: the area hook; a UNIT_AND_DEST target also fits the destination hook.
    CHECK(fits(TargetCategory::Area, TargetObject::Other, TargetReference::Other, TargetHookKind::Area));
    CHECK_FALSE(fits(TargetCategory::Area, TargetObject::Other, TargetReference::Other, TargetHookKind::Object));
    CHECK_FALSE(fits(TargetCategory::Area, TargetObject::Other, TargetReference::Other, TargetHookKind::Destination));
    CHECK(fits(TargetCategory::Area, TargetObject::UnitAndDest, TargetReference::Other, TargetHookKind::Destination));
    CHECK_FALSE(fits(TargetCategory::Area, TargetObject::UnitAndDest, TargetReference::Other, TargetHookKind::Object));
    // DEFAULT: SRC fits nothing, DEST fits the destination hook, a caster reference the object and destination hooks, a
    // target reference every kind.
    CHECK_FALSE(fits(TargetCategory::Default, TargetObject::Src, TargetReference::Caster, TargetHookKind::Object));
    CHECK(fits(TargetCategory::Default, TargetObject::Dest, TargetReference::Other, TargetHookKind::Destination));
    CHECK_FALSE(fits(TargetCategory::Default, TargetObject::Dest, TargetReference::Other, TargetHookKind::Area));
    CHECK(fits(TargetCategory::Default, TargetObject::Other, TargetReference::Caster, TargetHookKind::Object));
    CHECK(fits(TargetCategory::Default, TargetObject::Other, TargetReference::Caster, TargetHookKind::Destination));
    CHECK_FALSE(fits(TargetCategory::Default, TargetObject::Other, TargetReference::Caster, TargetHookKind::Area));
    for (TargetHookKind kind : {TargetHookKind::Area, TargetHookKind::Object, TargetHookKind::Destination})
        CHECK(fits(TargetCategory::Default, TargetObject::Other, TargetReference::Target, kind));
    // An unknown category fits nothing.
    CHECK_FALSE(fits(TargetCategory::Other, TargetObject::Other, TargetReference::Target, TargetHookKind::Area));
}

TEST_CASE("C14: an effect hook is registered only for an effect the spell has")
{
    // SPELL_EFFECT_DUMMY = 3, SPELL_EFFECT_SCRIPT_EFFECT = 77 and SPELL_EFFECT_ANY = 65535 in the pinned core.
    constexpr uint32_t kAny = 65535;
    CHECK(flh::effectHookFits(3, kAny, {3}));
    CHECK_FALSE(flh::effectHookFits(77, kAny, {3}));
    CHECK_FALSE(flh::effectHookFits(3, kAny, {77, 6}));
    CHECK(flh::effectHookFits(77, kAny, {3, 77}));
    // SPELL_EFFECT_ANY: every slot with a nonzero effect, none when the spell has no (live) effect at all.
    CHECK(flh::effectHookFits(kAny, kAny, {3}));
    CHECK(flh::effectHookFits(kAny, kAny, {0, 77}));
    CHECK_FALSE(flh::effectHookFits(kAny, kAny, {0}));
    CHECK_FALSE(flh::effectHookFits(kAny, kAny, {0, 0}));
    CHECK_FALSE(flh::effectHookFits(kAny, kAny, {}));
    // Zero is SPELL_EFFECT_NONE, a concrete name: it fits only an empty effect slot.
    CHECK(flh::effectHookFits(0, kAny, {0}));
    CHECK_FALSE(flh::effectHookFits(0, kAny, {3}));
}

TEST_CASE("C14: a handler's double is clamped into the integer field it overrides")
{
    CHECK(flh::clampToUint32(-1.0) == 0);
    CHECK(flh::clampToUint32(std::numeric_limits<double>::quiet_NaN()) == 0);
    CHECK(flh::clampToUint32(42.9) == 42);
    CHECK(flh::clampToUint32(1e300) == (std::numeric_limits<uint32_t>::max)());
    CHECK(flh::clampToInt32(-1e300) == (std::numeric_limits<int32_t>::min)());
    CHECK(flh::clampToInt32(1e300) == (std::numeric_limits<int32_t>::max)());
    CHECK(flh::clampToInt32(std::numeric_limits<double>::quiet_NaN()) == 0);
    CHECK(flh::clampToInt32(-7.9) == -7);
}

TEST_CASE("C9: the dummy effect reaches the creature, game object and item families")
{
    SpellRig rig(kSpell | kC1 | kC2);
    CHECK_FALSE(rig.dispatch.anyDummy());
    rig.ok("log = {}\n"
           "RegisterCreatureEvent(77, 30, function(e, caster, spell, eff, creature) log[#log+1] = 'c' .. e .. ':' .. "
           "spell .. ':' .. eff .. ':' .. creature:GetGUIDLow() end)\n"
           "RegisterGameObjectEvent(88, 3, function(e, caster, spell, eff, go) log[#log+1] = 'g' .. e .. ':' .. "
           "go:GetGUIDLow() return true end)\n"
           "RegisterItemEvent(3, 1, function(e, caster, spell, eff, item) log[#log+1] = 'i' .. e end)");
    CHECK(rig.dispatch.anyDummy());

    fl::HandleData const caster = FakeHost::creature(5, 1);
    fl::HandleData const creature = FakeHost::creature(1, 1, 0, 77);
    fl::HandleData const go = FakeHost::gameObject(2, 1, 0, 88);
    fl::HandleData const item = FakeHost::item(3);
    rig.host.add(caster, fl::ObjectInfo());
    rig.host.add(creature, fl::ObjectInfo());
    rig.host.add(go, fl::ObjectInfo());
    rig.host.add(item, fl::ObjectInfo());

    std::vector<fl::EventValue> dummyCreature{fl::EventValue(caster), fl::EventValue(100), fl::EventValue(1),
                                              fl::EventValue(creature)};
    CHECK_FALSE(rig.dispatch.dummy(fl::EluKind::Creature, flh::Subject{creature, 77}, 30, std::move(dummyCreature),
                                   kMap)
                    .handled);
    std::vector<fl::EventValue> dummyGo{fl::EventValue(caster), fl::EventValue(100), fl::EventValue(2),
                                       fl::EventValue(go)};
    CHECK(rig.dispatch.dummy(fl::EluKind::GameObject, flh::Subject{go, 88}, 3, std::move(dummyGo), kMap).handled);
    std::vector<fl::EventValue> dummyItem{fl::EventValue(caster), fl::EventValue(100), fl::EventValue(0),
                                         fl::EventValue(item)};
    CHECK_FALSE(rig.dispatch.dummy(fl::EluKind::Item, flh::Subject{item, 3}, 1, std::move(dummyItem), kMap).handled);
    CHECK(rig.ok("return table.concat(log, ',')") == "c30:100:1:1,g3:2,i1");

    // No dummy handler at all: the loader attaches nothing.
    rig.ok("ClearCreatureEvents() ClearGameObjectEvents() ClearItemEvents()");
    CHECK_FALSE(rig.dispatch.anyDummy());
}

TEST_CASE("C9: a unique-creature dummy handler alone arms the dummy hook")
{
    SpellRig rig(kSpell | kC1 | kC2);
    fl::HandleData const caster = FakeHost::creature(5, 1);
    fl::HandleData const creature = FakeHost::creature(1, 1, 0, 77);
    rig.host.add(caster, fl::ObjectInfo());
    rig.host.add(creature, fl::ObjectInfo());
    REQUIRE_FALSE(rig.dispatch.anyDummy());
    // The only dummy listener is one unique creature: the arming index must see it, or the family is never hooked and the
    // handler would start firing only once an unrelated entry-based dummy handler is registered.
    rig.ok("log = '' RegisterUniqueCreatureEvent('" + fl::guidText(creature.guid) +
           "', 0, 30, function(e, caster, spell, eff, c) log = log .. 'u' return true end)");
    CHECK(rig.dispatch.anyDummy());
    std::vector<fl::EventValue> args{fl::EventValue(caster), fl::EventValue(100), fl::EventValue(1),
                                     fl::EventValue(creature)};
    rig.dispatch.dummy(fl::EluKind::Creature, flh::Subject{creature, 77}, 30, std::move(args), kMap);
    CHECK(rig.ok("return log") == "u");
}

TEST_CASE("C11: instance LOAD queues the save payload; CHECK_ENCOUNTER answers what the world update published")
{
    SpellRig rig(kInstance);
    flh::HookDispatch hooks([&rig](fl::EluKind, std::optional<flh::MapKey>) { return unowned(rig.e()); });
    rig.host.instancedMaps.insert(30);
    rig.ok("log = {}\n"
           "RegisterMapEvent(30, 2, function(e, data, m) log[#log+1] = 'map' .. e .. ':' .. tostring(data) .. ':' .. "
           "m:GetInstanceId() end)\n"
           "RegisterInstanceEvent(5, 2, function(e, data, m) log[#log+1] = 'inst' .. e .. ':' .. tostring(data) .. "
           "':' .. m:GetMapId() end)");

    hooks.instanceLoaded(30, 5, std::string("payload"));
    CHECK(rig.ok("return #log") == "0");   // the hook only queues; no Lua runs in it
    CHECK(flh::hookQueue().size() == 1);   // one core callback, two parts
    CHECK(rig.router.drainHooks(flh::MapKey{30, 5}) == 1);
    CHECK(rig.ok("return table.concat(log, ',')") == "map2:payload:5,inst2:payload:30");

    // A fresh instance has no save data: instance_data is nil, not "".
    rig.ok("log = {}");
    hooks.instanceLoaded(30, 6, std::nullopt);
    rig.router.drainHooks(flh::MapKey{30, 6});
    CHECK(rig.ok("return table.concat(log, ',')") == "map2:nil:6");

    // CHECK_ENCOUNTER never runs Lua in the hook: the answer is what the world update (refreshInstanceEncounter, called
    // from the world tick) published; an ask records the instance too, in case the load did not.
    rig.ok("log = {}");
    CHECK_FALSE(hooks.instanceEncounter(30, 5));   // nothing published yet: the core's own answer stays
    CHECK(rig.ok("return #log") == "0");           // the hook ran no handler
    rig.ok("RegisterMapEvent(30, 7, function(e, data, m) log[#log+1] = 'check' return true end)");
    CHECK_FALSE(hooks.instanceEncounter(30, 5));   // still the published value: one update of lag
    CHECK(rig.ok("return #log") == "0");
    CHECK(flh::instanceEncounters().anyWatching());   // the LOAD marked the instance for the update
    CHECK(hooks.refreshInstanceEncounter(30, 5));     // the world update runs the handler
    CHECK(rig.ok("return #log") == "1");
    CHECK(hooks.instanceEncounter(30, 5));
    // The instance family is keyed by the instance id; a handler that turns false clears the published answer.
    rig.ok("ClearMapEvents(30, 7)");
    rig.ok("RegisterInstanceEvent(5, 7, function(e, data, m) return false end)");
    CHECK(hooks.refreshInstanceEncounter(30, 5));
    CHECK_FALSE(hooks.instanceEncounter(30, 5));
    CHECK_FALSE(hooks.instanceEncounter(30, 6));
    // Nobody listens any more: the update forgets the instance instead of publishing a stale answer.
    rig.ok("ClearInstanceEvents(5, 7)");
    CHECK_FALSE(hooks.refreshInstanceEncounter(30, 5));
    CHECK_FALSE(hooks.instanceEncounter(30, 5));
}

TEST_CASE("C11: the CHECK_ENCOUNTER watch starts at instance LOAD and outlives an update with no handler")
{
    SpellRig rig(kInstance);
    flh::HookDispatch hooks([&rig](fl::EluKind, std::optional<flh::MapKey>) { return unowned(rig.e()); });
    rig.host.instancedMaps.insert(30);
    // A fight is already running when the instance loads: only the CHECK handler exists (no LOAD listener).
    rig.ok("log = {}\n"
           "RegisterInstanceEvent(5, 7, function(e, data, m) log[#log+1] = 'check' return true end)");
    CHECK_FALSE(flh::instanceEncounters().anyWatching());

    hooks.instanceLoaded(30, 5, std::nullopt);
    // The load started the watch (no ask has come yet) and queued no LOAD notification (nobody listens to LOAD).
    CHECK(flh::hookQueue().size() == 0);
    std::vector<flh::MapKey> const watched = flh::instanceEncounters().watching();
    REQUIRE(watched.size() == 1);
    CHECK(watched.front().map == 30);
    CHECK(watched.front().instance == 5);
    CHECK_FALSE(hooks.instanceEncounter(30, 5));   // before the first update: the core's own answer stays

    // The world update after the load evaluates the instance; the first ask that follows reads the running fight, one
    // ask earlier than when the ask itself had to start the watch.
    CHECK(hooks.refreshInstanceEncounter(30, 5));
    CHECK(hooks.instanceEncounter(30, 5));
    CHECK(rig.ok("return #log") == "1");

    // An instance whose CHECK handler is gone (a script reload, or a handler registered only later) resets to false
    // without losing the watch: a handler a LOAD runs in a later tick is seen by the next update, not by the ask that
    // would have to restart the watch.
    rig.ok("ClearInstanceEvents(5, 7)");
    CHECK_FALSE(hooks.refreshInstanceEncounter(30, 5));
    flh::instanceEncounters().publish(flh::MapKey{30, 5}, false);   // what refreshInstanceEncounters does for it
    CHECK(flh::instanceEncounters().watching().size() == 1);
    rig.ok("RegisterMapEvent(30, 2, function(e, data, m) RegisterInstanceEvent(5, 7, function() return true end) end)");
    hooks.instanceLoaded(30, 5, std::nullopt);   // a reloaded instance re-runs LOAD on the same key
    rig.router.drainHooks(flh::MapKey{30, 5});   // the queued LOAD registers the CHECK handler
    CHECK(hooks.refreshInstanceEncounter(30, 5));   // the same tick's update now sees it
    CHECK(hooks.instanceEncounter(30, 5));

    // Several world updates before the first ask: the handler stays (it has no shot budget), so the ask still sees the
    // fight. A shot count on CHECK_ENCOUNTER is refused: background evaluations would spend it.
    for (int i = 0; i < 5; ++i)
        CHECK(hooks.refreshInstanceEncounter(30, 5));
    CHECK(hooks.instanceEncounter(30, 5));
    fl::CallResult const refused = rig.run("RegisterInstanceEvent(5, 7, function() return true end, 1)");
    REQUIRE_FALSE(refused.ok);
    CHECK(refused.error.find("CHECK_ENCOUNTER (7) has no shot count") != std::string::npos);
    CHECK(rig.run("RegisterMapEvent(30, 7, function() return true end, 1)").ok == false);
    // 2^32 narrows to zero: the refusal checks the value before narrowing, or it would install an unlimited handler.
    CHECK(rig.run("RegisterInstanceEvent(5, 7, function() return true end, 4294967296)").ok == false);

    // A LOAD that arrives while the map's creation queue waits for its replay (a creature hook opened one during
    // CreateMap) goes to the hook queue, not behind that queue: the next world update runs it, not the first player
    // enter (which a rejected entry would postpone).
    rig.ok("RegisterInstanceEvent(9, 2, function(e, data, m) log[#log+1] = 'load9' end)");
    flh::DeferredEvent creation;
    creation.kind = fl::EluKind::Creature;
    creation.entry = 77;
    creation.event = 23;
    REQUIRE(flh::creationQueue().deferCreation(flh::MapKey{30, 9}, creation, 1));
    hooks.instanceLoaded(30, 9, std::nullopt);
    CHECK(flh::creationQueue().pending(flh::MapKey{30, 9}));
    CHECK(flh::creationQueue().size() == 1);   // the LOAD did not join the creation queue
    CHECK(flh::hookQueue().size() == 1);
    CHECK(rig.router.drainHooks(flh::MapKey{30, 9}) == 1);
    CHECK(rig.ok("return log[#log]") == "load9");
    flh::creationQueue().drop(flh::MapKey{30, 9});
}

TEST_CASE("C11: CHECK_ENCOUNTER answers while another thread holds the Lua lock")
{
    SpellRig rig(kInstance);
    flh::HookDispatch hooks([&rig](fl::EluKind, std::optional<flh::MapKey>) { return unowned(rig.e()); });
    rig.host.instancedMaps.insert(30);

    std::mutex mutex;
    std::condition_variable cv;
    bool inside = false, release = false;
    rig.host.onGameCall = [&](fl::HandleData const&, std::string const& op, std::vector<fl::EventValue> const&,
                              std::vector<fl::EventValue>& out) {
        if (op != "object.getScale")
            return false;
        std::unique_lock<std::mutex> lock(mutex);
        inside = true;
        cv.notify_all();
        cv.wait(lock, [&] { return release; });
        out.clear();
        return true;
    };
    fl::HandleData const player = FakeHost::player(3, 30, 5);
    rig.host.add(player, fl::ObjectInfo());
    rig.ok("RegisterPlayerEvent(3, function(ev, p) p:GetScale() end)");
    std::thread runner([&] {
        flh::MapScope scope(30, 5);   // a map thread of the instance
        rig.e().emitEluna(fl::EluKind::Player, 0, 3, {fl::EventValue(player)});
    });
    {
        std::unique_lock<std::mutex> lock(mutex);
        cv.wait(lock, [&] { return inside; });
    }
    // The handler holds the Lua lock and is stuck. The hook must still answer at once: it only reads the published value.
    auto answer = std::async(std::launch::async, [&] { return hooks.instanceEncounter(30, 5); });
    bool const ready = answer.wait_for(std::chrono::seconds(5)) == std::future_status::ready;
    {
        std::lock_guard<std::mutex> lock(mutex);
        release = true;
    }
    cv.notify_all();
    runner.join();
    REQUIRE(ready);
    CHECK_FALSE(answer.get());
}

TEST_CASE("C11: without the instance hooks a LOAD/CHECK event is refused at registration")
{
    SpellRig rig(kC1 | kC2);
    rig.host.instancedMaps.insert(30);
    CHECK_FALSE(rig.run("RegisterInstanceEvent(5, 2, function() end)").ok);
    CHECK(rig.run("RegisterInstanceEvent(5, 7, function() end)").error.find("needs core hook C11") !=
          std::string::npos);
    CHECK_FALSE(rig.run("RegisterMapEvent(30, 2, function() end)").ok);
    CHECK_FALSE(rig.run("RegisterMapEvent(30, 7, function() end)").ok);
    // The create events still work through C1/C2.
    rig.ok("RegisterInstanceEvent(5, 5, function() end)\n"
           "RegisterMapEvent(30, 6, function() end)");
    // A world map never gets the instance LOAD; the registration is accepted for compatibility and says so.
    rig.ok("RegisterMapEvent(0, 2, function() end)");
    CHECK(rig.host.logContains("map LOAD needs core hook C11"));
}

TEST_CASE("C14: an emit that finds no handler still ends the call that created its handle")
{
    SpellRig rig(kSpell);
    rig.host.spells[5].id = 999;   // a handle in the fake store, as the adapter would have created it
    int const before = rig.host.endLuaCalls;
    std::vector<fl::EventValue> args{fl::EventValue(spellHandle(5, 999)), fl::EventValue(false)};
    fl::EventResult const r = rig.e().emitEluna(fl::EluKind::Spell, 999, 1, args);   // nobody scripts it
    CHECK(r.calls == 0);
    CHECK(rig.host.endLuaCalls == before + 1);
    CHECK(rig.host.spells.empty());
}

TEST_CASE("C14: a call that ends in one engine keeps another engine's live transient handles")
{
    SpellRig rig(kSpell);
    fl::Engine other(rig.host, rig.cfg);   // a second state on the same host, as a second map state is

    std::promise<void> aBlocked;
    std::promise<void> bEnded;
    auto aBlockedF = aBlocked.get_future();
    auto bEndedF = bEnded.get_future();
    std::atomic<bool> blockedOnce{false};
    rig.host.onGameCall = [&aBlocked, &bEndedF, &blockedOnce](fl::HandleData const& self, std::string const& op,
                                                             std::vector<fl::EventValue> const&,
                                                             std::vector<fl::EventValue>&)
    {
        if (self.kind == fl::ObjKind::Spell && op == "spell.getDuration" && !blockedOnce.exchange(true))
        {
            aBlocked.set_value();   // A owns the spell handle and is still inside its dispatch
            bEndedF.wait_for(std::chrono::seconds(5));   // B starts and ends its own call meanwhile
        }
        return false;
    };
    rig.ok("RegisterSpellEvent(4242, 1, function(e, s) kept = s s:GetEntry() s:GetDuration() after = kept:GetEntry() "
           "end)");
    rig.host.spells[1].id = 4242;   // the handle the spell event carries (after the registering chunk's endLuaCall)

    bool aRan = false, bRan = false;
    std::thread a([&] {
        std::vector<fl::EventValue> args{fl::EventValue(spellHandle(1, 4242)), fl::EventValue(false)};
        rig.e().emitEluna(fl::EluKind::Spell, 4242, 1, args);
        aRan = true;
    });
    std::thread b([&] {
        // Wait until A has claimed the handle, so B's own start cannot end an ownerless entry first.
        if (aBlockedF.wait_for(std::chrono::seconds(5)) != std::future_status::ready)
            return;
        REQUIRE(other.start());
        REQUIRE(other.runChunk("RegisterPlayerEvent(3, function() end)", "=other").ok);
        fl::HandleData const p = FakeHost::player(9);
        std::vector<fl::EventValue> args{fl::EventValue(p)};
        other.emitEluna(fl::EluKind::Player, 0, 3, args);   // this dispatch's endLuaCall runs on B's thread
        bEnded.set_value();
        bRan = true;
    });
    a.join();
    b.join();
    REQUIRE(aRan);
    REQUIRE(bRan);
    // B's call ended while A was mid-dispatch, and A's handle was still valid for A's later handler code.
    CHECK(rig.ok("return after") == "4242");
    // A's own dispatch ended too: its handle is stale now.
    CHECK_FALSE(rig.run("return kept:GetEntry()").ok);
}

TEST_CASE("C14: CHECK_CAST accepts only a representable integer in the core's range")
{
    SpellRig rig(kSpell);
    rig.ok("RegisterSpellEvent(100, 10, function() return math.huge end)");
    std::vector<fl::EventValue> args{fl::EventValue(spellHandle(1, 100))};
    CHECK_FALSE(rig.dispatch.spell(100, 10, args, kMap).hasValue);   // an infinity is no cast result

    rig.ok("RegisterSpellEvent(100, 10, function() return 0/0 end)");
    CHECK_FALSE(rig.dispatch.spell(100, 10, args, kMap).hasValue);   // NaN neither

    rig.ok("RegisterSpellEvent(100, 10, function() return 1e300 end)");
    CHECK_FALSE(rig.dispatch.spell(100, 10, args, kMap).hasValue);   // not representable as an int64

    rig.ok("RegisterSpellEvent(100, 10, function() return 42.5 end)");
    CHECK_FALSE(rig.dispatch.spell(100, 10, args, kMap).hasValue);   // a cast result is an integer

    rig.ok("RegisterSpellEvent(100, 10, function() return 42 end)");
    fl::EventResult const r = rig.dispatch.spell(100, 10, args, kMap);
    CHECK(r.hasValue);
    CHECK(r.value == 42);
}
