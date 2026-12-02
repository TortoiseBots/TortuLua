// C9/C11/C14 (ForeverCore 0.1.41): the game-free half of the spell loader, the dummy effect events and the instance
// LOAD/CHECK_ENCOUNTER hooks. The core adapters are compiled only against the core; these tests drive the dispatch on
// the fake world, exactly as tests/test_core_hooks.cpp does for C1-C4.
#include "Support.h"

#include "CoreHooks.h"
#include "HookQueue.h"
#include "engine/StateSet.h"

using namespace fltest;

namespace
{
unsigned const kC1 = static_cast<unsigned>(fl::CoreHook::AllCreature);
unsigned const kC2 = static_cast<unsigned>(fl::CoreHook::AllGameObject);
unsigned const kInstance = static_cast<unsigned>(fl::CoreHook::InstanceHooks);

struct SpellRig : Rig
{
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
          router([this](fl::EluKind, std::optional<flh::MapKey>) { return unowned(e()); })
    {
        flh::hookQueue().clear();
        flh::creationQueue().clear();
    }
};

flh::MapKey const kMap{1, 0};
}  // namespace

TEST_CASE("C11: instance LOAD queues the save payload for the map and instance families; CHECK_ENCOUNTER answers now")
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

    // CHECK_ENCOUNTER: default false (the core's own answer stays), a handler returning true says yes.
    CHECK_FALSE(hooks.instanceEncounter(30, 5));
    rig.ok("RegisterMapEvent(30, 7, function(e, data, m) return true end)");
    CHECK(hooks.instanceEncounter(30, 5));
    // The instance family is keyed by the instance id.
    rig.ok("ClearMapEvents(30, 7)")
        ;
    rig.ok("RegisterInstanceEvent(5, 7, function(e, data, m) return true end)");
    CHECK(hooks.instanceEncounter(30, 5));
    CHECK_FALSE(hooks.instanceEncounter(30, 6));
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
