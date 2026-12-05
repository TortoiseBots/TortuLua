# Checks cmake/DetectCoreHooks.cmake on the ScriptMgr.h shapes of ForeverCore 0.1.41 (C1-C4 plus the single C5/C7/C8
# hooks, the spell loader and the instance hooks), 0.1.40 (all of C1-C4) and 0.1.39.1 (the PlayerScript hooks only), and
# on headers without them (the macros must be recomputed, not left over from a previous call). The match is on class and
# method names only: renamed parameters, other spacing and another return type still count, a hook named only in a
# comment or a non-virtual dispatcher of the same name does not.
include(${SRC}/cmake/DetectCoreHooks.cmake)

file(MAKE_DIRECTORY ${OUT})

macro(expect_hooks LABEL C1 C1E C2 C2U GOSSIP ITEMUSE CMD SPELL INSTANCE MASK QUESTABANDON GAMEEVENTS AREATRIGGER)
    if(NOT FL_CORE_HOOK_C1 STREQUAL "${C1}" OR NOT FL_CORE_HOOK_C1_EVENTS STREQUAL "${C1E}" OR
       NOT FL_CORE_HOOK_C2 STREQUAL "${C2}" OR NOT FL_CORE_HOOK_C2_USE STREQUAL "${C2U}" OR
       NOT FL_CORE_HOOK_C3_GOSSIP STREQUAL "${GOSSIP}" OR NOT FL_CORE_HOOK_C3_ITEM_USE STREQUAL "${ITEMUSE}" OR
       NOT FL_CORE_HOOK_C4 STREQUAL "${CMD}" OR NOT FL_CORE_HOOK_SPELL_SCRIPTS STREQUAL "${SPELL}" OR
       NOT FL_CORE_HOOK_INSTANCE_HOOKS STREQUAL "${INSTANCE}" OR NOT FL_CORE_HOOK_MASK STREQUAL "${MASK}" OR
       NOT FL_CORE_HOOK_C5_QUEST_ABANDON STREQUAL "${QUESTABANDON}" OR
       NOT FL_CORE_HOOK_C7_GAME_EVENTS STREQUAL "${GAMEEVENTS}" OR
       NOT FL_CORE_HOOK_C8_AREA_TRIGGER STREQUAL "${AREATRIGGER}")
        message(FATAL_ERROR "${LABEL}: C1=${FL_CORE_HOOK_C1} C1e=${FL_CORE_HOOK_C1_EVENTS} C2=${FL_CORE_HOOK_C2} "
                "C2u=${FL_CORE_HOOK_C2_USE} C3g=${FL_CORE_HOOK_C3_GOSSIP} C3i=${FL_CORE_HOOK_C3_ITEM_USE} "
                "C4=${FL_CORE_HOOK_C4} spell=${FL_CORE_HOOK_SPELL_SCRIPTS} instance=${FL_CORE_HOOK_INSTANCE_HOOKS} "
                "C5q=${FL_CORE_HOOK_C5_QUEST_ABANDON} C7=${FL_CORE_HOOK_C7_GAME_EVENTS} "
                "C8=${FL_CORE_HOOK_C8_AREA_TRIGGER} mask=${FL_CORE_HOOK_MASK}; expected ${C1} ${C1E} ${C2} ${C2U} "
                "${GOSSIP} ${ITEMUSE} ${CMD} ${SPELL} ${INSTANCE} ${MASK} ${QUESTABANDON} ${GAMEEVENTS} ${AREATRIGGER}")
    endif()
endmacro()

