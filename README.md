# D2RLoader Plugin SDK

This is the public C++ SDK for D2RLoader plugins. It includes the headers, CMake
setup, and small examples needed to build a DLL plugin. Plugins do not need to
use D2RLoader's internal code.

Start with `D2RLPlugin/api.h` and the example closest to what you want to build.
Most plugins do not need to include each service header separately.

**SDK release: 0.5.0 · Plugin ABI: 5**

The SDK release tells you which headers and build tools you have. The plugin ABI
is the agreement on data and function calls between a plugin DLL and the loader.
The current loader also accepts plugin ABI 2, 3, and 4. Check that the services your
plugin needs are available too.
See [SDK and ABI Versioning](#sdk-and-abi-versioning).

## Requirements

* Windows x64
* CMake 3.29+
* MSVC or clang-cl
* D2RLoader with plugin ABI 5 support and the services your plugin requires

## Start a Plugin

Add the SDK to your build, then include:

```cpp
#include <D2RLPlugin/api.h>
```

`api.h` is the normal starting point. If you want narrow includes, use this as
the map:

| Header | Use it for |
|---|---|
| `services.h` | Stable service ids and service-query results. |
| `handles.h` | Safe `PlayerHandle` and `ItemHandle` values used by inventory, item, and network services. |
| `lifecycle_events.h` | Events for completed table loads and gameplay changes. |
| `resources.h` | Files stored in memory under the plugin's resource path. Singular `resource.h` only contains Windows resource ids. |
| `custom_tables.h` | Plugin-owned TXT/BIN table layouts and copied rows. |
| `data_tables.h` | Read-only access to D2R's compiled tables. |
| `inventory.h` | Existing-item discovery plus custom player pages and their policies. |
| `item.h` | Item inspection, creation, editing, deletion, and all-or-nothing exchanges. |
| `item_interactions.h` | Semantic activation events for proven item UI surfaces. |
| `panels.h` | Plugin panels, stock-panel children, custom inventory grids, and controller routes. |
| `widgets.h` | Safe lookup and basic control of existing UI widgets. |
| `input.h` | Named actions and bindings in D2R's Controls menu. |
| `network.h` | Private plugin messages for local and TCP/IP games, and observers and wrappers of client commands and server commands. |
| `client_commands.h` | Opcode masks and the checked layouts of client commands. |
| `server_commands.h` | The checked layouts of server commands, and the opcode set of all game commands. |
| `shared_events.h` | Shared tooltip and UI-message listeners. |
| `diagnostics.h` | Detection and ownership reporting for changed executable bytes. |
| `game_rules.h` | Final socket, stack, and skill-allocation rules. |
| `http.h` | Asynchronous HTTPS and loopback HTTP requests with copied inputs and bounded responses. |
| `threads.h` | Queue one task for the UI or the game. |
| `localization.h` | Copied active UTF-8 text by id or key. |
| `overlay.h` | Display-only lines, rectangles, and text drawn after the game UI. |
| `plugin_communication.h` | Versioned services and named events shared between plugins. |
| `core_exports.h` | Advanced D2RCore functions at ordinals 1-99. |
| `reimplementation_exports.h` | Advanced game functions using raw objects at ordinals 2000-2999. |

The two export headers are low-level contracts. A normal service-based plugin
does not need them.

Link your plugin to the SDK target:

```cmake
add_subdirectory(path/to/D2RLoader-PluginSDK)

add_library(MyPlugin SHARED my_plugin.cpp my_plugin.rc)
target_link_libraries(MyPlugin PRIVATE D2RLPlugin::D2RLPlugin)
```

If the SDK is installed, use the package instead:

```cmake
find_package(D2RLPlugin CONFIG REQUIRED)

add_library(MyPlugin SHARED my_plugin.cpp my_plugin.rc)
target_link_libraries(MyPlugin PRIVATE D2RLPlugin::D2RLPlugin)
```

Keep the default settings in one TOML file and embed it in the DLL:

```cmake
d2rlplugin_embed_config(
	TARGET MyPlugin
	FILE "${CMAKE_CURRENT_SOURCE_DIR}/my-plugin.toml"
)
```

D2RLoader creates `<scope>/d2rloader/config/<plugin-id>.toml` before loading the
plugin, but only when the file is missing. It never replaces an existing user or
mod config. The file passed to `d2rlplugin_embed_config` is the only default copy
you need to maintain. You may also ship a loose copy, but the DLL copy is used
when that file is missing. The embedded file must contain something and must be
no larger than 1 MiB.

Shared plugins can declare which config values affect multiplayer gameplay in
the embedded default file:

```toml
[my-plugin]
enabled = true
monster_scale = 1.25
theme = "dark"

[d2rl]
match = ["my-plugin.enabled", "my-plugin.monster_scale"]
```

D2RLoader compares the effective values at those exact paths. TOML formatting,
comments, key order, and unlisted values do not matter. The embedded list is
authoritative; an edited user config cannot change which values are compared.
List only settings that affect shared gameplay. Do not list secrets or
client-only display settings.

Each path must exist in the embedded defaults and use the same casing. A plugin
can list up to 64 unique paths. Plugins that parse the whole config file with a
strict schema must allow the reserved `d2rl` table. Plugins without
`d2rl.match` keep their existing binary-only compatibility check.

At minimum, a DLL plugin must:

* embed the D2RLoader plugin manifest resource
* export `D2RLoaderGetPluginInfo`
* export `D2RLoaderLoadPlugin`

Export `D2RLoaderUnloadPlugin` when the plugin has cleanup to do.

`PluginInfo::version` should contain a Semantic Versioning 2.0.0 value no longer
than 63 characters. Examples include `1.2.0`, `1.5.8-altfix.1`, and
`1.2.0+rotw`. D2RLoader extracts the first valid version for public
compatibility details. If none is found, it uses `invalid` without preventing
the plugin from loading.

## Build the Examples

Build every example from the SDK root:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Or build only the example you need:

```powershell
cmake --build build --target D2RLHelloConsolePlugin
```

To run the SDK checks too:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build --target D2RLPluginTests
ctest --test-dir build --output-on-failure
```

With the MSVC developer environment open and clang-cl on `PATH`, the Debug workflow runs all three steps:

```powershell
cmake --workflow --preset debug
```

Tests are enabled in the Debug preset and disabled in Release. `ctest --preset debug` runs the tests that have already been built. Use `cmake --build --preset debug-tests` to build the checks first.

The build copies sample plugins under the output `d2rloader` folder.

## Load a Plugin

Put a global plugin in:

```text
<game>/d2rloader/plugins/
```

Put a mod-scoped plugin in:

```text
<game>/mods/<mod>/d2rloader/plugins/
```

Mod plugins load first. If a mod plugin and global plugin use the same id, the
mod copy replaces the global copy while that mod is active.

If your plugin imports other DLLs, put them in the same folder as the plugin DLL.
When D2RLoader loads the plugin, Windows looks for these imports in three places
only: the plugin's folder, the game folder, and the Windows system folder. It
does not look in `PATH` or in the current folder. For example, `d2rl-sample.dll`
can import `zstd.dll` from the same `plugins` folder. D2RLoader does not load
`zstd.dll` as a plugin, because it has no D2RLoader plugin manifest and does not
export `D2RLoaderGetPluginInfo`. The startup log lists it as skipped.

This rule applies to the DLLs in the plugin's import table. If your plugin loads a
DLL later, with `LoadLibrary` or with delay loading, Windows does not use this rule.
In that case, give the full path of the DLL.

Every plugin using plugin ABI 3 or newer must set exactly one role in `PluginInfo::flags`:

- `PluginFlags::Client` is for UI, input, and other local behavior.
- `PluginFlags::Server` is for gameplay rules and character saves.
- `PluginFlags::Shared` is for behavior needed by both.

The host performs both roles. D2RLoader records server and shared plugins in the
character's plugin history. It does not record client-only plugins. In TCP/IP,
shared plugins must match between the host and client by id, version, plugin ABI,
scope, and compatibility flags. You may combine a role with `ModScopedOnly` and
`NativeHooks`.

### Mod plugins and the trust prompt

Before D2RLoader starts a mod that includes plugins or patches, it asks the player
once whether to allow them. A mod with 150 plugins gets one prompt, not 150.
D2RLoader asks again only when the mod's plugin or patch files change. Then the
prompt lists the changed, added, and removed files. Plugins and patches in the
global `<game>/d2rloader` folders never cause a prompt.

The prompt covers these files of the active mod:

- every `.dll` file directly in `mods/<mod>/d2rloader/plugins`, including helper DLLs
- every `.json` file directly in `mods/<mod>/d2rloader/patches`

Files in subfolders are not in the list, because D2RLoader does not load them.
Companion MPQ files, config files, and other files hold data, so they are not in
the list either. Give a helper DLL the `.dll` extension. Then a change to the
helper also causes a prompt.

D2RLoader calculates one SHA-256 value, the *extension hash*, from the path, size,
and SHA-256 of each listed file. When the player selects **Allow**, D2RLoader saves
this hash. When D2RCore starts, it opens every listed file, so that other programs
cannot change, rename, or delete them. Then it calculates the hash again. If the
hash is different, D2RCore loads none of the mod's plugins and patches, and the
player sees a message that the files changed. D2RCore never loads only some of the
files, because many mods need their plugins together.

While you develop a mod, a new prompt after each build is not useful. Add your mod
folder to `trusted_mods` in `<game>/d2rloader/config/d2rloader.toml`:

```toml
[d2rloader.advanced]
trusted_mods = ["MyDevMod"]
```

D2RLoader does not check the files of a trusted mod. The button "Always allow
this mod" in the prompt adds the folder to this list. To turn the prompt off
for all mods, set `ask_before_mod_extensions = false`. Debug `-server` and
`-client-test` runs never show the prompt.

Limits of the check:

- It covers the files that D2RCore loads when the game starts. If your plugin loads
  other files later, for example with `LoadLibrary`, the check does not cover them.
- A file that is added to the folder after the check is not loaded as a plugin or a
  patch. But Windows can still use a new DLL in the `plugins` folder when a plugin
  imports a DLL with that name.

## Boss and Herald modifiers

Use `ModifierPolicy` from `encounters.h` to choose the extra modifiers, auras,
and tier damage bonus for Herald replacements or naturally spawned bosses.
The host applies these settings.

Only one encounter provider can be registered at a time. While a provider is
registered, each other `registerProvider` call returns `Busy`, also a second
call from the same plugin. If you have several encounter features, register one
provider and make all their choices in its callbacks.

Put the policy in your decision's `modifiers` field and set the matching flag:

- `HeraldDecisionOverrideModifiers` replaces the usual random Herald modifiers
  and tier damage bonus for a Herald replacement.
- `BossDecisionApplyHeraldModifiers` applies the policy and Herald tier bonuses
  to a naturally spawned boss and its clones. This also works with zero clones.

### Choosing modifiers and auras

The two mask fields store allowed choices as bits: each bit is an on/off switch.
`allowedModifierMask` uses the game's monster modifier IDs (MonUMod IDs).
`allowedAuraMask` uses positions in `AuraSkillIds`, starting at zero, not skill IDs.
Only bits listed in `SupportedModifierMask` and `SupportedAuraMask` are accepted.

For example, this policy requests one Aura Enchanted modifier with Might:

```cpp
D2RL::Encounters::ModifierPolicy policy{};
policy.allowedModifierMask = 1U << 30; // Modifier ID 30: Aura Enchanted.
policy.minModifiers = 1;
policy.maxModifiers = 1;
policy.allowedAuraMask = 1U << 0; // Position 0 in AuraSkillIds: Might (skill 98).
policy.minAuras = 1;
policy.maxAuras = 1;
```

`1U << n` turns on bit `n`. Combine choices with `|` to allow more than one.
The example leaves `maxAuraLevel` and `damageBoostPercent` at zero.

### Counts and limits

- `minModifiers` and `maxModifiers` accept 0–9 added modifiers. `minAuras` and
  `maxAuras` accept 0–2 auras from Aura Enchanted. Each minimum must be no greater
  than its maximum.
- The game can add fewer than requested. Some modifiers cannot apply to every
  monster, existing modifiers use up space, and the allowed list may be too small.
- Allowing Aura Enchanted does not guarantee it will be chosen. Aura counts apply
  only when it is chosen. Setting `maxAuras` to zero prevents it from being chosen.
- `maxAuraLevel = 0` uses the game's normal aura-level formula, up to level 99.
  Values from 1–99 set the highest level an added aura can reach.
- `damageBoostPercent` accepts 0–10000. For example, `50` adds a 50% damage bonus.
  Zero disables only this bonus. Auras and other modifiers can still raise damage.

Existing modifiers and the boss's own skills, such as Duriel's Holy Freeze, stay
in place. The aura count limits only auras added by this policy.

The loader copies the policy before using it. These settings stay active for
that monster in the current game, even when its area unloads and loads again.
Ordinary Heralds are unchanged. Naturally spawned bosses keep their boss status,
boss loot, and experience.

### Choosing the auras yourself

Set `decideAura` in `ProviderRegistration` to choose the auras of a unique
monster with Aura Enchanted. This needs plugin ABI 5. D2RLoader does not read
`decideAura` from a plugin built for an older ABI.

The callback runs each time the game gives the monster its auras. This includes
a Herald or boss with a `ModifierPolicy`, and a demon bound by Bind Demon. The
game runs this again for the same monster, for example when a bound demon is
loaded again. Use only the request to make your choice, for example a weighted
roll from `request->seed`. Then the monster gets the same auras each time.

```cpp
static D2RL::Encounters::Result __cdecl DecideAura(const D2RL::PluginContext*, const D2RL::Encounters::AuraRequest* request,
	D2RL::Encounters::AuraDecision* decision, void*) noexcept {
	if ((request->flags & D2RL::Encounters::AuraRequestHerald) == 0) {
		return D2RL::Encounters::Result::Success; // Keep the game's auras.
	}

	const int32_t skillId = request->seed % 2 == 0 ? 122 : 123; // Fanaticism or Conviction.
	decision->auras[0] = { skillId, 10 };
	return D2RL::Encounters::Result::Success;
}
```

- `nativeAuras` holds the result of the game's rule, or of the policy when
  `flags` has `AuraRequestHasPolicy`. `decision->auras` starts with the same
  values.
- `auras[0]` is the main aura. `auras[1]` is the second aura, which the game
  gives only to a Herald or with a policy.
- Use `skillId = -1` for no aura. Otherwise use a Skills.txt row and a level from
  1 to 99. If one aura is not valid, or the callback returns another result, the
  monster keeps `nativeAuras`.
- The callback runs with both values of `aura_enchanted_selection`. With
  `"3.1"`, `nativeAuras` holds the auras of the 3.1 rule, and `flags` never has
  `AuraRequestBound`, because 3.1 has no special auras for a bound demon. The
  default is `"3.2"`.

### Prime evil threat

Set `HeraldDecisionMarkPrimeEvil` in a Herald decision, or
`BossDecisionMarkPrimeEvil` in a boss decision, to make the monster count as a
prime evil for the prime evil threat rule. The boss mark also applies to its
clones. The mark stays for the current game. It changes only the threat rule of
D2RLoader, not other game code that reads the prime evil flag of MonStats.txt.
This needs plugin ABI 5.

## SDK and ABI Versioning

These versions describe different parts of a plugin build:

| Version | Source | Used for |
|---|---|---|
| SDK release version, currently `0.5.0` | `D2RL_SDK_VERSION` in `include/D2RLPlugin/version.h` | Identifies the SDK headers and build tools used to build a plugin. |
| Plugin ABI version, currently `5` | `D2RL_PLUGIN_ABI_VERSION` in the same header | Identifies the data layout and function calls shared by a plugin DLL and the loader. |
| Minimum supported plugin ABI, currently `2` | `D2RL_PLUGIN_MIN_ABI_VERSION` in the same header | The oldest plugin ABI the loader accepts. |
| Service ABI version, such as `EncounterService::AbiVersion = 1` | Each service header | Identifies the data layout and function calls for one service, requested through `QueryService`. |
| Plugin release version, such as `1.2.0` | That plugin's `PluginInfo::version` | Plugin release identity, logs, and multiplayer matching. |
| D2RLoader version, such as `1.4.1` | `PluginContext::loaderVersion` and `PluginContext::loaderVersionNumber`, at run time | Identifies the D2RLoader that runs the plugin. |

`D2RL_SDK_VERSION` is a string that plugin code can use to log which SDK it was
built with. CMake uses the same value for the project and installed package
version. It is not added to DLL metadata or the game's UI automatically.

The plugin manifest and `PluginInfo::abiVersion` declare the plugin ABI.
`PluginContext::abiVersion` carries the plugin ABI accepted by the loader.
D2RLoader rejects unsupported plugin ABI versions before loading a DLL.

Several SDK releases can use the same plugin ABI while offering different
services. Query each service your plugin needs and check its `serviceSize`
before reading newer fields. Check that a function pointer is set before
calling it. If a required service or field is missing, report the requirement
and fail to load cleanly. An optional feature can stay disabled.

For an installed SDK package, `find_package(D2RLPlugin 0.5.0 REQUIRED)` accepts
that release or a later one with the same major number. All `0.x` releases
share major zero. Use `find_package(D2RLPlugin 0.5.0 EXACT REQUIRED)` to require
that specific release. These build-time checks do not check which services
the running loader provides.

Plugin ABI 3 introduced roles. D2RLoader treats ABI 2 plugins as
`PluginFlags::Shared`. They must match in TCP/IP and are recorded in the
character's plugin history.

### D2RLoader version

A plugin can read the version of the D2RLoader that runs it. The plugin context
has two fields for it:

- `loaderVersion` is the version text, for example `1.4.1` or `1.4.1-preview.4`.
  Use it for a log line or a message.
- `loaderVersionNumber` is one number that you can compare. It is
  `major * 65536 + minor * 256 + patch`, so D2RLoader 1.4.1 gives `0x010401`.
  `MakeLoaderVersionNumber(1, 4, 1)` builds the same number.

D2RLoader 1.4.1 is the first version that fills these fields. An older D2RLoader
gives `0` for the number and a null pointer for the text. Test for these values
before you use the fields. `GetLoaderVersionNumber(ctx)` and
`GetLoaderVersion(ctx)` read the fields, and they also accept a null context.

```cpp
const uint32_t loader = D2RL::GetLoaderVersionNumber(ctx);
if (loader == 0) {
	ctx->LogInfo("This D2RLoader is older than 1.4.1.");
} else if (loader < D2RL::MakeLoaderVersionNumber(1, 5, 0)) {
	ctx->LogInfo(D2RL::GetLoaderVersion(ctx));
}
```

The version does not tell you which services are present. Query each service and
check its size, as described above.

### SDK 0.5.0 additions

SDK 0.5.0 keeps plugin ABI 5 and the existing service ABI numbers. All additions
are new fields at the end of a service or of an event, new constants, or new
helper functions. A plugin built with SDK 0.4.0 keeps using the older part of
each service.

Network and commands:

- `NetworkService::wrapOutgoingClientCommand` and `unwrapOutgoingClientCommand`
  let a plugin see or stop a command on the client before the client sends it.
  See [Outgoing Client Command Wrappers](#outgoing-client-command-wrappers).
- Client command events have the player handle of the sender.
- `AdvancedStashItemCommand` is the layout of client command `0x63`, and
  `WarpXYCommand` is the layout of server command `0x15`.
- `ChatCommandService::postLocalLine` adds a line to the chat of the local
  player. See [In-game Chat Commands](#in-game-chat-commands).

Game rules, items, and events:

- `GameRuleService` has town levels and town rules: `registerTownLevel`,
  `registerTownRule`, and `unregisterTownRule`.
- `InventoryService::forEachGroundItem` lists the items on the ground, and
  `ItemService::pickUpGroundItem` picks one up.
- `SharedEventService` has listeners for the label of a ground item and for the
  edit of an item tooltip: `registerGroundItemLabelListener` and
  `registerItemTooltipEditListener`.
- Timed state events have the difficulty, the root owner of the source
  (`sourceRootOwner`), and `existingLevel`.
- A charm page can require an item in the main inventory
  (`requiredInventoryItemCode`).
- All plugins together can register 8 controller routes. A route has more
  placements, and a standalone route opens only the plugin panel.

Patches and diagnostics:

- `MutationService::stageRelay` writes a relative call or jump to a target
  outside the game image.
- `DiagnosticsService::enumerateTrackedModifications` lists the changes that
  D2RLoader tracks.
- `Diagnostics::CheckExpectedBytesOrCallThrough` accepts a call site that a
  call-through hook already changed.
- D2RLoader publishes four more of its game functions at the ordinals 2008 to
  2011: `GetActFromLevelId`, `PlaceOutdoorPresetGroup`,
  `GetNamespacedStringIdOrDefault`, and `GetNamespacedStringById`.

Other additions:

- `PluginContext::loaderVersion` and `loaderVersionNumber` give the version of
  the running D2RLoader. See [D2RLoader version](#d2rloader-version).
- A dropdown example (`examples/dropdown`).
- A doc comment for each service function, with the side, the thread, the time,
  and the SDK release of the function.

Check the full service size before you use a new field. For example,
`HasNetworkServiceField` tells you if the running D2RLoader has
`wrapOutgoingClientCommand`.

### SDK 0.4.0 additions

SDK 0.4.0 raises the plugin ABI to 5. D2RLoader still accepts plugins of ABI 2,
3, and 4.

- Plugin ABI 5 adds the aura callback of an encounter provider and the prime
  evil threat. See [Boss and Herald modifiers](#boss-and-herald-modifiers).
- `CombatService` reports damage, item effects, procs, reflected damage, skill
  cost, crushing blows, and timed states. See [Combat Rules](#combat-rules).
- `StatService` has stat rules and can read, set, and refresh a stat of a unit.
  See [Stat Rules](#stat-rules).
- `ChatCommandService` adds chat commands of a plugin.
  See [In-game Chat Commands](#in-game-chat-commands).
- `NetworkService` has observers and wrappers for client commands and for
  server commands. The largest plugin message is 4 KiB.
- `LifecycleService` reports a new character. The gameplay event `TownChanged`
  reports the entry to a town and the exit from it.
- `ItemCreateFlag::StartItem` marks a created item as a character start item.
- `WidgetService` reads and sets the text, the state, and the value of existing
  widgets, gives the screen rectangle of a widget, and has `releaseHandle`.
- `InputService` has key listeners and the Shift, Control, and Alt keys.
- `ItemService` gives the details and the tooltip text of an item.
- Extended saves allow up to 247 custom player pages.
  See [Inventory and Custom Player Pages](#inventory-and-custom-player-pages).
- `HttpService` has the result `BudgetExhausted`.

### SDK 0.3.0 additions

SDK 0.3.0 adds three features without changing the plugin ABI or the existing
service ABI numbers:

- `TableId::TreasureClasses` exposes D2R's compiled runtime form of
  TreasureClassEx.
- `LifecycleService` can report monster deaths with copied monster and direct
  killer identities.
- `WidgetService::getInputText` copies the current UTF-8 text from an input box.

These are appended service fields. Check the full service size before using
them. A plugin built with SDK 0.2.0 keeps using the older part of each service.

### SDK 0.2.0 source-name changes

Update these names when rebuilding a plugin with SDK 0.2.0:

| Previous name | Current name |
|---|---|
| `D2RL_PLUGIN_API_VERSION` | `D2RL_PLUGIN_ABI_VERSION` |
| `D2RL_PLUGIN_MIN_API_VERSION` | `D2RL_PLUGIN_MIN_ABI_VERSION` |
| `D2RL_PLUGIN_ROLES_API_VERSION` | `D2RL_PLUGIN_ROLES_ABI_VERSION` |
| `D2RL_PLUGIN_HTTP_API_VERSION` | `D2RL_PLUGIN_HTTP_ABI_VERSION` |
| `PluginInfo::apiVersion` and `PluginContext::apiVersion` | `PluginInfo::abiVersion` and `PluginContext::abiVersion` |
| `PluginInfoApiVersionSize` | `PluginInfoAbiVersionSize` |
| `NormalizePluginFlagsForApiVersion` | `NormalizePluginFlagsForAbiVersion` |
| Service types such as `InventoryServiceV1` | `InventoryService` |
| Service version constants such as `InventoryServiceV1Version` | `InventoryService::AbiVersion` |
| Size constants such as `InventoryServiceV1RequiredSize` | `InventoryServiceRequiredSize` |
| Field helpers such as `HasInventoryServiceV1Field` | `HasInventoryServiceField` |

All service types, size constants, and field helpers follow the same naming
change. Service queries now take only the typed output pointer:
`ctx->QueryService(&inventory)`. The free function is
`D2RL::QueryService(ctx, &inventory)`.

Update your C++ files and the `.rc` file that holds the plugin's manifest.
The old names have been removed, so these edits are needed before rebuilding.
Existing compiled DLLs still use the same data layout, manifest bytes, and
entry-point names. The plugin ABI stays at **4**.
These source-name changes did not change service ABI numbers.
`LocalizationService::AbiVersion` is 2 in SDK 0.2.0 and 0.3.0. Check each
service's version in its header.

## Services

Services are the normal way to use D2RLoader features. Query only the services
you need. Check a service table's size before using newer fields.

Some game and UI work must happen at the right time. `ThreadService` can queue
a callback, which is a function D2RLoader runs for you. See
[Running Work at the Right Time](#running-work-at-the-right-time).

Query a service through the plugin context:

```cpp
const D2RL::InventoryService* inventory = nullptr;
if (ctx->QueryService(&inventory) == D2RL::ServiceQueryResult::Success
	&& D2RL::HasInventoryServiceField(inventory, D2RL::InventoryServiceRequiredSize)) {
	// Use inventory here. D2RLoader still owns it.
}
```

The pointer type selects the service. Each service type defines its `Id` and
`AbiVersion`, so the query passes those values automatically. For example,
`InventoryService::AbiVersion` identifies the Inventory interface in these
headers. Each service has its own independent ABI number.

The query returns `UnsupportedVersion` if the loader knows the service but
does not support the requested ABI. A successful query still needs the field
checks shown above. The raw overload accepts an explicit ID, ABI number, and
`const void**` output for code that needs to request a service without a C++ type.

D2RLoader owns service tables. Do not change or free them. Pass your
`PluginContext` to calls that need an owner. You can still query services while
the plugin unloads so you can remove registrations, but you cannot add new live
state after unloading begins.

### In-game Chat Commands

On D2RLoader 1.4.0, a client plugin can query `ChatCommandService` to add a
command to the game's chat input. Register `"mymod"` without the slash.
`/mymod status` and `/MYMOD status` both call the plugin with `"status"`.
The callback can call `reply` to display text only in the typing player's chat.
Use `MaxNameBytes` and `MaxReplyBytes` from `D2RL::ChatCommands` for the limits.

From D2RLoader 1.4.1, `MaxReplyBytes` is 256, because the game shows at most
256 bytes of such a line. It was 512 before. A longer text returns
`InvalidArgument`, and no line is shown.

The native chat list suggests plugin commands as you type. Press Tab to accept
the selected suggestion, or the only suggestion if it is a plugin command.
Native commands keep priority. Plugin commands do not appear in `/help`.
The service is unavailable in headless processes.

D2RLoader removes registrations when the plugin unloads or fails to load.
Use `unregisterCommand` to stop a command earlier. The loader allows an
invocation already in progress to finish. Keep its user data alive until it
returns.

From D2RLoader 1.4.1, `postLocalLine` shows one line in the local player's chat
without a chat command. Use it for a message from a timer, a network message, or
a UI task. Only the local player sees the line, and D2RLoader sends no packet.

- Call it on the UI thread. On another thread it returns `Busy`. Queue a UI task
  with `ThreadService` and call it there.
- The local player must be in a game. Else it returns `Unavailable`.
- D2RLoader does not keep a line for later. When the result is not `Success`,
  the line is not shown.
- The text has the same limit as a reply: `MaxReplyBytes` bytes of UTF-8.

D2RLoader 1.4.0 does not have this function, so check the table first:

```cpp
if (D2RL::HasChatCommandServiceField(chat, D2RL::ChatCommandServicePostLocalLineFieldEnd)) {
	chat->postLocalLine(ctx, "The trade is complete.");
}
```

See the [chat command sample](examples/chat-command/chat_command_sample_plugin.cpp).

### Combat Rules

On D2RLoader 1.4.0, a plugin can query `CombatService` to change combat rules.
The listeners run where the game logic runs: in a single-player game, in the
host of a multiplayer game, and in the headless server. A multiplayer client
that does not host the game does not run them.

- A Crushing Blow listener receives each Crushing Blow proc. This covers the
  Crushing Blow item stat, Mirrored Blades, and native callers of the shared
  Crushing Blow function. The event has the attacker, the target, the final
  divisor, the target's life, its physical resistance, and the life that the
  retail rule removes (`nativeDamage`). Set `damage` to the life to remove.
  Life uses the game's 8.8 fixed-point format, so 256 is one hit point. Zero
  cancels the proc. D2RLoader writes the life, marks a kill, and shows the
  proc overlay.
- A timed state listener receives each timed state, for example Open Wounds
  (state 62), Slow from items (state 24), curses, and skill states. Set
  `stateId` in the listener to one state, or to `AnyState`. The listener runs
  after the curse resistance checks. It can change `value` and `duration`
  (in frames, 25 frames are one second) and select an `action`:
  - `Native` keeps the retail rule. The same skill and level refresh the
    duration and keep the state, a lower level is rejected, and anything else
    replaces the state. A refresh also writes a changed `value`.
  - `Reject` does not apply the state.
  - `UpdateExisting` writes `value` and `duration` into the existing state.
    A zero `duration` keeps the existing expiry. `existingValue` and
    `existingFramesLeft` describe that state.
  - `ReplaceExisting` removes the existing state and creates a new one.

  The listener also receives the fire and poison damage over time of each
  attack, skill, and item, with `origin` set to `Burn` (state 115) or `Poison`
  (state 2). Then `value` is the damage per frame as a positive number in the
  8.8 life format, and `existingValue` is the damage of the existing burn or
  poison. With `Native`, the game refreshes the existing state only when the
  new damage is at least the existing damage. `UpdateExisting` also writes a
  lower damage. A `value` or `duration` of zero or less applies nothing.
  Poison sends its skill id and level, and burn sends 0. When poison stacks
  (the `canstack` column of `States.txt`), the existing state is the poison of
  the same source.

  From D2RLoader 1.4.1, the event also has these fields. Check
  `HasTimedStateEventField(event, TimedStateEventRootOwnerFieldEnd)` before
  you use them:
  - `difficulty`: 0 Normal, 1 Nightmare, 2 Hell.
  - `existingLevel`: the level of the existing state, or 0 without one.
  - `sourceRootOwner` and `sourceRootOwnerUnit`: the unit at the top of the
    source's owner chain. A missile goes to the unit that fired it, and a
    summon, a minion, or a hireling goes to its owner. For example, the
    missile of a Necromancer's skeleton mage gives the Necromancer. A source
    without an owner is its own root owner.

  A listener can also change `level`, and the state keeps it. A plugin can
  store a count there, for example the number of stacked hits. With `Native`,
  the game compares the new level with `existingLevel`: the same level
  refreshes, a lower level is rejected, and a higher level replaces the state.
  So a plugin that stores a count usually selects `UpdateExisting`. Burn and
  poison ignore a changed level, because the game finds a poison stack by its
  level. An older D2RLoader ignores a changed level too.

  ```cpp
  // Open Wounds from a player or a player's summon stacks up to three hits.
  static void __cdecl StackOpenWounds(const D2RL::PluginContext*, D2RL::Combat::TimedStateEvent* event, void*) noexcept {
      if (!D2RL::Combat::HasTimedStateEventField(event, D2RL::Combat::TimedStateEventRootOwnerFieldEnd)) return;
      if (event->sourceRootOwner.type != D2RL::Lifecycle::UnitType::Player) return;
      if (event->hasExisting == 0) {
          event->level = 1;
          return;
      }

      if (event->existingLevel < 3) {
          event->value = event->existingValue + event->value;
          event->level = event->existingLevel + 1;
      } else {
          event->value = event->existingValue;
          event->level = event->existingLevel;
      }
      event->action = D2RL::Combat::StateAction::UpdateExisting;
  }
  ```
- An item effect listener runs before an effect handler of the game runs.
  Item stats select these handlers in the `itemeventfunc1` and
  `itemeventfunc2` columns of `ItemStatCost.txt`, and skills use the same
  handlers. Set `handler` in the listener to one handler (1 to 40), or to
  `AnyHandler`. For an item stat, `argument` is the stat key: the stat id in
  bits 32 to 47 and the layer in the low 32 bits. Select `Skip` to stop the
  handler. Mirrored Blades replaces handler 16 (Crushing Blow) with its own
  rule, and that rule also sends the event with handler 16.
- A proc cast listener receives each item skill proc: handler 20 (on hit or
  attack), 21 (when struck), and 30 (on death). It gets two calls for one
  proc. The first call comes after a successful roll, before the cast, with
  `result` set to `Pending`. Select `Cancel` to stop the cast. The second call
  comes after the cast, with `Cast`, `Failed`, or `Cancelled`, and D2RLoader
  ignores changes in it. Every listener gets the second call. `caster` is the
  unit that casts: the owner of the item stat, or the target for a skill with
  `ItemTgtDo`. `gameFrame` is the current game frame. `Cast` means that the
  skill setup and its start handlers ran. A skill that starts and then has no
  effect still counts as `Cast`.
- A reflected damage listener receives the damage that an item stat returns
  to the attacker: handler 6 (physical), 10 (lightning), 11 (fire), and 12
  (cold). It can set `damage` (8.8 fixed point, so 256 is one point of life),
  `duration` (the cold length in frames, used only for handler 12), and
  `resultFlags`, the damage result flags that the game applies the damage
  with. When `damage` is zero or less after the listeners, the game applies no
  damage. The retail flags are `NativeReflectedResultFlags` (0x4021). A flags
  value above 0xFFFF is invalid.
- A skill cost listener receives the cost of each skill that a player casts,
  in two phases: `Check` (before the skill starts) and `Payment`. It can set
  `cost` (8.8 fixed point, so 256 is one point) and `resourceStat` (6 for
  life, 8 for mana). Use the same rule in both phases, so that the check and
  the payment agree. In the `Payment` phase, `Handled` tells D2RLoader that
  the plugin pays the cost itself. A life cost needs more life than the cost,
  except with Blood Mana, where the retail Blood Mana rule pays it. Charged
  item skills send no event. The client checks the cost for its skill display
  with its own code, so a plugin that moves a cost from mana to life must also
  handle that display.
- A damage listener receives each damage type of a hit (physical, fire,
  lightning, cold, magic, and poison) after the game applied resistance and
  absorb, and before the game adds the types into the total damage of the
  hit. A type sends an event only when it has damage above zero before
  resistance, so a listener also sees a hit on an immune target. `baseDamage`
  is the amount before resistance. Set `damage` (8.8 fixed point) to the
  amount that the game uses for this type. A negative value counts as zero.
  For a missile hit, `attacker` is the missile.

Listeners run on the game thread, highest `priority` first, then in
registration order. Each listener sees the changes of the listeners before
it. A listener that sets nonzero Crushing Blow damage to zero, or selects
`Reject`, `Skip`, `Cancel`, or `Handled`, stops the chain. If a listener
faults, D2RLoader ignores its changes and logs the fault. The `game` and unit
pointers in an event are valid only during the callback. D2RLoader removes
the listeners when the plugin unloads.

This listener limits Crushing Blow on players to 50 life:

```cpp
static void __cdecl Limit(const D2RL::PluginContext*, D2RL::Combat::CrushingBlowEvent* event, void*) noexcept {
	if (event->target.type == D2RL::Lifecycle::UnitType::Player && event->damage > 50 * 256) event->damage = 50 * 256;
}
```

The [combat sample](examples/combat/combat_sample_plugin.cpp) also gives item
skill procs a cooldown of one second for each caster and skill. The cooldown
starts only when the cast happened.

### Stat Rules

On D2RLoader 1.4.0, a plugin can query `StatService` to change the effective
value of a stat. The effective value is the value that the game uses: the base
value of the unit, plus items, states, skills, and the calculations of
`ItemStatCost.txt`. A rule does not change the base value, and the saved
character does not change.

A rule belongs to one stat id (a row of `ItemStatCost.txt`). When the game
calculates that stat for a player or a monster, it calls the rule with the
result of its own calculation in `nativeValue`. Set `value` to the effective
value that the unit gets. The game stores the result, so each later read of
the stat returns it with no callback. A rule never runs for the stats of an
item, because the game adds the stats of an item to the unit that has it.

- `unitMask` selects `RulePlayers`, `RuleMonsters`, or both. Zero selects
  both.
- `dependencies` lists up to 8 other stats that the rule reads. When one of
  them changes on the unit, D2RLoader calculates the ruled stat again. A rule
  can read a stat with `readUnitStat`. With `Base` or `Effective`, it returns
  the stored value and never starts a calculation. With `Native`, it returns the
  game's own result without the plugin rules of that stat, the same value as
  `nativeValue` in a rule. It calculates that value at each call and changes
  nothing.
- For a condition that is not a stat, for example a state or an area, call
  `refreshUnitStat` on the game thread that owns the unit. It calculates every
  layer of the stat again. Do not call it from a rule.
- `layer` is the stat layer, for example the skill id of a skill stat, and 0
  for most stats. A rule runs for each layer that the game calculates.

Rules run highest `priority` first, then in registration order. Each rule sees
the `value` of the rule before it. If a rule faults, D2RLoader ignores its
change and logs the fault. `ownerUnit` is valid only during the callback. Do
not change stats or start game actions from a rule.

Rules run in each process that calculates the stat. This includes a
multiplayer client, which calculates the stats of its units for its own
display. `StatRuleClientUnit` in `flags` marks such a client copy. Each side of
a multiplayer game must run the plugin, or the client shows other values than
the host uses.

D2RLoader removes the rules when the plugin unloads. A stat gets its normal
value at its next calculation, for example when an item or a state changes.

This rule locks the maximum life (stat 7) of each player at 1. Life uses the
game's 8.8 fixed-point format, so 256 is one hit point:

```cpp
static void __cdecl LockMaxLife(const D2RL::PluginContext*, D2RL::Stats::StatRuleEvent* event, void*) noexcept {
	event->value = 256;
}

const D2RL::Stats::StatRule rule {
	.structSize = D2RL::Stats::StatRuleSize,
	.statId     = 7,
	.unitMask   = D2RL::Stats::RulePlayers,
	.callback   = LockMaxLife,
};
D2RL::Stats::RuleHandle handle = D2RL::Stats::InvalidHandle;
stats->registerStatRule(context, &rule, &handle);
```

The game limits the current life to the new maximum. The
[stats sample](examples/stats/stats_sample_plugin.cpp) has the full plugin.

`setUnitStat` sets the base value of one stat layer, as the game does when it
changes a stat itself. The effective value and the stats that depend on it
change, rules run, and the game sends the change to the players. Call it only
on the game thread and only for a unit of the game server. Another thread or a
rule gets `Unavailable`, a client copy of a unit gets `Unsupported`, and the
unit does not change. A stat that the game saves with the character, for
example strength (stat 0), is saved with the new value:

```cpp
stats->setUnitStat(context, player, 0, 0, 50);
```

### Communication Between Plugins

`PluginCommunicationService` lets one plugin offer a small function table to
another plugin. A function table is a struct containing function pointers. This
avoids direct DLL imports and `GetProcAddress`. D2RLoader checks the provider,
version, and table size before returning the table.

A service is identified by its provider plugin ID and a short service name.
Names use lowercase letters, numbers, `.`, `_`, or `-`. They cannot start or end
with a separator. Each name may contain up to 127 bytes.

This provider publishes a price lookup table:

```cpp
struct PriceService {
	using GetPriceFn = int32_t(__cdecl*)(const char* itemCode) noexcept;

	uint32_t   serviceSize;
	uint32_t   serviceVersion;
	GetPriceFn getPrice;
};

static auto __cdecl GetPrice(const char* itemCode) noexcept -> int32_t {
	// A real plugin can look up itemCode in its own data.
	return itemCode != nullptr ? 100 : 0;
}

static const PriceService prices {
	.serviceSize    = sizeof(PriceService),
	.serviceVersion = 1,
	.getPrice       = GetPrice,
};

static bool PublishPrices(const D2RL::PluginContext* context) noexcept {
	const D2RL::PluginCommunicationService* communication = nullptr;
	if (context->QueryService(&communication) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasPluginCommunicationServiceField(communication, D2RL::PluginCommunicationServiceRequiredSize)) {
		return false;
	}

	const D2RL::PluginCommunication::PublishServiceRequest request {
		.structSize     = D2RL::PluginCommunication::PublishServiceRequestSize,
		.name           = "price-api",
		.serviceVersion = 1,
		.tableSize      = sizeof(prices),
		.table          = &prices,
	};
	return communication->publishService(context, &request)
		== D2RL::PluginCommunication::Result::Success;
}
```

If that provider's plugin ID is `example.prices`, a consumer can acquire it:

```cpp
static D2RL::PluginCommunication::ServiceLease<PriceService> priceLease;

static bool FindPrices(const D2RL::PluginContext* context) noexcept {
	const D2RL::PluginCommunicationService* communication = nullptr;
	if (context->QueryService(&communication) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasPluginCommunicationServiceField(communication, D2RL::PluginCommunicationServiceRequiredSize)) {
		return false;
	}

	return D2RL::PluginCommunication::Acquire(
		context,
		communication,
		"example.prices",
		"price-api",
		1,
		sizeof(PriceService),
		&priceLease) == D2RL::PluginCommunication::Result::Success;
}
```

Keep the lease while using the table. Its destructor releases the handle. The
loader also releases forgotten handles when the consumer unloads. A newer
service version must keep the older fields and add new fields at the end. Use a
new service name when compatibility cannot be kept. Calls through the table run
on the consumer's calling thread. The provider must document which threads its
functions support.

Held handles also define unload order. Consumers unload before their providers.
The loader rejects an acquisition that would create a circular dependency. For
example, if plugin B holds a service from plugin A, plugin A cannot also acquire
a service from plugin B until B releases its first handle.

The same API supports named events. A plugin may subscribe before the publisher
loads. `publishEvent` copies up to 1 MiB of data, then runs matching callbacks in
subscription order on the publishing thread. The event pointers are valid only
until the callback returns. Keep callbacks short. Use `ThreadService` if the
work must run on the UI or game thread. If a callback fails, D2RLoader stops
that subscriber's callbacks and continues with other plugins. Event versions
follow the same compatibility rule as service versions.

### Display-only Overlays

`OverlayService` draws simple information after the normal game UI. The loader
decides when drawing runs and owns the drawing state. A plugin receives a
canvas handle instead of low-level ImGui, DirectX, or graphics device pointers.

Register a frame callback while the plugin loads. Drawing calls are valid only
inside that callback and on the same thread. Coordinates start at the top-left
corner of the screen. Colors use values from `0.0` to `1.0` for red, green,
blue, and alpha.

```cpp
static const D2RL::OverlayService* overlay = nullptr;

static void __cdecl DrawOverlay(
	const D2RL::PluginContext* context,
	const D2RL::Overlay::Frame* frame,
	void*) noexcept {
	const D2RL::Overlay::LineRequest line {
		.structSize = D2RL::Overlay::LineRequestSize,
		.canvas     = frame->canvas,
		.start      = { 20.0F, 20.0F },
		.end        = { 220.0F, 20.0F },
		.color      = { 1.0F, 0.8F, 0.2F, 1.0F },
		.thickness  = 2.0F,
	};
	(void)overlay->drawLine(context, &line);
}

static bool RegisterOverlay(const D2RL::PluginContext* context) noexcept {
	if (context->QueryService(&overlay) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasOverlayServiceField(overlay, D2RL::OverlayServiceRequiredSize)) {
		return false;
	}

	const D2RL::Overlay::CallbackRegistration registration {
		.structSize = D2RL::Overlay::CallbackRegistrationSize,
		.phase      = D2RL::Overlay::Phase::AfterGameUi,
		.priority   = 0,
		.callback   = DrawOverlay,
	};
	D2RL::Overlay::CallbackHandle handle = D2RL::Overlay::InvalidCallbackHandle;
	return overlay->registerFrameCallback(context, &registration, &handle)
		== D2RL::Overlay::Result::Success;
}
```

Higher priority callbacks run first. Equal priorities use registration order.
The loader removes callbacks when their plugin unloads and restores clip state
after every callback. This also happens when a callback fails. The V1 service
cannot capture mouse, keyboard, or controller input. It also does not support
images, custom shaders, or plugin-owned graphics resources. The loader handles
graphics device changes itself.

### Lifecycle

`LifecycleService` sends one `DataTablesLoadedEvent` after every completed
table load, including later reloads. Register listeners while the plugin loads.
D2RLoader runs them during a game update, in registration order, after stock
tables, plugin tables, and its own processing are ready. Keep callbacks short.

The revision starts at 1 and changes after each load. The event pointer is valid
only until the listener returns. D2RLoader removes listeners when the plugin
unloads. A listener may unregister itself to stop future calls. If another call
unregisters a listener while it is running, that call waits for it to finish.
The plugin should still check the state of each custom table it owns.

The same service reports game join and leave, local-player readiness, act and
area changes, town entry and exit, character-level changes, quest completion,
and resurrection. UI
callbacks run in registration order. Immediately after `LocalPlayerReady`, the
initial `ActChanged` and `LevelChanged` use `-1` as the previous value.
`TownChanged` comes after the `LevelChanged` event that caused it. Its current
value is `1` in an act town and `0` outside, and the first one after
`LocalPlayerReady` uses `-1` as the previous value. A move between two levels
outside town sends no `TownChanged`. A quest
event is emitted only when its `PrimaryGoalDone` flag changes from false to true;
existing completions are baselined when the player becomes ready. Its difficulty
and zero-based quest-state row are in the event. Register one listener for each
event you need while the plugin loads. A new game session makes player and item
handles from the old game invalid.

Monster-death listeners are separate because they run on the authoritative
server thread, not the UI thread. The event is sent after D2R handles the normal
drop. It contains copied game, level, monster, and direct-killer identities.
The killer may be a player, monster, missile, or another unit type. A missing
killer uses `UnitType::Invalid` and `InvalidUnitId`. The callback is for
observation only. Keep it short and queue later work when needed.

Character-created listeners also run on the authoritative game thread. D2R
sends the event once when it sets up a new character, after it gives the
charstats.txt start items and before the first save. A loaded character does
not send it. During the callback, `ItemService` calls with the event's `player`
handle work, so a plugin can give more start items. For example, CharmInv
creates its `charminvstart` items there. The client gets these items when the
character joins, together with the charstats.txt start items, not at the call.
The character has no room yet, so a create on the ground returns `Unavailable`.
These functions are optional. Check
`HasLifecycleServiceField(service, LifecycleServiceCharacterCreatedFieldEnd)`
before you use them.

### Resources and Companion MPQs

Use `ResourceService` to give D2RCore a file from memory. Pass the full virtual
path and the file bytes. D2RCore copies both, so the plugin may release its input
buffers as soon as the call returns.

Resource paths use forward slashes, begin with `data/`, and include the owning
plugin id. For example:

```text
data/global/excel/base/d2rloader/charm-inv/charminv.txt
```

The `d2rloader/<plugin-id>/` part keeps each plugin's files separate. A
successful registration returns a handle. Use it to check the resource state or
unregister it. D2RCore removes any remaining resources when the plugin unloads.

Resources are chosen in this order, with the first matching path winning:

```text
active mod -> mod-scoped plugin -> global plugin -> D2RLoader -> CASC/base game
```

A mod can replace a plugin default by using the same virtual path in its own MPQ
or MPQ folder. It does not need to edit the plugin package. If that copy is
invalid, unreadable, or too large, loading fails. D2RCore does not try the next
copy.

D2RCore looks beside each plugin DLL for `d2rl-<plugin-id>.mpq`. The DLL should
use the matching name `d2rl-<plugin-id>.dll`. During development, the companion
may be a folder. Use a packed MPQ for release. A plugin can see only files under
its own `d2rloader/<plugin-id>/` path, plus its panel layouts under
`data/global/ui/layouts/<plugin-id>/`. A mod-scoped plugin fully replaces a
global plugin with the same id, so its companion must contain all of its default
files. Put smaller mod overrides in the active mod's own MPQ.

A plugin may replace individual game strings through its own file:

```text
data/local/lng/strings/d2rloader/<plugin-id>/strings.json
```

Each plugin owns a string namespace matching its `PluginInfo.id`, for example
`d2rl-sample`. The `d2rl-` prefix is recommended and is not added automatically.
A local `Key` defines
new text in that namespace. To replace existing text, use its full key, such as
`d2r:strCancel` or `d2rloader:D2RLoaderSettingsGeneral`. Supply only the languages
you want to change. Custom `id` fields are ignored and can be omitted.

Any mod can override plugin text from its string JSON files by
using `<plugin-id>:Key`. It does not need to copy the plugin's file.
Mods choose a namespace for their own strings with top-level `"namespace": "sanctuary"` in
`d2rloader/metadata.json`. Explicit references and overrides work without this field.
Without `namespace`, unqualified mod strings keep native loading and IDs. Excel string references
without a namespace always use `d2r:`; custom references need `namespace:Key`.
Mod overrides win over plugin overrides. Conflicting plugin overrides are errors.
Packed MPQs need a listfile to discover arbitrary string filenames. Native mod
filenames already opened by the game also support overrides without a listfile.

Plugin layout text must use explicit references, such as
`@charm-inv:CharmInvPanelTitle` or `@d2r:strClose`. This keeps text working when
a mod copies the layout. An unqualified plugin layout reference reports an error
in the log and notification center, and that layout is not loaded.
See [Namespaced strings](LOCALIZATION.md) for complete examples.

When packaging with `D2RLCompiler build-plugin`, put the plugin id in
`data/d2rloader/compiler/table-schemas.json` inside the companion folder. The id
must match `PluginInfo.id`. A plugin with strings but no custom tables can use:

```json
{
	"format": 1,
	"plugin": "sp-trading",
	"tables": []
}
```

To package a release, leave the game and run this from the main menu:

```text
d2rl plugin pack <plugin-id-or-file-name>
```

The argument may be the plugin id (`charm-inv`) or its DLL name
(`d2rl-charm-inv` or `d2rl-charm-inv.dll`). The active plugin must use a folder
as its companion. D2RLoader compiles its custom TXT tables, packs the files, and
copies the loaded DLL. It writes the finished pair to
`d2rloader/packages/<plugin-id>/` as `d2rl-<plugin-id>.dll` and
`d2rl-<plugin-id>.mpq`. It does not change the development folder. Packages keep
both TXT and BIN files. The TXT is needed to validate the BIN and is also the
file an active mod can replace.

### Custom Tables

Use `CustomTableService` for plugin-owned Excel tables. The plugin does not
need Fog or game pointers. Give the service a short table name, one or both
banks, the row size, and the column list. V1 supports `Ascii`, `Byte`, `Word`,
and `Dword`.

Custom TXT files use a strict tab-separated format. The first row is the header
and must contain every registered column once. Every data row needs the same
number of cells. The file must end with a line feed. Names and text use printable
ASCII. A number is either empty, which means zero, or an unsigned decimal value
that fits the column size. A file with only a header is a valid empty table.
For an empty table, `getTableInfo` reports zero rows and `copyRows` accepts a
null output with zero bytes. Blank rows or invalid cells reject the whole table
before D2R reads it.

D2RCore adds the plugin id to the name. For example, plugin `charm-inv` and
table `charminv` use these paths:

```text
RotW: data/global/excel/d2rloader/charm-inv/charminv.txt
Base: data/global/excel/base/d2rloader/charm-inv/charminv.txt
```

Register tables while the plugin loads. They begin in the `Staged` state.
D2RCore activates them after the plugin loads, then reads or compiles them after
D2R's normal tables. Each bank has its own state, row count, and revision. Call
`getTableInfo`, allocate a local buffer, then call `copyRows` with that revision.
If a reload happens between the two calls, `copyRows` returns `StaleRevision`
without copying part of the table.

D2RCore manages row memory, BIN checks, TXT compilation, caching, reloads, and
cleanup. The plugin receives only a handle and copied rows. A companion MPQ
normally contains the default TXT. An active mod can replace the TXT or BIN at
the same virtual path. `include/D2RLPlugin/custom_tables.h` lists the V1 limits
and required `structSize` fields.

### Inventory and Custom Player Pages

Use `InventoryService` to find existing items or register custom player pages.

Existing items use safe handles owned by the plugin. Get the local player from a
UI callback, then inspect the cursor, equipment, belt, inventory, cube, trade,
personal stash, custom page, or shared stash. Cursor and equipment lookups return
handles. Inventory searches give the callback a copied `Items::ItemInfo` for
each match. `ItemService::getItemInfo` can refresh one handle later. Normal
item calls never expose a native pointer. Each call checks the plugin, game
session, runtime unit id, and item seed again.

`ItemInfo` contains the item code, quality, state, sockets, and affix IDs. If
you need item-owned stat rolls or a completed runeword's row, check for the
optional `getItemDetails` field. Call it first with a null stat pointer and
zero capacity. The returned `statCount` tells you how much space to allocate.
Call it again with that space. The item can change between the two calls, so
handle `InvalidArgument` if the second call needs more space.

```cpp
if (D2RL::HasItemServiceField(items, D2RL::ItemServiceDetailsFieldEnd)) {
	D2RL::Items::ItemDetails details { .structSize = D2RL::Items::ItemDetailsSize };
	if (items->getItemDetails(context, item, &details, nullptr, 0) == D2RL::Items::Result::Success) {
		std::vector<D2RL::Items::ItemStatValue> stats(details.statCount);
		const auto result = items->getItemDetails(context, item, &details, stats.data(), static_cast<uint32_t>(stats.size()));
		if (result == D2RL::Items::Result::Success) {
			// Use details and stats from this call.
		}
	}
}
```

The stat entries are copies from magic stat lists attached to the item. They
are not a final effective stat total. Other sources, such as socketed items,
can add values elsewhere. Each entry keeps its stat ID, layer, value, and
native list flags. The service includes only lists with flag `0x40` set.
Repeated IDs remain separate.
For an inferior item, `lowQualityRecordId` selects a LowQualityItems row.
For a completed runeword, `runewordRecordId` selects the matching Runes recipe.
The service also checks its stored name ID. A value of `-1` means the row could
not be resolved.

For an inventory-style hover, use the optional `getItemTooltip` field. Call it
on the UI thread with a live item handle from the local player's storage.
First pass a null output buffer and zero capacity. `BufferTooSmall` returns
the required byte count, including the null byte. Then pass a large enough
buffer. The service returns the game's current item text without changing
the item. For example, a Trade card can use this text as its hover tooltip.

For a catalog item that does not exist in storage, use `getItemPreviewTooltip`.
It builds and destroys a temporary Chronicle display item. It does not change
inventory, gameplay items, or unique-drop availability. Call it on the UI thread
while a local player is available. It uses the same buffer contract as
`getItemTooltip`. Check `ItemServicePreviewTooltipFieldEnd` before use.

`ItemPreviewSpec` selects the base code, quality, affixes, sockets, and item state.
Named qualities need the active SetItems or UniqueItems row index. Other
qualities use `UINT32_MAX` for that field. Affix IDs are one-based within
MagicPrefix or MagicSuffix, not combined runtime IDs. For example, prefix `1`
selects the first MagicPrefix record. Zero means no affix.

Optional `ItemPreviewStat` entries replace the total item-owned modifier value
for one stat and layer. Values use native units. For example, stat `7` with
value `5120` means +20 life. Unlisted values are native examples, not guaranteed
purchase rolls. Inferior previews are unsupported. Crafted and superior previews
need explicit modifiers because the preview does not choose a crafting recipe
or a QualityItems row.

`forEachGroundItem` lists the items that lie on the ground near a player. It
searches the same rooms as a stock pickup click. Each `ItemInfo` has the
container `Ground`, and `x` and `y` give the ground position. Call it on the
game thread for the server items, or on the UI thread for the items that the
client sees. The field is optional, so check
`InventoryServiceGroundItemsFieldEnd` first. A listed item can still be too
far away for a pickup.

```cpp
static auto __cdecl OnGroundItem(const D2RL::PluginContext*, const D2RL::Items::ItemInfo* item, void* userData) noexcept
	-> D2RL::Inventory::IterationAction {
	static_cast<std::vector<D2RL::ItemHandle>*>(userData)->push_back(item->handle);
	return D2RL::Inventory::IterationAction::Continue;
}

std::vector<D2RL::ItemHandle> groundItems;
if (D2RL::HasInventoryServiceField(inventory, D2RL::InventoryServiceGroundItemsFieldEnd)) {
	inventory->forEachGroundItem(context, player, nullptr, OnGroundItem, &groundItems);
}
```

D2RLoader 1.3.1 supports one custom player page without saved plugin ownership.
The `logicalId` field already exists in 1.3.1 for registration and network routing.
D2RLoader 1.4.0 adds multiple pages and saved plugin ownership in extended saves.

Retail saves allow one custom player page. If another plugin registers a page,
registration returns `Conflict` and the loader shows an error notification.
Retail saves do not record which plugin owns that page. If a different plugin
takes its slot later, it can receive the old page's items.
Extended saves allow up to 247 custom player pages. The last page is 252 because
D2R stores the page number plus three in one byte for grid links. Each page
has its own handle and grid. Its width and height must be from 1 through 16
because D2S item coordinates use four bits. After D2R uses a grid, changing
its size returns `Busy`. Restart before testing another size.

Register each page with a different, stable `logicalId`. This example creates
two 10-by-4 grids during plugin load. Keep the returned handles until unload.

```cpp
#include <D2RLPlugin/context.h>
#include <D2RLPlugin/inventory.h>
#include <array>

auto RegisterPages(const D2RL::PluginContext* ctx,
	std::array<D2RL::Inventory::PageRegistrationHandle, 2>* pages) noexcept -> bool {
	if (ctx == nullptr || pages == nullptr) return false;
	*pages = {};

	const D2RL::InventoryService* service = nullptr;
	if (ctx->QueryService(&service) != D2RL::ServiceQueryResult::Success) return false;

	if (!D2RL::HasInventoryServiceField(service, D2RL::InventoryServiceConfigurePlayerPageFieldEnd)) return false;

	if (service->registerPlayerPage == nullptr || service->unregisterPlayerPage == nullptr || service->configurePlayerPage == nullptr) return false;

	constexpr std::array ids { "materials", "trophies" };
	for (std::size_t index = 0; index < ids.size(); ++index) {
		D2RL::Inventory::PlayerPageRegistration registration {
			.structSize = D2RL::Inventory::PlayerPageRegistrationSize,
			.logicalId  = ids[index],
		};
		auto result = service->registerPlayerPage(ctx, &registration, &(*pages)[index]);
		if (result == D2RL::Inventory::Result::Success) {
			D2RL::Inventory::PlayerPageConfiguration grid {
				.structSize = D2RL::Inventory::PlayerPageConfigurationSize,
				.width      = 10,
				.height     = 4,
			};
			result = service->configurePlayerPage(ctx, (*pages)[index], &grid);
		}
		if (result == D2RL::Inventory::Result::Success) continue;

		for (auto handle : *pages) {
			if (handle != D2RL::Inventory::InvalidHandle)
				(void)service->unregisterPlayerPage(ctx, handle);
		}
		*pages = {};
		return false;
	}
	return true;
}
```

In retail mode, the second registration returns `Conflict`. In extended mode,
both pages can register. Call `configurePlayerPageItemPolicy` for each handle
before items can enter either page. Unregister both handles when the plugin
unloads.

The loader uses the plugin ID and `logicalId` to identify a page in an extended
save. Keep both values stable between plugin releases. Installation scope is
not part of this identity. Moving the same plugin between global and mod folders
preserves its saved page ownership. Page numbers can change when plugins load
in a different order. If an offline character has items from a missing page
plugin, the loader first copies the original character save into the `Recovery`
folder under `D2RLoader Backups`.
The character then loads without those items and shows a warning. If the copy
fails, the load stops. Other item placement errors also stop the load.

D2RLoader 1.4.0 uses extended character version `0x44520006` and item version `6`.
Earlier extended saves (`0x44520005`, item version `5`) still load. They use
the new format after the next save. Older custom-page items do not identify
their plugin. If a character has these items, keep only its original custom
page active until you load and save it once. The loader stops the load and
shows an error if more than one custom page is active. Retail saves keep their
format.

`executeLocalPlayerMove` supports `CursorToPage` and `PageToCursor`. A put uses
`x` and `y` as the item's top-left cell. A take may use any occupied cell. The
loader handles item size, collisions, placement, rollback, and updates. Call it
from a game callback on the local game or host. TCP/IP clients use the panel
binding path, which sends the request to the host.

The page owner may set an item policy. The callback receives copied item type
codes, including the exact type and matching parent types. Use
`MakeItemTypeFourCC` and `ItemPolicyRequestMatchesType` to compare them. Only
`Allow` accepts a local move. Unknown results reject it. `RemoveOnly` is for
saved-item recovery.

Charm activation is separate from item admission. Choose `StockInventoryOnly`,
`PlayerPageOnly`, or `StockInventoryAndPlayerPage`. Configure it while the page
is staged during plugin load. Only one registered page can select a policy other
than `StockInventoryOnly`. After a committed move or save restore, D2RCore
reruns the normal inventory update so stats, skills, auras, states, and
requirements are refreshed. There is no pre-save veto yet, so use a disposable
character while testing a new page provider.

Starting with D2RLoader 1.4.1, a custom page can also require an item in each
player's main inventory grid. Pass `PlayerPageCharmPolicyConfigurationSize`
as `structSize` and use `D2RL::Items::MakeItemCode` from `<D2RLPlugin/item.h>`
to set `requiredInventoryItemCode` to the base item code. For example,
`D2RL::Items::MakeItemCode("pou")` names an item with the code `pou`. A
value of zero keeps the policy unconditional. Use this field with
`PlayerPageOnly` or `StockInventoryAndPlayerPage`.

The cursor, Cube, stash, and other custom pages do not count. When the last
matching item leaves the main grid, the custom-page charms stop granting their
bonuses. The player can still open the page and move its items. If activating
the page would give the player two active charms from the same carry-one
group, the custom page stays inactive until the conflict clears. The chosen
policy still controls whether charms in the main grid grant bonuses.

### Item Creation and Transactions

Use `ItemService` to work with items without a native hook. Queue changes with
`ThreadService::runOnGameThread`. Only a local game or TCP/IP host may change
game items. A TCP/IP client sends a plugin message to the host. The host uses
`getPeerPlayer` to find that client, then changes items through the returned
player handle.

`createItem` starts with an item code and quality. It can also set the item
level, a SetItems or UniqueItems row, up to three prefix and suffix ids,
quantity, durability, sockets, identified or ethereal state, fixed seeds, and
extra properties. It can place the item automatically or at an exact position
in the inventory, cube, personal stash, shared stash, custom page, cursor, or
ground. An unsupported destination returns `Unsupported` before the item
appears. Outputs created by `executeTransaction` use the same destinations.

Shared-stash writes are an optional feature. Check the capability before using
them:

```cpp
const bool canWriteSharedStash = D2RL::HasItemServiceCapability(
	items,
	D2RL::Items::ItemServiceCapability::SharedStashWrite);
```

Set `sharedStashPage` to the normal tab number, starting at zero. For example,
zero means the first normal shared-stash tab. The loader rejects remove-only
tabs and tabs that are not active. Keep both `ItemCreateSpec::structSize` and
`ItemDestination::structSize` set to their current `Size` constants when the
destination is a shared-stash tab.

Properties use the same format as cube recipes. `propertyId` is the numeric
`*Id` from `Properties.txt`, not an `ItemStatCost.txt` stat id. `parameter` uses
the meaning defined by that property row and is zero for many normal properties.
`minimum` and `maximum` set the roll range. Use
`MakeExactProperty(propertyId, value, parameter)` for one exact value. One
property may update several D2R stats. The `item-transaction` sample uses
Properties `*Id 0` for exactly `+25 Defense`.

`generationSeed` controls item generation. `itemSeed` is stored on the item.
Both must be zero in `Random` mode. `Deterministic` mode supplies both and checks
that D2R kept them. Prefix and suffix ids use D2R's one-based combined MagicAffix
ids, in MagicSuffix, MagicPrefix, then AutoMagic order. They are not row numbers
from one source file. For example, when MagicSuffix has 10 rows, MagicPrefix
table-local ID 1 has combined ID 11. Set and Unique rows are zero-based.
`RandomQualityRecord` lets D2R choose. D2R's
once-per-game rule for each Unique row stays enabled by default, including for
random selection. Set `ItemCreateFlag::AllowDuplicateUnique` only when the
plugin intentionally permits the same Unique row more than once. Set items do
not use that rule. `ItemCreateFlag::StartItem` marks the item as a character
start item, like the charstats.txt items of a new character.

`editItem` changes supported fields on the existing item. Its handle, runtime
id, socket contents, and other data stay the same. V1 can change quantity,
durability, identified state, item level, socket count, and turn ethereal on. It
cannot safely turn ethereal off. Stored and cursor items can be edited. Other
locations are rejected before any change.

`destroyItem` removes a whole item. `executeTransaction` handles exchanges. It
can consume whole items or part of a stack, create any number of outputs, and
apply everything as one operation. If validation, creation, placement, or space
checks fail, it removes new outputs and restores the inputs. Use
`RejectIfNotEmpty` to protect socketed inputs. Choose `DestroyContents` only when
the socket contents should be deleted too. A non-stackable item has a quantity
of one.

`executeExistingItemTransaction` changes items that must keep their handles and
native identity. Pass a tagged array of `Debit`, `Edit`, and `Move` operations.
A debit must leave a positive quantity; use `executeTransaction` when an input
should be consumed completely. Debits and edits accept stored or cursor items.
Atomic edits cover durability, identified state, and item level. Atomic moves
cover the normal inventory, Cube, personal stash, normal shared-stash tabs, and
the current custom page. Equipment, cursor, belt, trade, corpse, and ground
moves are not accepted. A batch may contain up to 4,096 operations.

Every operation is validated before mutation. Moved items are removed from a
temporary occupancy model first, so a single transaction can swap or chain
their locations, including moves between shared-stash tabs. If a native
placement or postcondition fails, D2RLoader restores every source and
destination. The handles, runtime ids, seeds, sockets, and unrelated item data
stay intact. `failureIndex` identifies the rejected operation.

```cpp
if (!D2RL::HasItemServiceCapability(
		items,
		D2RL::Items::ItemServiceCapability::SharedStashWrite)) {
	return;
}

D2RL::Items::ExistingItemOperation operations[2] {};
auto& toShared = operations[0];
toShared.structSize = D2RL::Items::ExistingItemOperationSize;
toShared.kind = D2RL::Items::ExistingItemOperationKind::Move;
toShared.item = inventoryItem;
toShared.move.destination.structSize = D2RL::Items::ItemDestinationSize;
toShared.move.destination.container = D2RL::Items::ItemContainer::SharedStash;
toShared.move.destination.placement = D2RL::Items::Placement::Automatic;
toShared.move.destination.sharedStashPage = 0; // First normal tab.

auto& fromShared = operations[1];
fromShared.structSize = D2RL::Items::ExistingItemOperationSize;
fromShared.kind = D2RL::Items::ExistingItemOperationKind::Move;
fromShared.item = sharedStashItem;
fromShared.move.destination.structSize = D2RL::Items::ItemDestinationSize;
fromShared.move.destination.container = D2RL::Items::ItemContainer::PersonalStash;
fromShared.move.destination.placement = D2RL::Items::Placement::Automatic;

const D2RL::Items::ExistingItemTransaction transaction {
	.structSize     = D2RL::Items::ExistingItemTransactionSize,
	.player         = player,
	.operationCount = 2,
	.operations     = operations,
};
D2RL::Items::ExistingItemTransactionResult result {
	.structSize = D2RL::Items::ExistingItemTransactionResultSize,
};
items->executeExistingItemTransaction(context, &transaction, &result);
```

`splitStack` moves part of one stored stack to the empty cursor as one atomic
operation. The source keeps the same handle and saved identity. The new cursor
stack receives its own saved identity. The requested quantity must be at least
one and must leave at least one item in the source stack. Equipment, belt,
cursor, ground, and detached items are rejected.

This function was appended to the V1 service table. Check its field size before
calling it so the plugin can still load with an older D2RLoader build.

```cpp
if (D2RL::HasItemServiceField(items, D2RL::ItemServiceSplitStackFieldEnd)) {
	const D2RL::Items::SplitStackRequest request {
		.structSize = D2RL::Items::SplitStackRequestSize,
		.player     = player,
		.sourceItem = stack,
		.quantity   = 5,
	};
	D2RL::Items::SplitStackResult result {
		.structSize = D2RL::Items::SplitStackResultSize,
	};
	const auto split = items->splitStack(context, &request, &result);
}
```

`pickUpGroundItem` picks up one ground item for a player, as a click on the
item does. The game moves the item and sends the same item packets as for a
click. Call it on the game thread of a local game or a TCP/IP host. A remote
client gets `NotAuthoritative`, and other threads get `Busy`.

- `placement` `Automatic` uses the stock rules: a scroll goes into a matching
  tome, a potion into the belt, and other items into the first free inventory
  cell. `Cursor` puts the item on the cursor.
- `maxDistance` is the reach in subtiles. Zero uses the stock reach of 4. The
  maximum is 50. The line to the item must also be free.
- `NotFound`: the item is not on the ground near the player, or it is out of
  reach or behind a wall. `Conflict`: the player holds a cursor item, or the
  item has no room. In both cases the item stays where it is.

The item keeps its unit id, so the result usually gives the same handle back,
with its new container. Check `ItemServiceGroundPickupFieldEnd` first.

```cpp
if (D2RL::HasItemServiceField(items, D2RL::ItemServiceGroundPickupFieldEnd)) {
	const D2RL::Items::GroundPickupRequest request {
		.structSize = D2RL::Items::GroundPickupRequestSize,
		.player     = player,
		.item       = groundItem,
		.placement  = D2RL::Items::GroundPickupPlacement::Automatic,
	};
	D2RL::Items::GroundPickupResult result {
		.structSize = D2RL::Items::GroundPickupResultSize,
	};
	if (items->pickUpGroundItem(context, &request, &result) == D2RL::Items::Result::Success) {
		// result.container is Belt, Inventory, or Cursor.
	}
}
```

`augmentItemAffix` adds one eligible prefix or suffix to an existing Magic or
Rare item. The item keeps its handle, saved identity, and random seeds. The
target and an optional payment item must be in an inventory, Cube, personal
stash, current custom page, or on the cursor. Shared-stash items are not
supported. The payment can be part of a stack or the whole item.

This function is also optional. Check its field and capability before calling
it:

```cpp
const bool canAddAffix = D2RL::HasItemServiceField(
	items,
	D2RL::ItemServiceAffixAugmentFieldEnd)
	&& D2RL::HasItemServiceCapability(
		items,
		D2RL::Items::ItemServiceCapability::AffixAugment);
if (!canAddAffix) {
	return;
}

const D2RL::Items::AffixAugmentRequest request {
	.structSize      = D2RL::Items::AffixAugmentRequestSize,
	.player          = player,
	.item            = targetItem,
	.paymentItem     = currencyItem,
	.paymentQuantity = 1,
	.selection       = D2RL::Items::AffixSelection::RandomEligible,
	.kind            = D2RL::Items::AffixKind::Either,
};
D2RL::Items::AffixAugmentResult result {
	.structSize = D2RL::Items::AffixAugmentResultSize,
};
const auto status = items->augmentItemAffix(context, &request, &result);
if (status == D2RL::Items::Result::Success) {
	// result.appliedKind, result.appliedAffixId, and result.appliedSlot describe it.
}
```

`RandomEligible` requires `affixId` to be zero. It can choose either side, or
you can request only a prefix or suffix. `ExplicitId` requires that exact side
and a nonzero combined affix ID. Combined IDs use the same numbering as
`ItemInfo`: MagicSuffix rows first, then MagicPrefix rows.
For a completed runeword, `ItemInfo::prefixIds[0]` instead contains its name
string ID. Do not use that value as an affix ID.

Set `maxPrefixes`, `maxSuffixes`, and `maxAffixes` to zero to use D2R's normal
limits. A plugin can set smaller values for its own crafting rule. Magic items
allow one prefix and one suffix. Rare items allow three of each, with six in
total. Rare jewels keep their native total limit of four.

For a free operation, leave `paymentItem` invalid and `paymentQuantity` zero.
On an ordinary failure, the target and payment stay unchanged. Check
`result.failure` for the specific reason. `RollbackFailed` means a native error
made the final state uncertain. Do not retry affix changes in that game session;
D2RLoader blocks them until the next session as a safety measure.

`editNativeItem` is for changes V1 cannot describe. It requires
`PluginFlags::NativeHooks` and gives a native pointer to a game callback. The
pointer expires when the callback returns. D2RLoader does not check or publish
raw changes. Normal item inspection, creation, editing, deletion, and exchanges
do not need `NativeHooks`.

### Panels, Layouts, and Widgets

Use `PanelService` to register a named panel and open or close it. The name is
local to the plugin. It must use 1 through 64 ASCII letters, digits, hyphens, or
underscores, with no slash. D2RCore copies the name and returns a safe handle.
The plugin never receives a raw widget pointer. The owner can inspect, open,
close, toggle, or unregister the panel. D2RCore unregisters it when the plugin
unloads. Run active panel operations from a UI callback. At other times they
return `Busy`.

`PanelRegistration::flags` uses `PanelFlags`. `CloseOnEscape` makes Escape close
the plugin panel like a stock panel. `GameplayLeftSlot` shares the left side of
the screen with character stats and the Horadric Cube. Opening one panel in that
space closes the current one. D2RCore owns the stock panel ids and pointers. The
plugin only chooses the behavior.

`bindPlayerPageGrid` connects an `InventoryGridWidget` child to a custom player
page. Set `PlayerPageGridBinding::structSize`, pass panel and page handles from
the same plugin, and set `childName` to the layout child name. D2RCore copies the
name and connects the grid when the panel opens. No native pointer is exposed.

While the panel is open, Ctrl+click moves an item between the normal inventory
and custom page. D2RCore checks the page's item policy first. It uses D2R's
normal search for free inventory space and can undo the whole move if it fails.
The plugin does not receive an item pointer or quick-move callback.

`registerChildLayout` adds a plugin widget to a supported stock panel without
replacing the stock JSON. Register it while the plugin loads. Set `stockPanel`
to `StockPanel::PlayerInventory`, leave `reserved` at zero, and give it a local
`localId`. `KeyboardMouseOnly` hides it from controller layouts.
`ControllerOnly` hides it from keyboard and mouse layouts. Do not combine them.
D2RCore returns a `ChildLayoutHandle`; pass it to `unregisterChildLayout` to
remove the registration. Panel and child layouts share the same plugin resource
path, so each needs a different `localId`.

For plugin `charm-inv` and local id `InventoryButton`, the child layout uses the
logical name `charm-inv/InventoryButton`. Its HD file is:

```text
data/global/ui/layouts/charm-inv/InventoryButtonhd.json
```

An active mod can replace these files through the normal resource order. With no
input flag, D2RCore adds `PlayerInventory` children to the HD original and
expansion inventories, including controller versions. A controller-only child
may use `data/global/ui/layouts/controller/<plugin-id>/`. Otherwise D2RCore uses
the shared layout. Low-end sprites still work. Legacy non-HD inventory layouts
are not supported yet. The child file must be strict JSON. Its root may be an
`ImageWidget`, `ButtonWidget`, or another native widget with children. A button
can open a plugin panel directly:

```json
"onClickMessage": "PanelManager:TogglePanel:charm-inv/CharmInvPanel"
```

D2RCore applies the panel layout and grid binding while it opens the panel. If
the binding fails, it closes the panel. D2RCore and D2R still own the stock panel
and added widgets; the plugin receives no widget pointers. Unregistering affects
future layout loads. An existing widget stays until D2R reloads the panel or the
game restarts.

`registerControllerRoute` adds a plugin panel as a tab of the controller UI
switcher. Register it while the plugin loads, with a staged panel of the same
plugin. `placement` names the stock tab that the new tab follows:
`AfterParty`, `AfterQuestLog`, `AfterCharacter`, `AfterPlayerInventory`,
`AfterSkillTree`, or `AfterHirelingInventory`. Pause stays the last tab. Tabs
with the same placement keep the plugin load order. All plugins together can
register 8 routes; the next one returns `Unavailable`. When a mod layout has no
tab for the placement, the route has no tab, and D2RCore logs one warning.

With `PairWithPlayerInventory`, the plugin panel opens on the left and the stock
player inventory opens on the right. With `ControllerRouteFlags::None`, the route
is standalone: D2RCore opens and focuses only the plugin panel. A standalone
route cannot use a panel with `GameplayLeftSlot` (`InvalidArgument`). The tab
strip shows 8 tabs at a time. With more tabs, the strip moves by one tab when
the selection passes its edge. LB and RB wrap through all tabs.

D2RCore builds the full logical panel name as `<plugin-id>/<local-id>`. The
matching layout lives at
`data/global/ui/layouts/<plugin-id>/<local-id>hd.json`, and the JSON
root widget's `name` must exactly match the full logical name. For example,
plugin `charm-inv` and local id `CharmInvPanel` use:

```text
Logical name: charm-inv/CharmInvPanel
Layout: data/global/ui/layouts/charm-inv/CharmInvPanelhd.json
```

Custom child widgets follow the same pattern, such as
`charm-inv/InventoryGrid`. Pass that exact name when binding the widget.

### Local and TCP/IP Messages

Use `NetworkService` for small private plugin messages in local and TCP/IP
games. Register a non-zero local channel id while the plugin loads. D2RLoader
combines it with the plugin id and scope, so another plugin may use the same
number. The client and host connect only when their 64-bit
`compatibilityToken` values match.

Call `connectToHost` after entering a supported game. Local games and the TCP/IP
host connect inside the same process. A TCP/IP client makes a private handshake
with the host. An optional callback reports connecting, connected, rejected,
and disconnected states. It also reports when the game ends. If a connection
times out or returns `HostUnavailable`, call `connectToHost` again to retry.
`sendToHost` sends to the host callback. The host replies to its `PeerHandle`
with `sendToClient`.

For a player change, keep the peer handle, queue a game callback, and call
`getPeerPlayer`. The returned `PlayerHandle` belongs to that connected player,
which may not be the host's local player. Clients cannot look up host peers.
Message ids are plugin-defined `uint16_t` values. D2RLoader copies each payload
before the call returns.

`Network::MaxPayloadSize` is the largest payload of one message: 4096 bytes. One
message is one network packet, so a message is never split or joined. The limit is
the same for `sendToHost` and `sendToClient`. If `size` is larger, the call
returns `Result::PayloadTooLarge` and sends nothing. For example, D2RLoader sends
a payload of 4096 bytes and refuses a payload of 4097 bytes. Older D2RLoader versions
allowed at most 224 bytes. A plugin that must also run with such a version should
check the result and send smaller messages.

The traffic limit counts bytes, so a few large messages can use it up. The call
then returns `Result::RateLimited`. Send the message again later.

The service is not available on Battle.net. It limits traffic from each
plugin/peer pair and drops invalid packets without ending the game. Do not store
callback data pointers or treat channel and peer handles as game pointers. Check
`NetworkServiceRequiredSize` before using the full V1 table. This value is the
end of the first V1 table (64 bytes) and does not grow when a field is added.
Check the `FieldEnd` value of a newer field before you use it, as the next
section shows.

### Client Command Observers

A client command is one message of the game's own protocol that a game client
sends to the host to ask for an action, for example "drop 120 gold" or "spend a
stat point". The first byte of a command is its opcode (0 to 255). An observer is
a callback that D2RLoader calls after the host handles a command. Use it to log
commands, count them, or find abuse. An observer only watches. It cannot change a
command, its result, or the game.

Register an observer with `observeClientCommands`. Give it the opcodes that you
want, a callback, and optional `userData`. D2RLoader calls the callback only for
those opcodes, so a plugin pays only for the commands it asked for.

```cpp
#include <D2RLPlugin/api.h>
#include <cstdio>
#include <cstring>

static const D2RL::NetworkService*                network;
static D2RL::Network::ClientCommandObserverHandle observer = D2RL::Network::InvalidClientCommandObserverHandle;

static void __cdecl OnClientCommand(const D2RL::PluginContext* context, const D2RL::Network::ClientCommandEvent* event, void*) noexcept {
	if (!D2RL::Network::HasClientCommandEventField(event, D2RL::Network::ClientCommandEventRequiredSize)) {
		return;
	}

	using D2RL::Network::ClientCommandFlags;
	char text[160] {};

	// D2RLoader refused this command because of its own checks.
	if (D2RL::Network::HasClientCommandFlag(event->flags, ClientCommandFlags::Dropped)) {
		std::snprintf(text, sizeof(text), "Dropped client command 0x%02X from client %u (%u bytes).", event->opcode, event->clientId, event->size);
		context->LogWarn(text);
		return;
	}

	// A layout is valid only for a command of its exact size. Copy the bytes
	// instead of casting the pointer, because they are not aligned.
	if (event->opcode == D2RL::ClientCommands::DropGoldOpcode && event->size == D2RL::ClientCommands::DropGoldCommandSize) {
		D2RL::ClientCommands::DropGoldCommand command {};
		std::memcpy(&command, event->bytes, sizeof(command));
		std::snprintf(text, sizeof(text), "Client %u dropped %u of %u gold (host result %lld).", event->clientId, command.amount, command.claimedGold, static_cast<long long>(event->result));
		context->LogInfo(text);
	}
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the observer functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnobserveClientCommandsFieldEnd)) {
		return false;
	}

	using namespace D2RL::ClientCommands;
	const D2RL::Network::ClientCommandObserverRegistration registration {
		.structSize = D2RL::Network::ClientCommandObserverRegistrationSize,
		.opcodes    = MakeOpcodeMask(StatChangeOpcode, DropGoldOpcode),
		.callback   = OnClientCommand,
	};
	return network->observeClientCommands(context, &registration, &observer) == D2RL::Network::Result::Success;
}
```

For a player with 500 gold who drops 120, the second log line says "Client 1
dropped 120 of 500 gold (host result 0)". The `client-commands` example is a
complete plugin.

**Rules**

- **Only the host sees client commands.** A game that you join as a client gives
  the observer no event. A local game has its host in the same process, so the
  observer also sees the commands of the local player.
- **The callback runs on the game thread**, after the handler, and in the order
  of the commands. D2RLoader calls the observers of one command in the order of
  registration, also across plugins.
- **Return quickly.** The host waits for your callback before it handles the next
  command. Do not wait for another thread, a lock that another thread may hold, a
  file, or the network. Queue longer work with `ThreadService` instead.
- **Treat the data as read-only and short-lived.** The event and `bytes` are valid
  only during the call. Copy what you need. Never write to `bytes`.
- **The flags say what happened.** An event has exactly one of these flags:
  `Handled` (the handler ran), `Dropped` (D2RLoader refused the command with a
  check of its own, such as a wrong size), and `Ignored` (the host skipped the
  command because the player was dead, could not be interrupted, or had no
  player data). A game rule can still answer "no" to a handled command. For
  example, a gold drop with more gold than the player has gives `Handled` and
  `result` 1.
- **`owner` says who handled the command**: `Native` (the game) or `D2RLoader`.
- **`clientId` is the sender.** It is `InvalidClientCommandClientId` when the host
  knows no client for the command.
- **`player` is a handle for the sender's player** (SDK 1.4.1). It belongs to your
  plugin and works like the handle from `getPeerPlayer`: `ItemService` and
  `InventoryService` calls with it work during the callback. Do not keep it after
  the call. It is `InvalidPlayerHandle` when the command has no player (no
  handler, or no player data) or when D2RLoader cannot make a handle. An older
  D2RLoader sends a 40-byte event without this field. Check it first:

  ```cpp
  constexpr uint32_t playerEnd = offsetof(D2RL::Network::ClientCommandEvent, player) + sizeof(D2RL::PlayerHandle);
  if (D2RL::Network::HasClientCommandEventField(event, playerEnd) && event->player != D2RL::InvalidPlayerHandle) {
      // Use event->player here, for example with ItemService.
  }
  ```

- **Limits.** One plugin may register 8 observers, and all plugins together 64.
  A call over a limit returns `Result::LimitReached`.
- **Registering.** Any thread may call `observeClientCommands`. Do it while the
  plugin loads, or later. D2RLoader removes the observers of a plugin when the
  plugin unloads. Call `unobserveClientCommands` to remove one earlier. When it
  returns, the callback is not running and will not run again. It waits if
  another thread is inside the callback, so do not call it while you hold a lock
  that the callback also takes. A callback may remove its own observer.
- **Faults.** If a callback raises a structured exception, D2RLoader treats it
  like a fault in any other plugin callback. During a game, it creates a crash
  report. At other times, it marks the plugin as failed and stops calling it.
- **Check the table.** Use `HasNetworkServiceField` with
  `NetworkServiceUnobserveClientCommandsFieldEnd` before you call the observer
  functions. Older D2RLoader versions do not have them.

**Published layouts.** `client_commands.h` has the layout of a command only when
D2RLoader checked it in the game. All other commands arrive as raw bytes. A
published layout is a contract and changes only with a new SDK release. Each
layout has no padding, and numbers are little-endian.

| Opcode | Command | Layout |
|---|---|---|
| `0x3A` | Spend free stat points | `StatChangeCommand` |
| `0x47` | Drop gold | `DropGoldCommand` |
| `0x61` | Share data of a player | `ClientShareCommandHeader` (the payload follows) |
| `0x62` | Request debug data | `DebugDataRequestCommand` |
| `0x63` | Act on the advanced stash | `AdvancedStashItemCommand` (25 bytes, 4 subcommands) |
| `0x65` | Turn a Chronicle reward cosmetic on or off | `SetChronicleCosmeticsCommand` |

`AdvancedStashItemCommand` has one layout for four actions. `subcommand` selects the
action: `AdvancedStashMove` (an item goes in), `AdvancedStashTakeOne` and
`AdvancedStashTakeMany` (items of a stack come out), and `AdvancedStashMoveAll` (all
stacks move to another advanced stash). The meaning of `itemId`, `param0`, `param1`,
and `param2` depends on the subcommand. The comment at the layout in
`client_commands.h` gives it for each one.

`MakeOpcodeMask(StatChangeOpcode, DropGoldOpcode)` builds a mask with the
opcodes `0x3A` and `0x47`. `SetOpcode`, `ClearOpcode`, and `HasOpcode` change or
read a mask.

### Client Command Wrappers

A wrapper is a callback that D2RLoader calls before the host handles a client
command. (A client command is one message that a game client sends to the host. The
section "Client Command Observers" explains it.) Use a wrapper when you must do
more than watch: log a command and its result, refuse a command, or handle a
command in your own plugin. To only watch, use an observer.

Register a wrapper with `wrapClientCommand`. Give it one opcode and a callback.
The callback gets a `ClientCommandRequest`. It can run the rest of the handling
with `request->callNext(request)`, and it must return an outcome.

This plugin refuses a gold drop of more than 10,000 gold and lets the host handle
every other gold drop:

```cpp
#include <D2RLPlugin/api.h>
#include <cstring>

