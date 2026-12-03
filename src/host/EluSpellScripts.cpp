// C9/C14 (ForeverCore 0.1.41): one GlobalSpellScriptLoader that attaches a SpellScript and an AuraScript to any spell.
// The loader is asked for every spell and every aura the core creates; it answers from the engine's registration mask
// and returns no script at all for a spell nobody scripts. The scripts are thin: they turn the core's hook arguments
// into plain values, call the game-free SpellDispatch (src/host/SpellHooks.cpp) and hand a handler's answer back to the
// core. No Lua runs in the loader, and every hook runs in the state of the spell's map (Eluna routing).
#include "CoreHooks.h"
#include "GameAccess.h"
#include "Module.h"
#include "SpellHooks.h"

#include "fl_core_hooks.h"

#include "Creature.h"
#include "GameObject.h"
#include "Item.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "Unit.h"

#include <algorithm>
#include <list>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace
{
using fl::EluKind;
using fl::EventList;
using fl::EventResult;
using fl::EventValue;

constexpr uint32_t bit(uint32_t event) { return 1u << event; }
// The events of the AuraScript half (AURA_APPLICATION .. PROC); 1, 10-23 are SpellScript events.
constexpr uint32_t kAuraEvents = bit(2) | bit(3) | bit(4) | bit(5) | bit(6) | bit(7) | bit(8) | bit(9);
constexpr uint32_t kSpellEvents = bit(1) | bit(10) | bit(11) | bit(12) | bit(13) | bit(14) | bit(15) | bit(16) |
                                  bit(17) | bit(18) | bit(19) | bit(20) | bit(21) | bit(22) | bit(23);

flh::SpellDispatch const& spells()
{
    static flh::SpellDispatch const dispatch(&flh::eventEngine);
    return dispatch;
}

EventValue unitValue(Unit* unit)
{
    if (!unit || !unit->IsInWorld())
        return EventValue();
    return EventValue(flh::handleFor(unit));
}

EventValue objectValue(WorldObject* object)
{
    if (!object || !object->IsInWorld())
        return EventValue();
    return EventValue(flh::handleFor(object));
}

std::optional<flh::MapKey> mapOf(WorldObject* object)
{
    if (!object || !object->IsInWorld())
        return std::nullopt;
    Map* map = object->GetMap();
    if (!map)
        return std::nullopt;
    return flh::MapKey{map->GetId(), map->GetInstanceId()};
}

std::optional<flh::MapKey> spellScope(Spell* spell)
{
    return spell ? mapOf(spell->GetCaster()) : std::nullopt;
}

std::optional<flh::MapKey> auraScope(Aura* aura)
{
    return aura ? mapOf(aura->GetOwner()) : std::nullopt;
}

bool numberOf(EventValue const& value, double& out)
{
    if (auto const* i = std::get_if<int64_t>(&value.v))
    {
        out = static_cast<double>(*i);
        return true;
    }
    if (auto const* d = std::get_if<double>(&value.v))
    {
        out = *d;
        return true;
    }
    return false;
}

bool boolOf(EventValue const& value, bool& out)
{
    if (auto const* b = std::get_if<bool>(&value.v))
    {
        out = *b;
        return true;
    }
    if (auto const* i = std::get_if<int64_t>(&value.v))
    {
        out = *i != 0;
        return true;
    }
    return false;
}

bool hasDummyEffect(SpellInfo const* info)
{
    if (!info)
        return false;
    for (SpellEffectInfo const& effect : info->GetEffects())
        if (effect.Effect == SPELL_EFFECT_DUMMY || effect.Effect == SPELL_EFFECT_SCRIPT_EFFECT)
            return true;
    return false;
}

std::vector<uint32_t> effectTypes(SpellInfo const* info)
{
    std::vector<uint32_t> types;
    if (info)
        for (SpellEffectInfo const& effect : info->GetEffects())
            types.push_back(static_cast<uint32_t>(effect.Effect));
    return types;
}

flh::TargetCategory targetCategory(SpellImplicitTargetInfo const& info)
{
    switch (info.GetSelectionCategory())
    {
        case TARGET_SELECT_CATEGORY_CHANNEL: return flh::TargetCategory::Channel;
        case TARGET_SELECT_CATEGORY_NEARBY: return flh::TargetCategory::Nearby;
        case TARGET_SELECT_CATEGORY_CONE: return flh::TargetCategory::Cone;
        case TARGET_SELECT_CATEGORY_RECT: return flh::TargetCategory::Rect;
        case TARGET_SELECT_CATEGORY_AREA: return flh::TargetCategory::Area;
        case TARGET_SELECT_CATEGORY_DEFAULT: return flh::TargetCategory::Default;
        default: return flh::TargetCategory::Other;
    }
}

flh::TargetObject targetObject(SpellImplicitTargetInfo const& info)
{
    switch (info.GetObjectType())
    {
        case TARGET_OBJECT_TYPE_SRC: return flh::TargetObject::Src;
        case TARGET_OBJECT_TYPE_DEST: return flh::TargetObject::Dest;
        case TARGET_OBJECT_TYPE_UNIT_AND_DEST: return flh::TargetObject::UnitAndDest;
        default: return flh::TargetObject::Other;
    }
}

flh::TargetReference targetReference(SpellImplicitTargetInfo const& info)
{
    switch (info.GetReferenceType())
    {
        case TARGET_REFERENCE_TYPE_CASTER: return flh::TargetReference::Caster;
        case TARGET_REFERENCE_TYPE_TARGET: return flh::TargetReference::Target;
        default: return flh::TargetReference::Other;
    }
}

// One durable spell event: the docs' "event" is prepended by the engine; `args` are the documented arguments after it.
EventResult fire(Spell* spell, uint32_t event, std::vector<EventValue> args)
{
    if (!spell || !spell->GetSpellInfo())
        return EventResult();
    return spells().spell(spell->GetSpellInfo()->Id, event, args, spellScope(spell));
}

class forever_lua_spell_script final : public SpellScript
{
public:
    forever_lua_spell_script(uint32_t mask, uint32_t spellId, SpellInfo const* info, bool dummy)
        : _mask(mask), _spellId(spellId), _info(info), _dummy(dummy)
    {
    }

    void Register() override;

private:
    // A handler's answer that this adapter cannot use is reported once per spell script (one cast): a per-cast flood of
    // the same line would only hide the rest of the log.
    void warnOnce(bool& flag, char const* hook, char const* what)
    {
        if (flag)
            return;
        flag = true;
        TC_LOG_WARN("forever.lua", "ForeverLua: spell {} {}: {}", _spellId, hook, what);
    }
    void warnDroppedTargets(char const* hook, size_t count)
    {
        if (_warnedTargets)
            return;
        _warnedTargets = true;
        TC_LOG_WARN("forever.lua", "ForeverLua: spell {} {}: dropped {} target(s) that are not on the caster's map",
                    _spellId, hook, count);
    }
    void cast(uint32_t event)
    {
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell())), EventValue(false)};
        fire(GetSpell(), event, std::move(args));
    }
    SpellCastResult checkCast()
    {
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell()))};
        EventResult r = fire(GetSpell(), 10, std::move(args));
        if (!r.hasValue)
            return SPELL_CAST_OK;
        if (r.value < SPELL_CAST_OK || r.value > SPELL_FAILED_UNKNOWN)
        {
            warnOnce(_warnedCast, "check cast", "ignored a SpellCastResult outside the core's range");
            return SPELL_CAST_OK;
        }
        return static_cast<SpellCastResult>(r.value);
    }
    void effect(uint32_t event, SpellEffIndex effIndex, int32_t mode)
    {
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell())), EventValue(static_cast<int64_t>(effIndex)),
                                     EventValue(mode)};
        EventResult r = fire(GetSpell(), event, std::move(args));
        if (r.handled)
            PreventHitDefaultEffect(effIndex);
    }
    void areaTarget(SpellEffIndex effIndex, std::list<WorldObject*>& targets)
    {
        auto list = std::make_shared<EventList>();
        list->items.reserve(targets.size());
        for (WorldObject* target : targets)
            if (target)
                list->items.emplace_back(flh::handleFor(target));
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell())),
                                     EventValue(static_cast<int64_t>(effIndex)), EventValue(list)};
        fire(GetSpell(), 13, args);   // the handler may add, remove or reorder the table entries
        auto const* after = std::get_if<std::shared_ptr<EventList>>(&args[2].v);
        if (!after || !*after)
            return;
        // The handler's table is rebuilt for this spell's map: a kept handle of another map (or a name lookup) must never
        // enter the list this map's thread will touch.
        flh::SpellTargets const kept = flh::spellTargetsOnMap((*after)->items, spellScope(GetSpell()),
                                                              [](fl::HandleData const& handle) {
                                                                  return mapOf(flh::findObject(handle));
                                                              });
        if (kept.dropped)
            warnDroppedTargets("object area target list", kept.dropped);
        std::list<WorldObject*> out;
        for (fl::HandleData const& handle : kept.kept)
            if (WorldObject* object = flh::findObject(handle))
                out.push_back(object);
        targets = std::move(out);
    }
    void objectTarget(SpellEffIndex effIndex, WorldObject*& target)
    {
        // The hook hands the target to Lua: an object of another map would be touched by this map's thread.
        if (target && mapOf(target) != spellScope(GetSpell()))
        {
            warnDroppedTargets("object target", 1);
            return;
        }
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell())),
                                     EventValue(static_cast<int64_t>(effIndex)), objectValue(target)};
        fire(GetSpell(), 14, std::move(args));
    }
    void destinationTarget(SpellEffIndex effIndex, SpellDestination& target)
    {
        WorldLocation const& pos = target._position;
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell())),
                                     EventValue(static_cast<int64_t>(effIndex)),
                                     EventValue(static_cast<int64_t>(pos.GetMapId())),
                                     EventValue(static_cast<double>(pos.GetPositionX())),
                                     EventValue(static_cast<double>(pos.GetPositionY())),
                                     EventValue(static_cast<double>(pos.GetPositionZ())),
                                     EventValue(static_cast<double>(pos.GetOrientation()))};
        EventResult r = fire(GetSpell(), 15, args);
        if (r.values.size() < 5)
            return;
        double mapId = 0, x = 0, y = 0, z = 0, o = 0;
        if (!numberOf(r.values[0], mapId) || !numberOf(r.values[1], x) || !numberOf(r.values[2], y) ||
            !numberOf(r.values[3], z) || !numberOf(r.values[4], o))
            return;
        // A destination on another map would be resolved by this map's thread: refuse the override.
        std::optional<flh::MapKey> const here = spellScope(GetSpell());
        if (!here || mapId != static_cast<double>(here->map))
        {
            warnDroppedTargets("destination", 1);
            return;
        }
        target._position = WorldLocation(static_cast<uint32>(mapId), static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(z), static_cast<float>(o));
    }
    void calcAbsorb(DamageInfo const& damageInfo, uint32& resistAmount, int32& absorbAmount)
    {
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell())), unitValue(damageInfo.GetAttacker()),
                                     unitValue(damageInfo.GetVictim()),
                                     EventValue(static_cast<int64_t>(damageInfo.GetDamage())),
                                     EventValue(static_cast<int64_t>(damageInfo.GetAbsorb())),
                                     EventValue(static_cast<int64_t>(damageInfo.GetResist())),
                                     EventValue(static_cast<int64_t>(damageInfo.GetBlock())),
                                     EventValue(static_cast<int64_t>(damageInfo.GetSchoolMask())),
                                     EventValue(static_cast<int64_t>(damageInfo.GetDamageType())),
                                     EventValue(static_cast<int64_t>(damageInfo.GetAttackType())),
                                     EventValue(static_cast<int64_t>(damageInfo.GetHitMask())),
                                     EventValue(static_cast<int64_t>(resistAmount)),
                                     EventValue(static_cast<int64_t>(absorbAmount))};
        EventResult r = fire(GetSpell(), 18, args);
        double value = 0;
        if (r.values.size() >= 1 && numberOf(r.values[0], value))
            resistAmount = flh::clampToUint32(value);
        if (r.values.size() >= 2 && numberOf(r.values[1], value))
            absorbAmount = flh::clampToInt32(value);
    }
    void beforeHit(SpellMissInfo missInfo)
    {
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell())),
                                     EventValue(static_cast<int64_t>(missInfo))};
        fire(GetSpell(), 20, std::move(args));
    }
    void hit(uint32_t event)
    {
        std::vector<EventValue> args{EventValue(flh::handleForSpell(GetSpell()))};
        fire(GetSpell(), event, std::move(args));
    }
    void dummyEffect(SpellEffIndex effIndex)
    {
        Spell* spell = GetSpell();
        if (!spell)
            return;
        EventValue target;
        flh::Subject subject;
        EluKind kind = EluKind::Creature;
        uint32_t event = 30;
        if (Creature* creature = GetHitCreature())
        {
            target = objectValue(creature);
            subject = {flh::handleFor(creature), creature->GetEntry()};
        }
        else if (GameObject* go = GetHitGObj())
        {
            kind = EluKind::GameObject;
            event = 3;
            target = objectValue(go);
            subject = {flh::handleFor(go), go->GetEntry()};
        }
        else if (Item* item = GetHitItem())
        {
            kind = EluKind::Item;
            event = 1;
            flh::rememberItem(item);
            target = EventValue(flh::handleForItem(item));
            subject = {flh::handleForItem(item), item->GetEntry()};
        }
        else
            return;
        std::vector<EventValue> args{unitValue(GetCaster()), EventValue(static_cast<int64_t>(_spellId)),
                                     EventValue(static_cast<int64_t>(effIndex)), std::move(target)};
        EventResult r = spells().dummy(kind, subject, event, std::move(args), spellScope(spell));
        if (r.handled)
            PreventHitDefaultEffect(effIndex);
    }

    // The hook wrappers: the core's handler types carry no event id (and the target-select hooks no effect index), so
    // one small member function per hook pins both.
    void cast_event1() { cast(1); }
    void cast_event11() { cast(11); }
    void cast_event12() { cast(12); }
    void launch(SpellEffIndex effIndex) { effect(16, effIndex, 0); }
    void launchTarget(SpellEffIndex effIndex) { effect(17, effIndex, 1); }
    void hitEffect(SpellEffIndex effIndex) { effect(19, effIndex, 2); }
    void hitTarget(SpellEffIndex effIndex) { effect(21, effIndex, 3); }
    void hit_event22() { hit(22); }
    void hit_event23() { hit(23); }

    // The target-select hooks get no effect index from the core; one member function per effect index carries it.
    void area0(std::list<WorldObject*>& t) { areaTarget(0, t); }
    void area1(std::list<WorldObject*>& t) { areaTarget(1, t); }
    void area2(std::list<WorldObject*>& t) { areaTarget(2, t); }
    void object0(WorldObject*& t) { objectTarget(0, t); }
    void object1(WorldObject*& t) { objectTarget(1, t); }
    void object2(WorldObject*& t) { objectTarget(2, t); }
    void dest0(SpellDestination& t) { destinationTarget(0, t); }
    void dest1(SpellDestination& t) { destinationTarget(1, t); }
    void dest2(SpellDestination& t) { destinationTarget(2, t); }

    uint32_t _mask;
    uint32_t _spellId;
    SpellInfo const* _info;
    bool _dummy;
    bool _warnedTargets = false;
    bool _warnedCast = false;
};

