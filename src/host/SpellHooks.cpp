#include "SpellHooks.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace flh
{
using fl::EluKind;
using fl::EventResult;
using fl::EventValue;

SpellTargets spellTargetsOnMap(std::vector<EventValue> const& items, std::optional<MapKey> spellMap,
                               std::function<std::optional<MapKey>(fl::HandleData const&)> const& resolve)
{
    SpellTargets out;
    if (!spellMap)
    {
        out.dropped = items.size();   // no live caster: no target can belong to this spell's map
        return out;
    }
    out.kept.reserve(items.size());
    for (EventValue const& value : items)
    {
        auto const* handle = std::get_if<fl::HandleData>(&value.v);
        // A creature, game object or corpse names the map it lives on and never changes it: another map's handle is
        // dropped here, before any lookup, so this thread never runs findMap + the other map's object store. A player
        // can leave the map its handle names; its CURRENT map therefore comes from `resolve`, which the host answers
        // from its thread-safe player record, never by touching the player object.
        if (!handle || (handle->kind != fl::ObjKind::Player &&
                        (handle->mapId != spellMap->map || handle->instanceId != spellMap->instance)))
        {
            ++out.dropped;
            continue;
        }
        std::optional<MapKey> const map = resolve ? resolve(*handle) : std::nullopt;
        if (!map || *map != *spellMap)
        {
            ++out.dropped;
            continue;
        }
        out.kept.push_back(*handle);
    }
    return out;
}

SpellTargets recheckTargets(std::vector<fl::HandleData> const& kept, std::optional<MapKey> spellMap,
                            std::function<std::optional<MapKey>(fl::HandleData const&)> const& resolve)
{
    SpellTargets out;
    if (!spellMap)
    {
        out.dropped = kept.size();
        return out;
    }
    out.kept.reserve(kept.size());
    for (fl::HandleData const& handle : kept)
    {
        // A creature, game object or corpse name the map it lives on; only a player (or a player-owned handle) can have
        // left the spell's map while the handler ran. A non-player handle of another map never got this far, but the check
        // is kept so this function is safe on any list.
        if (handle.kind != fl::ObjKind::Player &&
            (handle.mapId != spellMap->map || handle.instanceId != spellMap->instance))
        {
            ++out.dropped;
            continue;
        }
        std::optional<MapKey> const now = resolve ? resolve(handle) : std::nullopt;
        if (!now || *now != *spellMap)
        {
            ++out.dropped;
            continue;
        }
        out.kept.push_back(handle);
    }
    return out;
}

bool targetHookFits(TargetCategory category, TargetObject object, TargetReference reference, TargetHookKind kind)
{
    bool const area = kind == TargetHookKind::Area;
    bool const dest = kind == TargetHookKind::Destination;
    switch (category)
    {
        case TargetCategory::Channel: return !area;   // SINGLE: object and destination hooks both fit
        case TargetCategory::Nearby: return true;     // BOTH
        case TargetCategory::Cone:
        case TargetCategory::Rect: return area;
        case TargetCategory::Area:
            return object == TargetObject::UnitAndDest ? (area || dest) : area;
        case TargetCategory::Default:
            switch (object)
            {
                case TargetObject::Src: return false;
                case TargetObject::Dest: return dest;
                default:
                    switch (reference)
                    {
                        case TargetReference::Caster: return !area;
                        case TargetReference::Target: return true;
                        default: return false;
                    }
            }
        case TargetCategory::Other: break;
    }
    return false;
}

bool effectHookFits(uint32_t effectName, uint32_t wildcard, std::vector<uint32_t> const& effectTypes)
{
    if (effectTypes.empty())
        return false;
    if (effectName == wildcard)   // SPELL_EFFECT_ANY (65535 in the core), not 0
        return std::any_of(effectTypes.begin(), effectTypes.end(), [](uint32_t effect) { return effect != 0; });
    return std::find(effectTypes.begin(), effectTypes.end(), effectName) != effectTypes.end();
}

uint32_t clampToUint32(double value)
{
    if (std::isnan(value) || value <= 0)   // also maps -0 and NaN to 0
        return 0;
    if (value >= static_cast<double>((std::numeric_limits<uint32_t>::max)()))
        return (std::numeric_limits<uint32_t>::max)();
    return static_cast<uint32_t>(value);
}

int32_t clampToInt32(double value)
{
    if (std::isnan(value))
        return 0;
    if (value <= static_cast<double>((std::numeric_limits<int32_t>::min)()))
        return (std::numeric_limits<int32_t>::min)();
    if (value >= static_cast<double>((std::numeric_limits<int32_t>::max)()))
        return (std::numeric_limits<int32_t>::max)();
    return static_cast<int32_t>(value);
}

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
