# TortuLua: Eluna-mode API coverage

What an Eluna-style script can call in TortuLua, and every documented Eluna name it cannot. The engine side is read from the registration code itself (`src/engine/elu/*.cpp`, `src/engine/EluAlias.cpp`), the documented side from `docs/coverage/eluna-documented-api.json` (Eluna's published documentation plus the maintainers' API specification, sections 2-4 and 7). Regenerate with `tools/coverage/gen_coverage.py --write`; `tools/coverage/gen_coverage.py --check` fails when the engine registers a name this file does not list.

Status is computed for the pinned core **with** the C1-C4 core hooks plus the 0.1.41 hooks C5 (quest abandon), C7 (game events), C8 (area trigger), C9/C14 (the spell loader) and C11 (instance LOAD and CHECK_ENCOUNTER) — ForeverCore 0.1.41, detection mask 4095: those events fire globally, without the ScriptName interim path, while the spell/aura events, the dummy effect events and instance LOAD/CHECK_ENCOUNTER compile out on 0.1.39 and 0.1.40 (their note says so). An event whose notification still needs a hook the core lacks registers and logs `needs core hook Cn` once; `Requires` names that hook. C10 and C13 have no core hook on this pin, with one exception: C11's CREATURE_CREATE and GAMEOBJECT_CREATE on dungeon and raid maps are forwarded from the C1/C2 add hooks. On an older core (0.1.40: mask 127) the three approximation events keep their documented fallback: server 24 the forever_lua_areatrigger ScriptName, 34/35 the once-per-tick poll, and player 38 becomes a `needs core hook C5` stub.

Status legend: **implemented** = registered and works; **implemented (approximation)** = registered and fires through a derived path, with the limits named in the Note (an area trigger ScriptName, a once-per-tick poll of the game-event list; both only on a core without the 0.1.41 hook); **stub** = the call or the registration raises the documented error (`not available on Classic 1.60`, `not available on this core`, `needs core hook Cn`); **missing** = documented and not in the engine; **extra** = in the engine and not in the documented API (our extensions, the Lua sandbox).

## Summary

| Family | Documented | Implemented | Stub | Missing | Implemented % | Resolvable % |
|---|---|---|---|---|---|---|
| Global | 110 | 107 | 3 | 0 | 97% | 100% |
| Object | 30 | 13 | 17 | 0 | 43% | 100% |
| WorldObject | 51 | 49 | 2 | 0 | 96% | 100% |
| Unit | 167 | 164 | 3 | 0 | 98% | 100% |
| Player | 263 | 241 | 22 | 0 | 92% | 100% |
| Creature | 94 | 90 | 4 | 0 | 96% | 100% |
| GameObject | 20 | 19 | 1 | 0 | 95% | 100% |
| Item | 66 | 58 | 8 | 0 | 88% | 100% |
| Group | 27 | 27 | 0 | 0 | 100% | 100% |
| Guild | 16 | 14 | 2 | 0 | 88% | 100% |
| Quest | 13 | 13 | 0 | 0 | 100% | 100% |
| Spell | 40 | 40 | 0 | 0 | 100% | 100% |
| Aura | 14 | 14 | 0 | 0 | 100% | 100% |
| Map | 19 | 17 | 2 | 0 | 89% | 100% |
| ElunaQuery | 17 | 17 | 0 | 0 | 100% | 100% |
| WorldPacket | 23 | 23 | 0 | 0 | 100% | 100% |
| Corpse | 5 | 5 | 0 | 0 | 100% | 100% |
| BattleGround | 18 | 18 | 0 | 0 | 100% | 100% |
| Vehicle | 6 | 0 | 6 | 0 | 0% | 100% |
| AuraEffect | 23 | 23 | 0 | 0 | 100% | 100% |
| ElunaProcInfo | 28 | 27 | 1 | 0 | 96% | 100% |
| SpellInfo | 190 | 186 | 4 | 0 | 98% | 100% |
| events: server | 34 | 34 | 0 | 0 | 100% | 100% |
| events: player | 51 | 34 | 17 | 0 | 67% | 100% |
| events: creature | 28 | 28 | 0 | 0 | 100% | 100% |
| events: gameobject | 13 | 11 | 2 | 0 | 85% | 100% |
| events: item | 8 | 5 | 3 | 0 | 62% | 100% |
| events: player gossip | 2 | 2 | 0 | 0 | 100% | 100% |
| events: creature gossip | 2 | 2 | 0 | 0 | 100% | 100% |
| events: gameobject gossip | 2 | 2 | 0 | 0 | 100% | 100% |
| events: item gossip | 2 | 2 | 0 | 0 | 100% | 100% |
| events: group | 7 | 5 | 2 | 0 | 71% | 100% |
| events: guild | 11 | 9 | 2 | 0 | 82% | 100% |
| events: map | 7 | 7 | 0 | 0 | 100% | 100% |
| events: instance | 7 | 4 | 3 | 0 | 57% | 100% |
| events: packet | 2 | 2 | 0 | 0 | 100% | 100% |
| events: battleground | 4 | 4 | 0 | 0 | 100% | 100% |
| events: spell | 23 | 23 | 0 | 0 | 100% | 100% |
| **all** | **1443** | **1339** | **104** | **0** | **93%** | **100%** |

`Implemented %` counts the names a script can call and get a result; `Resolvable %` also counts the documented stubs (the call exists and raises the documented error instead of `attempt to call a nil value`). A class row counts the class's own documented methods; inherited ones are counted on the class the documentation declares them on.

Class notes: `Object` — the 17 update-field and flag stubs: this core stores typed update-field fragments, and the setter type is private to its entity classes (Object/Updates/UpdateField.h: UpdateFieldPrivateSetter), so there is no public by-index or by-flag reader/writer; `Map` — the two instance-data stubs: this core's InstanceScript has no generic data store; encounter state is boss-state and persistent-value members registered by C++ scripts (Instances/InstanceScript.h); `AuraEffect` — reachable from a spell event handler when built against ForeverCore 0.1.41; the 23 spell events compile out on 0.1.39 and 0.1.40; `ElunaProcInfo` — reachable from a spell event handler when built against ForeverCore 0.1.41; the 23 spell events compile out on 0.1.39 and 0.1.40.

Test-mode only: 19 names in 8 toolkit tables (`Event`, `Timer`, `Cmd`, `World`, `Db`, `Json`, `Gm`, the `Data` alias) are installed with `Mode = test` and are not part of the eluna surface (appendix A).

## The surface

### Global functions

| Documented global | Status | Note |
|---|---|---|
| `AddTaxiPath` | **stub** | stub: not available (this server) |
| `AddVendorItem` | implemented |  |
| `AuthDBExecute` | implemented |  |
| `AuthDBQuery` | implemented |  |
| `AuthDBQueryAsync` | implemented |  |
| `Ban` | implemented |  |
| `CharDBExecute` | implemented |  |
| `CharDBQuery` | implemented |  |
| `CharDBQueryAsync` | implemented |  |
| `ClearBattleGroundEvents` | implemented |  |
| `ClearCreatureEvents` | implemented |  |
| `ClearCreatureGossipEvents` | implemented |  |
| `ClearGameObjectEvents` | implemented |  |
| `ClearGameObjectGossipEvents` | implemented |  |
| `ClearGroupEvents` | implemented |  |
| `ClearGuildEvents` | implemented |  |
| `ClearInstanceEvents` | implemented |  |
| `ClearItemEvents` | implemented |  |
| `ClearItemGossipEvents` | implemented |  |
| `ClearMapEvents` | implemented |  |
| `ClearPacketEvents` | implemented |  |
| `ClearPlayerEvents` | implemented |  |
| `ClearPlayerGossipEvents` | implemented |  |
| `ClearServerEvents` | implemented |  |
| `ClearUniqueCreatureEvents` | implemented |  |
| `CreateLongLong` | implemented | returns a native Lua 5.4 signed 64-bit integer |
| `CreateLuaEvent` | implemented |  |
| `CreatePacket` | implemented |  |
| `CreateULongLong` | implemented | returns a native Lua 5.4 64-bit integer |
| `GetActiveGameEvents` | implemented |  |
| `GetAreaName` | implemented |  |
| `GetCoreExpansion` | implemented | answers 0 (Classic 1.60) |
| `GetCoreName` | implemented | answers ForeverCore |
| `GetCoreVersion` | implemented |  |
| `GetCurrTime` | implemented |  |
| `GetGUIDEntry` | implemented |  |
| `GetGUIDLow` | implemented |  |
| `GetGUIDType` | implemented |  |
| `GetGameTime` | implemented |  |
| `GetGuildByLeaderGUID` | implemented |  |
| `GetGuildByName` | implemented |  |
| `GetItemGUID` | implemented | returns the 32-digit hex guid (same form as Object:GetGUID) |
| `GetItemLink` | implemented |  |
| `GetLuaEngine` | implemented | answers ForeverLua |
| `GetMapById` | implemented |  |
| `GetObjectGUID` | implemented | returns the 32-digit hex guid (same form as Object:GetGUID); optional third mapId defaults to 0 (required to match spawns off map 0) |
| `GetOwnerHalaa` | **stub** | stub: not available (Classic 1.60) |
| `GetPlayerByGUID` | implemented |  |
| `GetPlayerByName` | implemented |  |
| `GetPlayerCount` | implemented |  |
| `GetPlayerGUID` | implemented | returns the 32-digit hex guid (same form as Object:GetGUID) |
| `GetPlayersInWorld` | implemented |  |
| `GetPlayersOnMap` | implemented |  |
| `GetQuest` | implemented |  |
| `GetRealmID` | implemented |  |
| `GetSpellInfo` | implemented |  |
| `GetStateInstanceId` | implemented |  |
| `GetStateMap` | implemented |  |
| `GetStateMapId` | implemented |  |
| `GetTimeDiff` | implemented |  |
| `GetUnitGUID` | implemented | returns the 32-digit hex guid (same form as Object:GetGUID); optional third mapId defaults to 0 (required to match spawns off map 0) |
| `IsBagPos` | implemented |  |
| `IsBankPos` | implemented |  |
| `IsCompatibilityMode` | implemented |  |
| `IsEquipmentPos` | implemented |  |
| `IsGameEventActive` | implemented |  |
| `IsInventoryPos` | implemented |  |
| `Kick` | implemented |  |
| `PerformIngameSpawn` | implemented | save writes the spawn to the creature/gameobject table (eluna mode trusts its scripts) |
| `PrintDebug` | implemented |  |
| `PrintError` | implemented |  |
| `PrintInfo` | implemented |  |
| `RegisterBGEvent` | implemented |  |
| `RegisterCreatureEvent` | implemented |  |
| `RegisterCreatureGossipEvent` | implemented |  |
| `RegisterGameObjectEvent` | implemented |  |
| `RegisterGameObjectGossipEvent` | implemented |  |
| `RegisterGroupEvent` | implemented |  |
| `RegisterGuildEvent` | implemented |  |
| `RegisterInstanceEvent` | implemented | CREATURE_CREATE (5) and GAMEOBJECT_CREATE (6) come from the C1/C2 hooks (0.1.40), LOAD (2) and CHECK_ENCOUNTER (7) from WorldScript's instance hooks (0.1.41); INITIALIZE (1), UPDATE (3) and PLAYER_ENTER (4) still need InstanceScript forwarding. CHECK_ENCOUNTER is published by the world update, not run in the hook (the core asks from any thread): the watch starts at LOAD, lasts until the map is gone and every ask reports the last world update's answer, so a fight running when the instance loads is visible from the first ask after that update (an ask the core makes in the same stack as the map creation, before the first update, still reads false). CHECK_ENCOUNTER is a query, so its registration takes no shot count. An instance id is the core's runtime id and is reused, including by a later run of the same dungeon, so a handler that keeps per-run state re-registers for each run and clears it (ClearInstanceEvents) when the run ends |
| `RegisterItemEvent` | implemented |  |
| `RegisterItemGossipEvent` | implemented |  |
| `RegisterMapEvent` | implemented |  |
| `RegisterPacketEvent` | implemented |  |
| `RegisterPlayerEvent` | implemented |  |
| `RegisterPlayerGossipEvent` | implemented |  |
| `RegisterServerEvent` | implemented |  |
| `RegisterSpellEvent` | implemented | all 23 events run through one GlobalSpellScriptLoader built against ForeverCore 0.1.41; the adapter is compiled out on 0.1.39 and 0.1.40, where the registration stays a stub |
| `RegisterUniqueCreatureEvent` | implemented |  |
| `RegisterVehicleEvent` | **stub** | stub: not available (Classic 1.60) |
| `ReloadEluna` | implemented |  |
| `RemoveEventById` | implemented |  |
| `RemoveEvents` | implemented |  |
| `RunCommand` | implemented |  |
| `SaveAllPlayers` | implemented |  |
| `SendMail` | implemented |  |
| `SendWorldMessage` | implemented |  |
| `StartGameEvent` | implemented |  |
| `StopGameEvent` | implemented |  |
| `VendorRemoveAllItems` | implemented |  |
| `VendorRemoveItem` | implemented |  |
| `WorldDBExecute` | implemented |  |
| `WorldDBQuery` | implemented |  |
| `WorldDBQueryAsync` | implemented |  |
| `bit_and` | implemented |  |
| `bit_lshift` | implemented |  |
| `bit_not` | implemented |  |
| `bit_or` | implemented |  |
| `bit_rshift` | implemented |  |
| `bit_xor` | implemented |  |
### Global extras (in the engine, not in the documented API)