void forever_lua_spell_script::Register()
{
    std::vector<uint32_t> const types = effectTypes(_info);
    // The generic effect hooks use EFFECT_ALL/SPELL_EFFECT_ANY: the core accepts them when the spell has an effect slot
    // at all (EffectBase::CheckEffect), and rejects (and logs) them when it has none.
    bool const anyEffect = flh::effectHookFits(SPELL_EFFECT_ANY, types);
    if (_mask & bit(1))
        OnCast += SpellCastFn(cast_event1);
    if (_mask & bit(10))
        OnCheckCast += SpellCheckCastFn(checkCast);
    if (_mask & bit(11))
        BeforeCast += SpellCastFn(cast_event11);
    if (_mask & bit(12))
        AfterCast += SpellCastFn(cast_event12);
    if ((_mask & bit(16)) && anyEffect)
        OnEffectLaunch += SpellEffectFn(launch, EFFECT_ALL, SPELL_EFFECT_ANY);
    if ((_mask & bit(17)) && anyEffect)
        OnEffectLaunchTarget += SpellEffectFn(launchTarget, EFFECT_ALL, SPELL_EFFECT_ANY);
    if ((_mask & bit(19)) && anyEffect)
        OnEffectHit += SpellEffectFn(hitEffect, EFFECT_ALL, SPELL_EFFECT_ANY);
    if ((_mask & bit(21)) && anyEffect)
        OnEffectHitTarget += SpellEffectFn(hitTarget, EFFECT_ALL, SPELL_EFFECT_ANY);
    if (_mask & bit(18))
        OnCalculateResistAbsorb += SpellOnResistAbsorbCalculateFn(calcAbsorb);
    if (_mask & bit(20))
        BeforeHit += BeforeSpellHitFn(beforeHit);
    if (_mask & bit(22))
        OnHit += SpellHitFn(hit_event22);
    if (_mask & bit(23))
        AfterHit += SpellHitFn(hit_event23);
    // The dummy events only fit the effect type the spell really has: a hook bound to SPELL_EFFECT_SCRIPT_EFFECT on a
    // spell without one is rejected by the core and logged on every cast.
    if (_dummy && flh::effectHookFits(SPELL_EFFECT_DUMMY, types))
        OnEffectHitTarget += SpellEffectFn(dummyEffect, EFFECT_ALL, SPELL_EFFECT_DUMMY);
    if (_dummy && flh::effectHookFits(SPELL_EFFECT_SCRIPT_EFFECT, types))
        OnEffectHitTarget += SpellEffectFn(dummyEffect, EFFECT_ALL, SPELL_EFFECT_SCRIPT_EFFECT);
    if ((_mask & bit(13)) || (_mask & bit(14)) || (_mask & bit(15)))
    {
        // A target-select hook is filtered by the spell's own target type (the core matches Handler::GetTarget() against
        // the effect's TargetA/TargetB) AND by its selection category (TargetHook::CheckEffect): a hook whose kind does
        // not fit the category has an empty effect mask, is rejected, and is logged on every cast. Register only the
        // kinds and types this spell really uses, once each. The effect index is pinned by the wrapper function
        // (area0/area1/area2 ...).
        size_t const effects = _info ? std::min<size_t>(3, _info->GetEffects().size()) : 0;
        for (size_t i = 0; i < effects; ++i)
        {
            SpellEffectInfo const& effect = _info->GetEffect(SpellEffIndex(i));
            std::vector<uint16> targets;
            auto collect = [&](uint32 type)
            {
                if (type && std::find(targets.begin(), targets.end(), type) == targets.end())
                    targets.push_back(static_cast<uint16>(type));
            };
            collect(effect.TargetA.GetTarget());
            collect(effect.TargetB.GetTarget());
            for (uint16 type : targets)
            {
                SpellImplicitTargetInfo const info(type);
                flh::TargetCategory const category = targetCategory(info);
                flh::TargetObject const object = targetObject(info);
                flh::TargetReference const reference = targetReference(info);
                if ((_mask & bit(13)) && flh::targetHookFits(category, object, reference, flh::TargetHookKind::Area))
                {
                    if (i == 0) OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(area0, 0, type);
                    else if (i == 1) OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(area1, 1, type);
                    else OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(area2, 2, type);
                }
                if ((_mask & bit(14)) && flh::targetHookFits(category, object, reference, flh::TargetHookKind::Object))
                {
                    if (i == 0) OnObjectTargetSelect += SpellObjectTargetSelectFn(object0, 0, type);
                    else if (i == 1) OnObjectTargetSelect += SpellObjectTargetSelectFn(object1, 1, type);
                    else OnObjectTargetSelect += SpellObjectTargetSelectFn(object2, 2, type);
                }
                if ((_mask & bit(15)) &&
                    flh::targetHookFits(category, object, reference, flh::TargetHookKind::Destination))
                {
                    if (i == 0) OnDestinationTargetSelect += SpellDestinationTargetSelectFn(dest0, 0, type);
                    else if (i == 1) OnDestinationTargetSelect += SpellDestinationTargetSelectFn(dest1, 1, type);
                    else OnDestinationTargetSelect += SpellDestinationTargetSelectFn(dest2, 2, type);
                }
            }
        }
    }
}

