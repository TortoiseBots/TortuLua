# Live selftests for Eluna mode

These scripts exercise the parts of the Eluna API that the engine tests cannot reach on a real server.
Run them on a test server only, never on a live world. Every check writes one log line:

```
Eluna selftest R<n>: PASS <check> <values>
Eluna selftest R<n>: FAIL <check> <values>
```

Grep the server log for `Eluna selftest R` and read the PASS/FAIL lines. A `WAIT` line is not a
failure: it asks for the in-game action the row needs.

## Common setup

1. Build the module against the pinned core (ForeverCore 0.1.41, which provides the C1-C4 hooks plus the C5 quest-abandon, C7 game-event and C8 area-trigger hooks).
2. In `forever_lua.conf`: `ForeverLua.Enable = 1`, `ForeverLua.Mode = "eluna"`, and leave
   `ForeverLua.MapStates = 0` (the default); rows R4, R5 and R6 rely on the single world state.
3. Use a **dedicated script folder for one row at a time**: create an empty folder, copy only that
   row's `.lua` file into it and point `ForeverLua.ScriptPath` there. Do not point it at the whole
   `scripts/selftest` folder: `eluna_selftest.lua` also registers gossip on entry 90001 and would add
   a competing option and handler to R4.
4. Load the script (restart, or `.lua reload`), then do the in-game step for the row.

All four scripts use `PrintInfo`, so no database query is needed to read the result. The two SQL
files are world-database only and must not be applied to a live world.

## R4: creature gossip hello and select (`r4_gossip.lua`)

1. Apply `sql/r4_npc_90001.sql` to the **world** database of the test server, then **restart the world
   server** so the new template and model rows are loaded. Neither `.lua reload` nor the core's
   creature-template reload loads a new model row, so a running server cannot spawn 90001 until the
   restart. The SQL prints
   `source_templates` and `source_models`: both must be at least 1, and the final SELECTs must show one
   `Selftest Gossip Dummy` template row and at least one model row. If they do not, entry 823 or its
   model is missing on that data set (the setup changed nothing): replace 823 in the SQL with any
   harmless humanoid entry and apply again.
2. Spawn the NPC with `.npc add 90001` (or any GM spawn) and right-click it.
3. Pick **R4: no code box**, then right-click again and pick **R4: type r4-code**, type `r4-code`
   and confirm.

PASS lines:

```
Eluna selftest R4: PASS hello ... options=2 ...
Eluna selftest R4: PASS select option 1 ... code=nil ... menu_id=9001
Eluna selftest R4: PASS select option 2 code box ... code=r4-code ... menu_id=9001
```

Teardown: `.npc delete` the fixture creature in game (or despawn it), then apply
`sql/r4_npc_90001_remove.sql`. The teardown also deletes any `creature` spawn row saved for entry
90001, and its final SELECT must show 0 for templates, models, difficulties and spawns.

## R5: packet events and battleground events (`r5_packets_bg.lua`)

Packets: the load line ends with the exact text to say, for example `type /say r5-1764...`.
Type that line in the world within 30 s. The client sends `CMSG_CHAT_MESSAGE_SAY` (0x2C0023) and the
server sends `SMSG_CHAT` (0x4A0001) back. The two PASS lines appear together only when both packets
name the same player GUID and both carry that run's marker, so unrelated chat cannot satisfy the row.
The two opcode numbers are constants at the top of the script and match the pinned core; change them
only if your core logs a different number for chat.

Battleground: queue a bot battleground with the server's usual tooling and let it open and end.

PASS lines:

```
Eluna selftest R5: PASS packet receive ... opcode=0x2C0023 ...
Eluna selftest R5: PASS packet send ... opcode=0x4A0001 ...
Eluna selftest R5: PASS battleground start ... name=<bg> ...
Eluna selftest R5: PASS battleground end ... winner=<team> ...
```

## R6: item use and item gossip select (`r6_item_use.lua`)

Item **6948** (Hearthstone) is the test item.

1. Give it to the test character with `.additem 6948`.
2. Use it. The USE handler cancels the hearthstone cast (the documented `return false`) and the item
   gossip hello opens a one-option menu with a code box.
3. Pick the option, type `r6-code` and confirm.

PASS lines:

```
Eluna selftest R6: PASS item use ... entry=6948 ...
Eluna selftest R6: PASS item gossip hello ... menu=9002
Eluna selftest R6: PASS item gossip select ... code=r6-code ... menu_id=9002
```

The select needs core hook C3; ForeverCore 0.1.40 and later provide it.

## R8: bot API snapshot (`r8_bot_api.lua`)

1. Log at least one bot in and keep it in the world.
2. Load the script. It dumps the snapshot at load and again every 15 s when the bot set changes.

PASS lines: one per online bot, with the documented B1 fields and the bot player's own name and
level:

```
Eluna selftest R8: PASS bot <name> name=... guid=... level=... class=... role=... forced=...
    spec=... engine=... state=... alive=... combat=... valid=... master=... commander=...
    group=... player=<name>/<level> order=<seq>/<verb>/<result> run=<state>/<step>/<steps>/<plan>
```

`run=-` means the bot has no active dungeon run. Required fields are type-checked (name, the engine's
player GUID string `Player-<realm>-<hex counter>` such as `Player-70-0000000C`, level, class, role,
spec, engine state, flags, player name and level); a nil required value, a getter that raises, or a
malformed run table prints `ERR(...)` or leaves the value visible and turns the line into FAIL.

`Eluna selftest R8: WAIT no bots online` only means the snapshot was empty at that moment; log a bot
in and wait for the next dump.
