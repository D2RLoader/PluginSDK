# D2RLoader Plugin SDK Examples

These examples are small and focused. Start with `hello-console`, then choose
the example closest to what you want to build.

## Hello console plugin

`hello-console` is the smallest complete DLL plugin. It exports its plugin info,
registers `hello-plugin`, and writes one console message.

Build it with:

```powershell
cmake --build build --target D2RLHelloConsolePlugin
```

## Data tables plugin

`data-tables` adds a custom TXT file with two columns. After the tables load, it
copies and logs its rows. It also reads the RotW `Levels` and compiled
`TreasureClasses` tables. It does not use D2RLoader's internal `DataTables`
object.

This sample reads the tables after the load. To edit a supported column, call
`writeColumn` inside a table edit callback, before `DataTablesLoadedEvent`.
`TreasureClasses` has a row view but no editable columns.
Unloading the plugin stops future callbacks. A value already written stays
until another write replaces it or the tables load again.

Build it with:

```powershell
cmake --build build --target D2RLDataTablesSamplePlugin
```

## Gameplay lifecycle plugin

`gameplay-lifecycle` listens for joining and leaving a game, the local player
becoming ready, initial and later act/area changes, character-level changes,
quest completion, resurrection, and monster deaths with their direct killers.
It logs each event. It also shows when handles from the previous game stop being
valid. With D2RLoader 1.4.2, it also counts the loaded plugins when loading ends
on a client or in a build that includes the dedicated server.

### Read the final plugin load results

In `D2RLoaderLoadPlugin`, use `LifecycleService.registerPluginLoadCompleteListener`.
`PluginLoadComplete` runs once on the loading thread before the client or server
starts. Check each service field with its `FieldEnd` constant and check its
function pointer before you call it.
See [the sample](gameplay-lifecycle/gameplay_lifecycle_sample_plugin.cpp).

Use `PluginCommunicationService.forEachPluginLoadResult` in the notice or later.
Before the notice, `NotReady` leaves the count unchanged. `Success` with zero
records means that the load pass ended with an empty list. Pass a null visitor
for the count only. Returning false stops a visit and keeps the full count.

Copy the result during the visit if you need it later. Keep each record in
order. IDs can repeat or be empty. A disabled folder supplies only the file
name, scope and `Disabled` status. A skipped duplicate can have an ID.
`Rejected` means the loader refused the plugin. `Failed` means a load step
failed. `Errored` means the plugin loaded and had a runtime error before the
pass ended. Later errors do not change `Loaded` in this list. Use `forEachPlugin`
for the live list. Check `d2rloader.log` for the reason a plugin did not load.

The client sends `StartupComplete` on the next update after it opens the title
screen for the first time or prepares a direct launch into a game. A dedicated
server (`-server`) does not send it. Neither notice means that a host game is
ready. Use `HostGameStarted` for the start of a host game.

Build it with:

```powershell
cmake --build build --target D2RLGameplayLifecycleSamplePlugin
```

## Item transaction plugin

`item-transaction` shows a complete item exchange without native hooks. The
`item-sample-trade` command finds three El runes in the normal inventory and
replaces them with an identified ethereal cap. The cap has two sockets and
exactly `+25 Defense`. If any step fails, the runes are restored.

Build it with:

```powershell
cmake --build build --target D2RLItemTransactionSamplePlugin
```

## Item interactions plugin

`item-interactions` listens before an item is activated in a proven inventory
grid. It logs the safe item/player handles, container, selected cell, input
source, and held modifiers, then returns `Continue` so the stock action still
runs.

Build it with:

```powershell
cmake --build build --target D2RLItemInteractionsSamplePlugin
```

## Game rules plugin

`game-rules` finds the local player and one stored item, then reports the current
socket, stack, skill-cap, and skill-point rules. Run `game-rules-sample` in a
local game or on a TCP/IP host.

Build it with:

```powershell
cmake --build build --target D2RLGameRulesSamplePlugin
```

## Network ping plugin

`network-ping` opens a private message channel for the plugin. The
`network-sample-ping` command connects and sends a ping. The host finds the
player who sent it and replies with a pong.

Build it with:

```powershell
cmake --build build --target D2RLNetworkPingSamplePlugin
```

## Chat command plugin

`chat-command` registers `/mymod` on the client and replies in local chat.
A headless host gets the `ChatCommandService` table, but `registerCommand`,
`unregisterCommand`, `reply`, and `postLocalLine` return `Unavailable` there.
On the game thread of a running host game, use `sendChatLine` for system
chat or `showUnitSpeech` for text above a unit.

Build it with:

```powershell
cmake --build build --target D2RLChatCommandSamplePlugin
```