| Name | Note |
|---|---|
| `BotCommanderPlace` | our extension (B2): the chat form of place/rally/fall back, for one player's bots |
| `BotsInterrupt` | our extension (B2): the party's interrupt for a unit, one order returned |
| `ClearBotEvents` | our extension (B1): clears the bot handlers |
| `ForeverData` | our extension (E3): the persistent per-script table |
| `GetBotByGUID` | our extension (B1): a bot of the snapshot by guid |
| `GetBotByName` | our extension (B1): a bot of the snapshot |
| `GetBots` | our extension (B1): the bot snapshot, in name order |
| `GetBotsInGroup` | our extension (B1): the bots of a group |
| `GetBotsOfMaster` | our extension (B1): the bots a player masters or commands |
| `GetBotsOfOwner` | our extension (B1): the bots of a player's Battle.net account |
| `IsBotApiAvailable` | our extension (B1): the bot API is built into this server |
| `RegisterBotEvent` | our extension (B1): the ten bot events, world state only |
| `RegisterCommand` | our extension (E3): a GM command slot, README 'Writing scripts' |
| `print` | Lua sandbox builtin (Api.cpp registerCommon, both modes) |
| `require` | Lua sandbox module loader (Api.cpp registerCommon, both modes) |

### Class `Object`

Note: the 17 update-field and flag stubs: this core stores typed update-field fragments, and the setter type is private to its entity classes (Object/Updates/UpdateField.h: UpdateFieldPrivateSetter), so there is no public by-index or by-flag reader/writer.

| Documented method | Status | Note |
|---|---|---|
| `GetByteValue` | **stub** | stub: not available (this core) |
| `GetEntry` | implemented |  |
| `GetFloatValue` | **stub** | stub: not available (this core) |
| `GetGUID` | implemented | returns all 128 bits as a 32-digit hex string (the docs type is a 64-bit number); the type, entry and map live in the high half |
| `GetGUIDLow` | implemented |  |
| `GetInt32Value` | **stub** | stub: not available (this core) |
| `GetScale` | implemented |  |
| `GetTypeId` | implemented |  |
| `GetUInt16Value` | **stub** | stub: not available (this core) |
| `GetUInt32Value` | **stub** | stub: not available (this core) |
| `GetUInt64Value` | **stub** | stub: not available (this core) |
| `HasFlag` | **stub** | stub: not available (this core) |
| `IsInWorld` | implemented |  |
| `IsPlayer` | implemented |  |
| `RemoveFlag` | **stub** | stub: not available (this core) |
| `SetByteValue` | **stub** | stub: not available (this core) |
| `SetFlag` | **stub** | stub: not available (this core) |
| `SetFloatValue` | **stub** | stub: not available (this core) |
| `SetInt16Value` | **stub** | stub: not available (this core) |
| `SetInt32Value` | **stub** | stub: not available (this core) |
| `SetScale` | implemented |  |
| `SetUInt16Value` | **stub** | stub: not available (this core) |
| `SetUInt32Value` | **stub** | stub: not available (this core) |
| `SetUInt64Value` | **stub** | stub: not available (this core) |
| `ToCorpse` | implemented |  |
| `ToCreature` | implemented |  |
| `ToGameObject` | implemented |  |
| `ToPlayer` | implemented |  |
| `ToUnit` | implemented |  |
| `UpdateUInt32Value` | **stub** | stub: not available (this core) |
### Class `WorldObject` (inherits `Object`)

| Documented method | Status | Note |
|---|---|---|
| `Data` | implemented |  |
| `GetAngle` | implemented |  |
| `GetAreaId` | implemented |  |
| `GetCreaturesInRange` | implemented |  |
| `GetDistance` | implemented |  |
| `GetDistance2d` | implemented |  |
| `GetExactDistance` | implemented |  |
| `GetExactDistance2d` | implemented |  |
| `GetGameObjectsInRange` | implemented |  |
| `GetInstanceId` | implemented |  |
| `GetLocation` | implemented |  |
| `GetMap` | implemented |  |
| `GetMapId` | implemented |  |
| `GetName` | implemented |  |
| `GetNearestCreature` | implemented |  |
| `GetNearestGameObject` | implemented |  |
| `GetNearestPlayer` | implemented |  |
| `GetNearObject` | implemented |  |
| `GetNearObjects` | implemented |  |
| `GetO` | implemented |  |
| `GetPhaseMask` | **stub** | stub: not available (this core) |
| `GetPlayersInRange` | implemented |  |
| `GetRelativePoint` | implemented |  |
| `GetX` | implemented |  |
| `GetY` | implemented |  |
| `GetZ` | implemented |  |
| `GetZoneId` | implemented |  |
| `IsInBack` | implemented |  |
| `IsInFront` | implemented |  |
| `IsInMap` | implemented |  |
| `IsInRange` | implemented |  |
| `IsInRange2d` | implemented |  |
| `IsInRange3d` | implemented |  |
| `IsWithinDist` | implemented |  |
| `IsWithinDist2d` | implemented |  |
| `IsWithinDist3d` | implemented |  |
| `IsWithinDistInMap` | implemented |  |
| `IsWithinLoS` | implemented |  |
| `PlayDirectSound` | implemented |  |
| `PlayDistanceSound` | implemented |  |
| `PlayMusic` | implemented |  |
| `RegisterEvent` | implemented |  |
| `RemoveEventById` | implemented |  |
| `RemoveEvents` | implemented |  |
| `SendPacket` | implemented |  |
| `SendUnitSay` | implemented |  |
| `SendUnitWhisper` | implemented |  |
| `SendUnitYell` | implemented |  |
| `SetPhaseMask` | **stub** | stub: not available (this core) |
| `SpawnCreature` | implemented |  |
| `SummonGameObject` | implemented |  |
### Class `Unit` (inherits `WorldObject`)

| Documented method | Status | Note |
|---|---|---|
| `AddAura` | implemented |  |
| `AddFlatStatModifier` | implemented |  |
| `AddPctStatModifier` | implemented |  |
| `AddUnitState` | implemented |  |
| `Attack` | implemented |  |
| `AttackStop` | implemented |  |
| `CanModifyStats` | implemented |  |
| `CastCustomSpell` | implemented |  |
| `CastSpell` | implemented |  |
| `CastSpellAoF` | implemented |  |
| `ClearInCombat` | implemented |  |
| `ClearUnitState` | implemented |  |
| `CountPctFromCurHealth` | implemented |  |
| `CountPctFromMaxHealth` | implemented |  |
| `DealDamage` | implemented |  |
| `DealHeal` | implemented |  |
| `DeMorph` | implemented |  |
| `DisableMelee` | implemented |  |
| `Dismount` | implemented |  |
| `Emote` | implemented |  |
| `EmoteState` | implemented |  |
| `GetAura` | implemented |  |
| `GetBaseSpellPower` | implemented |  |
| `GetCharmerGUID` | implemented |  |
| `GetCharmGUID` | implemented |  |
| `GetClass` | implemented |  |
| `GetClassAsString` | implemented |  |
| `GetClassMask` | implemented |  |
| `GetControllerGUID` | implemented |  |
| `GetControllerGUIDS` | implemented |  |
| `GetCreatorGUID` | implemented |  |
| `GetCreatureType` | implemented |  |
| `GetCritterGUID` | implemented |  |
| `GetCurrentSpell` | implemented |  |
| `GetDisplayId` | implemented |  |
| `GetFaction` | implemented |  |
| `GetFriendlyUnitsInRange` | implemented |  |
| `GetGender` | implemented |  |
| `GetHealth` | implemented |  |
| `GetHealthPct` | implemented |  |
| `GetLevel` | implemented |  |
| `GetMaxHealth` | implemented |  |
| `GetMaxPower` | implemented |  |
| `GetMountId` | implemented |  |
| `GetMovementType` | implemented |  |
| `GetNativeDisplayId` | implemented |  |
| `GetOwnedAura` | implemented |  |
| `GetOwner` | implemented |  |
| `GetOwnerGUID` | implemented |  |
| `GetPetGUID` | implemented |  |
| `GetPower` | implemented |  |
| `GetPowerPct` | implemented |  |
| `GetPowerType` | implemented |  |
| `GetRace` | implemented |  |
| `GetRaceAsString` | implemented |  |
| `GetRaceMask` | implemented |  |
| `GetSpeed` | implemented |  |
| `GetStandState` | implemented |  |
| `GetStat` | implemented |  |
| `GetUnfriendlyUnitsInRange` | implemented |  |
| `GetVehicle` | **stub** | stub: not available (Classic 1.60) |
| `GetVehicleKit` | **stub** | stub: not available (Classic 1.60) |
| `GetVictim` | implemented |  |
| `HasAura` | implemented |  |
| `HasUnitState` | implemented |  |
| `HealthAbovePct` | implemented |  |
| `HealthBelowPct` | implemented |  |
| `InterruptSpell` | implemented |  |
| `IsAlive` | implemented |  |
| `IsArmorer` | implemented |  |
| `IsAttackingPlayer` | implemented |  |
| `IsAuctioneer` | implemented |  |
| `IsBanker` | implemented |  |
| `IsBattleMaster` | implemented |  |
| `IsCasting` | implemented |  |
| `IsCharmed` | implemented |  |
| `IsDead` | implemented |  |
| `IsDying` | implemented |  |
| `IsFlying` | implemented |  |
| `IsFriendlyTo` | implemented |  |
| `IsFullHealth` | implemented |  |
| `IsGossip` | implemented |  |
| `IsGuildMaster` | implemented |  |
| `IsHostileTo` | implemented |  |
| `IsInAccessiblePlaceFor` | implemented |  |
| `IsInCombat` | implemented |  |
| `IsInnkeeper` | implemented |  |
| `IsInWater` | implemented |  |
| `IsMounted` | implemented |  |
| `IsMoving` | implemented |  |
| `IsOnVehicle` | **stub** | stub: not available (Classic 1.60) |
| `IsPvPFlagged` | implemented |  |
| `IsQuestGiver` | implemented |  |
| `IsRooted` | implemented |  |
| `IsServiceProvider` | implemented |  |
| `IsSpiritGuide` | implemented |  |
| `IsSpiritHealer` | implemented |  |
| `IsSpiritService` | implemented |  |
| `IsStandState` | implemented |  |
| `IsStopped` | implemented |  |
| `IsTabardDesigner` | implemented |  |
| `IsTaxi` | implemented |  |
| `IsTrainer` | implemented |  |
| `IsUnderWater` | implemented |  |
| `IsVendor` | implemented |  |
| `IsVisible` | implemented |  |
| `Kill` | implemented |  |
| `ModifyPower` | implemented |  |
| `Mount` | implemented |  |
| `MoveChase` | implemented |  |
| `MoveClear` | implemented |  |
| `MoveConfused` | implemented |  |
| `MoveExpire` | implemented |  |
| `MoveFleeing` | implemented |  |
| `MoveFollow` | implemented |  |
| `MoveHome` | implemented |  |
| `MoveIdle` | implemented |  |
| `MoveJump` | implemented |  |
| `MoveRandom` | implemented |  |
| `MoveStop` | implemented |  |
| `MoveTo` | implemented |  |
| `NearTeleport` | implemented |  |
| `PerformEmote` | implemented |  |
| `RemoveAllAuras` | implemented |  |
| `RemoveArenaAuras` | implemented |  |
| `RemoveAura` | implemented |  |
| `RemoveBindSightAuras` | implemented |  |
| `RemoveCharmAuras` | implemented |  |
| `RestoreDisplayId` | implemented |  |
| `RestoreFaction` | implemented |  |
| `SendChatMessageToPlayer` | implemented |  |
| `SendUnitEmote` | implemented |  |
| `SendUnitSay` | implemented |  |
| `SendUnitWhisper` | implemented |  |
| `SendUnitYell` | implemented |  |
| `SetCanFly` | implemented |  |
| `SetConfused` | implemented |  |
| `SetCreatorGUID` | implemented |  |
| `SetCritterGUID` | implemented |  |
| `SetDisplayId` | implemented |  |
| `SetFacing` | implemented |  |
| `SetFacingToObject` | implemented |  |
| `SetFaction` | implemented |  |
| `SetFeared` | implemented |  |
| `SetFFA` | implemented |  |
| `SetHealth` | implemented |  |
| `SetImmuneTo` | implemented |  |
| `SetInCombatWith` | implemented |  |
| `SetLevel` | implemented |  |
| `SetMaxHealth` | implemented |  |
| `SetMaxPower` | implemented |  |
| `SetName` | implemented | non-pet creatures only (refuses Player and Pet handles so SaveToDB/SavePetToDB cannot persist an oversized name); capped at 64 bytes |
| `SetNativeDisplayId` | implemented |  |
| `SetOwnerGUID` | implemented |  |
| `SetPetGUID` | implemented |  |
| `SetPower` | implemented |  |
| `SetPowerType` | implemented |  |
| `SetPvP` | implemented |  |
| `SetRooted` | implemented |  |
| `SetSanctuary` | implemented |  |
| `SetSheath` | implemented |  |
| `SetSpeed` | implemented |  |
| `SetStandState` | implemented |  |
| `SetStunned` | implemented |  |
| `SetVisible` | implemented |  |
| `SetWaterWalk` | implemented |  |
| `StopSpellCast` | implemented |  |
### Class `Player` (inherits `Unit`)