static const D2RL::NetworkService*               network;
static D2RL::Network::ClientCommandWrapperHandle wrapper = D2RL::Network::InvalidClientCommandWrapperHandle;

static auto __cdecl OnDropGold(const D2RL::PluginContext* context, const D2RL::Network::ClientCommandRequest* request, void*) noexcept -> D2RL::Network::ClientCommandOutcome {
	using D2RL::Network::ClientCommandOutcome;

	// A layout is valid only for a command of its exact size. Copy the bytes
	// instead of casting the pointer, because they are not aligned.
	if (request->size == D2RL::ClientCommands::DropGoldCommandSize) {
		D2RL::ClientCommands::DropGoldCommand command {};
		std::memcpy(&command, request->bytes, sizeof(command));

		if (command.amount > 10000) {
			context->LogWarn("A player tried to drop more than 10000 gold.");

			// callNext is not called, so the command stops here.
			return ClientCommandOutcome::Rejected;
		}
	}

	// Let the layers below handle the command, and keep their result.
	(void)request->callNext(request);
	return ClientCommandOutcome::PassThrough;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the wrapper functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnwrapClientCommandFieldEnd)) {
		return false;
	}

	const D2RL::Network::ClientCommandWrapperRegistration registration {
		.structSize = D2RL::Network::ClientCommandWrapperRegistrationSize,
		.opcode     = D2RL::ClientCommands::DropGoldOpcode,
		.callback   = OnDropGold,
		.userData   = nullptr,
	};
	return network->wrapClientCommand(context, &registration, &wrapper) == D2RL::Network::Result::Success;
}
```

A player with 500 gold who drops 120 gold reaches the host handler. A drop of
12,000 gold stops in this wrapper: the host result is 1, and the plugin log has a
warning. The `client-command-wrapper` example is a complete plugin with two
wrappers: one that logs and allows, and one that refuses.

**The chain.** Several plugins may wrap the same opcode. For one opcode, the
wrappers and the host handler form a chain of layers. The plugin that loads first
is the outer layer: it sees the command first. The handler of D2RLoader or of the
game is the last layer. It is called the base.

```text
wrapper of plugin A  ->  wrapper of plugin B  ->  handler of D2RLoader or the game
(loaded first)           (loaded second)          (the base)
```

`callNext` in the callback of plugin A runs the wrapper of plugin B. `callNext` in
the callback of plugin B runs the base. The load order is the order in which
D2RLoader loads the plugins. A mod can set it with `load_order` in the
`[d2rloader.plugins]` section of its settings. A plugin cannot choose another
place. A wrapper that
you register later, after the game started, still takes the place of its plugin.
For example, plugin A loads before plugin B. If plugin B registers first, and
plugin A registers later, the wrapper of plugin A is still the outer layer.

Write each wrapper so that it works at any place in the chain:

- **Call `callNext` unless you mean to stop the command.** A command that stops in
  your layer (you return without `callNext`) never reaches the layers below you.
  The plugins below you do not see it, and the base handler does not run. This is
  intended, so use it with care. Observers still get an event.
- **Do not depend on your place.** Another plugin may be above or below you.
- **Return quickly.** The host waits for your callback before it handles the next
  command. Do not wait for another thread, a lock that another thread may hold, a
  file, or the network.
- **Treat the data as read-only and short-lived.** The request and `bytes` are valid
  only during the call. Never write to `bytes`. You cannot change the command in
  this version. `callNext` takes no bytes.

**The request.** `ClientCommandRequest` has the `opcode`, the `clientId` of the
sender, the `size` and `bytes` of the command, a `player` handle for the sender,
and `callNext`. The `player` handle works like the handle from `getPeerPlayer`: use
it only on the game thread, and do not keep it after the command. It can be
`InvalidPlayerHandle` if D2RLoader cannot make a handle, so check it. Check
`structSize` before you read a field that a later version may add.

**`callNext`.** It runs the layer below yours and returns the result of that layer.
Use the result to look at what happened. Do not return it as a number.

- Call it at most once for each command. A second call does nothing and returns
  `Network::ClientCommandCallNextError` (the smallest `int64_t`). The layers below
  you do not run again.
- Call it only inside your callback and on the same thread. After the callback
  returns, `callNext` does nothing and returns `ClientCommandCallNextError`.
- The result can be any number. For example, a handler returns 4 when the host
  must retry the command. Compare the result with `ClientCommandCallNextError`
  only to find a call that failed.

**Outcomes.** The callback returns an outcome. D2RLoader turns it into the result
of your layer. The layer above you sees that result as the return value of its
`callNext`.

| Outcome | Result of your layer | Use it when |
|---|---|---|
| `Done` | 0 | Your plugin handled the command, or you want to hide the result of the layers below. |
| `Rejected` | 1 | You refuse the command. |
| `PassThrough` | The result of your `callNext` | You let the layers below handle the command and keep their result. |

`PassThrough` without a call to `callNext` has no result to return. D2RLoader
treats it as `Done` and writes one log line for your wrapper. An outcome value that
D2RLoader does not know is handled like `PassThrough`. A plugin cannot return a raw
number. So a plugin cannot make a special result, such as the retry result 4, and
`PassThrough` is the only way to keep one.

**Observers and flags.** Observers run after the whole chain. The `owner` of the
event is `Plugin` when at least one wrapper ran, and `result` is the final result.
The flag `Dropped` is set when a wrapper returned `Rejected` without `callNext`,
or when a D2RLoader handler dropped the command. A command that the host ignores
(for example, the player is dead) does not reach the wrappers. Its event has the
flag `Ignored`.

**The log.** When a wrapper is added or removed, D2RLoader writes one Info line
with the chain of that opcode. For example:
`Client command 0x47: wrappers plugin-a -> plugin-b -> D2RLoader handler`. The
base is `D2RLoader handler` or `native handler`. A command that a wrapper stops
writes no line.

**Limits and results.**

- One plugin may have one wrapper for each opcode. A second call for the same
  opcode returns `Result::AlreadyRegistered`.
- One opcode may have 8 wrappers (`MaxClientCommandWrappersPerOpcode`). All
  plugins together may have 64 (`MaxClientCommandWrappers`). A call over a limit
  returns `Result::LimitReached`.
- You can wrap an opcode only if the host has a handler for it: `0x01` to `0x63`
  and `0x65`. The opcodes `0x00`, `0x64`, `0x66`, and `0x67` or more return
  `Result::InvalidArgument`.
- A wrapper that you register while your plugin loads becomes active when the load
  finishes. A plugin that fails to load never has an active wrapper.

**Faults.** If a callback raises a structured exception, D2RLoader writes one error
line and reports the plugin error as for any other plugin callback. During a game,
that creates a crash report. At other times, it marks the plugin as failed and
removes its wrappers. D2RLoader goes on with the layers below the failed layer, so
the other plugins are not affected. If the plugin stays active, D2RLoader removes
the wrapper after the third fault.

**Threads and lifetime.** The game thread calls the callback. Any thread may call
`wrapClientCommand` and `unwrapClientCommand`. D2RLoader removes the wrappers of a
plugin when the plugin unloads. `unwrapClientCommand` removes one wrapper earlier.
When it returns, the callback is not running and will not run again. It waits if
another thread is inside the callback, so do not call it while you hold a lock that
the callback also takes. A callback may remove its own wrapper. A command that is
already running keeps its list of layers, except for a layer that was removed:
D2RLoader does not call a removed layer again. A new wrapper starts with the next
command.

**Commands that the host retries.** The host handler of some commands can ask the
host to retry the command later (the result 4). Examples are the move commands, the
skill commands that start on a unit, and the pick-up command. A list of exact opcodes
would be easy to get wrong, so treat every command as one that the host may retry.
The chain then runs again for each retry, so your wrapper can see the same command
more than once. Return `PassThrough` to keep the retry result. If you return `Done`
or `Rejected`, the host does not retry.

**Only the host.** Only the host sees client commands. In a game that you join as a
client, the callback gets no call. A local game has its host in the same process,
so the callback gets the commands of the local player.

**Check the table.** Use `HasNetworkServiceField` with
`NetworkServiceUnwrapClientCommandFieldEnd` before you call the wrapper functions.
Older D2RLoader versions do not have them.

### Server Command Observers

A server command is one message of the game's own protocol that the host of a game
sends to a game client, for example "a new room" or "the path of your player was
wrong". The first byte of a command is its opcode (0 to 255). It goes the other way
from a client command (see "Client Command Observers"). An observer is a callback
that D2RLoader calls after the client handles a server command. Use it to log
commands, to count them, or to find a host that sends bad data. An observer only
watches. It cannot change a command, stop it, or change the game.

Register an observer with `observeServerCommands`. Give it the opcodes that you want,
a callback, and optional `userData`. D2RLoader calls the callback only for those
opcodes, so a plugin pays only for the commands it asked for.

```cpp
#include <D2RLPlugin/api.h>
#include <cstdio>
#include <cstring>

