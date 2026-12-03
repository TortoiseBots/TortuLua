// Guards: a handle that outlives its object (despawn, logout, instance unload) crashing or acting on a stale pointer.
#include "Support.h"
#include "TransientStore.h"

#include <atomic>
#include <future>

using namespace fltest;

namespace
{
void giveHandle(Rig& rig, fl::HandleData const& h, std::string const& globalName = "h")
{
    // Store the handle in a global of the Lua state through an event that carries it.
    rig.ok("Event.on('give', function(x) " + globalName + " = x end)");
    rig.emit("give", {fl::EventValue(h)});
}
}  // namespace

TEST_CASE("handles: reads re-resolve every time and answer nil once the object is gone")
{
    Rig rig;
    auto c = FakeHost::creature(11, 489, 3);
    rig.host.add(c, {"Hakkar's Servant", 14507, 10.f, 20.f, 30.f, 1.5f, true});
    giveHandle(rig, c);
    CHECK(rig.ok("return tostring(h:valid()) .. '|' .. h:name() .. '|' .. h:entry() .. '|' .. tostring(h:alive())") ==
          "true|Hakkar's Servant|14507|true");
    CHECK(rig.ok("local x, y, z, o = h:pos() return x .. ',' .. y .. ',' .. z .. ',' .. o") == "10.0,20.0,30.0,1.5");
    // the object moves: no cached position
    rig.host.find(c)->x = 99.f;
    CHECK(rig.ok("return (h:pos())") == "99.0");

    rig.host.remove(c);   // despawned, logged out, instance unloaded
    CHECK(rig.ok("return tostring(h:valid())") == "false");
    CHECK(rig.ok("return tostring(h:name()) .. tostring(h:entry()) .. tostring(h:alive()) .. tostring(h:pos())") == "nilnilnilnil");
    // the handle itself still knows its identity
    CHECK(rig.ok("return h:guid()") == "Guid-" + std::to_string(c.guid.hi) + "-11");
    CHECK(rig.ok("return h:kind() .. h:mapId() .. h:instanceId()") == "creature4893");
}

TEST_CASE("handles: actions on a gone object return false and \"gone\"")
{
    Rig rig;
    auto c = FakeHost::creature(12);
    rig.host.add(c, {"Boar", 1, 0, 0, 0, 0, true});
    giveHandle(rig, c);
    CHECK(rig.ok("local ok, why = h:despawn() return tostring(ok) .. tostring(why)") == "truenil");
    CHECK(rig.host.find(c) == nullptr);
    CHECK(rig.ok("local ok, why = h:despawn() return tostring(ok) .. '|' .. tostring(why)") == "false|gone");
    CHECK(rig.ok("local ok, why = h:despawn() return tostring(ok) .. '|' .. tostring(why)") == "false|gone");   // and again
}

TEST_CASE("handles: a stored handle survives across calls and across a new object reusing nothing")
{
    Rig rig;
    auto c = FakeHost::creature(13);
    rig.host.add(c, {"First", 1, 0, 0, 0, 0, true});
    giveHandle(rig, c);
    rig.host.remove(c);
    // another object appears with a different guid: the old handle must not see it
    rig.host.add(FakeHost::creature(14), {"Second", 2, 0, 0, 0, 0, true});
    CHECK(rig.ok("return tostring(h:valid()) .. tostring(h:name())") == "falsenil");
    // a player handle and a creature handle with the same low guid are different objects in the world
    rig.host.add(FakeHost::player(13), {"Playerone", 0, 0, 0, 0, 0, true});
    CHECK(rig.ok("return tostring(h:valid())") == "false");
}

TEST_CASE("handles: map handles compare by map and instance, not by an empty guid")
{
    Rig rig;
    fl::HandleData a;
    a.kind = fl::ObjKind::Map;
    a.mapId = 389;
    a.instanceId = 0;
    fl::HandleData b = a;
    b.instanceId = 1;
    fl::HandleData c = a;
    c.mapId = 1;
    rig.ok("Event.on('maps', function(x, y, z) A, B, C = x, y, z end)");
    rig.emit("maps", {fl::EventValue(a), fl::EventValue(b), fl::EventValue(c)});
    CHECK(rig.ok("return tostring(A == A) .. tostring(A == B) .. tostring(A == C)") == "truefalsefalse");
}

TEST_CASE("handles: equality is by guid, tostring is the guid string")
{
    Rig rig;
    rig.ok("Event.on('give2', function(a, b, c) A, B, C = a, b, c end)");
    rig.emit("give2", {fl::EventValue(FakeHost::creature(5)), fl::EventValue(FakeHost::creature(5)),
                       fl::EventValue(FakeHost::creature(6))});
    CHECK(rig.ok("return tostring(A == B) .. tostring(A == C) .. tostring(A ~= C)") == "truefalsetrue");
    CHECK(rig.ok("return tostring(A)") == "Guid-" + std::to_string(FakeHost::creature(5).guid.hi) + "-5");
    CHECK(rig.ok("local t = {} t[1] = A return tostring(t[1] == B) .. tostring(A == 5) .. tostring(A == nil)") == "truefalsefalse");
}