| Documented method | Status | Note |
|---|---|---|
| `AddComboPoints` | implemented |  |
| `AddItem` | implemented |  |
| `AddLifetimeKills` | **stub** | stub: not available (this core) |
| `AddQuest` | implemented |  |
| `AddTalent` | implemented |  |
| `AdvanceAllSkills` | implemented |  |
| `AdvanceSkill` | implemented |  |
| `AdvanceSkillsToMax` | implemented |  |
| `AreaExploredOrEventHappens` | implemented |  |
| `BindToInstance` | implemented |  |
| `CanBlock` | implemented |  |
| `CanCompleteQuest` | implemented |  |
| `CanCompleteRepeatableQuest` | implemented |  |
| `CanEquipItem` | implemented |  |
| `CanFly` | implemented |  |
| `CanParry` | implemented |  |
| `CanRewardQuest` | implemented |  |
| `CanShareQuest` | implemented |  |
| `CanSpeak` | implemented |  |
| `CanTitanGrip` | implemented |  |
| `CanUninviteFromGroup` | implemented |  |
| `CanUseItem` | implemented |  |
| `ClearComboPoints` | implemented |  |
| `CompleteQuest` | implemented |  |
| `DurabilityLoss` | implemented |  |
| `DurabilityLossAll` | implemented |  |
| `DurabilityPointLossForEquipSlot` | implemented |  |
| `DurabilityPointsLoss` | implemented |  |
| `DurabilityPointsLossAll` | implemented |  |
| `DurabilityRepair` | implemented |  |
| `DurabilityRepairAll` | implemented |  |
| `EquipItem` | implemented |  |
| `FailQuest` | implemented |  |
| `GetAccountId` | implemented |  |
| `GetAccountName` | implemented |  |
| `GetActiveSpec` | **stub** | stub: not available (Classic 1.60) |
| `GetArenaPoints` | **stub** | stub: not available (Classic 1.60) |
| `GetBaseSkillValue` | implemented |  |
| `GetBattlegroundId` | implemented |  |
| `GetBattlegroundTypeId` | implemented |  |
| `GetChampioningFaction` | implemented |  |
| `GetChatTag` | implemented |  |
| `GetClass` | implemented | declared on `Unit` |
| `GetCoinage` | implemented |  |
| `GetComboPoints` | implemented |  |
| `GetComboTarget` | implemented |  |
| `GetCorpse` | implemented |  |
| `GetDbcLocale` | implemented |  |
| `GetDbLocaleIndex` | implemented |  |
| `GetDifficulty` | implemented |  |
| `GetDrunkValue` | implemented |  |
| `GetEquippedItemBySlot` | implemented |  |
| `GetFreeTalentPoints` | **stub** | stub: not available (this core) |
| `GetGender` | implemented | declared on `Unit` |
| `GetGMRank` | implemented |  |
| `GetGossipTextId` | implemented |  |
| `GetGroup` | implemented |  |
| `GetGroupInvite` | implemented |  |
| `GetGuild` | implemented |  |
| `GetGuildId` | implemented |  |
| `GetGuildName` | implemented |  |
| `GetGuildRank` | implemented |  |
| `GetHealthBonusFromStamina` | implemented |  |
| `GetHonorPoints` | implemented |  |
| `GetInGameTime` | implemented |  |
| `GetItemByEntry` | implemented |  |
| `GetItemByGUID` | implemented |  |
| `GetItemByPos` | implemented |  |
| `GetItemCount` | implemented |  |
| `GetLatency` | implemented |  |
| `GetLevelPlayedTime` | implemented |  |
| `GetLFGRole` | **stub** | stub: not available (Classic 1.60) |
| `GetLifetimeKills` | implemented |  |
| `GetMailCount` | implemented |  |
| `GetMailItem` | implemented |  |
| `GetManaBonusFromIntellect` | implemented |  |
| `GetMaxSkillValue` | implemented |  |
| `GetNearbyGameObject` | implemented |  |
| `GetNextRandomRaidMember` | implemented |  |
| `GetOriginalGroup` | implemented |  |
| `GetOriginalSubGroup` | implemented |  |
| `GetPhaseMaskForSpawn` | **stub** | stub: not available (this core) |
| `GetPlayerIP` | implemented |  |
| `GetPureMaxSkillValue` | implemented |  |
| `GetPureSkillValue` | implemented |  |
| `GetQuestLevel` | implemented |  |
| `GetQuestRewardStatus` | implemented |  |
| `GetQuestStatus` | implemented |  |
| `GetRace` | implemented | declared on `Unit` |
| `GetRecruiterId` | implemented |  |
| `GetReputation` | implemented |  |
| `GetReputationRank` | implemented |  |
| `GetReqKillOrCastCurrentCount` | implemented |  |
| `GetRestBonus` | implemented |  |
| `GetSelectedPlayer` | implemented |  |
| `GetSelectedUnit` | implemented |  |
| `GetSelection` | implemented |  |
| `GetShieldBlockValue` | implemented |  |
| `GetSkillPermBonusValue` | implemented |  |
| `GetSkillTempBonusValue` | implemented |  |
| `GetSkillValue` | implemented |  |
| `GetSpecsCount` | **stub** | stub: not available (Classic 1.60) |
| `GetSpellCooldownDelay` | implemented |  |
| `GetSubGroup` | implemented |  |
| `GetTeam` | implemented |  |
| `GetTotalPlayedTime` | implemented |  |
| `GetXP` | implemented |  |
| `GetXPForNextLevel` | implemented |  |
| `GetXPRestBonus` | implemented |  |
| `GiveXP` | implemented |  |
| `GossipAddQuests` | implemented |  |
| `GossipClearMenu` | implemented |  |
| `GossipComplete` | implemented |  |
| `GossipMenuAddItem` | implemented |  |
| `GossipSendMenu` | implemented |  |
| `GossipSendPOI` | implemented |  |
| `GroupCreate` | implemented |  |
| `GroupEventHappens` | implemented |  |
| `GroupInvite` | implemented |  |
| `HasAchieved` | **stub** | stub: not available (Classic 1.60) |
| `HasAtLoginFlag` | implemented |  |
| `HasItem` | implemented |  |
| `HasPendingBind` | implemented |  |
| `HasQuest` | implemented |  |
| `HasQuestForGO` | implemented |  |
| `HasQuestForItem` | implemented |  |
| `HasReceivedQuestReward` | implemented |  |
| `HasRecruited` | implemented |  |
| `HasSkill` | implemented |  |
| `HasSpell` | implemented |  |
| `HasSpellCooldown` | implemented |  |
| `HasTalent` | implemented |  |
| `HasTitle` | implemented |  |
| `InArena` | implemented |  |
| `InBattleground` | implemented |  |
| `InBattlegroundQueue` | implemented |  |
| `IncompleteQuest` | implemented |  |
| `InRandomLfgDungeon` | **stub** | stub: not available (Classic 1.60) |
| `IsAcceptingWhispers` | implemented |  |
| `IsAFK` | implemented |  |
| `IsAlliance` | implemented |  |
| `IsARecruiter` | implemented |  |
| `IsDND` | implemented |  |
| `IsFalling` | implemented |  |
| `IsFlying` | implemented |  |
| `IsGM` | implemented |  |
| `IsGMChat` | implemented |  |
| `IsGMVisible` | implemented |  |
| `IsGroupVisibleFor` | implemented |  |
| `IsHonorOrXPTarget` | implemented |  |
| `IsHorde` | implemented |  |
| `IsImmuneToDamage` | implemented |  |
| `IsImmuneToEnvironmentalDamage` | implemented |  |
| `IsInArenaTeam` | **stub** | stub: not available (Classic 1.60) |
| `IsInGroup` | implemented |  |
| `IsInGuild` | implemented |  |
| `IsInSameGroupWith` | implemented |  |
| `IsInSameRaidWith` | implemented |  |
| `IsInWater` | implemented |  |
| `IsMoving` | implemented |  |
| `IsNeverVisible` | implemented |  |
| `IsOutdoorPvPActive` | implemented |  |
| `IsRecruited` | implemented |  |
| `IsRested` | implemented |  |
| `IsTaxiCheater` | implemented |  |
| `IsUsingLfg` | **stub** | stub: not available (Classic 1.60) |
| `IsVisibleForPlayer` | implemented |  |
| `KickPlayer` | implemented |  |
| `KilledMonsterCredit` | implemented |  |
| `KilledPlayerCredit` | implemented |  |
| `KillGOCredit` | implemented |  |
| `KillPlayer` | implemented |  |
| `LearnSpell` | implemented |  |
| `LearnTalent` | **stub** | stub: not available (this core) |
| `LeaveBattleground` | implemented |  |
| `LogoutPlayer` | implemented |  |
| `ModifyArenaPoints` | **stub** | stub: not available (Classic 1.60) |
| `ModifyHonorPoints` | implemented |  |
| `ModifyMoney` | implemented |  |
| `Mute` | implemented |  |
| `RemoveActiveQuest` | implemented |  |
| `RemoveArenaSpellCooldowns` | **stub** | stub: not available (Classic 1.60) |
| `RemovedInsignia` | implemented |  |
| `RemoveFromBattlegroundRaid` | implemented |  |
| `RemoveFromGroup` | implemented |  |
| `RemoveItem` | implemented |  |
| `RemoveLifetimeKills` | **stub** | stub: not available (this core) |
| `RemovePet` | implemented |  |
| `RemoveQuest` | implemented |  |
| `RemoveRewardedQuest` | implemented |  |
| `RemoveSpell` | implemented |  |
| `ResetAchievements` | **stub** | stub: not available (Classic 1.60) |
| `ResetAllCooldowns` | implemented |  |
| `ResetPetTalents` | **stub** | stub: not available (this core) |
| `ResetSpellCooldown` | implemented |  |
| `ResetTalents` | implemented |  |
| `ResetTalentsCost` | implemented |  |
| `ResetTypeCooldowns` | implemented |  |
| `ResurrectPlayer` | implemented |  |
| `RewardQuest` | implemented |  |
| `RunCommand` | implemented |  |
| `SaveToDB` | implemented |  |
| `Say` | implemented |  |
| `SendAddonMessage` | implemented |  |
| `SendAreaTriggerMessage` | **stub** | stub: not available (this core) |
| `SendAuctionMenu` | implemented |  |
| `SendBroadcastMessage` | implemented |  |
| `SendCinematicStart` | implemented |  |
| `SendGuildInvite` | implemented |  |
| `SendListInventory` | implemented |  |
| `SendMovieStart` | implemented |  |
| `SendNotification` | implemented |  |
| `SendPacket` | implemented |  |
| `SendQuestTemplate` | implemented |  |
| `SendShowBank` | implemented |  |
| `SendShowMailBox` | implemented |  |
| `SendSpiritResurrect` | implemented |  |
| `SendTabardVendorActivate` | implemented |  |
| `SendTaxiMenu` | implemented |  |
| `SendTrainerList` | implemented |  |
| `SendUpdateWorldState` | implemented |  |
| `SetAcceptWhispers` | implemented |  |
| `SetAchievement` | **stub** | stub: not available (Classic 1.60) |
| `SetArenaPoints` | **stub** | stub: not available (Classic 1.60) |
| `SetAtLoginFlag` | implemented |  |
| `SetBindPoint` | implemented |  |
| `SetCoinage` | implemented |  |
| `SetDrunkValue` | implemented |  |
| `SetFactionForRace` | implemented | refuses a race id the core's race store does not know with an error and leaves team and faction unchanged |
| `SetFFA` | implemented | declared on `Unit` |
| `SetFreeTalentPoints` | **stub** | stub: not available (this core) |
| `SetGameMaster` | implemented |  |
| `SetGender` | implemented |  |
| `SetGMChat` | implemented |  |
| `SetGMVisible` | implemented |  |
| `SetGuildRank` | implemented |  |
| `SetHonorPoints` | implemented |  |
| `SetKnownTitle` | implemented |  |
| `SetLevel` | implemented | declared on `Unit` |
| `SetLifetimeKills` | **stub** | stub: not available (this core) |
| `SetMovement` | implemented |  |
| `SetPlayerLock` | implemented |  |
| `SetPvPDeath` | implemented |  |
| `SetQuestStatus` | implemented |  |
| `SetReputation` | implemented |  |
| `SetRestBonus` | implemented |  |
| `SetSheath` | implemented | declared on `Unit` |
| `SetSkill` | implemented |  |
| `SetTaxiCheat` | implemented |  |
| `SpawnBones` | implemented |  |
| `StartTaxi` | implemented |  |
| `SummonPet` | implemented |  |
| `SummonPlayer` | implemented |  |
| `TalkedToCreature` | implemented |  |
| `Teleport` | implemented |  |
| `TextEmote` | implemented |  |
| `ToggleAFK` | implemented |  |
| `ToggleDND` | implemented |  |
| `UnbindAllInstances` | implemented |  |
| `UnbindInstance` | implemented |  |
| `UnsetKnownTitle` | implemented |  |
| `Whisper` | implemented |  |
| `Yell` | implemented |  |
### Class `Creature` (inherits `Unit`)