## Client commands plugin

`client-commands` watches the commands that game clients send to the host. It
logs each gold drop with its amount and the host result. It also logs each
command that D2RLoader refused. It checks that the loader has the observer
functions before it registers. See "Client Command Observers" in the main README.

Build it with:

```powershell
cmake --build build --target D2RLClientCommandsSamplePlugin
```

## Client command wrapper plugin

`client-command-wrapper` shows two wrappers in one plugin. A wrapper runs before
the host handles a client command, and it can run the rest of the handling with
`callNext`.

- The wrapper for gold drops logs and allows. It lets the host handle the
  command, and then writes the amount and the host result to the plugin log.
- The wrapper for stat changes is a veto. It refuses a command that asks for more
  than 5 points. It does not call `callNext`, so the layers below it never see
  the command.

It checks that the loader has the wrapper functions before it registers. See
"Client Command Wrappers" in the main README.

Build it with:

```powershell
cmake --build build --target D2RLClientCommandWrapperSamplePlugin
```

## Server commands plugin

`server-commands` watches the commands that a game client receives from the host.
It logs each path correction (opcode `0x2B`) with its number of points and its start
tile. It writes a warning when D2RLoader dropped a path correction. It counts the
sound commands (opcode `0x2C`) and writes one line for every 100 of them. It checks
that the loader has the server command observer functions before it registers. See
"Server Command Observers" in the main README.

Build it with:

```powershell
cmake --build build --target D2RLServerCommandsSamplePlugin
```

## Server command wrapper plugin

`server-command-wrapper` shows two wrappers in one plugin. A wrapper runs before a game
client handles a server command (a command that the host sends), and it can run the
rest of the handling with `callNext`.

- The wrapper for path corrections (opcode `0x2B`) logs and allows. It writes the
  number of points and the start tile to the plugin log, and then calls `callNext`.
- The wrapper for sounds (opcode `0x2C`) is a veto. It stops one sound (ID 27) and
  allows all others. A sound changes no state of the game, so it is a safe command to
  stop. Stopping other server commands can make the client and the host disagree. Read
  the warning in "Server Command Wrappers" in the main README first.

It checks that the loader has the server command wrapper functions before it
registers.

Build it with:

```powershell
cmake --build build --target D2RLServerCommandWrapperSamplePlugin
```

## HTTPS plugin

`https` registers the `https-sample` command. It queues a GET request to
`https://example.com/` and writes the result, status, header count, and body size
to the plugin log from the response callback.

Build it with:

```powershell
cmake --build build --target D2RLHttpsSamplePlugin
```

## UI panel plugin

`ui-panel` loads a panel layout from memory. The `ui-panel-sample` command opens
and closes it. This shows the Resource and Panel services without a companion
MPQ.

Build it with:

```powershell
cmake --build build --target D2RLUiPanelSamplePlugin
```

## Native dropdown plugin

`dropdown` loads a `DropdownListWidget` with three options in the embedded
layout. It uses WidgetService version 1 and checks that the running loader's
service table includes the functions it needs. It works with D2RLoader 1.4.0
or later when the loader accepts the sample's plugin ABI.

Build it with:

```powershell
cmake --preset debug
cmake --build --preset debug --target D2RLDropdownSamplePlugin
```

Copy `d2rl-dropdown-sample.dll` from `build/obj/debug/bin/debug/d2rloader/plugins/`
to the game's `d2rloader/plugins` folder. In the game:

1. Run `dropdown-sample` in the console. The dropdown shows `Magic` and the
   label shows `Selected index: 1`.
2. Close the console and select `Rare`. The label shows `Selected index: 2`.
3. Close the panel with Escape and run `dropdown-sample` again. The panel still
   shows `Rare`. Select `All qualities` to check that the listener is still
   connected. The label should show `Selected index: 0`.

The sample finds `Quality` and `Selection` by name after each open. If a mod
replaces the layout, keep both names and the option order. The sample closes
the panel and logs a warning if it cannot configure either control.

## Widget and localization plugin

`widget-localization` opens a panel with D2R's normal frame. Its button uses the
current translation of `strCancel`. The sample finds the button and input box by
name, reads the entered UTF-8 text and button position, and prints the result to
the console and log. Run `widget-localization-sample` once to open the panel,
type some text, then run it again.

Build it with:

```powershell
cmake --build build --target D2RLWidgetLocalizationSamplePlugin
```

## Input action plugin

`input-action` adds an action to D2R's Controls menu. Its default key is F8.
Pressing it writes a message to the log and handles the key so D2R does not use
the same press again. The saved key stays with the action after plugin updates.

