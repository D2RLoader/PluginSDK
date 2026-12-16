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
See [SDK and ABI Versioning](https://wiki.d2rloader.net/en/sdk/versioning).

## What plugins can rely on

SDK updates keep public services, documented D2RCore exports, and documented
behavior compatible. The release notes explain any approved break and tell
authors what they need to change. The promise does not cover native hooks at
game addresses, private exports, or game structure layouts.

Each SDK release adds a contract file at `abi/<version>.json` and a test plugin
at `tests/probes/v<version>/`. The contract records the public binary layout and
the files of the test plugin so later releases can check them.

## Documentation

The guides and the API reference are on the [D2RLoader Wiki](https://wiki.d2rloader.net/en/sdk).

| Page | What it covers |
|-|-|
| [Getting started](https://wiki.d2rloader.net/en/sdk/getting-started) | The header map, the CMake setup, the embedded config, the required exports, and the build of the examples. |
| [Load a Plugin](https://wiki.d2rloader.net/en/sdk/loading-plugins) | The plugin folders, how Windows finds the imports of a plugin, the plugin roles, and the trust prompt for mod plugins. |
| [SDK and ABI Versioning](https://wiki.d2rloader.net/en/sdk/versioning) | The SDK release, the plugin ABI, the service ABI numbers, and the field checks. |
| [SDK changes](https://wiki.d2rloader.net/en/sdk/changes) | What each SDK release added or renamed. |
| [Services](https://wiki.d2rloader.net/en/sdk/guides) | How to query a service, how to run work at the right time, and one guide for each service. |
| [API Reference](https://wiki.d2rloader.net/en/sdk/api) | Each function, struct, enum, and callback type, generated from the comments in the headers. |
| [Low-Level D2RCore Access](https://wiki.d2rloader.net/en/sdk/advanced/core-exports) | The D2RCore exports, for plugins that need live D2R objects. Most plugins do not need them. |

The guides can receive community edits. The API reference pages are generated
from the headers. To correct an API page, change the comment in the header.

## Requirements

* Windows x64
* CMake 3.29+
* MSVC or clang-cl
* D2RLoader with plugin ABI 5 support and the services your plugin requires

The SDK tests also need Node.js with TypeScript support and Clang on `PATH`.
Run them from an x64 MSVC developer shell so Clang can find the C++ headers.

## Quick Start

Add the SDK to your build and link your plugin to the SDK target:

```cmake
add_subdirectory(path/to/D2RLoader-PluginSDK)

add_library(MyPlugin SHARED my_plugin.cpp my_plugin.rc)
target_link_libraries(MyPlugin PRIVATE D2RLPlugin::D2RLPlugin)
```

Then include:

```cpp
#include <D2RLPlugin/api.h>
```

At minimum, a DLL plugin must:

* embed the D2RLoader plugin manifest resource
* export `D2RLoaderGetPluginInfo`
* export `D2RLoaderLoadPlugin`

Export `D2RLoaderUnloadPlugin` when the plugin has cleanup to do. The
[hello console example](examples/hello-console) is the smallest complete plugin.
[Getting started](https://wiki.d2rloader.net/en/sdk/getting-started) explains
each step, the installed package, and the embedded default config.

Put the built DLL in `<game>/d2rloader/plugins/`, or in
`<game>/mods/<mod>/d2rloader/plugins/` for a plugin of one mod.

## Examples

Build every example from the SDK root:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

[examples/README.md](examples/README.md) describes each example and lists which
example uses which service. The folders:

| Topic | Examples |
|-|-|
| Start | [hello-console](examples/hello-console), [config-file](examples/config-file) |
| Game data | [data-tables](examples/data-tables), [gameplay-lifecycle](examples/gameplay-lifecycle), [game-rules](examples/game-rules), [stats](examples/stats), [combat](examples/combat) |
| Items | [item-transaction](examples/item-transaction), [item-interactions](examples/item-interactions) |
| UI and input | [ui-panel](examples/ui-panel), [dropdown](examples/dropdown), [widget-localization](examples/widget-localization), [input-action](examples/input-action), [shared-events](examples/shared-events), [chat-command](examples/chat-command) |
| Network | [network-ping](examples/network-ping), [client-commands](examples/client-commands), [client-command-wrapper](examples/client-command-wrapper), [server-commands](examples/server-commands), [server-command-wrapper](examples/server-command-wrapper), [https](examples/https) |
| Patches | [patching](examples/patching), [json-patches](examples/json-patches) |

## License

The SDK is MIT licensed. You can use it for open-source or closed-source
plugins. See `LICENSE`.

This SDK is not affiliated with, endorsed by, or sponsored by Blizzard Entertainment. Diablo and Diablo II: Resurrected are trademarks or registered trademarks of Blizzard Entertainment.
