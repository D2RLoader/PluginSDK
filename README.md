# D2RLoader Plugin SDK

Build a Windows x64 DLL plugin with the public C++20 headers and CMake target.
You do not need D2RLoader's internal code.

**SDK 0.6.0 | Plugin ABI 5 | New features require D2RLoader 1.4.2 or newer**

## Start here

1. [Build hello-console](examples/README.md#build-your-first-plugin) and run
   `hello-plugin` in the D2RLoader console. It prints a greeting.
2. Read the [exports and command](examples/hello-console/hello_console_plugin.cpp)
   and the [manifest](examples/hello-console/hello_console_plugin.rc). Keep both
   source files when you start your own plugin.
3. [Show settings](examples/README.md#show-settings) with `config-file-sample`.
   Edit the TOML file while the game runs. The plugin logs the new values.
4. [Remember Strength](examples/README.md#remember-strength) with `character-journal`.
   Save and exit, then join again to compare the current and previous values.

[Choose from 25 examples](examples/README.md#choose-an-example). Each entry tells
you where it runs, how to trigger it and what to expect. See also
[the optional renderer](examples/README.md#draw-with-dear-imgui),
[JSON without a DLL](examples/README.md#patches) and
[which 1.4.2 features the samples use](examples/README.md#six-features-in-142).

## Use the SDK in your project

Use CMake 3.29 or newer, MSVC or clang-cl, and the Windows resource compiler.
In a CMake project with C++ and RC enabled, add the SDK source:

```cmake
add_subdirectory(path/to/D2RLoader-PluginSDK)
```

If you installed the SDK, use `find_package(D2RLPlugin 0.6.0 REQUIRED)` instead.
The install provides the headers and CMake package. The examples are in the
source tree. With either setup, link the same target:

```cmake
add_library(MyPlugin SHARED my_plugin.cpp my_plugin.rc)
target_link_libraries(MyPlugin PRIVATE D2RLPlugin::D2RLPlugin)
```

Include `<D2RLPlugin/api.h>`. Embed the manifest in the DLL. Export
`D2RLoaderGetPluginInfo` and `D2RLoaderLoadPlugin`. Export `D2RLoaderUnloadPlugin`
if your plugin has cleanup to do. See [Getting started](https://wiki.d2rloader.net/en/sdk/getting-started)
and [Load a Plugin](https://wiki.d2rloader.net/en/sdk/loading-plugins).

## Compatibility

The SDK version identifies the headers and tools. The plugin ABI describes
how the DLL and loader exchange data and make calls. D2RLoader 1.4.2 accepts
ABI 2 through 5 at the version check. The manifest and `PluginInfo` must agree.
Other load checks still apply. Query each service, check the field size and
check the function pointer before using an optional feature.

Version 0.6.0 changes some C++ names. For example, replace
`Overlay::Result::LimitExceeded` with `Overlay::Result::LimitReached`.
The installed 0.6 package does not satisfy a request for 0.5.0 or earlier.
See [SDK changes](https://wiki.d2rloader.net/en/sdk/changes) and
[SDK and ABI Versioning](https://wiki.d2rloader.net/en/sdk/versioning).

Compatibility covers public services, documented D2RCore exports and documented
behavior. Release notes explain approved breaks. Native hooks at game addresses,
private exports and game layouts are outside that promise. Each release records
its binary contract in `abi/<version>.json` and its probe in `tests/probes/v<version>/`.

## Documentation and license

Did your plugin write to a skill, missile, object or monster AI function table?
See [Migrating from native function tables](https://wiki.d2rloader.net/en/sdk/guides/function-tables).

The [SDK wiki](https://wiki.d2rloader.net/en/sdk) has [service guides](https://wiki.d2rloader.net/en/sdk/guides),
the [API reference](https://wiki.d2rloader.net/en/sdk/api) and
[low-level D2RCore access](https://wiki.d2rloader.net/en/sdk/advanced/core-exports).
Edit guides on the wiki. Correct the generated reference in the header comments.

The [MIT license](LICENSE) permits open-source and closed-source plugins.
This SDK is not affiliated with, endorsed by, or sponsored by Blizzard Entertainment.
Diablo and Diablo II: Resurrected are trademarks or registered trademarks of Blizzard Entertainment.