| Documented method | Status | Note |
|---|---|---|
| `AddLootMode` | implemented |  |
| `AddThreat` | implemented |  |
| `AttackStart` | implemented |  |
| `CallAssistance` | implemented |  |
| `CallForHelp` | implemented |  |
| `CanAggro` | **stub** | stub: not available (this core); no core aggro predicate: eligibility is Creature::CanStartAttack(Unit const*, bool), which needs a target |
| `CanAssistTo` | implemented |  |
| `CanCompleteQuest` | implemented |  |
| `CanFly` | implemented |  |
| `CanStartAttack` | implemented |  |
| `CanSwim` | implemented |  |
| `CanWalk` | **stub** | stub: not available (this core); the core has IsWalking()/SetWalk() and the CreatureChaseMovementType::CanWalk chase mode, not a walking-capability query |
| `ClearFixate` | implemented |  |
| `ClearThreat` | implemented |  |
| `ClearThreatList` | implemented |  |
| `DespawnOrUnsummon` | implemented |  |
| `FixateTarget` | implemented |  |
| `FleeToGetAssistance` | implemented |  |
| `GetAggroRange` | implemented |  |
| `GetAIName` | implemented |  |
| `GetAITarget` | implemented |  |
| `GetAITargets` | implemented |  |
| `GetAITargetsCount` | implemented |  |
| `GetAttackDistance` | implemented |  |
| `GetCorpseDelay` | implemented |  |
| `GetCreatureFamily` | implemented |  |
| `GetCreatureSpellCooldownDelay` | implemented |  |
| `GetCurrentWaypointId` | implemented |  |
| `GetDBTableGUIDLow` | implemented |  |
| `GetDefaultMovementType` | implemented |  |
| `GetExtraFlags` | implemented |  |
| `GetHomePosition` | implemented |  |
| `GetLootMode` | implemented |  |
| `GetLootRecipient` | implemented |  |
| `GetLootRecipientGroup` | implemented |  |
| `GetNPCFlags` | implemented |  |
| `GetRank` | implemented |  |
| `GetRespawnDelay` | implemented |  |
| `GetScriptId` | implemented |  |
| `GetScriptName` | implemented |  |
| `GetShieldBlockValue` | implemented |  |
| `GetSpawnId` | implemented |  |
| `GetThreat` | implemented |  |
| `GetWanderRadius` | implemented |  |
| `GetWaypointPath` | implemented |  |
| `HasCategoryCooldown` | implemented |  |
| `HasLootMode` | implemented |  |
| `HasLootRecipient` | implemented |  |
| `HasQuest` | implemented |  |
| `HasSearchedAssistance` | implemented |  |
| `HasSpell` | implemented |  |
| `HasSpellCooldown` | implemented |  |
| `IsBoss` | implemented |  |
| `IsCivilian` | implemented |  |
| `IsDamageEnoughForLootingAndReward` | **stub** | stub: not available (this core); the core keeps Creature::m_PlayerDamageReq and the LowerPlayerDamageReq/ResetPlayerDamageReq helpers, but no loot/reward predicate |
| `IsDungeonBoss` | implemented |  |
| `IsElite` | implemented |  |
| `IsGuard` | implemented |  |
| `IsInEvadeMode` | implemented |  |
| `IsRacialLeader` | implemented |  |
| `IsRegeneratingHealth` | implemented |  |
| `IsReputationGainDisabled` | implemented |  |
| `IsTappedBy` | implemented |  |
| `IsTargetableForAttack` | implemented |  |
| `IsTrigger` | implemented |  |
| `IsWorldBoss` | implemented |  |
| `MoveWaypoint` | implemented |  |
| `RemoveCorpse` | implemented |  |
| `RemoveFromWorld` | implemented | ordinary world creatures only: a creature owned by a player (a pet, guardian, minion, totem or charm) is refused, its owner's pet lifecycle removes it |
| `RemoveLootMode` | implemented |  |
| `ResetAllThreat` | implemented |  |
| `ResetLootMode` | implemented |  |
| `Respawn` | implemented |  |
| `SaveToDB` | implemented |  |
| `SelectVictim` | implemented |  |
| `SetAggroEnabled` | **stub** | stub: not available (this core); no aggro-enabled flag; Creature::SetReactState(REACT_PASSIVE) is the core's control |
| `SetDeathState` | implemented |  |
| `SetDefaultMovementType` | implemented |  |
| `SetDisableGravity` | implemented |  |
| `SetDisableReputationGain` | implemented |  |
| `SetEquipmentSlots` | implemented |  |
| `SetHomePosition` | implemented |  |
| `SetHover` | implemented |  |
| `SetInCombatWithZone` | implemented |  |
| `SetLootMode` | implemented |  |
| `SetNoCallAssistance` | implemented |  |
| `SetNoSearchAssistance` | implemented |  |
| `SetNPCFlags` | implemented |  |
| `SetReactState` | implemented |  |
| `SetRegeneratingHealth` | implemented |  |
| `SetRespawnDelay` | implemented |  |
| `SetWalk` | implemented |  |
| `SetWanderRadius` | implemented |  |
| `UpdateEntry` | implemented |  |
### Class `GameObject` (inherits `WorldObject`)

| Documented method | Status | Note |
|---|---|---|
| `Despawn` | implemented |  |
| `GetDBTableGUIDLow` | implemented |  |
| `GetDisplayId` | implemented |  |
| `GetGoState` | implemented |  |
| `GetLootRecipient` | implemented |  |
| `GetLootRecipientGroup` | implemented |  |
| `GetLootState` | implemented |  |
| `HasQuest` | implemented |  |
| `IsActive` | implemented |  |
| `IsDestructible` | implemented |  |
| `IsSpawned` | implemented |  |
| `IsTransport` | implemented |  |
| `RemoveFromWorld` | implemented |  |
| `Respawn` | implemented |  |
| `SaveToDB` | **stub** | stub: not available (this server) |
| `SetGoState` | implemented |  |
| `SetLootState` | implemented |  |
| `SetRespawnTime` | implemented |  |
| `SetSpawnedByDefault` | implemented |  |
| `UseDoorOrButton` | implemented |  |
### Class `Item` (inherits `Object`)

| Documented method | Status | Note |
|---|---|---|
| `CanBeTraded` | implemented |  |
| `ClearEnchantment` | implemented |  |
| `GetAllowableClass` | implemented |  |
| `GetAllowableRace` | implemented |  |
| `GetArmor` | implemented |  |
| `GetBagSize` | implemented |  |
| `GetBagSlot` | implemented |  |
| `GetBuyCount` | implemented |  |
| `GetBuyPrice` | implemented |  |
| `GetClass` | implemented |  |
| `GetCount` | implemented |  |
| `GetDamageInfo` | implemented |  |
| `GetDisplayId` | implemented |  |
| `GetDurability` | implemented |  |
| `GetEnchantmentId` | implemented |  |
| `GetEntry` | implemented |  |
| `GetExtraFlags` | implemented |  |
| `GetFlags` | implemented |  |
| `GetFlags2` | implemented |  |
| `GetInventoryType` | implemented |  |
| `GetItemId` | implemented |  |
| `GetItemLevel` | implemented |  |
| `GetItemLink` | implemented |  |
| `GetItemSet` | implemented |  |
| `GetMaxDurability` | implemented |  |
| `GetMaxStackCount` | implemented |  |
| `GetName` | implemented |  |
| `GetOwner` | implemented |  |
| `GetOwnerGUID` | implemented |  |
| `GetQuality` | implemented |  |
| `GetRandomProperty` | **stub** | stub: not available (this core); this core has no legacy random property id: items carry ItemRandomBonusListId (Item::GetItemRandomBonusListId, m_randomBonusListId) |
| `GetRandomSuffix` | **stub** | stub: not available (this core); this core has no legacy random suffix id: items carry ItemRandomBonusListId (Item::GetItemRandomBonusListId, m_randomBonusListId) |
| `GetRequiredLevel` | implemented |  |
| `GetSellPrice` | implemented |  |
| `GetSlot` | implemented |  |
| `GetSpeed` | implemented |  |
| `GetSpellId` | implemented |  |
| `GetSpellTrigger` | implemented |  |
| `GetStatInfo` | implemented |  |
| `GetStatsCount` | implemented |  |
| `GetSubClass` | implemented |  |
| `HasQuest` | implemented |  |
| `IsArmorVellum` | **stub** | stub: not available (Classic 1.60) |
| `IsBag` | implemented |  |
| `IsBoundAccountWide` | implemented |  |
| `IsBoundByEnchant` | implemented |  |
| `IsBroken` | implemented |  |
| `IsConjuredConsumable` | implemented |  |
| `IsCurrencyToken` | implemented |  |
| `IsEquipped` | implemented |  |
| `IsInBag` | implemented |  |
| `IsInTrade` | implemented |  |
| `IsLocked` | implemented |  |
| `IsNotBoundToPlayer` | implemented |  |
| `IsNotEmptyBag` | implemented |  |
| `IsPotion` | implemented |  |
| `IsRefundExpired` | implemented |  |
| `IsSoulBound` | implemented |  |
| `IsWeaponVellum` | **stub** | stub: not available (Classic 1.60) |
| `SaveToDB` | **stub** | stub: not available (this server); Item::SaveToDB called without a CharacterDatabaseTransaction begins and commits its own synchronous transaction: the write would block the game thread |
| `SetBinding` | implemented |  |
| `SetCount` | implemented |  |
| `SetEnchantment` | implemented |  |
| `SetOwner` | **stub** | stub: not available (this server); the core keeps an item in its owner's inventory, update queue and database rows; rewriting only the owner guid would leave the item in the old owner's bag |
| `SetRandomProperty` | **stub** | stub: not available (this core); this core has no legacy random property id: items carry ItemRandomBonusListId (Item::SetItemRandomBonusList, m_randomBonusListId) |
| `SetRandomSuffix` | **stub** | stub: not available (this core); this core has no legacy random suffix id: items carry ItemRandomBonusListId (Item::SetItemRandomBonusList, m_randomBonusListId) |
### Class `Group`