# A dispatcher in ScriptMgr has the same method names as the hooks but is not virtual and is not a hook.
set(DISPATCH "
class TC_GAME_API ScriptMgr
{ public: bool OnItemUse(Player* player, Item* item, SpellCastTargets const& targets, ObjectGuid castId); };")

set(HOOKED "${OUT}/hooked/ScriptMgr.h")
file(WRITE ${HOOKED} "
class TC_GAME_API AllCreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureAddWorld(Creature* creature);
    virtual void OnCreatureRemoveWorld(Creature* creature);
    virtual void OnCreatureEngage(Creature* creature, Unit* target);
    virtual void OnCreatureLeaveCombat(Creature* creature);
    virtual void OnCreatureJustDied(Creature* creature, Unit* killer);
    virtual void OnCreatureAppear(Creature* creature);
};
class TC_GAME_API AllGameObjectScript : public ScriptObject
{ public:
    virtual void OnGameObjectAddWorld(GameObject* go);
    virtual void OnGameObjectRemoveWorld(GameObject* go);
    virtual void OnGameObjectUse(GameObject* go, Player* player);
};
class TC_GAME_API PlayerScript : public ScriptObject
{ public:
    virtual void OnGossipSelect(Player* player, ObjectGuid source, uint32 menuId, uint32 listId, std::string const& code);
    virtual bool OnItemUse(Player* player, Item* item, SpellCastTargets const& targets, ObjectGuid castId);
    virtual bool OnCommand(Player* player, std::string_view command);
    virtual void OnQuestAbandon(Player* player, uint32 questId);
    virtual void OnAreaTrigger(Player* player, AreaTriggerEntry const* trigger, bool entered);
};
class TC_GAME_API GlobalSpellScriptLoader : public ScriptObject
{ public:
    virtual SpellScript* GetSpellScript(SpellInfo const* spellInfo) const;
    virtual AuraScript* GetAuraScript(SpellInfo const* spellInfo) const;
};
class TC_GAME_API WorldScript : public ScriptObject
{ public:
    virtual void OnGameEventStart(uint16 eventId);
    virtual void OnGameEventStop(uint16 eventId);
    virtual void OnInstanceMapLoad(InstanceMap* map, char const* saveData);
    virtual bool OnInstanceEncounterCheck(InstanceMap* map);
};${DISPATCH}")
forever_lua_detect_core_hooks("${HOOKED}")
expect_hooks("every hook" 1 1 1 1 1 1 1 1 1 4095 1 1 1)

# The same declarations with every parameter renamed, other spacing and return types: still detected.
set(RENAMED "${OUT}/renamed/ScriptMgr.h")
file(WRITE ${RENAMED} "
class  TC_GAME_API  AllCreatureScript : public ScriptObject
{ public:
    virtual void
      OnCreatureAddWorld (Creature* c);
    virtual void OnCreatureRemoveWorld(Creature *cr);
    virtual   void OnCreatureEngage(Creature* mob, Unit* victim);
    virtual void OnCreatureLeaveCombat( Creature * mob );
    virtual void OnCreatureJustDied(Creature* mob, Unit* who);
    virtual void OnCreatureAppear(Creature* mob);
};
class TC_GAME_API AllGameObjectScript : public ScriptObject
{ public:
    virtual void OnGameObjectAddWorld(GameObject* gameobject);
    virtual void OnGameObjectRemoveWorld(GameObject* gameobject);
    virtual void OnGameObjectUse(GameObject* gameobject, Player* user);
};
class TC_GAME_API PlayerScript : public ScriptObject
{ public:
    virtual void OnGossipSelect(Player* p, ObjectGuid src, uint32 menu, uint32 index, std::string const& text);
    virtual bool OnItemUse(Player* p, Item* i, SpellCastTargets const& t, ObjectGuid id);
    virtual bool OnCommand(Player* p, std::string_view text);
    virtual void OnQuestAbandon(Player* p, uint32 q);
    virtual void OnAreaTrigger(Player* p, AreaTriggerEntry const* t, bool in);
};
class  TC_GAME_API GlobalSpellScriptLoader : public ScriptObject
{ public:
    virtual  SpellScript*  GetSpellScript (SpellInfo const* info) const;
    virtual AuraScript* GetAuraScript(SpellInfo const* info) const;
};
class TC_GAME_API WorldScript : public ScriptObject
{ public:
    virtual void OnGameEventStart(uint16 ev);
    virtual void OnGameEventStop(uint16 ev);
    virtual void
      OnInstanceMapLoad (InstanceMap* m, char const* data);
    virtual bool OnInstanceEncounterCheck( InstanceMap* m );
};")
forever_lua_detect_core_hooks("${RENAMED}")
expect_hooks("renamed parameters" 1 1 1 1 1 1 1 1 1 4095 1 1 1)

# Only add/remove (no combat or use notifications): the C1/C2 base hooks without the extras.
set(BASEONLY "${OUT}/baseonly/ScriptMgr.h")
file(WRITE ${BASEONLY} "
class TC_GAME_API AllCreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureAddWorld(Creature* creature);
    virtual void OnCreatureRemoveWorld(Creature* creature);
    virtual void OnCreatureEngage(Creature* creature, Unit* target);
};
class TC_GAME_API AllGameObjectScript : public ScriptObject
{ public:
    virtual void OnGameObjectAddWorld(GameObject* go);
    virtual void OnGameObjectRemoveWorld(GameObject* go);
};")
forever_lua_detect_core_hooks("${BASEONLY}")
expect_hooks("add/remove only" 1 0 1 0 0 0 0 0 0 3 0 0 0)

# The header the pushed core branches really carry (AllCreatureScript + AllGameObjectScript, no PlayerScript hooks):
# C1, its notifications, C2 and its use: bits 1+2+32+64.
set(REAL "${OUT}/real/ScriptMgr.h")
file(WRITE ${REAL} "
class TC_GAME_API AllCreatureScript : public ScriptObject
{
    protected:
        explicit AllCreatureScript(char const* name) noexcept;
    public:
        ~AllCreatureScript();
        // Called when a creature (pets included) is added to the world.
        virtual void OnCreatureAddWorld(Creature* creature);
        virtual void OnCreatureRemoveWorld(Creature* creature);
        virtual void OnCreatureEngage(Creature* creature, Unit* target);
        virtual void OnCreatureLeaveCombat(Creature* creature);
        virtual void OnCreatureJustDied(Creature* creature, Unit* killer);
        virtual void OnCreatureAppear(Creature* creature);
};
class TC_GAME_API AllGameObjectScript : public ScriptObject
{
    public:
        virtual void OnGameObjectAddWorld(GameObject* go);
        virtual void OnGameObjectRemoveWorld(GameObject* go);
        virtual void OnGameObjectUse(GameObject* go, Player* player);
};
class TC_GAME_API ScriptMgr
{ public: void OnCreatureAppear(Creature* creature); void OnCreatureLeaveCombat(Creature* creature); };")
forever_lua_detect_core_hooks("${REAL}")
expect_hooks("the pushed core branches" 1 1 1 1 0 0 0 0 0 99 0 0 0)

# ForeverCore 0.1.40: AllCreatureScript and AllGameObjectScript with the protected constructor, the non-virtual
# destructor and the multi-line comment blocks between the virtuals, plus the PlayerScript hooks and the non-virtual
# ScriptMgr dispatchers. Every hook, mask 127.
set(CORE0140 "${OUT}/core0140/ScriptMgr.h")
file(WRITE ${CORE0140} "
class TC_GAME_API AllCreatureScript : public ScriptObject
{
    protected:

        explicit AllCreatureScript(char const* name) noexcept;

    public:

        ~AllCreatureScript();

        // Called when a creature (pets included) is added to the world (map thread, maps update in parallel).
        virtual void OnCreatureAddWorld(Creature* creature);

        // Called when a creature has been removed from the world (map thread). IsInWorld() is already false.
        // Do not despawn or delete the creature from this hook (the AI still holds it): defer by GUID.
        virtual void OnCreatureRemoveWorld(Creature* creature);

        // The hooks below only tell a script what happened (no ScriptName needed): a script cannot change the outcome.
        // A handler must not kill, despawn or end combat synchronously (EndAllPvECombat's loop holds a reference).
        virtual void OnCreatureEngage(Creature* creature, Unit* target);
        virtual void OnCreatureLeaveCombat(Creature* creature);
        virtual void OnCreatureJustDied(Creature* creature, Unit* killer);
        virtual void OnCreatureAppear(Creature* creature);
};
class TC_GAME_API AllGameObjectScript : public ScriptObject
{
    protected:

        explicit AllGameObjectScript(char const* name) noexcept;

    public:

        ~AllGameObjectScript();

        // Called when a game object (a transport included, at every map crossing) is added to the world.
        virtual void OnGameObjectAddWorld(GameObject* go);

        // Called after the object left the world (its use may have removed it): do not touch the object.
        virtual void OnGameObjectRemoveWorld(GameObject* go);

        // Called after the AI's OnGossipHello, also for the default action (the use cannot be stopped).
        virtual void OnGameObjectUse(GameObject* go, Player* player);
};
class TC_GAME_API PlayerScript : public ScriptObject
{ public:
    virtual void OnGossipSelect(Player* player, ObjectGuid source, uint32 menuId, uint32 listId, std::string const& code);
    virtual bool OnItemUse(Player* player, Item* item, SpellCastTargets const& targets, ObjectGuid castId);
    virtual bool OnCommand(Player* player, std::string_view command);
};
class TC_GAME_API ScriptMgr
{ public:
    void OnCreatureAddWorld(Creature* creature);
    void OnCreatureRemoveWorld(Creature* creature);
    void OnCreatureEngage(Creature* creature, Unit* target);
    void OnCreatureLeaveCombat(Creature* creature);
    void OnCreatureJustDied(Creature* creature, Unit* killer);
    void OnCreatureAppear(Creature* creature);
    void OnGameObjectAddWorld(GameObject* go);
    void OnGameObjectRemoveWorld(GameObject* go);
    void OnGameObjectUse(GameObject* go, Player* player); };")
forever_lua_detect_core_hooks("${CORE0140}")
expect_hooks("the 0.1.40 shape" 1 1 1 1 1 1 1 0 0 127 0 0 0)

# ForeverCore 0.1.41 (the three approximation hooks): PlayerScript::OnQuestAbandon and OnAreaTrigger, and WorldScript::
# OnGameEventStart/Stop as a pair. None of C1-C4: mask 128 + 256 + 512 = 896.
set(CORE0141 "${OUT}/core0141/ScriptMgr.h")
file(WRITE ${CORE0141} "
class TC_GAME_API WorldScript : public ScriptObject
{
    public:
        virtual void OnGameEventStart(uint16 eventId);
        virtual void OnGameEventStop(uint16 eventId);
};
class TC_GAME_API PlayerScript : public ScriptObject
{ public:
    virtual void OnQuestStatusChange(Player* player, uint32 questId);
    virtual void OnAreaTrigger(Player* player, AreaTriggerEntry const* trigger, bool entered);
    virtual void OnQuestAbandon(Player* player, uint32 questId);
};
class TC_GAME_API ScriptMgr
{ public: void OnGameEventStart(uint16 eventId); void OnGameEventStop(uint16 eventId); };")
forever_lua_detect_core_hooks("${CORE0141}")
expect_hooks("the 0.1.41 additions" 0 0 0 0 0 0 0 0 0 896 1 1 1)

# Half a pair is not the hook: OnGameEventStart without OnGameEventStop leaves C7 off (the poll stays active).
set(HALF "${OUT}/half/ScriptMgr.h")
file(WRITE ${HALF} "
class TC_GAME_API WorldScript : public ScriptObject
{ public: virtual void OnGameEventStart(uint16 eventId); };")
forever_lua_detect_core_hooks("${HALF}")
expect_hooks("half a game-event pair" 0 0 0 0 0 0 0 0 0 0 0 0 0)

# ForeverCore 0.1.41 in full: the 0.1.40 shape plus GlobalSpellScriptLoader (C9/C14), WorldScript's instance hooks
# (C11) and the single 0.1.41 player/world hooks. Every bit on: mask 127 + 128 + 256 + 512 + 1024 + 2048 = 4095.
set(CORE0141FULL "${OUT}/core0141full/ScriptMgr.h")
file(WRITE ${CORE0141FULL} "
class TC_GAME_API AllCreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureAddWorld(Creature* creature);
    virtual void OnCreatureRemoveWorld(Creature* creature);
    virtual void OnCreatureEngage(Creature* creature, Unit* target);
    virtual void OnCreatureLeaveCombat(Creature* creature);
    virtual void OnCreatureJustDied(Creature* creature, Unit* killer);
    virtual void OnCreatureAppear(Creature* creature);
};
class TC_GAME_API AllGameObjectScript : public ScriptObject
{ public:
    virtual void OnGameObjectAddWorld(GameObject* go);
    virtual void OnGameObjectRemoveWorld(GameObject* go);
    virtual void OnGameObjectUse(GameObject* go, Player* player);
};
class TC_GAME_API PlayerScript : public ScriptObject
{ public:
    virtual void OnGossipSelect(Player* player, ObjectGuid source, uint32 menuId, uint32 listId, std::string const& code);
    virtual bool OnItemUse(Player* player, Item* item, SpellCastTargets const& targets, ObjectGuid castId);
    virtual bool OnCommand(Player* player, std::string_view command);
    virtual void OnQuestAbandon(Player* player, uint32 questId);
    virtual void OnAreaTrigger(Player* player, AreaTriggerEntry const* trigger, bool entered);
};
class TC_GAME_API GlobalSpellScriptLoader : public ScriptObject
{
    protected:
        explicit GlobalSpellScriptLoader(char const* name) noexcept;
    public:
        // Return a fully valid SpellScript pointer, or nullptr for a spell this loader does not handle.
        virtual SpellScript* GetSpellScript(SpellInfo const* spellInfo) const;
        virtual AuraScript* GetAuraScript(SpellInfo const* spellInfo) const;
};
class TC_GAME_API WorldScript : public ScriptObject
{
    public:
        virtual void OnGameEventStart(uint16 eventId);
        virtual void OnGameEventStop(uint16 eventId);
        virtual void OnInstanceMapLoad(InstanceMap* map, char const* saveData);
        virtual bool OnInstanceEncounterCheck(InstanceMap* map);
};
class TC_GAME_API ScriptMgr
{ public:
    void OnGameEventStart(uint16 eventId);
    void OnGameEventStop(uint16 eventId);
    void OnInstanceMapLoad(InstanceMap* map, char const* saveData);
    bool OnInstanceEncounterCheck(InstanceMap* map); };")
forever_lua_detect_core_hooks("${CORE0141FULL}")
expect_hooks("the 0.1.41 full shape" 1 1 1 1 1 1 1 1 1 4095 1 1 1)

# Each new hook needs its whole pair: one method alone is not the API.
set(SPELLONLY "${OUT}/spellonly/ScriptMgr.h")
file(WRITE ${SPELLONLY} "
class TC_GAME_API GlobalSpellScriptLoader : public ScriptObject
{ public:
    virtual SpellScript* GetSpellScript(SpellInfo const* spellInfo) const;
};
class TC_GAME_API WorldScript : public ScriptObject
{ public:
    virtual void OnInstanceMapLoad(InstanceMap* map, char const* saveData); };")
forever_lua_detect_core_hooks("${SPELLONLY}")
expect_hooks("half of each new hook" 0 0 0 0 0 0 0 0 0 0 0 0 0)

# The same method names in unrelated script classes do not count (the class scope is the whole point).
set(CROSSNEW "${OUT}/crossnew/ScriptMgr.h")
file(WRITE ${CROSSNEW} "
class TC_GAME_API SpellScriptLoader : public ScriptObject
{ public:
    virtual SpellScript* GetSpellScript(SpellInfo const* spellInfo) const;
    virtual AuraScript* GetAuraScript(SpellInfo const* spellInfo) const;
};
class TC_GAME_API InstanceMapScript : public ScriptObject
{ public:
    virtual void OnInstanceMapLoad(InstanceMap* map, char const* saveData);
    virtual bool OnInstanceEncounterCheck(InstanceMap* map); };")
forever_lua_detect_core_hooks("${CROSSNEW}")
expect_hooks("new hook names in other classes" 0 0 0 0 0 0 0 0 0 0 0 0 0)

# ForeverCore 0.1.39.1: no AllCreatureScript / AllGameObjectScript, only the PlayerScript hooks. C3 and C4 stay on,
# C1, C2 and their notifications do not: mask 28.
set(CORE013901 "${OUT}/core013901/ScriptMgr.h")
file(WRITE ${CORE013901} "
class TC_GAME_API PlayerScript : public ScriptObject
{ public:
    virtual void OnGossipSelect(Player* player, ObjectGuid source, uint32 menuId, uint32 listId, std::string const& code);
    virtual bool OnItemUse(Player* player, Item* item, SpellCastTargets const& targets, ObjectGuid castId);
    virtual bool OnCommand(Player* player, std::string_view command);
};
class TC_GAME_API ScriptMgr
{ public: bool OnItemUse(Player* player, Item* item, SpellCastTargets const& targets, ObjectGuid castId); };")
forever_lua_detect_core_hooks("${CORE013901}")
expect_hooks("the 0.1.39.1 shape" 0 0 0 0 1 1 1 0 0 28 0 0 0)

# The first E6 draft's notification names (Evade/Reset) are not hooks of the real core: the notifications stay off.
set(OLDNAMES "${OUT}/oldnames/ScriptMgr.h")
file(WRITE ${OLDNAMES} "
class TC_GAME_API AllCreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureAddWorld(Creature* creature);
    virtual void OnCreatureRemoveWorld(Creature* creature);
    virtual void OnCreatureEngage(Creature* creature, Unit* target);
    virtual void OnCreatureEvade(Creature* creature);
    virtual void OnCreatureJustDied(Creature* creature, Unit* killer);
    virtual void OnCreatureReset(Creature* creature);
};")
forever_lua_detect_core_hooks("${OLDNAMES}")
expect_hooks("old names" 1 0 0 0 0 0 0 0 0 1 0 0 0)

# The same method names declared ONLY in unrelated classes (and a non-virtual dispatcher) enable nothing: the scan is scoped
# to the AllCreatureScript / AllGameObjectScript / PlayerScript / GlobalSpellScriptLoader / WorldScript bodies.
set(CROSS "${OUT}/cross/ScriptMgr.h")
file(WRITE ${CROSS} "
class TC_GAME_API CreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureAddWorld(Creature* creature);
    virtual void OnCreatureRemoveWorld(Creature* creature);
    virtual void OnCreatureEngage(Creature* creature, Unit* target);
    virtual void OnCreatureLeaveCombat(Creature* creature);
    virtual void OnCreatureJustDied(Creature* creature, Unit* killer);
    virtual void OnCreatureAppear(Creature* creature);
};
class TC_GAME_API GameObjectScript : public ScriptObject
{ public:
    virtual void OnGameObjectAddWorld(GameObject* go);
    virtual void OnGameObjectRemoveWorld(GameObject* go);
    virtual void OnGameObjectUse(GameObject* go, Player* player);
};
class TC_GAME_API ItemScript : public ScriptObject
{ public:
    virtual void OnGossipSelect(Player* player, ObjectGuid source, uint32 menuId, uint32 listId, std::string const& code);
    virtual bool OnItemUse(Player* player, Item* item, SpellCastTargets const& targets, ObjectGuid castId);
    virtual bool OnCommand(Player* player, std::string_view command);
    virtual void OnQuestAbandon(Player* player, uint32 questId);
    virtual void OnAreaTrigger(Player* player, AreaTriggerEntry const* trigger, bool entered);
};
class TC_GAME_API CreatureScriptB : public ScriptObject
{ public:
    virtual void OnGameEventStart(uint16 eventId);
    virtual void OnGameEventStop(uint16 eventId);
};
class TC_GAME_API SpellScriptLoaderB : public ScriptObject
{ public:
    virtual SpellScript* GetSpellScript(SpellInfo const* spellInfo) const;
    virtual AuraScript* GetAuraScript(SpellInfo const* spellInfo) const;
};
class TC_GAME_API InstanceMapScriptB : public ScriptObject
{ public:
    virtual void OnInstanceMapLoad(InstanceMap* map, char const* saveData);
    virtual bool OnInstanceEncounterCheck(InstanceMap* map);
};
class TC_GAME_API AllCreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureAddWorld(Creature* creature);
};
class TC_GAME_API PlayerScript : public ScriptObject
{ public: virtual void OnSpellCast(Player* player, Spell* spell, bool skipCheck); };${DISPATCH}")
forever_lua_detect_core_hooks("${CROSS}")
expect_hooks("same names in unrelated classes" 0 0 0 0 0 0 0 0 0 0 0 0 0)

# The methods split over classes: each is found only in its own class body, nested braces inside a body do not end it.
set(NESTED "${OUT}/nested/ScriptMgr.h")
file(WRITE ${NESTED} "
class TC_GAME_API AllCreatureScript : public ScriptObject
{ public:
    struct Helper { int x; };
    virtual void OnCreatureAddWorld(Creature* creature);
    virtual void OnCreatureRemoveWorld(Creature* creature);
};
class TC_GAME_API AllGameObjectScript : public ScriptObject
{ public:
    virtual void OnGameObjectAddWorld(GameObject* go);
    virtual void OnGameObjectRemoveWorld(GameObject* go);
};
class TC_GAME_API CreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureEngage(Creature* creature, Unit* target);
    virtual void OnCreatureLeaveCombat(Creature* creature);
    virtual void OnCreatureJustDied(Creature* creature, Unit* killer);
    virtual void OnCreatureAppear(Creature* creature);
};")
forever_lua_detect_core_hooks("${NESTED}")
expect_hooks("events in another class, nested struct" 1 0 1 0 0 0 0 0 0 3 0 0 0)

# The old AI-replacement hook is not a hook this module uses, and a hook named only in a comment is not a hook.
set(STALE "${OUT}/stale/ScriptMgr.h")
file(WRITE ${STALE} "
// virtual void OnCreatureAddWorld(Creature* creature); virtual void OnCreatureRemoveWorld(Creature* creature);
// virtual void OnQuestAbandon(Player* player, uint32 questId); virtual void OnGameEventStart(uint16 eventId);
// virtual SpellScript* GetSpellScript(SpellInfo const* info) const; virtual bool OnInstanceEncounterCheck(InstanceMap* m);
/* virtual bool OnCommand(Player* player, std::string_view command); virtual void OnAreaTrigger(Player* p, AreaTriggerEntry const* t, bool in); */
class TC_GAME_API AllCreatureScript : public ScriptObject
{ public:
    virtual void OnCreatureAICreate(Creature* creature, CreatureAI*& ai);
};
class TC_GAME_API PlayerScript : public ScriptObject
{ public: virtual void OnSpellCast(Player* player, Spell* spell, bool skipCheck); };${DISPATCH}")
forever_lua_detect_core_hooks("${STALE}")
expect_hooks("stale and commented" 0 0 0 0 0 0 0 0 0 0 0 0 0)

set(BARE "${OUT}/bare/ScriptMgr.h")
file(WRITE ${BARE} "
class TC_GAME_API PlayerScript : public ScriptObject
{ public: virtual void OnSpellCast(Player* player, Spell* spell, bool skipCheck); };")
forever_lua_detect_core_hooks("${BARE}")
expect_hooks("bare header" 0 0 0 0 0 0 0 0 0 0 0 0 0)

forever_lua_detect_core_hooks("${OUT}/missing/ScriptMgr.h")
expect_hooks("missing header" 0 0 0 0 0 0 0 0 0 0 0 0 0)
message(STATUS "core hook detection: ok")