TEST_CASE("handles: userdata with a locked metatable and no writable fields")
{
    Rig rig;
    giveHandle(rig, FakeHost::creature(1));
    CHECK(rig.ok("return type(h)") == "userdata");
    CHECK(rig.ok("return getmetatable(h)") == "fl.Handle");   // a string: scripts cannot reach the real metatable
    CHECK_FALSE(rig.run("h.x = 1").ok);
    CHECK_FALSE(rig.run("setmetatable(h, {})").ok);
    CHECK_FALSE(rig.run("return h:nosuchmethod()").ok);
}

TEST_CASE("handles: a map handle follows its instance (unloaded instance reads as gone)")
{
    Rig rig;
    fl::HandleData m;
    m.kind = fl::ObjKind::Map;
    m.guid.lo = 531;
    m.mapId = 531;
    m.instanceId = 77;
    rig.host.add(m, {"Temple of Ahn'Qiraj", 0, 0, 0, 0, 0, true});
    giveHandle(rig, m, "map");
    CHECK(rig.ok("return tostring(map:valid()) .. map:kind()") == "truemap");
    rig.host.remove(m);   // instance unloaded
    CHECK(rig.ok("return tostring(map:valid()) .. tostring(map:name())") == "falsenil");
}

TEST_CASE("handles: a handle from before a reload is not usable in the new state (new state, new objects)")
{
    Rig rig;
    giveHandle(rig, FakeHost::creature(9));
    rig.e().reload();
    CHECK(rig.ok("return tostring(h)") == "nil");
}

TEST_CASE("handles: a transient id belongs to the thread that created it")
{
    flh::TransientStore store;
    int first = 1, second = 2;
    std::promise<void> aAdded;
    std::promise<void> bFinished;
    auto aAddedF = aAdded.get_future();
    auto bFinishedF = bFinished.get_future();
    std::atomic<uint32_t> firstId{0};
    bool stillLive = false, goneAfterOwnCall = false, bSeesOwn = false, bGoneAfterOwn = false, bKeptOther = false;
    bool bOnlyOwnId = false;
    std::thread a([&] {
        firstId = store.add(&first);
        aAdded.set_value();
        bFinishedF.wait();   // B added and ended its call meanwhile
        stillLive = store.find(firstId) == &first;
        store.takeThread();
        goneAfterOwnCall = store.find(firstId) == nullptr;
    });
    std::thread b([&] {
        aAddedF.wait();
        uint32_t const id = store.add(&second);
        bSeesOwn = store.find(id) == &second;
        auto const mine = store.takeThread();
        bOnlyOwnId = mine.size() == 1 && mine[0] == id;
        bGoneAfterOwn = store.find(id) == nullptr;
        bKeptOther = store.find(firstId) == &first;   // the other thread's id is not this call's to end
        bFinished.set_value();
    });
    a.join();
    b.join();
    CHECK(stillLive);
    CHECK(goneAfterOwnCall);
    CHECK(bSeesOwn);
    CHECK(bOnlyOwnId);
    CHECK(bGoneAfterOwn);
    CHECK(bKeptOther);
    CHECK(store.size() == 0);

    // An id a host learns from a handle it did not create (the fake's direct fill) is owned by whoever claims it first.
    uint32_t const claimed = store.add(nullptr);
    store.takeThread();
    store.own(claimed);
    CHECK(store.owner(claimed) == std::this_thread::get_id());
    CHECK(store.takeThread().size() == 1);
    CHECK(store.size() == 0);
}

TEST_CASE("handles: a hook scope retires its ids when the hook returns, nested scopes included")
{
    flh::TransientStore store;
    int outerObject = 1, innerObject = 2, callObject = 3;
    uint32_t const callId = store.add(&callObject);   // no scope: the running Lua call owns it
    uint32_t outerId = 0, innerId = 0;
    {
        flh::TransientScope outer(store);
        outerId = store.add(&outerObject);
        {
            flh::TransientScope inner(store);
            innerId = store.add(&innerObject);
        }
        // The nested hook returned: its stack object is gone, the outer hook's handle is still live.
        CHECK(store.find(innerId) == nullptr);
        CHECK(store.find(outerId) == &outerObject);
    }
    CHECK(store.find(outerId) == nullptr);   // the outer hook returned
    CHECK(store.find(callId) == &callObject);
    CHECK(store.takeThread().size() == 1);
    CHECK(store.size() == 0);
}