| Documented method | Status | Note |
|---|---|---|
| `AddMember` | implemented |  |
| `ConvertToLFG` | implemented |  |
| `ConvertToRaid` | implemented |  |
| `Disband` | implemented |  |
| `GetGUID` | implemented |  |
| `GetLeaderGUID` | implemented |  |
| `GetMemberFlags` | implemented |  |
| `GetMemberGroup` | implemented |  |
| `GetMemberGUID` | implemented |  |
| `GetMembers` | implemented |  |
| `GetMembersCount` | implemented |  |
| `HasFreeSlotSubGroup` | implemented |  |
| `IsAssistant` | implemented |  |
| `IsBFGroup` | implemented |  |
| `IsBGGroup` | implemented |  |
| `IsFull` | implemented |  |
| `IsLeader` | implemented |  |
| `IsLFGGroup` | implemented |  |
| `IsMember` | implemented |  |
| `IsRaidGroup` | implemented |  |
| `RemoveMember` | implemented |  |
| `SameSubGroup` | implemented |  |
| `SendPacket` | implemented |  |
| `SetLeader` | implemented |  |
| `SetMemberFlag` | implemented |  |
| `SetMembersGroup` | implemented |  |
| `SetTargetIcon` | implemented |  |
### Class `Guild`

| Documented method | Status | Note |
|---|---|---|
| `AddMember` | implemented | an explicit rankId is validated by the core: the member is added at the lowest rank, then moved to rankId only if the guild has that rank; if it has not, the member stays at the lowest rank and a warning is logged (the call is queued, so it cannot return the refusal) |
| `DeleteMember` | implemented |  |
| `Disband` | implemented |  |
| `GetId` | implemented |  |
| `GetInfo` | implemented |  |
| `GetLeader` | implemented |  |
| `GetLeaderGUID` | implemented |  |
| `GetMemberCount` | implemented |  |
| `GetMembers` | implemented |  |
| `GetMOTD` | implemented |  |
| `GetName` | implemented |  |
| `SendPacket` | implemented |  |
| `SendPacketToRanked` | implemented |  |
| `SetBankTabText` | **stub** | stub: not available (Classic 1.60); Classic 1.60 has no guild bank (no client window and GUILD 9/11 never fire), so the core's Guild::SetBankTabText has no tab to name |
| `SetLeader` | **stub** | stub: not available (this server); the pinned core changes a guild leader only through Guild::HandleSetNewGuildMaster, which needs the old leader's session and its client permission checks; there is no server-side setter (Guild::_SetLeader is private) |
| `SetMemberRank` | implemented |  |
### Class `Quest`

| Documented method | Status | Note |
|---|---|---|
| `GetFlags` | implemented |  |
| `GetId` | implemented |  |
| `GetLevel` | implemented |  |
| `GetMaxLevel` | implemented |  |
| `GetMinLevel` | implemented |  |
| `GetNextQuestId` | implemented |  |
| `GetNextQuestInChain` | implemented |  |
| `GetPrevQuestId` | implemented |  |
| `GetTitle` | implemented |  |
| `GetType` | implemented |  |
| `HasFlag` | implemented |  |
| `IsDaily` | implemented |  |
| `IsRepeatable` | implemented |  |
### Class `Spell`

| Documented method | Status | Note |
|---|---|---|
| `CalculateDamage` | implemented |  |
| `Cancel` | implemented |  |
| `Cast` | implemented |  |
| `CleanupTargetList` | implemented |  |
| `Finish` | implemented |  |
| `GetCaster` | implemented |  |
| `GetCastTime` | implemented |  |
| `GetDelayMoment` | implemented |  |
| `GetDelayStart` | implemented |  |
| `GetDuration` | implemented |  |
| `GetEntry` | implemented |  |
| `GetGameObjectTargetCountForEffect` | implemented |  |
| `GetItemTargetCountForEffect` | implemented |  |
| `GetOriginalCaster` | implemented |  |
| `GetPowerCost` | implemented |  |
| `GetRuneState` | implemented |  |
| `GetSpellInfo` | implemented |  |
| `GetState` | implemented |  |
| `GetTarget` | implemented |  |
| `GetTargetDest` | implemented |  |
| `GetUnitTargetCountForEffect` | implemented |  |
| `IsAutoActionResetSpell` | implemented |  |
| `IsAutoRepeat` | implemented |  |
| `IsChannelActive` | implemented |  |
| `IsDeletable` | implemented |  |
| `IsIgnoringCooldowns` | implemented |  |
| `IsInterruptable` | implemented |  |
| `IsNeedSendToClient` | implemented |  |
| `IsPositive` | implemented |  |
| `IsProcDisabled` | implemented |  |
| `IsTriggered` | implemented |  |
| `IsTriggeredByAura` | implemented |  |
| `SetAutoRepeat` | implemented |  |
| `SetDelayStart` | implemented |  |
| `SetExecutedCurrently` | implemented |  |
| `SetReferencedFromCurrent` | implemented |  |
| `SetRuneState` | implemented |  |
| `SetSpellValue` | implemented |  |
| `SetState` | implemented |  |
| `UpdatePointers` | implemented |  |
### Class `Aura`

| Documented method | Status | Note |
|---|---|---|
| `GetAuraId` | implemented |  |
| `GetCaster` | implemented |  |
| `GetCasterGUID` | implemented |  |
| `GetCasterLevel` | implemented |  |
| `GetDuration` | implemented |  |
| `GetEntry` | implemented |  |
| `GetMaxDuration` | implemented |  |
| `GetOwner` | implemented |  |
| `GetSpellInfo` | implemented |  |
| `GetStackAmount` | implemented |  |
| `Remove` | implemented |  |
| `SetDuration` | implemented |  |
| `SetMaxDuration` | implemented |  |
| `SetStackAmount` | implemented |  |
### Class `Map`

Note: the two instance-data stubs: this core's InstanceScript has no generic data store; encounter state is boss-state and persistent-value members registered by C++ scripts (Instances/InstanceScript.h).

| Documented method | Status | Note |
|---|---|---|
| `Data` | implemented |  |
| `GetAreaId` | implemented |  |
| `GetDifficulty` | implemented |  |
| `GetHeight` | implemented |  |
| `GetInstanceData` | **stub** | stub: not available (this core); no generic instance data store to read (see the Map class note) |
| `GetInstanceId` | implemented |  |
| `GetMapId` | implemented |  |
| `GetName` | implemented |  |
| `GetPlayerCount` | implemented |  |
| `GetPlayers` | implemented |  |
| `GetWorldObject` | implemented |  |
| `IsArena` | implemented |  |
| `IsBattleground` | implemented |  |
| `IsDungeon` | implemented |  |
| `IsEmpty` | implemented |  |
| `IsHeroic` | implemented |  |
| `IsRaid` | implemented |  |
| `SaveInstanceData` | **stub** | stub: not available (this core); no generic instance data store to save (see the Map class note) |
| `SetWeather` | implemented |  |
### Class `ElunaQuery`

| Documented method | Status | Note |
|---|---|---|
| `GetBool` | implemented |  |
| `GetColumnCount` | implemented |  |
| `GetDouble` | implemented |  |
| `GetFloat` | implemented |  |
| `GetInt16` | implemented |  |
| `GetInt32` | implemented |  |
| `GetInt64` | implemented |  |
| `GetInt8` | implemented |  |
| `GetRow` | implemented |  |
| `GetRowCount` | implemented |  |
| `GetString` | implemented |  |
| `GetUInt16` | implemented |  |
| `GetUInt32` | implemented |  |
| `GetUInt64` | implemented |  |
| `GetUInt8` | implemented |  |
| `IsNull` | implemented |  |
| `NextRow` | implemented |  |
### Class `WorldPacket`

| Documented method | Status | Note |
|---|---|---|
| `GetOpcode` | implemented | only what CreatePacket made or a packet event passes; the events get a read-only copy |
| `GetSize` | implemented |  |
| `ReadByte` | implemented |  |
| `ReadDouble` | implemented |  |
| `ReadFloat` | implemented |  |
| `ReadGUID` | implemented |  |
| `ReadLong` | implemented |  |
| `ReadShort` | implemented |  |
| `ReadString` | implemented |  |
| `ReadUByte` | implemented |  |
| `ReadULong` | implemented |  |
| `ReadUShort` | implemented |  |
| `SetOpcode` | implemented |  |
| `WriteByte` | implemented |  |
| `WriteDouble` | implemented |  |
| `WriteFloat` | implemented |  |
| `WriteGUID` | implemented |  |
| `WriteLong` | implemented |  |
| `WriteShort` | implemented |  |
| `WriteString` | implemented |  |
| `WriteUByte` | implemented |  |
| `WriteULong` | implemented |  |
| `WriteUShort` | implemented |  |
### Class `Corpse` (inherits `WorldObject`)

| Documented method | Status | Note |
|---|---|---|
| `GetGhostTime` | implemented |  |
| `GetOwnerGUID` | implemented |  |
| `GetType` | implemented |  |
| `ResetGhostTime` | implemented |  |
| `SaveToDB` | implemented |  |
### Class `BattleGround`

| Documented method | Status | Note |
|---|---|---|
| `GetAlivePlayersCountByTeam` | implemented |  |
| `GetBonusHonorFromKillCount` | implemented |  |
| `GetBracketId` | implemented |  |
| `GetEndTime` | implemented |  |
| `GetFreeSlotsForTeam` | implemented |  |
| `GetInstanceId` | implemented |  |
| `GetMap` | implemented |  |
| `GetMapId` | implemented |  |
| `GetMaxLevel` | implemented |  |
| `GetMaxPlayers` | implemented |  |
| `GetMaxPlayersPerTeam` | implemented |  |
| `GetMinLevel` | implemented |  |
| `GetMinPlayers` | implemented |  |
| `GetMinPlayersPerTeam` | implemented |  |
| `GetName` | implemented |  |
| `GetStatus` | implemented |  |
| `GetTypeId` | implemented |  |
| `GetWinner` | implemented |  |
### Class `Vehicle`

| Documented method | Status | Note |
|---|---|---|
| `AddPassenger` | **stub** | stub: not available (Classic 1.60) |
| `GetEntry` | **stub** | stub: not available (Classic 1.60) |
| `GetOwner` | **stub** | stub: not available (Classic 1.60) |
| `GetPassenger` | **stub** | stub: not available (Classic 1.60) |
| `IsOnBoard` | **stub** | stub: not available (Classic 1.60) |
| `RemovePassenger` | **stub** | stub: not available (Classic 1.60) |
### Class `Bot` (engine only: no documented counterpart)

`Bot` extras (in the engine, not in the documented API): `Assist` (our extension (B2): the order of this bot), `Attack` (our extension (B2): the order of this bot), `ClearCrowdControl` (our extension (B2): the order of this bot), `Come` (our extension (B2): the order of this bot), `CorpseRun` (our extension (B2): the order of this bot), `CrowdControl` (our extension (B2): the order of this bot), `EndPull` (our extension (B2): the order of this bot), `Engage` (our extension (B2): the order of this bot), `Flee` (our extension (B2): the order of this bot), `Follow` (our extension (B2): the order of this bot), `Free` (our extension (B2): the order of this bot), `GetClass` (our extension (B1)), `GetCommander` (our extension (B1)), `GetEngineState` (our extension (B1)), `GetGroup` (our extension (B1)), `GetGUID` (our extension (B1)), `GetLastOrder` (our extension (B1)), `GetLevel` (our extension (B1)), `GetMaster` (our extension (B1)), `GetName` (our extension (B1)), `GetPlayer` (our extension (B1)), `GetRole` (our extension (B1)), `GetRun` (our extension (B1)), `GetSpec` (our extension (B1)), `Guard` (our extension (B2): the order of this bot), `HasEngine` (our extension (B1)), `Hold` (our extension (B2): the order of this bot), `IsAlive` (our extension (B1)), `IsInCombat` (our extension (B1)), `IsRoleForced` (our extension (B1)), `IsValid` (our extension (B1)), `PauseRun` (our extension (B2): the order of this bot), `Pull` (our extension (B2): the order of this bot), `Rebuff` (our extension (B2): the order of this bot), `Release` (our extension (B2): the order of this bot), `ResumeRun` (our extension (B2): the order of this bot), `SetToggle` (our extension (B2): the order of this bot), `Stance` (our extension (B2): the order of this bot), `StartRun` (our extension (B2): the order of this bot), `Stay` (our extension (B2): the order of this bot), `Stop` (our extension (B2): the order of this bot), `StopRun` (our extension (B2): the order of this bot)


### Class `AuraEffect`

