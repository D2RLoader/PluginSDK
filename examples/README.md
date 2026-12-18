# D2RLoader Plugin SDK examples

Start with a console greeting. Then [show settings](#show-settings) as you
edit the config file or [remember Strength](#remember-strength) from one game
to the next. [Choose an example](#choose-an-example) lists all 25 folders.

## Build your first plugin

Use the SDK source tree, not just the installed headers. Open an x64 Visual
Studio developer shell on Windows. You need MSVC or clang-cl with C++20 support,
the Windows resource compiler, CMake 3.29 or newer and Ninja for these commands.
From the SDK root:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DD2RLPLUGIN_BUILD_TESTS=OFF
cmake --build build --target D2RLHelloConsolePlugin
```

1. Copy `build/bin/debug/d2rloader/plugins/d2rl-hello-console.dll` to
   `<game>/d2rloader/plugins/`. For one mod, use
   `<game>/mods/<mod>/d2rloader/plugins/` instead.
2. Start D2RLoader 1.4.2 with that plugin. Open the D2RLoader console and run
   `hello-plugin`. Expect `hello from the D2RLoader SDK.`
3. Open [hello_console_plugin.cpp](hello-console/hello_console_plugin.cpp).
   Follow `D2RLoaderLoadPlugin` to the command callback. The
   [resource file](hello-console/hello_console_plugin.rc) embeds the ABI number.
   Use a unique plugin ID and command name when you adapt it.

For another DLL, replace `D2RLHelloConsolePlugin` with the target below.
`cmake --build build` builds all 23 default DLLs in this setup. Copy only the
example you want to try. Some change gameplay. To find its DLL name, see the
second argument of `d2rlplugin_add_sample` in [CMakeLists.txt](CMakeLists.txt).
The [renderer](#draw-with-dear-imgui) needs a separate build option.
The [JSON example](#patches) needs no compiler.

## Choose an example

- [First plugins](#first-plugins): console, [typed settings](#show-settings) and chat.
- [Game data and rules](#game-data-and-rules): tables, events, [character data](#remember-strength), limits, stats and combat.
- [Items](#items): activation and an inventory exchange.
- [UI and input](#ui-and-input): panels, widgets, localization, keys, tooltips and rendering.
- [Network](#network): a ping, observers, wrappers and HTTPS.
- [Patches](#patches): a DLL and a separate JSON file.
- [Six features in 1.4.2](#six-features-in-142): registered features, helper code and APIs without a sample call.
- [Find a service](#service-coverage): look up an example by its SDK table.

**Side** says where you see the action. The host runs the game rules in a local
game or a TCP/IP game. The client runs the UI. One process can do both.
**Shared** is the plugin role, not the thread of a callback. It includes plugins
that set both `Client` and `Server`. For TCP/IP, use matching Shared plugins on
the host and clients. See [PluginFlags](../include/D2RLPlugin/lifecycle.h).

Run named commands in the local D2R console unless the entry says chat. Look
in `d2rloader/logs/<plugin-id>.log` for plugin messages and `d2rloader.log` for
load failures. For a mod plugin, use that mod's `d2rloader` folder. The folder
links open the source.

## First plugins

| Example and target | Side | Try it and look for |
|-|-|-|
| [hello-console](hello-console) `D2RLHelloConsolePlugin` | Shared, local UI | Run `hello-plugin` to print the greeting. The load message goes to the log. |
| [config-file](config-file) `D2RLConfigFileSamplePlugin` | Shared, local console | Run `config-file-sample` to see `enabled` and `message`. [Edit the file](#show-settings) for a new log entry. |
| [chat-command](chat-command) `D2RLChatCommandSamplePlugin` | Client | In game chat, type `/mymod` for help. `/mymod status` echoes `status` locally. |

### Show settings

Build `D2RLConfigFileSamplePlugin` and copy `d2rl-config-file-sample.dll` as
above. The [plugin](config-file/config_file_plugin.cpp) reads a TOML boolean
and a string. It asks for the string size in bytes, including the final null,
before it supplies a buffer.

1. Start D2RLoader. If `d2rloader/config/config-file-sample.toml` is missing,
   the loader creates it from the [embedded defaults](config-file/config-file-sample.toml).
   With those defaults, `config-file-sample.log` shows
   `Initial: enabled=true, message=Hello from config-file-sample.toml`.
2. Run `config-file-sample` in the console. It shows the current values with
   the label `Command`.
3. Keep the game running. Under `[config-file-sample]`, change only `message`
   to `message = "Hello again"` and save the file. Look for
   `External: enabled=true, message=Hello again` in the plugin log.
4. Try `message = 42`. The plugin reports `TypeMismatch` for the message key.
   Restore the quotes and save again to see the corrected values.

The change notice identifies the source, not the key. The listener reads both
settings again. It never writes the file. `External` means a file edit and
`Write` means an SDK write. The loader delivers notices on a later frame and
checks for external edits at most once every 500 ms.

`d2rlplugin_embed_config` embeds the `[d2rl]` list that selects
`config-file-sample.enabled` for TCP/IP comparison. The message can differ.
Editing the user's list does not change what gets compared. An invalid embedded
list leaves the comparison unverified. Typed reads report errors instead of
substituting defaults.

## Game data and rules

| Example and target | Side | Try it and look for |
|-|-|-|
| [data-tables](data-tables) `D2RLDataTablesSamplePlugin` | Shared, after table load | Start with the RotW tables. The log shows compiled `Levels` and `TreasureClasses` row information, then a summary of the custom `offers` table. |
| [gameplay-lifecycle](gameplay-lifecycle) `D2RLGameplayLifecycleSamplePlugin` | Shared | Start the loader for the plugin count. Join, change area and leave for client notices with a session generation. Kill a monster for a host log entry with its direct killer. |
| [character-journal](character-journal) `D2RLCharacterJournalSamplePlugin` | Server, host game | Join with a fresh character, save and exit, then join again. The [journal](#remember-strength) logs current and previous Strength. |
| [game-rules](game-rules) `D2RLGameRulesSamplePlugin` | Shared, host | With a stored item, run `game-rules-sample` in a local game or on the TCP/IP host. The log gives the cap and allocation decision for skill ID 0, socket and stack limits for the first item found, and result codes. |
| [stats](stats) `D2RLStatsSamplePlugin` | Shared, host and client | Join with a test character and inspect maximum life. The rule sets it to **1 life** for every player. The stored value is 256 in 8.8 fixed point. |
| [combat](combat) `D2RLCombatSamplePlugin` | Shared, host | Apply Open Wounds repeatedly from a player or their summon. Up to three hits contribute. Crushing Blow against a player costs at most 50 life. A successful item skill cast starts a 25-frame cooldown for that caster and skill. |

`data-tables` reads after the load. To edit a supported column, use `writeColumn`
inside a table edit callback **before** `DataTablesLoadedEvent`. The compiled
`TreasureClasses` view has no editable columns. Unloading a plugin does not undo
a table write. The value stays until another write or a table reload.

### Remember Strength

Build `D2RLCharacterJournalSamplePlugin` and copy `d2rl-character-journal-sample.dll`
as above. Try a local game with the standard tables. Read
`character-journal-sample.log` after each join.

1. Join with a fresh character. For a character with 20 Strength, expect
   `Strength: current=20, previous=none`. Note your own starting value.
2. Change Strength if you like. Use **Save and Exit** normally. Join another
   game with the same character. If Strength rose from 20 to 25, expect
   `Strength: current=25, previous=20`. Without a change the two values match.
3. Join with a second fresh character. Expect `previous=none` again.

The [plugin](character-journal/character_journal_sample_plugin.cpp) listens for
`PlayerJoined` on the host. The character is in the world with equipment bonuses
and saved pets. The plugin reads effective Strength (stat 0, layer 0) with the
event's unit handle. It uses the player handle for the `Character` store and
keeps neither handle.

The key `strength-at-join` holds one `int32_t` for that character. The plugin
reads the old value before replacing it. Only `NotFound` means there is no
entry. A failed read or an unexpected byte count leaves the entry alone.
The plugin records the value at **join**, not at exit. The normal character
save writes the `.d2rlp` file next to the character save. A disconnect need not
save the character. The plugin does not request a save.

### Read the final plugin load results

In [gameplay-lifecycle](gameplay-lifecycle/gameplay_lifecycle_sample_plugin.cpp),
`ObservePluginLoading` checks the service field and function pointer, then
registers `registerPluginLoadCompleteListener` during load. The callback runs
once on the loading thread before the client or dedicated server starts. It uses
`forEachPluginLoadResult` to count loaded plugins and all records.

Before this notice, `NotReady` leaves the count alone. `Success` with zero
records means the load pass ended with an empty list. Pass a null visitor for
the count only. Returning false ends a visit but keeps the full count.

Copy records you need during the visit. Keep their order. IDs can repeat or be
empty. A disabled folder supplies only the file name, scope and `Disabled`
status. A skipped duplicate can have an ID. `Rejected` means the loader refused
the plugin. `Failed` means a load step failed. `Errored` means a plugin loaded
and had a runtime error before the pass ended. Later errors do not change
`Loaded` in this list. Use `forEachPlugin` for the live list.

`StartupComplete` is a later client notice. A dedicated server does not send it.
For a running host game, use `HostGameStarted`. The sample logs session changes.
It does not check old handles by calling a service with them.

## Items

| Example and target | Side | Try it and look for |
|-|-|-|
| [item-interactions](item-interactions) `D2RLItemInteractionsSamplePlugin` | Client | Activate an item in an inventory grid. The log shows item and player handles, container, cell, input and modifiers. `Continue` lets the next listener or normal handling run. |
| [item-transaction](item-transaction) `D2RLItemTransactionSamplePlugin` | Shared, host | In a local game or on the TCP/IP host, put three El runes in normal inventory and leave room for a cap. Run `item-sample-trade`. Success consumes the runes and creates an identified ethereal cap with two sockets and +25 Defense. |

The trade queues work on the host game thread. It finds the inputs first and
then submits one transaction. The exchange can succeed even if a later call
cannot read back the cap's details. Look for the commit message in the log.

## UI and input

| Example and target | Side | Try it and look for |
|-|-|-|
| [ui-panel](ui-panel) `D2RLUiPanelSamplePlugin` | Shared, client UI | Run `ui-panel-sample` in a game. The embedded layout opens a panel with a stock background. Run the command again to close it. |
| [dropdown](dropdown) `D2RLDropdownSamplePlugin` | Client | Run `dropdown-sample`. Change `Magic` to `Rare`. The label changes from index 1 to 2. Close and reopen to see the selection again. |
| [widget-localization](widget-localization) `D2RLWidgetLocalizationSamplePlugin` | Client | Run `widget-localization-sample`, type in the panel and run the command again. The console and log show the input, the translation of `strCancel` and the button rectangle. |
| [input-action](input-action) `D2RLInputActionSamplePlugin` | Client | Press the sample action (default F8) for a log entry. Separately, hold the existing Transmute binding in the Cube or Bank for repeated Convert requests. |
| [shared-events](shared-events) `D2RLSharedEventsSamplePlugin` | Client | Inspect identified armor. Look for a line below Defense, a footer and a display-only Strength bonus. Run `shared-events-sample` to send a UI message and see the reply in the console and log. |

The dropdown looks up `Quality` and `Selection` on each open. Keep both names
and the option order if you replace the layout. The sample closes the panel
and logs a warning if it cannot configure the controls.

`shared-events` puts the extra line at the bottom of the attributes if Defense
is absent. Its separate text editor can replace Defense, weapon damage and stat
lines with known bounds. Changing the displayed value does not change the item.

### Draw with Dear ImGui

[imgui-renderer](imgui-renderer) is an optional **client** DLL. It draws after
the game UI with `GraphicsService` and gets pointer and text input through
`InputService`. Supply Dear ImGui **1.77** source with `examples/imgui_impl_dx12.cpp`.
CMake does not fetch it. Set `D2RLPLUGIN_IMGUI_SOURCE_DIR` at configure time,
then build `D2RLImguiRendererSamplePlugin` explicitly. It stays out of the
default build even with the path set. See the [renderer build commands](../docs/own-renderer.md#build-the-example).
If you only need the sample, add `-DD2RLPLUGIN_BUILD_TESTS=OFF` to that configure command.

Load the DLL on a graphical client. Press **Count click** to increment the count.
Click **Text** and type to see the characters. Use the game's Direct3D 12 library.
Do not ship a separate `d3d12.dll` with the plugin.

## Network

The command names describe the **sender**. For example, `client-commands` runs
its observer on the host. These four command plugins react to game traffic.
They do not generate the commands they observe or wrap.

| Example and target | Side | Try it and look for |
|-|-|-|
| [network-ping](network-ping) `D2RLNetworkPingSamplePlugin` | Shared, client and host | Join a TCP/IP game and run `network-sample-ping` on the client. It connects the channel if needed. The host log reports the player lookup. The client log reports the pong. |
| [client-commands](client-commands) `D2RLClientCommandsSamplePlugin` | Shared, host | Drop gold from a client. The host logs the amount and result. It also warns about dropped commands in its filter: stat changes, gold drops and debug data requests. |
| [client-command-wrapper](client-command-wrapper) `D2RLClientCommandWrapperSamplePlugin` | Shared, host | Drop gold to see the result after `callNext`. A single request for more than five stat points is refused and logged. |
| [server-commands](server-commands) `D2RLServerCommandsSamplePlugin` | Shared, client | When the host corrects a path, look for its point count and start tile or a warning for a dropped correction. The client also logs every 100th sound command. |
| [server-command-wrapper](server-command-wrapper) `D2RLServerCommandWrapperSamplePlugin` | Shared, client | A path correction is logged and passed on. When the host sends sound ID 27, that sound is muted. Other sound commands pass through. |
| [https](https) `D2RLHttpsSamplePlugin` | Client | Run `https-sample` to request `https://example.com/`. The console confirms queuing. The callback logs the result, HTTP status, header count and body size. |

An observer reports a result. A wrapper can call `callNext` or return `Rejected`
before that call. Dropping a command that changes game state can leave the
client and host out of sync. See the [network contracts](../include/D2RLPlugin/network.h).

## Patches

| Example and target | Side | Try it and look for |
|-|-|-|
| [patching](patching) `D2RLPatchingSamplePlugin` | Shared, each process | On load, the DLL checks the expected bytes and writes the same values. Run `patching-sample` for status. By default the memory examples are enabled and the native hook is off. |
| [json-patches](json-patches) No DLL | Loader startup, each process with the file | Place [example-patches.json](json-patches/example-patches.json) in `<game>/d2rloader/patches/` or `<game>/mods/<mod>/d2rloader/patches/`. Start the loader. The values match the original bytes, so there is no visible game change. |

Building `patching` also copies the JSON and sample TOML to the build output.
They are separate from the DLL. The switches `ApplyMemoryPatchExamples` and
`InstallNativeHookExample` are C++ constants, not settings read from that TOML.
The DLL queries Diagnostics for the sample range. A native hook requires the
`NativeHooks` flag. The JSON example uses strict JSON and works without the DLL.

## Six features in 1.4.2

**Used by the DLLs when available**

- [Display-only item stats](shared-events/shared_events_sample_plugin.cpp):
  `SharedEventService::registerItemTooltipStatListener` installs `AddDisplayStrength`.
  It adds 5 to the displayed Strength in the standard tables before grouping and
  text edits. It does not recalculate damage or defense.
- [Hold Transmute](input-action/input_action_sample_plugin.cpp):
  `InputService::setCubeTransmuteRepeat` requests a 600 ms delay and 250 ms
  interval. The first active requester in load order gets its timing. The
  initial press still acts immediately. Hold a key or mouse button, not a wheel
  step. Each Convert still needs a valid recipe to produce an item.

**Helpers only. Loading the DLL does not enable these policies.**

- [Choose a curse](combat/combat_sample_plugin.cpp): `LimitCurses` takes a limit
  and list IDs. The registered timed listener handles Open Wounds. To use the
  helper, use `CombatService::registerTimedStateListener` with `ListenerSelectCurse`.
  Check `TimedStateEventReplaceCurseListFieldEnd` and `isCurse`. Use the target's
  live `StatListInfo::listId` values and check for a recast first.
  `ReplaceExisting` with a stale `replaceCurseList` rejects the state.
- [Collect gold at the host's range](item-transaction/item_transaction_sample_plugin.cpp):
  `CollectGold` checks `HostGoldPickup` and calls `ItemService::pickUpGroundItem`
  with `GroundPickupHostGold`, automatic placement and zero distance. A caller
  supplies the player and pile on the host game thread after `forEachGroundItem`
  returns, outside any transaction. The cursor must be empty and the pile must
  be within reach with a clear line. This direct pickup can work during
  Whirlwind. Ordinary pickup commands get no exception.

**Borrow a native unit**

For a fresh lookup, pass a `UnitHandle` to a synchronous visitor. This example
passes the unit to your own `Inspect` function on the calling side. The client
has no host game pointer. Do not store or transfer either pointer.

```cpp
const D2RL::UnitService* units = nullptr;
if (context->QueryService(&units) != D2RL::ServiceQueryResult::Success) return;
if (!D2RL::HasUnitServiceField(units, D2RL::UnitServiceWithNativeUnitFieldEnd)) return;
if (!units->withNativeUnit) return;
const auto visit = [](const D2RL::PluginContext*, D2RL::Native::Game* game, D2RL::Native::Unit* unit, void*) noexcept {
    Inspect(game, unit);
};
if (units->withNativeUnit(context, handle, visit, nullptr) != D2RL::Units::Result::Success) return;
```

For the exact argument of a missile callback, check
`call->structSize >= D2RL::GameFunctions::MissileCallNativeFieldEnd` and use
`call->nativeMissile`. This also works before the client lists the missile.
For a skill, check `SkillCallNativeFieldEnd` before reading `nativeCaster`.
Use pointers before `callPreviousFunction` or other reentry. They do not keep
the objects alive and expire on removal, invalidation or callback return.

**No example calls these functions**

- [EncounterService::setPrimeEvil](../include/D2RLPlugin/encounters.h) marks one
  live host monster for Prime Evil threat when a player or the player's missile
  damages it. The mark does not change the monster's native class or which
  monsters native skills can target.
- [UnitService::withNativePlayer](../include/D2RLPlugin/units.h) borrows the host
  game and player pointers for one synchronous callback. Keep neither pointer.

## Service coverage

These are starting points, not a list of every API. For an unlisted service,
see the [service IDs](../include/D2RLPlugin/services.h) and its header.

| Service | Example to read |
|-|-|
| PluginApi (typed config) | `config-file` |
| Lifecycle | `gameplay-lifecycle`, `character-journal` |
| PluginCommunication | `gameplay-lifecycle` |
| PluginData | `character-journal` |
| CustomTable, DataTable, Resource | `data-tables` |
| GameRule, Inventory | `game-rules` |
| Combat | `combat` |
| Stat | `stats`, `character-journal` |
| Item, Thread | `item-transaction` |
| ItemInteraction | `item-interactions` |
| Panel | `ui-panel` |
| Widget, Localization | `widget-localization` |
| SharedEvent | `shared-events`, `dropdown` |
| Input | `input-action` |
| Graphics | `imgui-renderer` |
| ChatCommand | `chat-command` |
| Network | `network-ping`, the command observers and wrappers |
| Http | `https` |
| Diagnostics | `patching` |

## Plugin manifest

Each DLL includes a matching `.rc` file. Plugin ABI 2 and later require the
manifest resource. Its version must match `PluginInfo::abiVersion`.

```cpp
D2RL_PLUGIN_MANIFEST_RESOURCE_ID RCDATA { D2RL_PLUGIN_RESOURCE_DWORD(D2RL_PLUGIN_ABI_VERSION) }
```

## Contract tests

The first build above disables SDK tests. For header and contract checks, use
a separate build folder. Add Node.js with TypeScript support and Clang to
`PATH`. Run from the same x64 developer shell at the SDK root:

```powershell
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tests --target D2RLPluginTests
ctest --test-dir build-tests --output-on-failure
```

These checks do not run the example plugins in a game.