static const D2RL::NetworkService*                network;
static D2RL::Network::ServerCommandObserverHandle observer = D2RL::Network::InvalidServerCommandObserverHandle;

static void __cdecl OnServerCommand(const D2RL::PluginContext* context, const D2RL::Network::ServerCommandEvent* event, void*) noexcept {
	if (!D2RL::Network::HasServerCommandEventField(event, D2RL::Network::ServerCommandEventRequiredSize)) {
		return;
	}

	using D2RL::Network::ServerCommandFlags;
	char text[160] {};

	// D2RLoader refused this path correction because it had more than 50 points.
	if (D2RL::Network::HasServerCommandFlag(event->flags, ServerCommandFlags::Dropped)) {
		context->LogWarn("The host sent a path correction with more than 50 points. D2RLoader dropped it.");
		return;
	}

	// A layout is valid only for a command of its exact size. Copy the bytes
	// instead of casting the pointer, because they are not aligned.
	if (event->opcode == D2RL::ServerCommands::CorrectPathOpcode && event->size == D2RL::ServerCommands::CorrectPathCommandSize) {
		D2RL::ServerCommands::CorrectPathCommand command {};
		std::memcpy(&command, event->bytes, sizeof(command));
		std::snprintf(text, sizeof(text), "The host corrected the path: %u points, starting at tile %u,%u.", command.pointCount, command.start.x, command.start.y);
		context->LogInfo(text);
	}
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the server command functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnobserveServerCommandsFieldEnd)) {
		return false;
	}

	using namespace D2RL::ServerCommands;
	const D2RL::Network::ServerCommandObserverRegistration registration {
		.structSize = D2RL::Network::ServerCommandObserverRegistrationSize,
		.opcodes    = MakeOpcodeMask(CorrectPathOpcode),
		.callback   = OnServerCommand,
	};
	return network->observeServerCommands(context, &registration, &observer) == D2RL::Network::Result::Success;
}
```

For a path of 3 points that starts at tile 100,200, the log line says "The host
corrected the path: 3 points, starting at tile 100,200." The `server-commands` example
is a complete plugin.

**Rules**

- **Only a client sees server commands.** A game that you host without a local player
  (a dedicated host) gives the observer no event. A local game has its client in the
  same process, so the observer sees the commands that the local player receives.
- **The callback runs on the game thread**, after the handler, in the order of the
  commands. D2RLoader calls the observers of one command in the order of
  registration, also across plugins.
- **Return quickly.** The client waits for your callback before it handles the next
  command. Do not wait for another thread, a lock that another thread may hold, a
  file, or the network. Queue longer work with `ThreadService` instead.
- **Treat the data as read-only and short-lived.** The event and `bytes` are valid
  only during the call. Copy what you need. Never write to `bytes`.
- **The flags say what happened.** An event has exactly one of these flags: `Handled`
  (the handler ran), `Dropped` (a D2RLoader handler refused the command with a check
  of its own, for example a path correction with more than 50 points, or a plugin
  wrapper stopped the command), and `Ignored` (D2RLoader did not run a handler,
  because the size of the command does not fit its opcode, or because a unit update
  names a unit type of 6 or more or is shorter than the bytes that the game reads to
  find the unit. The game ignores such a command.)
- **`owner` says who owns the handler**: `Native` (the game) or `D2RLoader`. A command
  for which the game has only an empty function also has the owner `Native`. The owner
  is `Plugin` when at least one plugin wrapper ran for the command (see "Server Command
  Wrappers").
- **There is no client ID, no result, and no player handle.** The host is always the
  sender. The handlers of the client return nothing. A command that acts on a unit has
  the ID of that unit in its bytes. Read it with a published layout.
- **Only game commands.** You can observe the opcodes `0x00` to `0xAE`. The system
  messages of the game (`0xAF` and above) and the private messages of D2RLoader are
  not observable. A mask that holds such an opcode returns `Result::InvalidArgument`.
  `ServerCommands::AllGameOpcodes()` is a mask of all game opcodes.
- **Limits.** One plugin may register 8 observers, and all plugins together 64. These
  limits are separate from the limits of the client command observers. A call over a
  limit returns `Result::LimitReached`.
- **Registering.** Any thread may call `observeServerCommands`. Do it while the plugin
  loads, or later. D2RLoader removes the observers of a plugin when the plugin
  unloads. Call `unobserveServerCommands` to remove one earlier. When it returns, the
  callback is not running and will not run again. It waits if another thread is
  inside the callback, so do not call it while you hold a lock that the callback
  also takes. A callback may remove its own observer.
- **Faults.** If a callback raises a structured exception, D2RLoader treats it like a
  fault in any other plugin callback. During a game, it creates a crash report. At
  other times, it marks the plugin as failed and stops calling it.
- **Check the table.** Use `HasNetworkServiceField` with
  `NetworkServiceUnobserveServerCommandsFieldEnd` before you call the observer
  functions. Older D2RLoader versions do not have them.

**When the event comes.** The observer runs after the handler and after the game has
counted the command. Two groups of commands need a note:

- **Unit updates.** The commands `0x0C` to `0x10`, `0x17`, `0x24`, `0x4C`, `0x4D`,
  `0x67` to `0x6F`, `0x71`, and `0x72` change a unit (a player or a monster). The game
  does not apply them in the handler, which is an empty function. Before the handler
  runs, the game looks for the unit that the command names. If the unit exists, the
  game saves a copy of the command in the queue of the unit, and applies it later,
  when it updates the unit. So the event comes when the game queues the command, not
  when it applies it. The event has the flag `Handled`.
- **The heartbeat (`0x8F`).** Before the handler runs, D2RLoader writes the tick
  count of the client (a 32-bit number, in milliseconds) into the bytes 13 to 16, as
  the game does. The bytes in the event hold that number, not the number that the
  host sent.

**Published layouts.** `server_commands.h` has the layout of a command only when
D2RLoader checked it in the game. All other commands arrive as raw bytes. A published
layout is a contract and changes only with a new SDK release. Each layout has no
padding, and numbers are little-endian.

| Opcode | Command | Layout |
|---|---|---|
| `0x15` | The host moves a unit to a tile in one jump | `WarpXYCommand` (11 bytes) |
| `0x2B` | The host corrects the path of the local player | `CorrectPathCommand` (206 bytes, up to 50 points) |
| `0x2C` | A unit plays a sound | `PlaySoundCommand` (8 bytes) |

The game calls the command `0x15` a warp. `unitType` and `unitId` name the unit, and
`x` and `y` are the tile that it moves to. `flags` holds the bits
`WarpXYRefreshLocalView` and `WarpXYMovePathTarget`. The client ignores the command
when it has no such unit, or when the unit is on that tile already.

`pointCount` in `CorrectPathCommand` is one byte, so it can hold up to 255. Check it
before you read `points[pointCount - 1]`. D2RLoader drops a command with a count
above 50, and the event then has the flag `Dropped`.

`ServerCommands::MakeOpcodeMask(CorrectPathOpcode, PlaySoundOpcode)` builds a mask
with the opcodes `0x2B` and `0x2C`. `SetOpcode`, `ClearOpcode`, and `HasOpcode` change
or read a mask. They are the same functions as in `ClientCommands`.

### Server Command Wrappers

A wrapper is a callback that D2RLoader calls before a game client handles a server
command. (A server command is one message that the host of a game sends to a game
client. The section "Server Command Observers" explains it.) Use a wrapper when you
must do more than watch: run code before the client handles a command, or stop the
handler of a command. To only watch, use an observer.

**Warning: a stopped server command makes the client and the host disagree.** A
server command keeps the client in step with the host. If a wrapper stops a command,
the client does not do what the host told it to do, and the host does not know this.
The serious cases are the commands that change items (the inventory of the client
becomes wrong, and the host may refuse the next item action) and the commands that
change the act or the level. Stop a command only when you fully understand what it
does. A sound is a safe example, because it changes no state of the game.

Register a wrapper with `wrapServerCommand`. Give it one opcode and a callback. The
callback gets a `ServerCommandRequest`. It can run the rest of the handling with
`request->callNext(request)`, and it must return an outcome.

This plugin stops the sound with ID 27 and lets the client play every other sound:

```cpp
#include <D2RLPlugin/api.h>
#include <cstring>

