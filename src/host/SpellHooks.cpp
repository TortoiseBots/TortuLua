#include "SpellHooks.h"

namespace flh
{
using fl::EluKind;
using fl::EventResult;
using fl::EventValue;

namespace
{
std::shared_ptr<fl::Engine> worldEngine(SpellDispatch::EngineFn const& engine)
{
    return engine ? engine(EluKind::Spell, std::nullopt) : nullptr;
}
}  // namespace

uint32_t SpellDispatch::spellMask(uint32_t spellId) const
{
    std::shared_ptr<fl::Engine> e = worldEngine(_engine);
    return e ? e->elunaEventMask(EluKind::Spell, spellId) : 0;
}

bool SpellDispatch::dummyListening(EluKind kind, uint32_t event) const
{
    std::shared_ptr<fl::Engine> e = worldEngine(_engine);
    return e && e->listeningElunaAny(kind, event);
}

bool SpellDispatch::anyDummy() const
{
    return dummyListening(EluKind::Creature, 30) || dummyListening(EluKind::GameObject, 3) ||
           dummyListening(EluKind::Item, 1);
}

EventResult SpellDispatch::spell(uint32_t spellId, uint32_t event, std::vector<EventValue>& args,
                                 std::optional<MapKey> scope) const
{
    return _router.spellEvent(spellId, event, args, scope);
}

EventResult SpellDispatch::dummy(EluKind kind, Subject const& target, uint32_t event, std::vector<EventValue> args,
                                 std::optional<MapKey> scope) const
{
    if (kind == EluKind::Item)
        return _router.fireIn(scope, kind, target.entry, event, std::move(args));   // an item has no map of its own
    return _router.fireOn(kind, target, event, std::move(args));
}
}  // namespace flh