Build it with:

```powershell
cmake --build build --target D2RLInputActionSamplePlugin
```

## Dear ImGui renderer plugin

`imgui-renderer` draws a button and a text field over the game UI. The plugin
owns its Dear ImGui context and gets pointer and text input through the SDK.
The [own renderer guide](../docs/own-renderer.md) shows how to build this opt-in
example and explains the graphics and input callbacks.

D2RLoader loads the Direct3D 12 library that the game uses before the plugins,
so a plugin imports `d3d12.dll` in the normal way and does not ship its own
`d3d12.dll`.

## Shared events plugin

`shared-events` adds a white line below Durability on an item tooltip. If the
item has no Durability, the line goes at the bottom of the attributes. It also
adds text to the keybind/action footer and listens for one UI message. Run
`shared-events-sample` to see the message in the console, log, and event
callback.

Build it with:

```powershell
cmake --build build --target D2RLSharedEventsSamplePlugin
```

## Config file plugin

`config-file` embeds its default TOML file with `d2rlplugin_embed_config`.
D2RLoader creates the user's config if it is missing. The sample reads that
file with `ReadConfig`. Allow the reserved `[d2rl]` table if you parse it.

This Shared plugin lists `config-file-sample.enabled` in `match` in its
embedded defaults. The TCP/IP host and client must agree on `enabled`.
They can use different `message` values. Changing the list in the user's file
does not change the comparison. An invalid embedded list does not stop the
plugin from loading. D2RLoader logs a warning when it checks compatibility
and leaves the comparison unverified.

Build it with:

```powershell
cmake --build build --target D2RLConfigFileSamplePlugin
```

## Runtime patching plugin

`patching` shows runtime patches, expected-byte checks, patch ownership reports,
and the native inline-hook helper. This is an advanced example.

The patch examples are safe as shipped: they write the same bytes already in
the target image. The plugin checks every target with `CheckExpectedBytes`
before writing any of them.

The inline-hook example is off by default. To test it, set
`InstallNativeHookExample` to `true` in
`patching/patching_sample_plugin.cpp`. A plugin that installs inline hooks must
declare `D2RL::PluginFlags::NativeHooks`.

Build it with:

```powershell
cmake --build build --target D2RLPatchingSamplePlugin
```

## DLL-less JSON patches

`json-patches/example-patches.json` shows a simple patch without a DLL. As
shipped, it writes the same bytes that are already in D2R.

To test it manually, place it in one of these folders:

```text
<game>/d2rloader/patches/
<game>/mods/<mod>/d2rloader/patches/
```

D2RLoader only loads strict `*.json` files from those folders.

## Service coverage

Every V1 service has a focused example. Some examples combine services when the
feature needs both.

| Service | Public example |
|---|---|
| Lifecycle | `data-tables`, `gameplay-lifecycle` |
| Plugin communication | `gameplay-lifecycle` |
| Resource | `data-tables`, `ui-panel`, `widget-localization` |
| Custom Table | `data-tables` |
| Panel | `ui-panel`, `widget-localization` |
| Inventory | `item-transaction`, `game-rules` |
| Network | `network-ping`, `client-commands`, `client-command-wrapper`, `server-commands`, `server-command-wrapper` |
| HTTPS | `https` |
| Input | `input-action`, `imgui-renderer` |
| Graphics | `imgui-renderer` |
| Data Table | `data-tables` |
| Shared Event | `shared-events` |
| Diagnostics | `patching` |
| Game Rule | `game-rules` |
| Widget | `widget-localization`, `shared-events`, `dropdown` |
| Work queue (`ThreadService`) | `item-transaction`, `network-ping`, `game-rules` |
| Localization | `widget-localization` |
| Item | `item-transaction` |
| Item Interaction | `item-interactions` |
| Chat Command | `chat-command` |

## Plugin manifest

Every plugin ABI 2 or newer DLL needs `D2RL_PLUGIN_MANIFEST_RESOURCE_ID`. It is an
`RCDATA` DWORD containing `D2RL_PLUGIN_ABI_VERSION`. Each DLL example has a
matching `.rc` file:

```cpp
D2RL_PLUGIN_MANIFEST_RESOURCE_ID RCDATA { D2RL_PLUGIN_RESOURCE_DWORD(D2RL_PLUGIN_ABI_VERSION) }
```

A missing manifest or old plugin ABI 1 manifest is not compatible.

## Contract tests

The SDK also compiles each public header by itself and checks important ids,
handles, public data layouts, item-code helpers, and property helpers.

```powershell
cmake --build build --target D2RLPluginTests
ctest --test-dir build --output-on-failure
```