static const D2RL::NetworkService*               network;
static D2RL::Network::ServerCommandWrapperHandle wrapper = D2RL::Network::InvalidServerCommandWrapperHandle;

static auto __cdecl OnPlaySound(const D2RL::PluginContext* context, const D2RL::Network::ServerCommandRequest* request, void*) noexcept -> D2RL::Network::ServerCommandOutcome {
	using D2RL::Network::ServerCommandOutcome;

	// A layout is valid only for a command of its exact size. Copy the bytes
	// instead of casting the pointer, because they are not aligned.
	if (request->size == D2RL::ServerCommands::PlaySoundCommandSize) {
		D2RL::ServerCommands::PlaySoundCommand command {};
		std::memcpy(&command, request->bytes, sizeof(command));

		if (command.soundId == 27) {
			context->LogInfo("Stopped the sound 27.");

			// callNext is not called, so the command stops here.
			return ServerCommandOutcome::Rejected;
		}
	}

	// Let the layers below handle the command.
	(void)request->callNext(request);
	return ServerCommandOutcome::PassThrough;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the wrapper functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnwrapServerCommandFieldEnd)) {
		return false;
	}

	const D2RL::Network::ServerCommandWrapperRegistration registration {
		.structSize = D2RL::Network::ServerCommandWrapperRegistrationSize,
		.opcode     = D2RL::ServerCommands::PlaySoundOpcode,
		.callback   = OnPlaySound,
		.userData   = nullptr,
	};
	return network->wrapServerCommand(context, &registration, &wrapper) == D2RL::Network::Result::Success;
}
```

When the host sends a sound command with sound ID 27, the client does not handle it,
and the plugin log has one line. Every other sound reaches the client. The
`server-command-wrapper` example is a complete plugin with two wrappers: one that
logs and allows, and one that stops a command.

**The chain.** Several plugins may wrap the same opcode. For one opcode, the
wrappers and the handler of the client form a chain of layers. The plugin that loads
first is the outer layer: it sees the command first. The handler of D2RLoader or of
the game is the last layer. It is called the base.

```text
wrapper of plugin A  ->  wrapper of plugin B  ->  handler of D2RLoader or the game
(loaded first)           (loaded second)          (the base)
```

`callNext` in the callback of plugin A runs the wrapper of plugin B. `callNext` in
the callback of plugin B runs the base. The load order is the order in which
D2RLoader loads the plugins. A mod can set it with `load_order` in the
`[d2rloader.plugins]` section of its settings. A plugin cannot choose another
place. A wrapper that you register later, after the game started, still takes the
place of its plugin. For example, plugin A loads before plugin B. If plugin B
registers first, and plugin A registers later, the wrapper of plugin A is still the
outer layer.

Write each wrapper so that it works at any place in the chain:

- **Call `callNext` unless you mean to stop the command.** A command that stops in
  your layer (you return without `callNext`) never reaches the layers below you.
  The plugins below you do not see it, and the base handler does not run. Observers
  still get an event.
- **Do not depend on your place.** Another plugin may be above or below you.
- **Return quickly.** The client waits for your callback before it handles the next
  command. Do not wait for another thread, a lock that another thread may hold, a
  file, or the network.
- **Treat the data as read-only and short-lived.** The request and `bytes` are valid
  only during the call. Never write to `bytes`. You cannot change the command in
  this version. `callNext` takes no bytes.

**What a wrapper wraps.** A wrapper wraps only the call of the handler. The client
does its other work for a command in the order that the game uses, and a wrapper
cannot stop that work:

- **The size check.** A command with a size that does not fit its opcode never
  reaches a wrapper. The game ignores such a command.
- **Unit updates.** The commands `0x0C` to `0x10`, `0x17`, `0x24`, `0x4C`, `0x4D`,
  `0x67` to `0x6F`, `0x71`, and `0x72` change a unit. For these commands, the
  game saves a copy of the command in the queue of the unit BEFORE the wrappers
  run, and applies the copy later, when it updates the unit. The handler that the
  wrappers wrap is an empty function. So a wrapper on one of these opcodes sees the
  command, but it cannot stop the change of the unit.
- **The heartbeat (`0x8F`).** D2RLoader writes the tick count of the client into
  the bytes 13 to 16 before the wrappers run, as the game does.
- **The statistics.** The game counts every command, also a command that a wrapper
  stopped. It does this after the chain.
- **Opcode `0x2B`.** The base is a handler of D2RLoader. It drops a path correction
  with more than 50 points when the chain reaches it. A wrapper sees such a command
  first, so check `pointCount` before you read the points. If your wrapper calls
  `callNext`, the base drops the command and the game handler never runs.
- **System messages and private messages.** The system messages of the game
  (opcodes `0xAF` and above) and the private messages of D2RLoader do not reach a
  wrapper. `wrapServerCommand` returns `Result::InvalidArgument` for these opcodes.

**The request.** `ServerCommandRequest` has the `opcode`, the `size` and `bytes` of
the command, a `player` handle, and `callNext`. There is no client ID, because the
host is always the sender. The `player` handle is for the local player of the
client. It works like the handle from `InventoryService` `getLocalPlayer`: use it
only on the game thread, and do not keep it after the command. It is
`InvalidPlayerHandle` when the client has no local player yet, or when D2RLoader
cannot make a handle, so check it. Many commands are about other units, for example
a monster. A command that names a unit has the ID of that unit in its bytes. Read it
with a published layout. Check `structSize` before you read a field that a later
version may add.

**`callNext`.** It runs the layer below yours and returns a number for that layer:
0 when the layer below did not refuse the command (the base always gives 0), and 1
when the layer below returned `Rejected`. A server command has no other result,
because the handlers of the client return nothing.

- Call it at most once for each command. A second call does nothing and returns
  `Network::ServerCommandCallNextError` (the smallest `int64_t`). The layers below
  you do not run again.
- Call it only inside your callback and on the same thread. After the callback
  returns, `callNext` does nothing and returns `ServerCommandCallNextError`.

**Outcomes.** The callback returns an outcome. D2RLoader gives the layer above you
a small number as the return value of its `callNext`.

| Outcome | The layer above you sees | Use it when |
|---|---|---|
| `Done` | 0 | Your plugin handled the command, or you have no more to say. |
| `Rejected` | 1 | You refuse the command. If you did not call `callNext`, the layers below did not run. |
| `PassThrough` | The result of your `callNext`, or 0 if you did not call it | You let the layers below handle the command. |

`PassThrough` without a call to `callNext` is the same as `Done`. D2RLoader does
not write a warning for it. An outcome value that D2RLoader does not know is
handled like `PassThrough`. A plugin cannot return a raw number.

**Observers and flags.** Observers run after the whole chain and after the game has
counted the command. The `owner` of the event is `Plugin` when at least one wrapper
ran. D2RLoader sets the flag `Dropped` when a wrapper returns `Rejected` without
`callNext`, or when a D2RLoader handler drops the command. A command that the
client ignores (a wrong size, or a unit update that the game cannot look up safely)
does not reach the wrappers. Its event has the flag `Ignored`.

**The log.** When you add or remove a wrapper, D2RLoader writes one Info line
with the chain of that opcode. For example:
`Server command 0x2B: wrappers plugin-a -> plugin-b -> D2RLoader handler`. The base
is `D2RLoader handler` or `native handler`. A command that a wrapper stops writes no
line.

**Limits and results.**

- One plugin may have one wrapper for each opcode. A second call for the same
  opcode returns `Result::AlreadyRegistered`.
- One opcode may have 8 wrappers (`MaxServerCommandWrappersPerOpcode`). All
  plugins together may have 64 (`MaxServerCommandWrappers`). A call over a limit
  returns `Result::LimitReached`. These limits are separate from the limits of the
  client command wrappers. There are 175 game opcodes (`0x00` to `0xAE`), and all
  plugins together may have only 64 wrappers, so you cannot wrap every opcode. Wrap
  only the opcodes that you need.
- You can wrap the game opcodes `0x00` to `0xAE`. The opcodes `0xAF` and above return
  `Result::InvalidArgument`.
- A wrapper that you register while your plugin loads becomes active when the load
  finishes. A plugin that fails to load never has an active wrapper.

**Faults.** If a callback raises a structured exception, D2RLoader writes one error
line and reports the plugin error as for any other plugin callback. During a game,
that creates a crash report. At other times, it marks the plugin as failed and
removes its wrappers. D2RLoader goes on with the layers below the failed layer, so
the other plugins are not affected. If the plugin stays active, D2RLoader removes
the wrapper after the third fault.

**Threads and lifetime.** The game thread of the client calls the callback. Any
thread may call `wrapServerCommand` and `unwrapServerCommand`. D2RLoader removes the
wrappers of a plugin when the plugin unloads. `unwrapServerCommand` removes one
wrapper earlier. When it returns, the callback is not running and will not run
again. It waits if another thread is inside the callback, so do not call it while
you hold a lock that the callback also takes. A callback may remove its own
wrapper. A command that is already running keeps its list of layers, except for a
layer that was removed: D2RLoader does not call a removed layer again. A new wrapper
starts with the next command.

**Only a client.** Only a client sees server commands. A game that you host without
a local player (a dedicated host) gives the wrapper no call. A local game has its
client in the same process, so the callback gets the commands that the local
player receives.

**Check the table.** Use `HasNetworkServiceField` with
`NetworkServiceUnwrapServerCommandFieldEnd` before you call the wrapper functions.
Older D2RLoader versions do not have them.

### Outgoing Client Command Wrappers

A wrapper for outgoing client commands is a callback that D2RLoader calls on the
client before a client command leaves that client. (A client command is one message
that a game client sends to the host. The section "Client Command Observers" explains
it.) Use it when the client must refuse an action before the host gets the command.
`wrapClientCommand` is different: it runs on the host, where the command arrives.

**Warning: the game does not know that a wrapper stopped a command.** The code of the
game that runs before and after the send still runs, and the game may wait for an
answer of the host that never comes. Stop a command only when you fully understand
what the game does around it.

An Advanced Stash deposit (opcode 0x63, `AdvancedStashMove`) leaves nothing behind when
you stop it. This is true for a deposit from the inventory (`param2` is 0) and for a
deposit from a shared stash page (`param2` not 0). D2RLoader raises the mark of the
stash category tab only when the host answers, so a stopped command leaves no mark,
and the item stays in its place.

A wrapper is not a security check. A player without your plugin still sends the
command. If the host must refuse it, also wrap the command on the host with
`wrapClientCommand`.

Register a wrapper with `wrapOutgoingClientCommand`. Give it one opcode and a
callback. The callback gets an `OutgoingClientCommandRequest`. It lets the command go
on with `request->callNext(request)`, and it must return an outcome.

This plugin refuses each deposit into the Advanced Stash and lets the other Advanced
Stash commands pass:

```cpp
#include <D2RLPlugin/api.h>
#include <cstring>

