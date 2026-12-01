// Bot players hold real Player objects and real handles, but their session is kept by the bot module, not by the
// world session list the player map table used to be rebuilt from: every method call on a bot's handle was refused as
// "gone" by the map threads' access checks. The table now takes the object accessor's player store as well, where a
// bot is like any other player.
#include "Support.h"

using namespace fltest;

namespace
{
fl::Config elunaConfig(fl::Config c)
{
    c.mode = fl::EngineMode::Eluna;
    c.eventBudget = {0, 0};
    c.commandBudget = {0, 0};
    c.loadBudget = {0, 0};
    c.tickBudgetMs = 0;
    return c;
}

struct BotRig : Rig
{
    BotRig() : Rig([](fl::Config& c) { c = elunaConfig(c); }) { }
};
}  // namespace

TEST_CASE("bots: a bot player handle in a player event answers GetName and GetLevel")
{
    BotRig rig;
    fl::HandleData const bot = FakeHost::player(401, 0, 0);
    rig.host.add(bot, {"Botname", 0, 1.f, 2.f, 3.f, 4.f, true});
    rig.host.markBot(bot);
    rig.host.gameResults["unit.getLevel"] = {fl::EventValue(static_cast<int64_t>(60))};

    // The world thread's tick: the session list has no bot, the player store has every player.
    rig.host.refreshPlayerMaps();
    REQUIRE(rig.host.playerMaps.get(bot.guid).has_value());
    CHECK(*rig.host.playerMaps.get(bot.guid) == flh::MapKey{0, 0});

    rig.ok("RegisterPlayerEvent(3, function(event, player) got = player:GetName() .. '|' .. player:GetLevel() end)");
    {
        // A map thread's hook (the live case: player.login/kill/use delivered while the map updates): the access check
        // resolves the handle only against the table, and without the bot in it the method raised "Player no longer
        // exists" here.
        flh::MapScope const scope(0, 0);
        rig.e().emitEluna(fl::EluKind::Player, 0, 3, {fl::EventValue(bot)});
    }

    CHECK(rig.ok("return got") == "Botname|60");
}

TEST_CASE("bots: a human player of the session list keeps answering in a map scope")
{
    BotRig rig;
    fl::HandleData const human = FakeHost::player(402, 0, 0);
    rig.host.add(human, {"Humanname", 0, 1.f, 2.f, 3.f, 4.f, true});
    rig.host.refreshPlayerMaps();

    rig.ok("RegisterPlayerEvent(3, function(event, player) got = player:GetName() end)");
    {
        flh::MapScope const scope(0, 0);
        rig.e().emitEluna(fl::EluKind::Player, 0, 3, {fl::EventValue(human)});
    }
    CHECK(rig.ok("return got") == "Humanname");
}

TEST_CASE("bots: a bot that leaves the world is refused again")
{
    BotRig rig;
    fl::HandleData const bot = FakeHost::player(403, 0, 0);
    rig.host.add(bot, {"Botgone", 0, 1.f, 2.f, 3.f, 4.f, true});
    rig.host.markBot(bot);
    rig.host.refreshPlayerMaps();
    rig.ok("RegisterPlayerEvent(3, function(event, player) stored = player end)");
    {
        flh::MapScope const scope(0, 0);
        rig.e().emitEluna(fl::EluKind::Player, 0, 3, {fl::EventValue(bot)});
    }

    rig.host.remove(bot);
    rig.host.refreshPlayerMaps();
    CHECK_FALSE(rig.host.playerMaps.get(bot.guid).has_value());
    fl::CallResult r = rig.run("return stored:GetName()");
    CHECK_FALSE(r.ok);
    CHECK(r.error.find("Player no longer exists") != std::string::npos);
}