Note: reachable from a spell event handler when built against ForeverCore 0.1.41; the 23 spell events compile out on 0.1.39 and 0.1.40.

| Documented method | Status | Note |
|---|---|---|
| `CalculateAmount` | implemented |  |
| `CalculatePeriodic` | implemented |  |
| `CanBeRecalculated` | implemented |  |
| `ChangeAmount` | implemented |  |
| `GetAmount` | implemented |  |
| `GetAmplitude` | implemented |  |
| `GetAuraType` | implemented |  |
| `GetBase` | implemented |  |
| `GetBaseAmount` | implemented |  |
| `GetCaster` | implemented |  |
| `GetCasterGUID` | implemented |  |
| `GetEffIndex` | implemented |  |
| `GetId` | implemented |  |
| `GetPeriodicTimer` | implemented |  |
| `GetRemainingTicks` | implemented |  |
| `GetSpellInfo` | implemented |  |
| `GetTargetList` | implemented |  |
| `GetTickNumber` | implemented |  |
| `GetTotalTicks` | implemented |  |
| `RecalculateAmount` | implemented |  |
| `SetAmount` | implemented |  |
| `SetCanBeRecalculated` | implemented |  |
| `SetPeriodicTimer` | implemented |  |
### Class `ElunaProcInfo`

Note: reachable from a spell event handler when built against ForeverCore 0.1.41; the 23 spell events compile out on 0.1.39 and 0.1.40.

| Documented method | Status | Note |
|---|---|---|
| `GetActionTarget` | implemented |  |
| `GetActor` | implemented |  |
| `GetAttackType` | implemented |  |
| `GetBlock` | implemented |  |
| `GetDamage` | implemented |  |
| `GetDamageAbsorb` | implemented |  |
| `GetDamageType` | implemented |  |
| `GetEffectiveHeal` | implemented |  |
| `GetHeal` | implemented |  |
| `GetHealAbsorb` | implemented |  |
| `GetHitMask` | implemented |  |
| `GetMap` | implemented |  |
| `GetProcSpell` | implemented |  |
| `GetResist` | implemented |  |
| `GetSchoolMask` | implemented |  |
| `GetSpellInfo` | implemented |  |
| `GetSpellPhaseMask` | implemented |  |
| `GetSpellTypeMask` | implemented |  |
| `GetTypeMask` | implemented |  |
| `HasDamage` | implemented |  |
| `HasHeal` | implemented |  |
| `SetAbsorbDamage` | implemented |  |
| `SetAbsorbHeal` | implemented |  |
| `SetBlockDamage` | implemented |  |
| `SetDamage` | implemented |  |
| `SetEffectiveHeal` | implemented |  |
| `SetHeal` | **stub** | stub: not available (this core) |
| `SetResistDamage` | implemented |  |
### Class `SpellInfo`