static const D2RL::NetworkService*                       network;
static D2RL::Network::OutgoingClientCommandWrapperHandle wrapper = D2RL::Network::InvalidOutgoingClientCommandWrapperHandle;

static auto __cdecl OnAdvancedStashCommand(const D2RL::PluginContext* context, const D2RL::Network::OutgoingClientCommandRequest* request, void*) noexcept
	-> D2RL::Network::OutgoingClientCommandOutcome {
	using D2RL::Network::OutgoingClientCommandOutcome;

	// A layout is valid only for a command of its exact size. Copy the bytes
	// instead of casting the pointer, because they are not aligned.
	if (request->size == D2RL::ClientCommands::AdvancedStashItemCommandSize) {
		D2RL::ClientCommands::AdvancedStashItemCommand command {};
		std::memcpy(&command, request->bytes, sizeof(command));

		if (command.subcommand == D2RL::ClientCommands::AdvancedStashMove) {
			context->LogInfo("Refused a deposit into the Advanced Stash.");

			// callNext is not called, so the command is not sent.
			return OutgoingClientCommandOutcome::Rejected;
		}
	}

	// Let the layers below send the command.
	(void)request->callNext(request);
	return OutgoingClientCommandOutcome::PassThrough;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without these functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnwrapOutgoingClientCommandFieldEnd)) {
		return false;
	}

	const D2RL::Network::OutgoingClientCommandWrapperRegistration registration {
		.structSize = D2RL::Network::OutgoingClientCommandWrapperRegistrationSize,
		.opcode     = D2RL::ClientCommands::AdvancedStashItemOpcode,
		.callback   = OnAdvancedStashCommand,
		.userData   = nullptr,
	};
	return network->wrapOutgoingClientCommand(context, &registration, &wrapper) == D2RL::Network::Result::Success;
}
```

**The chain.** Several plugins may wrap the same opcode. For one opcode, the wrappers
and the sender of D2RLoader form a chain of layers. The plugin that loads first is the
outer layer: it sees the command first. The sender is the last layer. It is called the
base, and it gives the command to the connection. A layer runs the layer below it with
`callNext`, at most once for each command. A command that a layer does not pass on is
not sent, and the layers below do not see it. When you add or remove a wrapper,
D2RLoader writes the chain of that opcode to its log:

```text
Outgoing client command 0x63: wrappers plugin-a -> plugin-b -> sender
```

**The outcome.** Return `PassThrough` after you called `callNext`. Return `Rejected`
when you stop a command, so that the layer above you can tell: its `callNext` returns
1. `Done` is for a layer that handled the command itself. For a layer that did not
call `callNext`, all three outcomes stop the command.

**What a wrapper sees.**

- The client commands that the game sends: the opcodes with a handler on the host,
  which are the same opcodes as for `wrapClientCommand`. `wrapOutgoingClientCommand`
  returns `Result::InvalidArgument` for the other opcodes (for example 0x00, 0x64,
  0x66, and 0x67 and above).
- The commands that D2RLoader sends in place of the game, for example the Advanced
  Stash deposit and the gold pickup.
- Only a command that is really sent. The game does not send a command again when
  its bytes are the same as the bytes of the last sent command. Such a repeat never
  reaches a wrapper. A command that a wrapper stopped does not count as sent, so the
  same command reaches the wrappers again when the game sends it again.
- A large command (more than 512 bytes, for example a transmute with many items)
  whole, before D2RLoader packs it for the connection.
- Not the private messages of D2RLoader (for example the plugin channels and the
  requests of D2RLoader's own panels), and not the system messages of the game.

A wrapper cannot change the bytes of a command.

**Limits.** One opcode can have at most 8 wrappers, and all plugins together at most
64. A call over a limit returns `Result::LimitReached`. One plugin may have one
wrapper for each opcode. A second call returns `Result::AlreadyRegistered`. These
limits are separate from the limits of the other wrapper kinds.

**Faults, threads, and lifetime.** These rules are the same as for the server command
wrappers above. The thread that sends the command calls the callback. This is the game
thread of the client. Return quickly, and do not wait for another thread, a lock, a
file, or the network. `request->player` is a handle for the local player, or
`InvalidPlayerHandle`.

**Only a client.** Only a client sends client commands. A game that you host without
a local player (a dedicated host) gives the wrapper no call. A local game has its
client in the same process, so the callback gets the commands that the local player
sends.

**Check the table.** Use `HasNetworkServiceField` with
`NetworkServiceUnwrapOutgoingClientCommandFieldEnd` before you call the two
functions. D2RLoader 1.4.0 and older do not have them.

### Input Actions

`InputService` registers named actions, not raw keyboard hooks. They appear in
D2R's Controls menu and keep saved bindings while the plugin is missing. The
Controls menu clears conflicts with D2R actions and other plugin actions. Plugin
actions do not run while chat, a text field in a `TextEntry` plugin panel, or
the binding control is active. D2RLoader calls the press and release handlers
during input processing.
Queue any UI or game work they need. Returning `Handled` consumes the key press.
Register actions while the plugin loads. D2RLoader removes them when it unloads.

Add `PanelFlags::TextEntry` to a panel with an input text box. While that box
has focus in the open panel, D2RLoader stops plugin actions and D2R hotkeys.
The panel loses this state when the box loses focus or the panel closes.

For other key controls, register an `InputService` key listener while the plugin
loads. It receives key down and key up before plugin actions and D2R hotkeys.
Return `KeyEventResult::Block` to consume a key event. Use
`HasInputServiceField` before calling the optional listener functions.

### Shared UI Events

`SharedEventService` provides tooltip, ground-label, and panel-message events. An
item tooltip addition listener fills a small UTF-8 buffer with the text it wants
to add. Choose `Description`, `Attributes`, or
`ActionFooter`, then place the text at the top or bottom. Attribute text may also
go above or below one of these D2R fields: Defense, Damage, Chance to Block,
Durability, Quantity, Strength, Dexterity, or Level requirement, Attack Speed,
or Sockets. If the field is missing, omit the text or move it to the top or
bottom of that section.

Write text in the order it should appear. D2RLoader handles D2R's reversed item
text internally. New item text starts in neutral white so it cannot inherit a
color from nearby text. An inline D2R color marker can change it. Lower slots
appear first when several additions use the same position. Higher priority runs
first; equal priorities use registration order.

UI-message listeners receive copied target, command, and text values. They may
consume D2R messages or widget actions before normal panel handling. Plugin
targets reach these listeners before D2R can discard an unknown target.
`CharacterCreate:Create` also reports whether the selected character is
Hardcore or Softcore; other UI messages report `Unknown`.
D2RLoader runs these listeners during UI updates. Listeners may unregister
themselves. D2RLoader removes them when the plugin unloads.

To edit item labels on the ground, check `HasSharedEventServiceField` with
`SharedEventServiceGroundItemLabelFieldEnd`, then call
`registerGroundItemLabelListener`. The listener receives the localized name,
item quality, ethereal flag, actual socket count, and color palette index
before D2R measures the label. The `item` handle belongs to the receiving
plugin. This event does not change loot filtering or inventory names.

For example, to show the actual socket count, copy the name into `replacement`
and append the count. Set `replacementLength` to the number of UTF-8 bytes
before the final null byte. Use `replacementCapacity` as the buffer limit.
It includes the null byte. Leave `replacementLength` at zero to keep the
current name. Set `palette` to change only its color. The retained name must
fit in `replacementCapacity`, including its null byte. A fault or invalid
edit keeps the preceding text and color. Higher priorities run first, and equal
priorities run in registration order. Each listener sees the preceding valid
edit. The text and replacement pointers are valid only during the callback.

To edit existing item tooltip text, check `HasSharedEventServiceField` with
`SharedEventServiceItemTooltipEditFieldEnd`, then call
`registerItemTooltipEditListener`. This runs on the UI thread for the displayed
item and the item in its equipped comparison. Each event gives the receiving
plugin its own item handle. It does not change the item or the result of an
explicit SDK tooltip preview.

- `Stat` gives the stat ID, its full parameter, and the actual stored value.
  If `hasBounds` is 1, `minimum` and `maximum` give the verified bounds. They
  may be equal. The callback can receive bounds even when the tooltip hides
  ranges. Crafted items and items with socketed jewels have `hasBounds` set to
  0 because their full ranges cannot be verified. Grouped lines can be edited
  through `Body`.
- `Defense` gives the value in display units and supplies bounds when they can
  be verified, even if the tooltip hides ranges. `WeaponDamage` gives the
  displayed damage endpoints in `value` and `secondValue`. For a single damage
  value they are equal.
- `Body` gives the complete item text after the typed edits and existing text
  additions. The action footer is separate. The text is in native order, which
  D2R displays from bottom to top.

Use `replacement` and `replacementLength` as for the ground-label editor.
Leave `replacementLength` at zero for any part you do not want to edit. Higher
priorities run first, and equal priorities run in registration order. Each
listener sees the preceding valid edit. Invalid output or a callback fault
keeps the preceding text. Listeners can unregister themselves and are removed
when the plugin unloads.

### Item Interactions

`ItemInteractionService` reports a logical item activation before D2R handles
it. The event contains generation-safe item and player handles, the actual item
container, the selected cell, keyboard modifiers, and whether the active input
source is keyboard/mouse or controller. V1 emits `Activate` from proven normal
inventory, Cube, personal-stash, custom-page, shared-stash, and belt controls.
Shared-stash and belt events are opt-in. Set the listener's `containerMask` to
`DefaultContainerMask` plus the extra container bits you need. A zero mask keeps
the default inventory, Cube, personal-stash, and custom-page behavior. First
check that the service table contains `supportedContainerMask`. Then request only
the extra bits that field reports. Older loaders do not contain this field and
support only the default containers. Vendor, trade, corpse, ground, equipment,
and cursor paths remain excluded.

Callbacks run on the UI thread. Higher priority runs first; equal priorities use
registration order. Return `Continue` to leave the item action alone. Return
`Consume` to stop lower-priority listeners and the normal D2R action. Handles
belong to the receiving plugin, and all registrations are removed automatically
when that plugin unloads. See `item-interactions` for a complete listener.

### Patch Diagnostics

`DiagnosticsService` compares expected bytes with the running game. A changed
range is `Tracked` when it overlaps a plugin patch or hook known to D2RLoader.
Otherwise it is `Untracked`. The result includes the change type, owner count,
and plugin id when there is one known owner.

D2RLoader can change native function bytes before plugins load. Other plugins
can also change them. If expected bytes differ, identify the live code before
calling or hooking it. `DiagnosticsService` can identify tracked plugin changes.
An executable address alone does not prove the function's behavior or that a
hook can safely call through to it.

Use `enumerateModificationRanges` when you need the exact changed parts. The
first call asks for the number of entries. The next call fills the buffer. If
the number grows between calls, `BufferTooSmall` asks the plugin to resize the
buffer and try again.

```cpp
if (!D2RL::HasDiagnosticsServiceField(
		diagnostics, D2RL::DiagnosticsServiceEnumerateModificationRangesFieldEnd)) {
	return false;
}