class forever_lua_aura_script final : public AuraScript
{
public:
    forever_lua_aura_script(uint32_t mask, uint32_t spellId) : _mask(mask), _spellId(spellId) { }

    void Register() override
    {
        if (_mask & bit(2))
        {
            OnEffectApply += AuraEffectApplyFn(apply, EFFECT_ALL, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
            OnEffectRemove += AuraEffectRemoveFn(remove, EFFECT_ALL, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        }
        if (_mask & bit(3))
            OnDispel += AuraDispelFn(dispel);
        if (_mask & bit(4))
            OnEffectPeriodic += AuraEffectPeriodicFn(periodic, EFFECT_ALL, SPELL_AURA_ANY);
        if (_mask & bit(5))
            OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(updatePeriodic, EFFECT_ALL, SPELL_AURA_ANY);
        if (_mask & bit(6))
            DoEffectCalcAmount += AuraEffectCalcAmountFn(calcAmount, EFFECT_ALL, SPELL_AURA_ANY);
        if (_mask & bit(7))
            DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(calcPeriodic, EFFECT_ALL, SPELL_AURA_ANY);
        if (_mask & bit(8))
            DoCheckProc += AuraCheckProcFn(checkProc);
        if (_mask & bit(9))
            OnProc += AuraProcFn(proc);
    }

private:
    EventValue auraValue() { return EventValue(flh::handleForAura(GetAura())); }
    EventValue effectValue(AuraEffect const* effect)
    {
        return EventValue(flh::handleForAuraEffect(const_cast<AuraEffect*>(effect)));
    }
    EventValue targetValue() { return unitValue(GetTarget()); }
    EventResult fireEvent(uint32_t event, std::vector<EventValue> args)
    {
        return spells().spell(_spellId, event, args, auraScope(GetAura()));
    }

    void application(AuraEffect const* effect, AuraEffectHandleModes mode, bool apply)
    {
        std::vector<EventValue> args{auraValue(), effectValue(effect), targetValue(),
                                     EventValue(static_cast<int64_t>(mode)), EventValue(apply)};
        EventResult r = fireEvent(2, std::move(args));
        if (apply && r.handled)
            PreventDefaultAction();   // true = do not apply the aura effect
    }
    void apply(AuraEffect const* effect, AuraEffectHandleModes mode) { application(effect, mode, true); }
    void remove(AuraEffect const* effect, AuraEffectHandleModes mode) { application(effect, mode, false); }
    void dispel(DispelInfo* info)
    {
        EventValue dispeller;
        if (info)
            if (WorldObject* who = info->GetDispeller())
                dispeller = objectValue(who);
        std::vector<EventValue> args{auraValue(), std::move(dispeller),
                                     EventValue(static_cast<int64_t>(info ? info->GetDispellerSpellId() : 0)),
                                     EventValue(static_cast<int64_t>(info ? info->GetRemovedCharges() : 0))};
        fireEvent(3, std::move(args));
    }
    void periodic(AuraEffect const* effect)
    {
        std::vector<EventValue> args{auraValue(), effectValue(effect), targetValue()};
        EventResult r = fireEvent(4, std::move(args));
        if (r.handled)
            PreventDefaultAction();   // true = no tick
    }
    void updatePeriodic(AuraEffect* effect)
    {
        std::vector<EventValue> args{auraValue(), effectValue(effect)};
        fireEvent(5, std::move(args));
    }
    void calcAmount(AuraEffect const* effect, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        std::vector<EventValue> args{auraValue(), effectValue(effect), EventValue(static_cast<double>(amount)),
                                     EventValue(canBeRecalculated)};
        EventResult r = fireEvent(6, args);
        double number = 0;
        if (r.values.size() >= 1 && numberOf(r.values[0], number))
            amount = number;
        bool flag = false;
        if (r.values.size() >= 2 && boolOf(r.values[1], flag))
            canBeRecalculated = flag;
    }
    void calcPeriodic(AuraEffect const* effect, bool& isPeriodic, int32& periodicTimer)
    {
        std::vector<EventValue> args{auraValue(), effectValue(effect), EventValue(isPeriodic),
                                     EventValue(static_cast<int64_t>(periodicTimer))};
        EventResult r = fireEvent(7, args);
        bool flag = false;
        double number = 0;
        if (r.values.size() >= 1 && boolOf(r.values[0], flag))
            isPeriodic = flag;
        if (r.values.size() >= 2 && numberOf(r.values[1], number))
            periodicTimer = flh::clampToInt32(number);
    }
    bool checkProc(ProcEventInfo& info)
    {
        std::vector<EventValue> args{auraValue(), EventValue(flh::handleForProcInfo(&info))};
        return !fireEvent(8, std::move(args)).cancel;   // false = no proc
    }
    void proc(ProcEventInfo& info)
    {
        std::vector<EventValue> args{auraValue(), EventValue(flh::handleForProcInfo(&info))};
        EventResult r = fireEvent(9, std::move(args));
        if (r.handled)
            PreventDefaultAction();   // true = no default proc handling
    }

    uint32_t _mask;
    uint32_t _spellId;
};

class forever_lua_global_spell final : public GlobalSpellScriptLoader
{
public:
    forever_lua_global_spell() : GlobalSpellScriptLoader("forever_lua_global_spell") { }

    SpellScript* GetSpellScript(SpellInfo const* info) const override
    {
        if (!info)
            return nullptr;
        uint32_t const mask = spells().spellMask(info->Id) & kSpellEvents;
        bool const dummy = hasDummyEffect(info) && spells().anyDummy();
        if (!mask && !dummy)
            return nullptr;
        return new forever_lua_spell_script(mask, info->Id, info, dummy);
    }
    AuraScript* GetAuraScript(SpellInfo const* info) const override
    {
        if (!info)
            return nullptr;
        uint32_t const mask = spells().spellMask(info->Id) & kAuraEvents;
        if (!mask)
            return nullptr;
        return new forever_lua_aura_script(mask, info->Id);
    }
};
}  // namespace

void AddSC_forever_lua_spell_scripts()
{
#if FL_CORE_HOOK_SPELL_SCRIPTS
    new forever_lua_global_spell();
#endif
}