| Documented method | Status | Note |
|---|---|---|
| `CalcCastTime` | implemented |  |
| `CanBeUsedInCombat` | implemented |  |
| `CanDispelAura` | implemented |  |
| `CanPierceImmuneAura` | implemented |  |
| `CanSpellProvideImmunityAgainstAura` | implemented |  |
| `CheckTarget` | implemented |  |
| `CheckTargetCreatureType` | implemented |  |
| `EffectIsAreaAuraEffect` | implemented |  |
| `EffectIsAura` | implemented |  |
| `EffectIsAuraType` | implemented |  |
| `EffectIsEffect` | implemented |  |
| `EffectIsEffectType` | implemented |  |
| `EffectIsTargetingArea` | implemented |  |
| `EffectIsUnitOwnedAuraEffect` | implemented |  |
| `GetActiveIconID` | implemented |  |
| `GetAllEffectsMechanicMask` | implemented |  |
| `GetAllowedMechanicMask` | implemented |  |
| `GetAreaGroupId` | implemented |  |
| `GetAttackType` | implemented |  |
| `GetAttributes` | implemented |  |
| `GetAttributesCu` | implemented |  |
| `GetAttributesEx` | implemented |  |
| `GetAttributesEx2` | implemented |  |
| `GetAttributesEx3` | implemented |  |
| `GetAttributesEx4` | implemented |  |
| `GetAttributesEx5` | implemented |  |
| `GetAttributesEx6` | implemented |  |
| `GetAttributesEx7` | implemented |  |
| `GetAuraInterruptFlags` | implemented |  |
| `GetAuraState` | implemented |  |
| `GetBaseLevel` | implemented |  |
| `GetCasterAuraSpell` | implemented |  |
| `GetCasterAuraState` | implemented |  |
| `GetCasterAuraStateNot` | implemented |  |
| `GetCategory` | implemented |  |
| `GetCategoryRecoveryTime` | implemented |  |
| `GetChannelInterruptFlags` | implemented |  |
| `GetDiminishingReturnsGroupForSpell` | implemented |  |
| `GetDiminishingReturnsGroupType` | implemented |  |
| `GetDiminishingReturnsLimitDuration` | implemented |  |
| `GetDiminishingReturnsMaxLevel` | implemented |  |
| `GetDispel` | implemented |  |
| `GetDmgClass` | implemented |  |
| `GetDuration` | implemented |  |
| `GetEffectAmplitude` | implemented |  |
| `GetEffectApplyAuraName` | implemented |  |
| `GetEffectBasePoints` | implemented |  |
| `GetEffectBonusMultiplier` | implemented |  |
| `GetEffectCalcRadius` | implemented |  |
| `GetEffectCalcValue` | implemented |  |
| `GetEffectChainTarget` | implemented |  |
| `GetEffectDamageMultiplier` | implemented |  |
| `GetEffectDieSides` | implemented | returns ClassicSpellValue DieSides (vanilla damaging/healing/absorbing effects; 0 for others) |
| `GetEffectHasRadius` | implemented |  |
| `GetEffectImplicitTargetType` | implemented |  |
| `GetEffectIndex` | implemented |  |
| `GetEffectItemType` | implemented |  |
| `GetEffectMechanic` | implemented |  |
| `GetEffectMechanicMask` | implemented |  |
| `GetEffectMiscValue` | implemented |  |
| `GetEffectMiscValueB` | implemented |  |
| `GetEffectPointsPerComboPoint` | implemented |  |
| `GetEffectProvidedTargetMask` | implemented |  |
| `GetEffectRealPointsPerLevel` | implemented |  |
| `GetEffectSpellClassMask` | implemented |  |
| `GetEffectTargetACheckType` | implemented |  |
| `GetEffectTargetADirectionAngle` | implemented |  |
| `GetEffectTargetADirectionType` | implemented |  |
| `GetEffectTargetAIsArea` | implemented |  |
| `GetEffectTargetAObjectType` | implemented |  |
| `GetEffectTargetAReferenceType` | implemented |  |
| `GetEffectTargetASelectionCategory` | implemented |  |
| `GetEffectTargetATarget` | implemented |  |
| `GetEffectTargetBCheckType` | implemented |  |
| `GetEffectTargetBDirectionAngle` | implemented |  |
| `GetEffectTargetBDirectionType` | implemented |  |
| `GetEffectTargetBIsArea` | implemented |  |
| `GetEffectTargetBObjectType` | implemented |  |
| `GetEffectTargetBReferenceType` | implemented |  |
| `GetEffectTargetBSelectionCategory` | implemented |  |
| `GetEffectTargetBTarget` | implemented |  |
| `GetEffectTriggerSpell` | implemented |  |
| `GetEffectType` | implemented |  |
| `GetEffectUsedTargetObjectType` | implemented |  |
| `GetEffectValueMultiplier` | implemented |  |
| `GetEquippedItemClass` | implemented |  |
| `GetEquippedItemInventoryTypeMask` | implemented |  |
| `GetEquippedItemSubClassMask` | implemented |  |
| `GetExcludeCasterAuraSpell` | implemented |  |
| `GetExcludeTargetAuraSpell` | implemented |  |
| `GetExplicitTargetMask` | implemented |  |
| `GetFacingCasterFlags` | implemented |  |
| `GetId` | implemented |  |
| `GetInterruptFlags` | implemented |  |
| `GetManaCost` | implemented |  |
| `GetManaCostPercentage` | implemented |  |
| `GetManaCostPerlevel` | implemented |  |
| `GetManaPerSecond` | implemented |  |
| `GetManaPerSecondPerLevel` | **stub** | stub: not available (this core) |
| `GetMaxAffectedTargets` | implemented |  |
| `GetMaxDuration` | implemented |  |
| `GetMaxLevel` | implemented |  |
| `GetMaxRange` | implemented |  |
| `GetMaxTargetLevel` | implemented |  |
| `GetMaxTicks` | implemented |  |
| `GetMechanic` | implemented |  |
| `GetMinRange` | implemented |  |
| `GetPowerType` | implemented |  |
| `GetPreventionType` | implemented |  |
| `GetPriority` | **stub** | stub: not available (this core) |
| `GetProcChance` | implemented |  |
| `GetProcCharges` | implemented |  |
| `GetProcFlags` | implemented |  |
| `GetRank` | implemented |  |
| `GetReagent` | implemented |  |
| `GetReagentCount` | implemented |  |
| `GetRecoveryTime` | implemented |  |
| `GetRequiresSpellFocus` | implemented |  |
| `GetRuneCostID` | **stub** | stub: not available (this core) |
| `GetSchoolMask` | implemented |  |
| `GetSpeed` | implemented |  |
| `GetSpellFamilyFlags` | implemented |  |
| `GetSpellFamilyName` | implemented |  |
| `GetSpellIconID` | implemented |  |
| `GetSpellLevel` | implemented |  |
| `GetSpellMechanicMaskByEffectMask` | implemented |  |
| `GetSpellSpecific` | implemented |  |
| `GetSpellVisual` | implemented |  |
| `GetStackAmount` | implemented |  |
| `GetStances` | implemented |  |
| `GetStancesNot` | implemented |  |
| `GetStartRecoveryCategory` | implemented |  |
| `GetStartRecoveryTime` | implemented |  |
| `GetTargetAuraSpell` | implemented |  |
| `GetTargetAuraState` | implemented |  |
| `GetTargetAuraStateNot` | implemented |  |
| `GetTargetCreatureType` | implemented |  |
| `GetTargets` | implemented |  |
| `GetTotem` | implemented |  |
| `GetTotemCategory` | implemented |  |
| `HasAreaAuraEffect` | implemented |  |
| `HasAura` | implemented |  |
| `HasEffect` | implemented |  |
| `HasInitialAggro` | implemented |  |
| `HasOnlyDamageEffects` | implemented |  |
| `IsAbilityLearnedWithProfession` | implemented |  |
| `IsAbilityOfSkillType` | implemented |  |
| `IsAffected` | implemented |  |
| `IsAffectedBySpellMod` | **stub** | stub: not available (this core) |
| `IsAffectedBySpellMods` | implemented |  |
| `IsAffectingArea` | implemented |  |
| `IsAllowingDeadTarget` | implemented |  |
| `IsAuraExclusiveBySpecificPerCasterWith` | implemented |  |
| `IsAuraExclusiveBySpecificWith` | implemented |  |
| `IsAutocastable` | implemented |  |
| `IsAutoRepeatRangedSpell` | implemented |  |
| `IsBreakingStealth` | implemented |  |
| `IsChanneled` | implemented |  |
| `IsCooldownStartedOnEvent` | implemented |  |
| `IsDeathPersistent` | implemented |  |
| `IsDifferentRankOf` | implemented |  |
| `IsExplicitDiscovery` | implemented |  |
| `IsGroupBuff` | implemented |  |
| `IsHighRankOf` | implemented |  |
| `IsItemFitToSpellRequirements` | implemented |  |
| `IsLootCrafting` | implemented |  |
| `IsMoveAllowedChannel` | implemented |  |
| `IsMultiSlotAura` | implemented |  |
| `IsNextMeleeSwingSpell` | implemented |  |
| `IsPassive` | implemented |  |
| `IsPassiveStackableWithRanks` | implemented |  |
| `IsPositive` | implemented |  |
| `IsPositiveEffect` | implemented |  |
| `IsPrimaryProfession` | implemented |  |
| `IsPrimaryProfessionFirstRank` | implemented |  |
| `IsProfession` | implemented |  |
| `IsProfessionOrRiding` | implemented |  |
| `IsRangedWeaponSpell` | implemented |  |
| `IsRanked` | implemented |  |
| `IsRankOf` | implemented |  |
| `IsRequiringDeadTarget` | implemented |  |
| `IsSelfCast` | implemented |  |
| `IsSingleTarget` | implemented |  |
| `IsStackableOnOneSlotWithDifferentCasters` | implemented |  |
| `IsStackableWithRanks` | implemented |  |
| `IsTargetingArea` | implemented |  |
| `NeedsComboPoints` | implemented |  |
| `NeedsExplicitUnitTarget` | implemented |  |
| `NeedsToBeTriggeredByCaster` | implemented |  |
| `SpellCancelsAuraEffect` | implemented |  |
### Events: server

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | NETWORK_START | NETWORK_START | implemented |  |  |
| 2 | NETWORK_STOP | NETWORK_STOP | implemented |  |  |
| 3 | SOCKET_OPEN | SOCKET_OPEN | implemented |  |  |
| 4 | SOCKET_CLOSE | SOCKET_CLOSE | implemented |  |  |
| 5 | PACKET_RECEIVE | PACKET_RECEIVE | implemented |  |  |
| 6 | PACKET_RECEIVE_UNKNOWN | PACKET_RECEIVE_UNKNOWN | implemented |  | the spec names no driving hook (section 3: none); the engine registers it and logs nothing |
| 7 | PACKET_SEND | PACKET_SEND | implemented |  |  |
| 8 | OPEN_STATE_CHANGE | OPEN_STATE_CHANGE | implemented |  |  |
| 9 | CONFIG_LOAD | CONFIG_LOAD | implemented |  |  |
| 11 | SHUTDOWN_INIT | SHUTDOWN_INIT | implemented |  |  |
| 12 | SHUTDOWN_CANCEL | SHUTDOWN_CANCEL | implemented |  |  |
| 13 | UPDATE | UPDATE | implemented |  |  |
| 14 | STARTUP | STARTUP | implemented |  |  |
| 15 | SHUTDOWN | SHUTDOWN | implemented |  |  |
| 16 | LUA_STATE_CLOSE | LUA_STATE_CLOSE | implemented |  |  |
| 17 | MAP_CREATE | MAP_CREATE | implemented |  | world (continent) maps only; dungeons and raids need C11 |
| 18 | MAP_DESTROY | MAP_DESTROY | implemented |  | world (continent) maps only; dungeons and raids need C11 |
| 19 | GRID_LOAD | GRID_LOAD | implemented |  |  |
| 20 | GRID_UNLOAD | GRID_UNLOAD | implemented |  |  |
| 21 | MAP_PLAYER_ENTER | MAP_PLAYER_ENTER | implemented |  | world (continent) maps only; dungeons and raids need C11 |
| 22 | MAP_PLAYER_LEAVE | MAP_PLAYER_LEAVE | implemented |  | world (continent) maps only; dungeons and raids need C11 |
| 23 | MAP_UPDATE | MAP_UPDATE | implemented |  | world (continent) maps only; dungeons and raids need C11 |
| 24 | TRIGGER_ON_TRIGGER | TRIGGER_ON_TRIGGER | implemented |  | 0.1.41: every trigger entered, notify only (OnAreaTrigger); the forever_lua_areatrigger ScriptName can skip the core's default |
| 25 | WEATHER_CHANGE | WEATHER_CHANGE | implemented |  |  |
| 26 | AUCTION_ADD | AUCTION_ADD | implemented |  |  |
| 27 | AUCTION_REMOVE | AUCTION_REMOVE | implemented |  |  |
| 28 | AUCTION_SUCCESSFUL | AUCTION_SUCCESSFUL | implemented |  |  |
| 29 | AUCTION_EXPIRE | AUCTION_EXPIRE | implemented |  |  |
| 30 | ADDON_ON_MESSAGE | ADDON_ON_MESSAGE | implemented |  |  |
| 31 | DELETE_CREATURE | DELETE_CREATURE | implemented |  |  |
| 32 | DELETE_GAMEOBJECT | DELETE_GAMEOBJECT | implemented |  |  |
| 33 | LUA_STATE_OPEN | LUA_STATE_OPEN | implemented |  |  |
| 34 | GAME_EVENT_START | GAME_EVENT_START | implemented |  | 0.1.41: OnGameEventStart, queued to the next world update; without the hook, polled once per tick |
| 35 | GAME_EVENT_STOP | GAME_EVENT_STOP | implemented |  | 0.1.41: OnGameEventStop, queued to the next world update; without the hook, polled once per tick |
### Events: player

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | CHARACTER_CREATE | CHARACTER_CREATE | implemented |  |  |
| 2 | CHARACTER_DELETE | CHARACTER_DELETE | implemented |  |  |
| 3 | LOGIN | LOGIN | implemented |  |  |
| 4 | LOGOUT | LOGOUT | implemented |  |  |
| 5 | SPELL_CAST | SPELL_CAST | implemented |  |  |
| 6 | KILL_PLAYER | KILL_PLAYER | implemented |  |  |
| 7 | KILL_CREATURE | KILL_CREATURE | implemented |  |  |
| 8 | KILLED_BY_CREATURE | KILLED_BY_CREATURE | implemented |  |  |
| 9 | DUEL_REQUEST | DUEL_REQUEST | implemented |  |  |
| 10 | DUEL_START | DUEL_START | implemented |  |  |
| 11 | DUEL_END | DUEL_END | implemented |  |  |
| 12 | GIVE_XP | GIVE_XP | implemented |  |  |
| 13 | LEVEL_CHANGE | LEVEL_CHANGE | implemented |  |  |
| 14 | MONEY_CHANGE | MONEY_CHANGE | implemented |  |  |
| 15 | REPUTATION_CHANGE | REPUTATION_CHANGE | implemented |  |  |
| 16 | TALENTS_CHANGE | TALENTS_CHANGE | implemented |  |  |
| 17 | TALENTS_RESET | TALENTS_RESET | implemented |  |  |
| 18 | CHAT | CHAT | implemented |  | a changed message is written back; a false return cannot block it (the core's OnChat hook is void) |
| 19 | WHISPER | WHISPER | implemented |  | a changed message is written back; a false return cannot block it (the core's OnChat hook is void) |
| 20 | GROUP_CHAT | GROUP_CHAT | implemented |  | a changed message is written back; a false return cannot block it (the core's OnChat hook is void) |
| 21 | GUILD_CHAT | GUILD_CHAT | implemented |  | a changed message is written back; a false return cannot block it (the core's OnChat hook is void) |
| 22 | CHANNEL_CHAT | CHANNEL_CHAT | implemented |  | a changed message is written back; a false return cannot block it (the core's OnChat hook is void) |
| 23 | EMOTE | EMOTE | **stub** | C5 | stub: needs core hook C5 |
| 24 | TEXT_EMOTE | TEXT_EMOTE | implemented |  |  |
| 25 | SAVE | SAVE | implemented |  |  |
| 26 | BIND_TO_INSTANCE | BIND_TO_INSTANCE | implemented |  |  |
| 27 | UPDATE_ZONE | UPDATE_ZONE | implemented |  |  |
| 28 | MAP_CHANGE | MAP_CHANGE | implemented |  |  |
| 29 | EQUIP | EQUIP | **stub** | C5 | stub: needs core hook C5 |
| 30 | FIRST_LOGIN | FIRST_LOGIN | implemented |  |  |
| 31 | CAN_USE_ITEM | CAN_USE_ITEM | **stub** | C5 | stub: needs core hook C5 |
| 32 | LOOT_ITEM | LOOT_ITEM | implemented |  |  |
| 33 | ENTER_COMBAT | ENTER_COMBAT | **stub** | C5 | stub: needs core hook C5 |
| 34 | LEAVE_COMBAT | LEAVE_COMBAT | **stub** | C5 | stub: needs core hook C5 |
| 35 | REPOP | REPOP | implemented |  |  |
| 36 | RESURRECT | RESURRECT | **stub** | C5 | stub: needs core hook C5 |
| 37 | LOOT_MONEY | LOOT_MONEY | **stub** | C5 | stub: needs core hook C5 |
| 38 | QUEST_ABANDON | QUEST_ABANDON | implemented |  | 0.1.41: the core's quest-log abandon only (no reward, no core removal); older cores need C5 |
| 39 | LEARN_TALENTS | LEARN_TALENTS | **stub** | C5 | stub: needs core hook C5 |
| 40 | ENVIRONMENTAL_DEATH | ENVIRONMENTAL_DEATH | **stub** | C5 | stub: needs core hook C5 |
| 41 | TRADE_ACCEPT | TRADE_ACCEPT | **stub** | C5 | stub: needs core hook C5 |
| 42 | COMMAND | COMMAND | implemented |  |  |
| 43 | SKILL_CHANGE | SKILL_CHANGE | **stub** | C5 | stub: needs core hook C5 |
| 44 | LEARN_SPELL | LEARN_SPELL | **stub** | C5 | stub: needs core hook C5 |
| 45 | ACHIEVEMENT_COMPLETE | ACHIEVEMENT_COMPLETE | **stub** |  | stub: not available (no achievements on Classic 1.60) |
| 46 | DISCOVER_TAXI | DISCOVER_TAXI | **stub** | C5 | stub: needs core hook C5 |
| 47 | UPDATE_AREA | UPDATE_AREA | implemented |  |  |
| 48 | CAN_INIT_TRADE | CAN_INIT_TRADE | **stub** | C5 | stub: needs core hook C5 |
| 49 | CAN_SEND_MAIL | CAN_SEND_MAIL | **stub** | C5 | stub: needs core hook C5 |
| 50 | CAN_JOIN_LFG | CAN_JOIN_LFG | **stub** |  | stub: not available (no dungeon finder on Classic 1.60) |
| 51 | — | QUEST_STATUS_CHANGED | implemented |  | documented by name; the spec's id table has no id for it |
### Events: creature

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | ENTER_COMBAT | ENTER_COMBAT | implemented |  |  |
| 2 | LEAVE_COMBAT | LEAVE_COMBAT | implemented |  |  |
| 3 | TARGET_DIED | TARGET_DIED | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 4 | DIED | DIED | implemented |  |  |
| 5 | SPAWN | SPAWN | implemented |  |  |
| 6 | REACH_WP | REACH_WP | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 7 | AIUPDATE | AIUPDATE | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 8 | RECEIVE_EMOTE | RECEIVE_EMOTE | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 9 | DAMAGE_TAKEN | DAMAGE_TAKEN | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 10 | PRE_COMBAT | PRE_COMBAT | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 12 | OWNER_ATTACKED | OWNER_ATTACKED | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 13 | OWNER_ATTACKED_AT | OWNER_ATTACKED_AT | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 14 | HIT_BY_SPELL | HIT_BY_SPELL | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 15 | SPELL_HIT_TARGET | SPELL_HIT_TARGET | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 19 | JUST_SUMMONED_CREATURE | JUST_SUMMONED_CREATURE | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 20 | SUMMONED_CREATURE_DESPAWN | SUMMONED_CREATURE_DESPAWN | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 21 | SUMMONED_CREATURE_DIED | SUMMONED_CREATURE_DIED | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 22 | SUMMONED | SUMMONED | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 23 | RESET | RESET | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 24 | REACH_HOME | REACH_HOME | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 26 | CORPSE_REMOVED | CORPSE_REMOVED | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 27 | MOVE_IN_LOS | MOVE_IN_LOS | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 30 | DUMMY_EFFECT | DUMMY_EFFECT | implemented |  | implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40 |
| 31 | QUEST_ACCEPT | QUEST_ACCEPT | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 34 | QUEST_REWARD | QUEST_REWARD | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 35 | DIALOG_STATUS | DIALOG_STATUS | implemented |  | fires only for creatures whose ScriptName is forever_lua |
| 36 | ADD | ADD | implemented |  |  |
| 37 | REMOVE | REMOVE | implemented |  |  |
### Events: gameobject

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | AIUPDATE | AIUPDATE | implemented |  | fires only for game objects whose ScriptName is forever_lua_gameobject |
| 2 | SPAWN | SPAWN | implemented |  | fires only for game objects whose ScriptName is forever_lua_gameobject |
| 3 | DUMMY_EFFECT | DUMMY_EFFECT | implemented |  | implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40 |
| 4 | QUEST_ACCEPT | QUEST_ACCEPT | implemented |  | fires only for game objects whose ScriptName is forever_lua_gameobject |
| 5 | QUEST_REWARD | QUEST_REWARD | implemented |  | fires only for game objects whose ScriptName is forever_lua_gameobject |
| 6 | DIALOG_STATUS | DIALOG_STATUS | implemented |  | fires only for game objects whose ScriptName is forever_lua_gameobject |
| 7 | DESTROYED | DESTROYED | **stub** |  | stub: not available (no destructible game objects on Classic 1.60) |
| 8 | DAMAGED | DAMAGED | **stub** |  | stub: not available (no destructible game objects on Classic 1.60) |
| 9 | LOOT_STATE_CHANGE | LOOT_STATE_CHANGE | implemented |  | fires only for game objects whose ScriptName is forever_lua_gameobject |
| 10 | GO_STATE_CHANGED | GO_STATE_CHANGED | implemented |  | fires only for game objects whose ScriptName is forever_lua_gameobject |
| 12 | ADD | ADD | implemented |  |  |
| 13 | REMOVE | REMOVE | implemented |  |  |
| 14 | USE | USE | implemented |  |  |
### Events: item

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | DUMMY_EFFECT | DUMMY_EFFECT | implemented |  | implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40 |
| 2 | USE | USE | implemented |  |  |
| 3 | QUEST_ACCEPT | QUEST_ACCEPT | implemented |  | fires for items whose ScriptName is forever_lua_item |
| 4 | EXPIRE | EXPIRE | implemented |  | fires for items whose ScriptName is forever_lua_item |
| 5 | REMOVE | REMOVE | implemented |  | fires for items whose ScriptName is forever_lua_item |
| 6 | — | ADD | **stub** | C13 | stub: needs core hook C13; documented by name; the spec's id table has no id for it |
| 7 | — | EQUIP | **stub** | C13 | stub: needs core hook C13; documented by name; the spec's id table has no id for it |
| 8 | — | UNEQUIP | **stub** | C13 | stub: needs core hook C13; documented by name; the spec's id table has no id for it |
### Events: player gossip

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | HELLO | HELLO | implemented |  | the documentation says HELLO is not applicable to player gossip; the engine registers it |
| 2 | SELECT | SELECT | implemented |  |  |
### Events: creature gossip

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | HELLO | HELLO | implemented |  |  |
| 2 | SELECT | SELECT | implemented |  |  |
### Events: gameobject gossip

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | HELLO | HELLO | implemented |  |  |
| 2 | SELECT | SELECT | implemented |  |  |
### Events: item gossip

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | HELLO | HELLO | implemented |  |  |
| 2 | SELECT | SELECT | implemented |  |  |
### Events: group

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | MEMBER_ADD | MEMBER_ADD | implemented |  |  |
| 2 | MEMBER_INVITE | MEMBER_INVITE | implemented |  |  |
| 3 | MEMBER_REMOVE | MEMBER_REMOVE | implemented |  |  |
| 4 | LEADER_CHANGE | LEADER_CHANGE | implemented |  |  |
| 5 | DISBAND | DISBAND | implemented |  |  |
| 6 | CREATE | CREATE | **stub** | C10 | stub: needs core hook C10 |
| 7 | — | MEMBER_ACCEPT | **stub** | C10 | stub: needs core hook C10; documented by name; the spec's id table has no id for it |
### Events: guild

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | ADD_MEMBER | ADD_MEMBER | implemented |  |  |
| 2 | REMOVE_MEMBER | REMOVE_MEMBER | implemented |  |  |
| 3 | MOTD_CHANGE | MOTD_CHANGE | implemented |  |  |
| 4 | INFO_CHANGE | INFO_CHANGE | implemented |  |  |
| 5 | CREATE | CREATE | implemented |  |  |
| 6 | DISBAND | DISBAND | implemented |  |  |
| 7 | MONEY_WITHDRAW | MONEY_WITHDRAW | implemented |  |  |
| 8 | MONEY_DEPOSIT | MONEY_DEPOSIT | implemented |  |  |
| 9 | ITEM_MOVE | ITEM_MOVE | **stub** |  | stub: not available (no guild bank on Classic 1.60) |
| 10 | EVENT | EVENT | implemented |  |  |
| 11 | BANK_EVENT | BANK_EVENT | **stub** |  | stub: not available (no guild bank on Classic 1.60) |
### Events: map

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | INITIALIZE | INITIALIZE | implemented |  |  |
| 2 | LOAD | LOAD | implemented |  | implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40; dungeon and raid maps only (C11 LOAD): a world map registration is accepted but never fires |
| 3 | UPDATE | UPDATE | implemented |  |  |
| 4 | PLAYER_ENTER | PLAYER_ENTER | implemented |  |  |
| 5 | CREATURE_CREATE | CREATURE_CREATE | implemented |  | dungeon and raid maps only (C11): the C1 add hook forwards it; registering it for a world map raises |
| 6 | GAMEOBJECT_CREATE | GAMEOBJECT_CREATE | implemented |  | dungeon and raid maps only (C11): the C2 add hook forwards it; registering it for a world map raises |
| 7 | CHECK_ENCOUNTER | CHECK_ENCOUNTER | implemented |  | implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40; dungeon and raid maps only (C11 CHECK_ENCOUNTER): a world map registration is accepted but never fires; the hook never runs Lua on the asking thread, it answers the value the world update published from the handler one update earlier (the watch starts at instance LOAD and lasts until the map is gone, so a fight already running when the instance loads is visible from the first ask after that update; an ask in the same stack as the map creation, before the first update, still reads false). It is a query, so the registration takes no shot count |
### Events: instance

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | INITIALIZE | INITIALIZE | **stub** | C11 | stub: needs core hook C11 |
| 2 | LOAD | LOAD | implemented |  | implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40 |
| 3 | UPDATE | UPDATE | **stub** | C11 | stub: needs core hook C11 |
| 4 | PLAYER_ENTER | PLAYER_ENTER | **stub** | C11 | stub: needs core hook C11 |
| 5 | CREATURE_CREATE | CREATURE_CREATE | implemented |  | dungeon and raid maps (C11) via the C1 add hook; the argument is the instance's own map |
| 6 | GAMEOBJECT_CREATE | GAMEOBJECT_CREATE | implemented |  | dungeon and raid maps (C11) via the C2 add hook; the argument is the instance's own map |
| 7 | CHECK_ENCOUNTER | CHECK_ENCOUNTER | implemented |  | implemented when built against ForeverCore 0.1.41 (detected at configure time); compiles out on 0.1.39 and 0.1.40 |
### Events: packet

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 5 | PACKET_RECEIVE | PACKET_RECEIVE | implemented |  | read-only copy of the core packet (ServerScript hook): a returned false cannot change the wire packet |
| 7 | PACKET_SEND | PACKET_SEND | implemented |  | read-only copy of the core packet (ServerScript hook): a returned false cannot change the wire packet |
### Events: battleground

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | START | START | implemented |  |  |
| 2 | END | END | implemented |  |  |
| 3 | CREATE | CREATE | implemented |  |  |
| 4 | PRE_DESTROY | PRE_DESTROY | implemented |  |  |
### Events: spell

| id | Documented name | Registered name | Status | Requires | Note |
|---|---|---|---|---|---|
| 1 | — | CAST | implemented |  | documented by name; the spec's id table has no id for it |
| 2 | — | AURA_APPLICATION | implemented |  | documented by name; the spec's id table has no id for it |
| 3 | — | DISPEL | implemented |  | documented by name; the spec's id table has no id for it |
| 4 | — | PERIODIC_TICK | implemented |  | documented by name; the spec's id table has no id for it |
| 5 | — | PERIODIC_UPDATE | implemented |  | documented by name; the spec's id table has no id for it |
| 6 | — | AURA_CALC_AMOUNT | implemented |  | documented by name; the spec's id table has no id for it |
| 7 | — | CALC_PERIODIC | implemented |  | documented by name; the spec's id table has no id for it |
| 8 | — | CHECK_PROC | implemented |  | documented by name; the spec's id table has no id for it |
| 9 | — | PROC | implemented |  | documented by name; the spec's id table has no id for it |
| 10 | — | CHECK_CAST | implemented |  | documented by name; the spec's id table has no id for it |
| 11 | — | BEFORE_CAST | implemented |  | documented by name; the spec's id table has no id for it |
| 12 | — | AFTER_CAST | implemented |  | documented by name; the spec's id table has no id for it |
| 13 | — | OBJECT_AREA_TARGET | implemented |  | documented by name; the spec's id table has no id for it |
| 14 | — | OBJECT_TARGET | implemented |  | documented by name; the spec's id table has no id for it |
| 15 | — | DEST_TARGET | implemented |  | documented by name; the spec's id table has no id for it |
| 16 | — | EFFECT_LAUNCH | implemented |  | documented by name; the spec's id table has no id for it |
| 17 | — | EFFECT_LAUNCH_TARGET | implemented |  | documented by name; the spec's id table has no id for it |
| 18 | — | EFFECT_CALC_ABSORB | implemented |  | documented by name; the spec's id table has no id for it |
| 19 | — | EFFECT_HIT | implemented |  | documented by name; the spec's id table has no id for it |
| 20 | — | BEFORE_HIT | implemented |  | documented by name; the spec's id table has no id for it |
| 21 | — | EFFECT_HIT_TARGET | implemented |  | documented by name; the spec's id table has no id for it |
| 22 | — | HIT | implemented |  | documented by name; the spec's id table has no id for it |
| 23 | — | AFTER_HIT | implemented |  | documented by name; the spec's id table has no id for it |
### Events: bot (engine only: no documented counterpart)

| id | Registered name |
|---|---|
| 1 | BOT_ADDED |
| 2 | BOT_REMOVED |
| 3 | ORDER_GIVEN |
| 4 | ORDER_DONE |
| 5 | ORDER_FAILED |
| 6 | BOT_DIED |
| 7 | WIPE |
| 8 | RUN_STEP |
| 9 | RUN_STOPPED |
| 10 | RUN_LOST |


## Appendix A: test-mode surface (not available in eluna mode)

These are installed only with `Mode = test` (`registerApi`, and the `Data` alias of `ForeverData`); a script running in eluna mode does not see them.

| Table | Members |
|---|---|
| `Cmd` | `register` |
| `Data` | `get`, `set`, `delete`, `keys` |
| `Db` | `select`, `has` |
| `Event` | `on`, `off` |
| `Gm` | `run` |
| `Json` | `encode`, `decode` |
| `Timer` | `after`, `every`, `cancel` |
| `World` | `now`, `clock`, `gameTime`, `log` |

## Appendix B: documented names with no id in the spec's event tables

The documentation pages list event names without numeric ids; the maintainers' API specification, section 3 carries the ids. Where the documentation lists more names than the spec's table (item, group) or the spec has no table at all (spell), the engine assigns ids and matches those names by words against its event tables (counted as missing only if the engine does not register them).

* `group`: `on_member_accept`
* `item`: `on_add`, `on_equip`, `on_unequip`
* `spell`: `on_cast`, `on_aura_application`, `on_dispel`, `on_periodic_tick`, `on_periodic_update`, `on_aura_calc_amount`, `on_calc_periodic`, `on_check_proc`, `on_proc`, `on_check_cast`, `on_before_cast`, `on_after_cast`, `on_object_area_target`, `on_object_target`, `on_dest_target`, `on_effect_launch`, `on_effect_launch_target`, `on_effect_calc_absorb`, `on_effect_hit`, `on_before_hit`, `on_effect_hit_target`, `on_hit`, `on_after_hit`

## Appendix C: how the report is built

* Globals: `set(L, "Name", fl::safe<fn>)` in `registerGlobals`/`registerGameGlobals`, the `ForeverData` table of `registerForeverData`, and `print`/`require` of `registerCommon`.
* Class methods: the `luaL_Reg` tables passed to `addMethods` (plus `Corpse`, `BattleGround`, the `Map` methods of `registerBattleGroundMethods`, `Aura` where the engine has it) and the section 7 stubs of `addStubMethod` and the core stubs of `addCoreStubMethod`; inheritance from the `createClass` calls.
* Events: the `SpecRow` tables of `EluAlias.cpp`, joined to the families by `eluEventSpec`; the hook note comes from `hookGapFor`, the derived-path note from `approximationNoteFor` and the Classic-era note from `classicStubFor` (`EluCommon.cpp`), evaluated for the pinned core (ForeverCore 0.1.41: C1-C4, the C5 quest-abandon hook, C7 game events, C8 area trigger, C9/C14 and the C11 instance LOAD/CHECK present; C10 and the rest of C11/C13 absent except the C11 create events forwarded from C1/C2).
* Stub detection: the registered C++ function (or the single function it only forwards to) raises `not available on Classic 1.60`, `needs core hook Cn` or `not available on this server`; a name registered with `addCoreStubMethod` or raising `not available on this core` is a core stub.