const uint8_t expected[] { 0x48, 0x89, 0x5C, 0x24, 0x08 };
const D2RL::Diagnostics::HookQuery query {
	.structSize   = D2RL::Diagnostics::HookQuerySize,
	.rva          = 0x00123456,
	.expected     = expected,
	.expectedSize = sizeof(expected),
};

std::vector<D2RL::Diagnostics::ModificationRange> ranges;
uint32_t rangeCount = 0;
auto result = diagnostics->enumerateModificationRanges(
	context, &query, nullptr, 0, &rangeCount);
while (result == D2RL::Diagnostics::Result::BufferTooSmall) {
	ranges.resize(rangeCount);
	result = diagnostics->enumerateModificationRanges(
		context, &query, ranges.data(), static_cast<uint32_t>(ranges.size()), &rangeCount);
}
if (result != D2RL::Diagnostics::Result::Success) {
	return false;
}
ranges.resize(rangeCount);
```

Each tracked entry names one known patch or hook and its owner. An untracked
entry covers changed bytes with no known owner. `callThrough` is `Yes` only for
a loader-managed inline hook with a working pointer to the original function.
It is `No` when that hook has no working pointer. Byte patches and unknown
changes report `Unknown`.

Before you hook or call a native function that another plugin may also hook,
`D2RL::CheckExpectedBytesOrCallThrough(context, rva, expected, size)` returns
true when the bytes are unchanged or when every change is a D2RLoader-managed
inline hook that still calls the original function.

### Atomic Patch Transactions

`MutationService` groups byte patches, relative calls or jumps, and inline hooks
into one transaction. Staging only copies the request. It does not change game
memory. `commit` first checks every address, expected byte range, overlap, hook
target, and call-through pointer. It then applies the complete group. If a
later step fails, D2RLoader restores the earlier changes.

```cpp
const D2RL::MutationService* mutations = nullptr;
if (context->QueryService(&mutations) != D2RL::ServiceQueryResult::Success
	|| !D2RL::HasMutationServiceField(mutations, D2RL::MutationServiceRequiredSize)) {
	return false;
}

