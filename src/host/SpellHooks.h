// ForeverLua host side, C9/C14: the game-free half of the global spell script. The core adapter (EluSpellScripts.cpp,
// compiled only when the core has GlobalSpellScriptLoader) turns a Spell/Aura hook into plain values and calls this
// class; eluEventSpec names the 23 events and their return conventions, EluAlias.cpp registers them, and
// tests/test_spell_hooks.cpp drives exactly this code on the fake world.
//
// Cost: the core asks the loader for every spell and every aura it creates. The loader answers from one lock-free hash
// lookup per state (Engine::elunaEventMask / listeningElunaAny) and returns no script at all for a spell nobody
// scripts, so an unscripted spell pays one lookup and no hook object.
#pragma once

#include "EluRouter.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace flh
{
// The targets a target-select handler left in its table, rebuilt for the spell's own map: an entry survives only when it
// is a handle whose object is in the world and on the caster's map instance. A kept handle (or one from GetPlayerByName)
// of another map must never enter this spell's target list: the map thread would touch it (cross-thread crash).
struct SpellTargets
{
    std::vector<fl::HandleData> kept;
    size_t dropped = 0;   // non-handles, gone objects and objects of another map
};
// `spellMap` is the caster's map, none when the caster is not in the world (then nothing survives). `resolve` answers
// the object's CURRENT map key, nothing when it is gone or out of the world. It is only called for a handle that may be
// on the spell's map: a non-player handle of another map (a creature, game object or corpse never changes map) is
// dropped without a lookup, so the caller never touches another map's object store. A player handle may be stale (a
// player moves), so `resolve` must answer players from the host's thread-safe player record, never from the object.
SpellTargets spellTargetsOnMap(std::vector<fl::EventValue> const& items, std::optional<MapKey> spellMap,
                               std::function<std::optional<MapKey>(fl::HandleData const&)> const& resolve);

// The use-time second pass over the kept list of an area-target handler: the handler ran between the first pass and the
// build of the final list, so a player may have changed map (or an object left the world) in between. Each handle is
// resolved again and dropped when the object is no longer on `spellMap`; `resolve` has spellTargetsOnMap's contract and
// answers the object's map now (nothing when it is gone). Without a spell map nothing survives.
SpellTargets recheckTargets(std::vector<fl::HandleData> const& kept, std::optional<MapKey> spellMap,
                            std::function<std::optional<MapKey>(fl::HandleData const&)> const& resolve);

// The core's TargetHook::CheckEffect selection-category rule, as plain values: a target-select handler is only bound to
// a hook the core accepts, or SpellScript::_Validate logs an error for it on every cast.
enum class TargetCategory : uint8_t
{
    Other,     // NYI, TRAJ (no target hook fits)
    Channel,   // SINGLE
    Nearby,    // BOTH
    Cone,
    Rect,
    Area,
    Default
};
enum class TargetObject : uint8_t
{
    Other,
    Src,
    Dest,
    UnitAndDest
};
enum class TargetReference : uint8_t
{
    Other,
    Caster,
    Target
};
enum class TargetHookKind : uint8_t
{
    Area,
    Object,
    Destination
};
bool targetHookFits(TargetCategory category, TargetObject object, TargetReference reference, TargetHookKind kind);

// The core's EffectBase::CheckEffect for an effect name over the spell's effect list. `wildcard` is the core's
// SPELL_EFFECT_ANY: it fits the spell when an effect slot has a nonzero effect (the core skips empty slots and logs a
// hook whose mask is zero). A concrete name (including SPELL_EFFECT_NONE 0) only fits an effect of that type, so the
// adapter registers a hook only when this answers true.
bool effectHookFits(uint32_t effectName, uint32_t wildcard, std::vector<uint32_t> const& effectTypes);

// A handler's double, clamped into the integer field it overrides (converting an out-of-range double is undefined).
uint32_t clampToUint32(double value);
int32_t clampToInt32(double value);

class SpellDispatch
{
public:
    using EngineFn = EluRouter::EngineFn;
    explicit SpellDispatch(EngineFn engine) : _router(engine), _engine(std::move(engine)) { }

    // The RegisterSpellEvent ids registered for this spell, as a bit per event id (1 << id), from the world state's
    // registry. Every state loads the same script folder, so this is also the registration of a map state; a script
    // that registers only inside a map-only branch is not attached (documented in eluna-mode.md).
    uint32_t spellMask(uint32_t spellId) const;
    // True when any handler of that family event is registered for any entry: the dummy effect events are keyed by the
    // creature/game object/item the spell hits, not by the spell.
    bool dummyListening(fl::EluKind kind, uint32_t event) const;
    // creature DUMMY_EFFECT (30), gameobject DUMMY_EFFECT (3) or item DUMMY_EFFECT (1).
    bool anyDummy() const;

    // One spell/aura event: docs arguments after the numeric event id, run in the state of the caster's map.
    fl::EventResult spell(uint32_t spellId, uint32_t event, std::vector<fl::EventValue>& args,
                          std::optional<MapKey> scope) const;
    // One dummy/script effect: the target family, the target (its entry keys the handler) and the docs arguments.
    // `scope` is the spell's map (the item family has no map of its own).
    fl::EventResult dummy(fl::EluKind kind, Subject const& target, uint32_t event, std::vector<fl::EventValue> args,
                          std::optional<MapKey> scope) const;

private:
    EluRouter _router;
    EngineFn _engine;
};
}  // namespace flh