D2RL::Mutations::TransactionHandle transaction = 0;
if (mutations->beginTransaction(context, &transaction) != D2RL::Mutations::Result::Success) {
	return false;
}

const uint8_t expected[] { 0x74, 0x05 };
const uint8_t replacement[] { 0x90, 0x90 };
const D2RL::Mutations::BytePatchRequest patch {
	.structSize   = D2RL::Mutations::BytePatchRequestSize,
	.rva          = 0x00123456,
	.expected     = expected,
	.expectedSize = sizeof(expected),
	.bytes        = replacement,
	.size         = sizeof(replacement),
};
D2RL::Mutations::OperationHandle operation = 0;
if (mutations->stageBytePatch(context, transaction, &patch, &operation) != D2RL::Mutations::Result::Success) {
	mutations->cancelTransaction(context, transaction);
	return false;
}

D2RL::Mutations::CommitResult result {
	.structSize = D2RL::Mutations::CommitResultSize,
};
if (mutations->commit(context, transaction, &result) != D2RL::Mutations::Result::Success) {
	mutations->cancelTransaction(context, transaction);
	return false;
}
```

The service copies `expected` and `replacement` during the staging call, so the
arrays may be local variables. Each byte patch must have matching expected and
replacement sizes. A relative call or jump needs at least 5 bytes. A transaction
cannot overlap another staged operation or an existing loader-tracked patch.

The source and target of a relative call or jump must both be RVAs inside the
loaded D2R.exe image. This rule applies to `PluginContext::PatchCallRel32`,
`PluginContext::PatchJmpRel32`, and `MutationService::stageRel32Patch`.
For example, code at the game module base plus `0x2000` has target RVA `0x2000`.
A function in a plugin DLL or a `VirtualAlloc` relay is not a valid target.
D2RLoader 1.3.1 checks this range and rejects targets outside the image.

To send a relative call or jump to code outside the image, stage a relay first.
`stageRelay` reserves one 16-byte slot in the `.relays` section of the image
and returns its RVA. The slot jumps to your target. Use the relay RVA as the
target of `stageRel32Patch` in the same transaction:

```cpp
if (!D2RL::HasMutationServiceField(mutations, D2RL::MutationServiceStageRelayFieldEnd)) {
	return false; // This D2RLoader has no relays.
}

const D2RL::Mutations::RelayRequest relay {
	.structSize = D2RL::Mutations::RelayRequestSize,
	.target     = reinterpret_cast<void*>(&MyDetour),
};
D2RL::Mutations::OperationHandle relayOperation = 0;
uint64_t                         relayRva       = 0;
if (mutations->stageRelay(context, transaction, &relay, &relayOperation, &relayRva) != D2RL::Mutations::Result::Success) {
	mutations->cancelTransaction(context, transaction);
	return false;
}

const uint8_t expectedCall[] { 0xE8, 0x10, 0x20, 0x30, 0x00 };
const D2RL::Mutations::Rel32PatchRequest call {
	.structSize   = D2RL::Mutations::Rel32PatchRequestSize,
	.rva          = 0x00123456,
	.expected     = expectedCall,
	.expectedSize = sizeof(expectedCall),
	.kind         = D2RL::Rel32PatchKind::Call,
	.targetRva    = relayRva,
	.size         = sizeof(expectedCall),
};
// Stage the call, then commit as shown above.
```

The target must be committed executable memory, for example a function in your
plugin DLL. Otherwise `stageRelay` returns `InvalidArgument`. It returns
`Unsupported` when the image has no relay section, and `Unavailable` when the
plugin already used 256 relays in this load or the section is full. A relay
that was written counts toward the 256 also after a rollback, until the plugin
loads again. Commit writes the relay slots before the patches that use them.

A relative target inside the relay section must be the start of your own slot.
The slot must come from the same transaction or from a transaction that is
still committed. Any other target, for example a slot of another plugin or a
free slot, fails at commit with `InvalidArgument` and `InvalidRange`, and no
bytes change. No other patch or hook can write inside the relay section.
`PluginContext::PatchCallRel32` and `PluginContext::PatchJmpRel32` refuse relay
targets.

`cancelTransaction` frees a relay that was not written. A written relay keeps
its bytes after rollback or unload, because a thread can still run through it.
D2RLoader never gives that slot out again.

Inline hooks require `PluginFlags::NativeHooks`. Keep the operation handle from
`stageInlineHook`, then call `getInlineHookOriginal` after commit succeeds. This
is the call-through trampoline, which lets the hook call the original function.
D2RLoader does not publish it during a partly completed commit.
An inline hook at a function entry receives calls from every caller. If you
replace a patch at one call site with a function hook, account for the other
callers too.

`CommitResult::operation` identifies the operation that failed. The
`OriginalStateRestored` flag confirms that no part of the transaction remains
active. `cancelTransaction` discards a transaction that did not commit. A
successful transaction stays active until the plugin unloads, when D2RLoader
restores its patches and removes its hooks.

If commit returns `RollbackFailed`, call `cancelTransaction` once more. It makes
another restore attempt. D2RLoader also retries cleanup when the plugin unloads.

Commit uses one loader lock so loader-managed patches cannot race with one
another. It does not pause every game thread for the whole operation. Game code
running at the same moment may briefly see the changes being applied.

### Game Rules

`GameRuleService` returns the rules used by the current game: maximum sockets,
maximum stack size, skill cap, and whether a player can spend a skill point. The
skill check does not spend the point. Read item and skill limits from a UI or
queued game callback. `canAllocateSkill` needs a game callback.

#### Town Rules

A plugin can add town levels and choose the town where a player arrives.
Check `HasGameRuleServiceField` with
`GameRuleServiceUnregisterTownRuleFieldEnd` before you use these fields.

`registerTownLevel` makes a level a town. Each game check that asks whether a
level is a town then returns true for it. Call it only while the plugin loads.
A stock town (1, 40, 75, 103, 109) returns `Success` and changes nothing. The
level stays a town until each plugin that registered it unloads.

A town rule chooses the arrival town of one act. The game asks for it in four
places: a restart, a player's town portal, a Portal Shrine, and a preset blue
portal. The rules run one time for each arrival, highest `priority` first, then
in registration order. Each rule sees the `town` of the rule before it, or
`defaultTown` for the first rule. Later questions about the same act during
that arrival get the same town.

- `act` is zero-based. `sourceLevelId` is the level where the player is. For a
  preset blue portal, it is the level of the portal object.
- `player` is `InvalidPlayerHandle` for a preset blue portal.
- Set `town` to a stock town or a registered town of the same act. Another
  value gives `defaultTown`, and D2RLoader logs one warning for the rule.
- Rules run inline on the game server thread. Do not start game actions from a
  rule. If a rule faults, D2RLoader ignores its change and logs the fault.

D2RLoader removes the rules and the town levels when the plugin unloads.

This plugin makes the Cold Plains (level 3) the town of act 1:

```cpp
static void __cdecl ChooseColdPlains(const D2RL::PluginContext*, D2RL::GameRules::TownRuleEvent* event, void*) noexcept {
	if (event->act == 0) event->town = 3;
}

rules->registerTownLevel(context, 3);
const D2RL::GameRules::TownRule rule {
	.structSize = D2RL::GameRules::TownRuleSize,
	.callback   = ChooseColdPlains,
};
D2RL::GameRules::TownRuleHandle handle = 0;
rules->registerTownRule(context, &rule, &handle);
```

### HTTP Requests

`HttpService` sends GET, POST, PUT, PATCH, DELETE, and HEAD requests to
`https://` URLs. It also sends HTTP requests to `localhost`, `127.0.0.1`, and
`[::1]`. `send` copies the URL, headers, and body before it returns. A request
uses no thread while it waits for the network. The response callback runs on a
D2RLoader worker thread, never on the UI or game thread. At most 8 worker
threads run callbacks, and one thread runs the callbacks of many requests, one
after the other. So keep a callback short, and do not keep request state in a
`thread_local` variable. Queue UI or game work through `ThreadService` when a
response must affect D2R.

Local HTTP requests do not use a proxy or follow redirects. HTTPS requests keep
normal certificate and host-name checks. HTTPS redirects can remain on HTTPS.
They cannot redirect to HTTP. A transport success may still have an HTTP error
status such as 404. The response headers, strings, and body are borrowed and
valid only during the callback. Zero timeout and response-limit fields use the
documented defaults. `cancel` stops a request and suppresses its callback. When
the response is ready and its callback is queued or running, `cancel` returns
`Busy`. D2RLoader also cancels every outstanding request when the plugin
unloads.

A plugin can have at most 128 requests open at the same time, and all plugins
together at most 1,024. A request counts from `send` until its callback returns
or `cancel` succeeds. When a new request would go over a limit, `send` returns
`Busy`.

D2RLoader does not keep cookies. Each request starts with no cookies. A cookie
that a response sets is not sent with a later request. It is also not sent when
the same request follows a redirect. To keep a session, read the `Set-Cookie`
response header and send a `Cookie` request header yourself.

`timeoutMs` limits the whole request: the connection, the request, the
response headers, and the whole body. When the time ends, the callback gets
`Timeout`. For example, with `timeoutMs = 1000`, D2RLoader stops a server that
sends its body slowly after about 1 second. D2RLoader sends requests with
WinHTTP, the HTTP library of Windows.

### Running Work at the Right Time

D2R needs some work to happen during a UI update or game update. You do not need
to create or manage threads. Use `ThreadService::runOnUiThread` or
`ThreadService::runOnGameThread` to queue a callback, and D2RLoader runs it at
the right time.

Queuing returns right away, and each callback runs once. D2RLoader drops waiting
callbacks when the plugin unloads. It also drops waiting game callbacks when the
game session changes. Change items and use native item pointers only from a game
callback. A remote TCP/IP client must ask the host to make those changes.

### Existing Widgets

`WidgetService` finds existing panels and child widgets by name. Its handles
store plugin-owned paths, not game pointers, so they still work after a panel is
reopened. From a UI callback, a plugin may read a local rectangle, change
visibility or enabled state, and send a normal target/command/text action.
`getInputText` accepts an `InputTextBoxWidget` or a derived widget. Call it first
with a null or small output buffer to get `BufferTooSmall` and the required UTF-8
byte count. The count includes the trailing null byte. Call it again with a
large enough buffer. Like the other widget calls, it must run on the UI thread.

Each different path takes one handle. For example, a panel, a row in it, and a
label in that row take three handles. A second lookup of the same path returns
the same handle, so a plugin can look up a widget again at any time. A plugin
can hold 16,384 handles at one time (256 before D2RLoader 1.4.0). At the
limit, `findPanel` and `findWidget` return `Unavailable` for a new path.

`releaseHandle` gives one handle back when the plugin does not need it any
more. It does not change the widget. After the call, the handle returns
`StaleHandle`, and a later lookup of the same path returns a new handle.
Handles that the plugin found through the released handle continue to work.
For example, release the handles of list rows that the plugin does not show
any more. Check `WidgetServiceReleaseHandleFieldEnd` with
`HasWidgetServiceField` before calling this optional function. D2RLoader
releases all handles of a plugin when the plugin unloads.

`setText` changes a text label and accepts up to 4,095 UTF-8 bytes.
`getText` reads a label. `setInputText` writes an input box and sends its text
change message. It accepts up to 4,095 UTF-8 bytes and checks the box's length
limit. `clearInputText` also clears autocomplete. `focusWidget` puts keyboard
focus on a visible, active control in an open panel. For example, call
`clearInputText` after a successful send, then call `focusWidget` when the
panel opens. `getWidgetState` reads visibility, enabled state, and focus.
`setWidgetRect` changes local position and size through D2R's layout functions.

`getWidgetScreenRect` reads the widget's screen position and scaled size.
It includes parent positions, anchors, and UI scaling. Hidden widgets can also
be measured. Compare two widgets with this function. Do not mix these values
with local rectangles or overlay canvas coordinates.

For example, show a wider left panel only when its right edge stays left of the
inventory's left edge.
Keep space between the frames. Check `WidgetServiceGetWidgetScreenRectFieldEnd`
with `HasWidgetServiceField` before calling this optional function.

Dropdowns, toggle buttons, and sliders have typed get and set calls. Dropdown
indices start at zero. A slider value must be between its minimum and maximum.
These setters do not send a UI message.

`setWidgetEventMessage` binds a button click, input change, input Enter, or
dropdown change to a target and command. Call it after each panel open. Omit
the matching message field from the layout. A UI message listener receives
the custom target before D2R handles the message. Consume a plugin message
after handling it. For dropdowns, see [Native dropdowns](#native-dropdowns).

`setTooltipText` changes the hover text of a focusable widget, such as a
button. It accepts up to 16,383 UTF-8 bytes.
For buttons, it updates both enabled and disabled hover text. Empty text clears it.
`setImageSprite` loads a game UI sprite into an `ImageWidget`. It keeps the
image's proportions and centers it inside a rectangle in parent coordinates.
For example, a 98 × 98 rune image stays centered in a 128 × 128 card icon.
Pass a logical path without `.sprite`, such as
`items\\misc\\rune\\ber_rune`. Check each optional field with
`HasWidgetServiceField` before use. Call these functions on the UI thread.

#### Native dropdowns

Use `"type": "DropdownListWidget"` and list the option labels in the widget's
`fields.states` array. D2R reads and renders these options when it loads your
plugin layout. The first option is index `0`. For example, with states
`["All", "Unique"]`, `getDropdownSelection` returns `1` for `"Unique"`.
Call `setDropdownSelection` on the UI thread after opening the panel to set the
initial selection. It changes the visible option without sending a change event.

To handle user changes, omit `onUpdateMessage` from the layout and register a
UI message listener with `SharedEventService`. After each panel open, find the
dropdown by name and call `setWidgetEventMessage` with
`Widgets::EventKind::DropdownChanged`. Give it a target and command unique to
your plugin. Each name must be nonempty, null-terminated, and at most 127 bytes.
The runtime binding lets you use names the layout parser does not know.

In the listener, match the target and command and call `getDropdownSelection`.
The dropdown sends the index as binary data, so `UiMessageEvent::text` is null.
Return `UiMessageAction::Consume` for your message. To preserve the selection
when reopening the panel, store the index and apply it again before rebinding.

These calls are available in D2RLoader 1.4.0. Query `WidgetService` version 1
with `context->QueryService(&widgets)`. A version match does not guarantee that
the service table includes these fields. Check `HasWidgetServiceField` with
the field end for each function you use, then check its pointer for null:

- `getDropdownSelection`: `WidgetServiceDropdownSelectionFieldEnd`.
- `setDropdownSelection`: `WidgetServiceSetDropdownSelectionFieldEnd`.
- `setWidgetEventMessage`: `WidgetServiceSetWidgetEventMessageFieldEnd`.
- `setDropdownUpdateMessage`: `WidgetServiceSetDropdownUpdateMessageFieldEnd`.
  This dropdown-specific function binds the same event and can be used when
  the generic binding is unavailable.

One size check for the last field you use also covers the preceding fields.
The [dropdown sample](examples/README.md#native-dropdown-plugin) shows the
layout, service checks, change listener, and reopening logic together.

### Localization

`LocalizationService` copies active UTF-8 text by key. A local key such as
`Title` belongs to the calling plugin. Use `d2r:strCancel` to read native game
text, or `d2rloader:D2RLoaderSettingsGeneral` to read loader text. Numeric lookup
accepts original game IDs only. The service version is 2.
Call once with a null or small output buffer to get `BufferTooSmall` and the
required byte count, then call again with that size. The count includes the
trailing null byte.

## Advanced: Low-Level D2RCore Access

You can skip this section when starting a plugin. Most plugins should use
`PluginContext` and the services above. Direct D2RCore access is for plugins that
need live D2R objects or another feature the services do not provide.

D2RCore uses ordinals 1-99 for its named public API. There is no ordinal 0.
`D2RLPlugin/core_exports.h` defines the names, ordinals, binary layouts, and
function types. `IsInGame` is ordinal 13. `ExecuteConsoleCommand` is ordinal 14.
`PrepareHostEnvironment` is ordinal 15.

`ExecuteConsoleCommand` accepts a null-terminated command up to
`MaxConsoleCommandLength`. It briefly enables D2R's cheat flag, sends the
command, waits for dispatch, and restores the old flag before returning. A
`true` result means D2RCore accepted the command, not that the command succeeded.
Normal host, operator, and active-mod rules still apply. Call it from the UI, or
queue it with `ThreadService::runOnUiThread`.

`PrepareHostEnvironment` is for dedicated-server plugins that create a game
without D2RLoader's normal hosting screen. After loading every game resource and
Excel table, call it once and then start accepting players. D2RLoader captures
the full local fingerprint, plugin inventory, all gameplay banks, item-stat
schemas, and handshake data as one immutable server-wide manifest. Repeated
calls keep the original frozen manifest.

The dedicated server may host simultaneous Classic, Lord of Destruction, and
Reign of the Warlock games. D2RLoader performs a version-neutral transport
preflight first, then reads the target game's version from D2R when admitting
the player and compares only that game's gameplay bank and item-stat schema.

The error buffer is optional. When supplied, it receives an empty string on
success or a null-terminated explanation on failure, truncated to fit. A
dedicated server must not accept players when preparation returns `false`.

Keep using `PluginContext` to register commands and write to the console. It
tracks ownership and cleans up when the plugin unloads. If you call a public
export directly, your plugin must resolve it or link its import library. The SDK
header only defines the function.

Ordinal 100 begins D2RCore's private loader API and is not part of the Plugin
SDK. Supported low-level game functions use the separate 2000-2999 range.

`DataTableService` gives read-only access to the active compiled Excel tables.
It does not expose the loader's main `DataTables` object. Query
`ServiceId::DataTable`, choose `Classic`, `Lod`, or `Rotw`, then request a table
by its stable `TableId`.

Each `TableView` reports the row pointer, count, size, bank, and load revision.
`getRow` reads by physical row index. `findRowById` also supports the logical
ids in `Skills` and `Levels`; `Items`, `ItemTypes`, and `TreasureClasses` use
their row indexes. `findRowByCode` supports `Items` and `ItemTypes`. Other keyed
lookups return `Unsupported`.

`TreasureClasses` is D2R's compiled runtime form of TreasureClassEx. Its rows
are not `TreasureClassExTxt` rows. The runtime layout contains a dynamic item
list, so always check the reported row size against the layout for the running
game build before reading it.

Rows use the compiled layout for the running game build. Set `structSize` on
every output and check `rowSize` before casting a pointer. Use this service only
from a game callback. Row pointers are read-only and expire when the next table
load starts. Do not store, change, or free them. The service is unavailable
during a load. `DataTablesLoadedEvent` tells the plugin when the new rows are
ready.

`D2RLPlugin/reimplementation_exports.h` lists the public low-level game
functions at ordinals 2000-2999, along with their stability and function types.
The first supported functions are:

* `GetLevelIdFromUnit` at ordinal 2000
* `GetLevelIdFromRoomContext` at ordinal 2001
* `GetItemHandednessForUnit` at ordinal 2002
* `CanEquipItemPair` at ordinal 2003
* `GenerateUnitCastId` at ordinal 2004
* `SetUnitCastId` at ordinal 2005
* `TryGetMonumodConstant` at ordinal 2006
* `CastAmplifyDamage` at ordinal 2007
* `GetActFromLevelId` at ordinal 2008
* `PlaceOutdoorPresetGroup` at ordinal 2009 (target-specific)
* `GetNamespacedStringIdOrDefault` at ordinal 2010
* `GetNamespacedStringById` at ordinal 2011

The level helpers return zero for a null pointer or an object with no current
level. `GetItemHandednessForUnit` returns a named handedness value. It treats a
null or non-item pointer as one-handed. `CanEquipItemPair` accepts a missing item
because one item cannot cause a pair conflict. Its optional flag enables the
standard 3.2 CharStats off-hand rule.

`GenerateUnitCastId` returns `UINT32_MAX` for a null game. Otherwise it advances
the game's cast-group counter and wraps `0x7FFFFFFE` to `1`. `SetUnitCastId`
does nothing for a null unit. Custom missile and skill handlers can use these
helpers for D2R's normal next-hit-delay grouping.

`TryGetMonumodConstant` copies one signed `monumod.constants` value for a game
version. It returns false if the version, table, row, or output is invalid.
`CastAmplifyDamage` applies the retail 3.2 Cursed modifier. Rows 34 and 35 choose
the normal and alternate chance. Monster flags decide whether it can run, then
D2R's normal radius function applies the curse. Its game and unit arguments must
be matching live objects. Passing null does nothing.

`GetActFromLevelId` takes a game version (`GameVersionClassic`, `GameVersionLod`,
or `GameVersionRotw`) and a level ID. It returns the zero-based act from the
`Act` column of the `Levels` table, so act I is 0. It returns 0 for an invalid
level ID or act. It reads the data tables. Call it on the game thread while the
tables are loaded, for example from a game callback.

`PlaceOutdoorPresetGroup` tries to place one outdoor preset at a random free
position of a level that the game is building. Its arguments are the game
version, the DRLG level, the `LvlPrest` row, the variant, and the native offset
and flags values for the fit check. It returns 1 when it placed the preset and 0
when no position fits. Call it only on the thread that builds this level, while
the level's outdoor grids exist. A null level or layout stops the process. This
function is target-specific: its arguments follow the current game build.

`GetNamespacedStringIdOrDefault` returns the string number of a key, such as
`d2r:Key` or `my_mod:Key`. A key without a namespace uses `d2r`. If the key is
empty, its `data` is null, or no string table defines it, the function returns
your `missing` value. Pass the key as a `StringView`: `data` points to the
characters and `size` is the length in bytes, without a terminating NUL.
`GetNamespacedStringById` returns the text of a string number, or the game's
missing-string text. Call both functions on the game thread after the string
tables are loaded. Copy the returned text if you need it later. It stays valid
only until the next string table reload.

In this example, `getStringIdOrDefault` (type `GetNamespacedStringIdOrDefaultFn`)
and `getStringById` (type `GetNamespacedStringByIdFn`) are the functions at
ordinals 2010 and 2011 of `D2RCore.dll`:

```cpp
using namespace D2RL::Reimplementations;
const StringView key { "my_mod:Greeting", 15 };
const uint16_t   id   = getStringIdOrDefault(&key, 0);
const char*      text = getStringById(id);
```

Every other non-null argument must point to the right live D2R object. Call these
functions only from a game callback where that object is valid. They cannot make
an old or guessed address safe.

The `data-tables` sample shows the safer service-based path. It registers a
custom TXT file and its compiled layout, logs the custom rows after each load,
reads the RotW `Levels` table, and finds level 124.

## License

The SDK is MIT licensed. You can use it for open-source or closed-source
plugins. See `LICENSE`.

This SDK is not affiliated with, endorsed by, or sponsored by Blizzard Entertainment. Diablo and Diablo II: Resurrected are trademarks or registered trademarks of Blizzard Entertainment.
