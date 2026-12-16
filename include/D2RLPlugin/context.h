#pragma once

#include <D2RLPlugin/console.h>
#include <D2RLPlugin/hooks.h>
#include <D2RLPlugin/lifecycle.h>
#include <D2RLPlugin/patching.h>
#include <D2RLPlugin/plugin_files.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

using LogFn           = void(__cdecl*)(const PluginContext* ctx, const char* message) noexcept;
using EnsureConfigFn  = bool(__cdecl*)(const PluginContext* ctx, const char* defaultToml) noexcept;
using ReadConfigFn    = bool(__cdecl*)(const PluginContext* ctx, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using WriteConfigFn   = bool(__cdecl*)(const PluginContext* ctx, const char* tomlText) noexcept;
/// Supplies the plugin information before D2RLoader decides whether to load the plugin.
///
/// D2RLoader calls the D2RLoaderGetPluginInfo export before game initialization.
/// @return Plugin information, or null to decline loading. Keep the structure and its strings valid through load.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.2.0
using GetPluginInfoFn = const PluginInfo*(__cdecl*)() noexcept;
/// Initializes a plugin after D2RLoader accepts its information and prepares its context.
///
/// D2RLoader calls the D2RLoaderLoadPlugin export before game initialization.
/// @param ctx The non-null context for this plugin. Use the same pointer when calling the SDK.
/// @return True if initialization succeeded and D2RLoader can finish loading the plugin. False aborts the load.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.2.0
using LoadPluginFn    = bool(__cdecl*)(const PluginContext* ctx) noexcept;
/// Lets the plugin release its resources when D2RLoader unloads it. The D2RLoaderUnloadPlugin export is optional.
///
/// D2RLoader calls it on the startup thread if it cannot finish a load after D2RLoaderLoadPlugin succeeded.
/// During explicit D2RCore unload, it runs on the thread that detaches D2RCore. Process termination skips this call.
/// Before the call, D2RLoader removes the hooks of the plugin and restores its patches. The plugin does not restore
/// them in this function.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.2.0
using UnloadPluginFn  = void(__cdecl*)() noexcept;

// apiSize lets plugins check which API fields are available.
struct PluginApi {
	uint32_t                 apiSize;
	uint32_t                 reserved0;
	/// Writes an informational entry to the plugin log.
	/// @param ctx The plugin context. A null context or a context without a log has no effect.
	/// @param message A null-terminated string. Null writes an empty message. Long entries are truncated.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	LogFn                    logInfo;
	/// Writes a warning entry to the plugin log.
	/// @param ctx The plugin context. A null context or a context without a log has no effect.
	/// @param message A null-terminated string. Null writes an empty message. Long entries are truncated.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	LogFn                    logWarn;
	/// Writes an error entry to the plugin log.
	/// @param ctx The plugin context. A null context or a context without a log has no effect.
	/// @param message A null-terminated string. Null writes an empty message. Long entries are truncated.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	LogFn                    logError;
	/// Creates the plugin config file if it is missing. It leaves an existing file unchanged.
	///
	/// D2RLoader uses the config path for the plugin's load scope. If creating the file changes multiplayer
	/// compatibility, an active TCP/IP host must start a new game before accepting more players.
	/// @param ctx The plugin context. It must contain a config path and must not be null.
	/// @param defaultToml Null-terminated TOML text for a new file. Null creates an empty file.
	/// @return True if the file exists or D2RLoader writes it. False if the context has no usable config path,
	/// D2RLoader cannot create the parent directory, or it cannot write the file.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	EnsureConfigFn           ensureConfig;
	/// Reads the plugin config file as text. D2RLoader requires two consecutive reads to match.
	///
	/// If you validate the whole file, allow the reserved [d2rl] table. D2RLoader reads the list of settings to
	/// compare in TCP/IP games from the embedded defaults, not from this copy of the file.
	///
	/// To ask for the buffer size, pass null for output and provide requiredSize. This first call returns false.
	/// @param ctx The plugin context. It must contain a config path and must not be null.
	/// @param output Receives the file text and a final null character. It may be null to ask for the size.
	/// @param outputSize The buffer size in bytes, including space for the final null character.
	/// @param requiredSize Receives the required size in bytes, including the final null character.
	/// It may be null. D2RLoader sets it after reading the file, even if output is null or too small.
	/// @return True if D2RLoader copies the text. False if there is no usable path, the file is missing, a read
	/// fails, the file exceeds 1 MiB, the two reads differ, or output is null or too small.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	ReadConfigFn             readConfig;
	/// Writes the full plugin config file. It replaces the contents of an existing file.
	///
	/// A true result confirms the write. It does not confirm that the text is valid TOML. If the write changes
	/// multiplayer compatibility, an active TCP/IP host must start a new game before accepting more players.
	/// @param ctx The plugin context. It must contain a config path and must not be null.
	/// @param tomlText Null-terminated TOML text. Null writes an empty file.
	/// @return True if D2RLoader writes the file. False if the context has no usable config path, D2RLoader cannot
	/// create the parent directory, or it cannot write the file.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	WriteConfigFn            writeConfig;
	/// Replaces bytes in the loaded D2R.exe image after checking their current values.
	///
	/// D2RLoader applies this change immediately. A failed write or restore can leave changed bytes in memory.
	/// The call fails when the range overlaps a change of another plugin that D2RLoader tracks. D2RLoader restores
	/// the bytes when the plugin unloads, before it calls D2RLoaderUnloadPlugin. Prefer MutationService: a transaction
	/// gives the reason of a refusal.
	/// @param ctx The plugin context. It must not be null. D2RLoader needs its plugin ID to record the patch.
	/// @param rva The byte offset from the base of D2R.exe. The range must not overlap the relay section.
	/// @param expected The current bytes to match. This buffer must not be null.
	/// @param expectedSize The number of expected bytes. It must equal size.
	/// @param bytes The replacement bytes. This buffer must not be null.
	/// @param size The number of bytes to replace. It must be greater than zero.
	/// @return True if D2RLoader writes and records the patch. False if the range is invalid or overlaps the relay
	/// section, bytes or expected is null, the sizes differ, D2RLoader cannot compare the bytes, the bytes differ,
	/// or D2RLoader cannot write or record the patch. If recording fails, D2RLoader tries to restore the expected bytes.
	/// Inside D2RLoaderUnloadPlugin, D2RLoader accepts no new patch: the call returns true without a write when the
	/// image has the requested bytes already, and false in each other case.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	PatchBytesFn             patchBytes;
	/// Fills a range in the loaded D2R.exe image with one byte value after checking the current bytes.
	///
	/// D2RLoader applies this change immediately. A failed write or restore can leave changed bytes in memory.
	/// The call fails when the range overlaps a change of another plugin that D2RLoader tracks. D2RLoader restores
	/// the bytes when the plugin unloads, before it calls D2RLoaderUnloadPlugin. Prefer MutationService: a transaction
	/// gives the reason of a refusal.
	/// @param ctx The plugin context. It must not be null. D2RLoader needs its plugin ID to record the patch.
	/// @param rva The byte offset from the base of D2R.exe. The range must not overlap the relay section.
	/// @param expected The current bytes to match. This buffer must not be null.
	/// @param expectedSize The number of expected bytes. It must equal size.
	/// @param value The byte value to write at each offset.
	/// @param size The number of bytes to fill. It must be greater than zero.
	/// @return True if D2RLoader writes and records the patch. False if the range is invalid or overlaps the relay
	/// section, expected is null, the sizes differ, D2RLoader cannot prepare or compare the bytes, the bytes differ,
	/// or D2RLoader cannot write or record the patch. If recording fails, D2RLoader tries to restore the expected bytes.
	/// Inside D2RLoaderUnloadPlugin, D2RLoader accepts no new patch: the call returns true without a write when the
	/// image has the requested bytes already, and false in each other case.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	PatchFillFn              patchFill;
	/// Writes an integer to the loaded D2R.exe image after checking the current bytes.
	///
	/// D2RLoader applies this change immediately. A failed write or restore can leave changed bytes in memory.
	/// The call fails when the range overlaps a change of another plugin that D2RLoader tracks. D2RLoader restores
	/// the bytes when the plugin unloads, before it calls D2RLoaderUnloadPlugin. Prefer MutationService: a transaction
	/// gives the reason of a refusal.
	/// @param ctx The plugin context. It must not be null. D2RLoader needs its plugin ID to record the patch.
	/// @param rva The byte offset from the base of D2R.exe. The range must not overlap the relay section.
	/// @param expected The current bytes to match. This buffer must not be null.
	/// @param expectedSize The number of expected bytes. It must equal size.
	/// @param value The integer to write. D2RLoader writes its low size bytes in little-endian order.
	/// @param size The number of bytes to write: 1, 2, 4, or 8.
	/// @return True if D2RLoader writes and records the patch. False if size is unsupported, the range is invalid
	/// or overlaps the relay section, expected is null, the sizes differ, D2RLoader cannot compare the bytes, the
	/// bytes differ, or D2RLoader cannot write or record the patch. If recording fails, D2RLoader tries to restore
	/// the expected bytes.
	/// Inside D2RLoaderUnloadPlugin, D2RLoader accepts no new patch: the call returns true without a write when the
	/// image has the requested bytes already, and false in each other case.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	PatchWriteFn             patchWrite;
	/// Writes a relative jump or call with a signed 32-bit displacement after checking the current bytes.
	///
	/// D2RLoader applies this change immediately. It fills any bytes after the five-byte instruction with NOPs.
	/// A failed write or restore can leave changed bytes in memory.
	/// The call fails when the range overlaps a change of another plugin that D2RLoader tracks. D2RLoader restores
	/// the bytes when the plugin unloads, before it calls D2RLoaderUnloadPlugin. Prefer MutationService: a transaction
	/// gives the reason of a refusal.
	/// @param ctx The plugin context. It must not be null. D2RLoader needs its plugin ID to record the patch.
	/// @param rva The byte offset from the base of D2R.exe. The range must not overlap the relay section.
	/// @param expected The current bytes to match. This buffer must not be null.
	/// @param expectedSize The number of expected bytes. It must equal size.
	/// @param targetRva The target as a byte offset from the base of D2R.exe: an address inside D2R.exe and outside
	/// the relay section, or a function in the module of the calling plugin (its address minus the base of D2R.exe).
	/// For a plugin function D2RLoader makes the relay slot, and the slot counts toward the limit of 256.
	/// @param size The number of bytes to replace, including any NOPs. It must be at least 5.
	/// @param kind Jump or Call.
	/// @return True if D2RLoader writes and records the patch. False if kind is invalid, size is below 5, the source
	/// range or target is invalid or overlaps the relay section, the target is out of reach, expected is null, the
	/// sizes differ, D2RLoader cannot prepare or compare the bytes, the bytes differ, or D2RLoader cannot write or
	/// record the patch. If recording fails, D2RLoader tries to restore the expected bytes.
	/// Inside D2RLoaderUnloadPlugin, D2RLoader accepts no new patch, and the call returns false.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	PatchRel32Fn             patchRel32;
	uintptr_t                reserved[4];
	/// Compares bytes in the loaded D2R.exe image with the expected bytes. It does not change memory.
	/// @param ctx The plugin context for logging. It may be null.
	/// @param rva The byte offset from the base of D2R.exe.
	/// @param expected The bytes to match. This buffer must not be null.
	/// @param expectedSize The number of bytes to compare. It must be greater than zero.
	/// @return True if all bytes match. False if the range is invalid, expected is null, D2RLoader cannot compare
	/// the bytes, or the bytes differ.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	CheckExpectedBytesFn     checkExpectedBytes;
	uintptr_t                reserved2[4];
	/// Registers a command for the D2R console. Local commands run in the local console, and a TCP/IP client can
	/// send a remote-enabled command to its host.
	///
	/// During loading, call from the plugin's load callback. D2RLoader saves the request and tries to register it
	/// after the plugin becomes active. A true result at load time does not confirm that the console accepted it.
	/// After loading, register on the UI thread that owns the local console. Do not register while the host game
	/// thread dispatches a remote console command. D2RLoader does not check the calling thread.
	/// @param ctx The plugin context. It must not be null. D2RLoader must know this plugin.
	/// @param command The registration. It must not be null. Set registrationSize to at least
	/// ConsoleCommandRegistrationRequiredSize. Use a non-null callback and a null-terminated name of 1 to 64 bytes
	/// with no ASCII whitespace. Separate aliases with commas or ASCII whitespace. Names and aliases ignore ASCII
	/// case. Description, usage, aliases, and userData may be null. The console reads up to 512 bytes of description,
	/// 256 bytes of usage, and 512 bytes of aliases. D2RLoader copies the text and keeps the callback and userData
	/// pointers. Keep them valid while the command can run.
	/// @return True if D2RLoader saves the request during load or registers it after load. False if the registration
	/// is null or too small, the name is null or empty, the callback is null, D2RLoader cannot find the plugin or
	/// save the request, the console rejects a name or alias that is invalid or conflicts with a command or variable,
	/// or the console cannot register the command because of an exception.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	RegisterConsoleCommandFn registerConsoleCommand;
	/// Writes a message to the local D2R console. It does nothing if the console does not exist.
	///
	/// D2RLoader does not check the calling thread and does not queue the message. From another thread, queue a UI task
	/// with ThreadService and write the message there.
	/// @param ctx The plugin context. D2RLoader ignores it, so it may be null.
	/// @param message A null-terminated string. Null and empty strings have no effect. A newline starts a new line.
	/// @param kind The message kind. An unknown value is treated as Output.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.2.0
	WriteConsoleMessageFn    writeConsoleMessage;
	/// Installs an inline hook in the loaded D2R.exe image after checking the current bytes.
	///
	/// The plugin must opt in with PluginFlags::NativeHooks. During loading, call from the plugin's load callback.
	/// The hook runs where the game calls the hooked code. D2RLoader removes tracked hooks during plugin shutdown.
	///
	/// The call fails inside a function that D2RLoader replaced. A hook at the start of a native function shares
	/// the function with the hooks and wraps of other plugins. The original output is null after a failure. Prefer
	/// MutationService: stageFunctionWrap, stageSiteHook, or stageInlineHook give the reason of a refusal.
	/// @param ctx The plugin context. It must not be null. D2RLoader must know this plugin.
	/// @param hook The registration. It must not be null. Set registrationSize to at least
	/// InlineHookRegistrationRequiredSize. Set rva to a byte offset inside D2R.exe, outside the relay section.
	/// Provide non-null expected bytes, a nonzero expectedSize in bytes, and a non-null target function.
	/// Set original to a writable pointer if you need to call the original function. Otherwise, it may be null.
	/// D2RLoader uses the original field only if registrationSize includes it.
	/// @return True if D2RLoader enables and records the hook. False if the registration is invalid, D2RLoader
	/// cannot find the plugin, NativeHooks is not set, the range is invalid or overlaps the relay section,
	/// D2RLoader cannot compare the bytes, the bytes differ, or D2RLoader cannot initialize the hook system,
	/// create, enable, or record the hook, or catches an error while installing it.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	InstallInlineHookFn      installInlineHook;
	uintptr_t                reserved3[4];
	/// Gets a D2RLoader service table by ID and exact ABI version.
	///
	/// D2RLoader owns the table. Do not change or free it. Check the table size before using fields that may be
	/// absent. A query can also succeed during plugin cleanup. Each function in the table has its own call rules.
	///
	/// For UnknownService, UnsupportedVersion or Unavailable during load or while the plugin is active, check
	/// d2rloader.log for the reason and the supported ABI version if known. Each time the plugin loads, D2RLoader
	/// logs the first 32 distinct combinations of service ID, requested ABI version and result once each.
	/// The next distinct refusal triggers one summary.
	/// @param context The plugin context. It must not be null.
	/// @param serviceId The requested service ID.
	/// @param serviceVersion The requested service ABI version. It must match exactly.
	/// @param service Receives the table pointer. It must be writable and must not be null.
	/// D2RLoader clears it before checking the plugin, service ID, or version.
	/// @retval Success service receives the table pointer.
	/// @retval UnknownService D2RLoader does not recognize serviceId.
	/// @retval UnsupportedVersion D2RLoader knows the service, but serviceVersion does not match its ABI version.
	/// @retval Unavailable The service does not provide a table in the current runtime mode.
	/// @retval OwnerInactive D2RLoader cannot obtain access to the plugin. It must be loading, active, faulted, or closing.
	/// @retval InvalidArgument context or service is null, service is not writable, or D2RLoader caught a fault.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	QueryServiceFn           queryService;
	/// Copies a storage or save directory path. The first successful request for PluginData or Cache creates the directory.
	///
	/// PluginData and Cache use the game directory, then d2rloader, then plugin-data or cache, then the active mod name
	/// or vanilla, then the plugin ID. The plugin's load scope does not change these paths.
	/// @param context The plugin context. It must not be null.
	/// @param kind The directory to resolve.
	/// @param buffer Receives the path including its final null character. Pass null with zero capacity to ask for the size.
	/// @param capacity The buffer capacity in wchar_t characters, including space for the final null character.
	/// @param requiredSize Receives the required capacity in characters. It must not be null.
	/// @retval Success D2RLoader copied the path.
	/// @retval BufferTooSmall The required capacity was returned, but no path was copied and no directory was created.
	/// @retval Unavailable D2RLoader could not resolve or create the directory.
	/// @retval InvalidArgument An argument is null where it is required, or kind is unknown.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Storage::GetPathFn getStoragePath;
	/// Reads one typed value from the plugin's TOML file.
	///
	/// Each dot separates two names. Match the case of every table and key. Rules.Game.Count, Rules.game.Count and
	/// Rules.Game.count are different settings. A quoted name that contains a dot is not a nested path.
	///
	/// D2RLoader reserves the [d2rl] table. In a Shared plugin's embedded defaults, set match to an array of up to
	/// 64 unique, case-sensitive paths to settings in those defaults. For example, match = ["rules.enabled"] makes
	/// D2RLoader compare the value of rules.enabled on the TCP/IP host and client. It does not copy the value.
	/// A missing list selects no settings. An invalid list does not prevent the plugin from loading. When D2RLoader
	/// checks compatibility, it logs a warning and leaves the comparison unverified.
	///
	/// The comparison uses the embedded default if the exact path is missing from the file or has a different TOML type.
	/// This call reads the file itself, including [d2rl]. It does not substitute the embedded default.
	/// @param context The plugin context. It must not be null.
	/// @param key A null-terminated path of fewer than 1 MiB. Use bare TOML keys. A single key addresses the root.
	/// @param type The requested type. Number accepts a TOML float or integer.
	/// @param value The output structure and, for Text, its buffer. It must not be null.
	/// @retval Success D2RLoader copied the value.
	/// @retval NotFound The config file or key is missing.
	/// @retval TypeMismatch The stored value has a different type. An array such as d2rl.match is not a scalar.
	/// @retval BufferTooSmall Value::textSize received the required size, but no text was copied.
	/// @retval Unavailable D2RLoader could not read a stable, valid TOML file.
	/// @retval InvalidArgument The context, key, type, or value structure is invalid.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Config::ReadValueFn readConfigValue;
	/// Writes one typed value to the plugin's TOML file. It creates the file, table, or key if missing.
	///
	/// This uses the same file as writeConfig, including the mod-scoped config file. An existing key keeps its line
	/// position and trailing comment. If a change affects multiplayer compatibility, you may need to start a new game
	/// before more players can join.
	/// Match the case of every table and key. Writing Count does not replace count. A Number write needs a TOML float
	/// if the key already exists, even though a Number read also accepts an integer.
	/// @param context The plugin context. It must not be null.
	/// @param key A null-terminated path under 1 MiB. Separate bare TOML names with dots. One name selects a root key.
	/// @param type The type to write.
	/// @param value The input structure. It must not be null.
	/// @retval Success The file has the requested value.
	/// @retval TypeMismatch The key already has a different type. The file is unchanged.
	/// @retval Unavailable D2RLoader could not read or write the config file, or the edit would make the TOML invalid.
	/// @retval InvalidArgument The context, key, type, or input value is invalid.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Config::WriteValueFn writeConfigValue;
	/// Registers a listener for changes to the plugin's config file.
	///
	/// A registration made during load starts when the plugin becomes active. D2RLoader delivers notices from the frame
	/// pump, never inside the write call. It checks for external changes at most once every 500 ms. D2RLoader removes
	/// the listener after its third fault.
	/// @param context The plugin context. It must not be null.
	/// @param listener The registration. Keep its callback and userData valid while the listener can run.
	/// @param handle Receives the listener handle. It must not be null.
	/// @retval Success D2RLoader registered the listener and returned its handle.
	/// @retval Unavailable D2RLoader could not access the config path or retain the registration.
	/// @retval InvalidArgument A pointer is null, or the registration is invalid.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Config::RegisterConfigChangedListenerFn registerConfigChangedListener;
	/// Removes a config listener. It waits for a running callback on another thread before returning.
	/// @param context The plugin context. It must not be null.
	/// @param handle The handle from registerConfigChangedListener. It must not be zero.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound This plugin has no listener with that handle.
	/// @retval InvalidArgument The context is null or the handle is zero.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Config::UnregisterConfigChangedListenerFn unregisterConfigChangedListener;
	/// Reads a scalar D2RLoader setting in force after D2RLoader applies the global and mod settings.
	///
	/// Of the 21 rules in GameRules::Rule, this call reads only d2rcore.game_rules.death_gold_loss_percent,
	/// d2rcore.game_rules.carried_gold_limit and d2rcore.game_rules.personal_stash_gold_limit. Use Integer for all three.
	/// Other core settings in the same section, such as shared_stash_gold_per_tab, are separate from these 21 rules.
	/// Use GameRuleService::getGameRule for any of the 21 rules. A client in a joined game reads the host's value.
	/// @param context The plugin context. It must not be null.
	/// @param key The null-terminated section and key, joined by a dot. Use the exact case and fewer than 1 MiB.
	/// @param type Use Bool for a boolean, Integer for an integer or port, and Text for a string or named option.
	/// @param value The output structure and, for Text, its buffer. It must not be null.
	/// @retval Success D2RLoader copied the setting. Named options use their TOML spelling.
	/// @retval NotFound This call does not support the key. This includes the other 18 rules and the plugin load order.
	/// @retval TypeMismatch The setting does not have the requested type.
	/// @retval BufferTooSmall Value::textSize received the required size, but no text was copied.
	/// @retval Unavailable D2RLoader could not prepare the result.
	/// @retval InvalidArgument The context, key, type, or value structure is invalid.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Config::GetLoaderSettingFn getLoaderSetting;
};

inline constexpr uint32_t PluginApiV2Size           = static_cast<uint32_t>(offsetof(PluginApi, queryService));
inline constexpr uint32_t PluginApiQueryServiceSize = static_cast<uint32_t>(offsetof(PluginApi, queryService) + sizeof(QueryServiceFn));
inline constexpr uint32_t PluginApiSize             = static_cast<uint32_t>(offsetof(PluginApi, queryService) + sizeof(QueryServiceFn));
inline constexpr uint32_t PluginApiGetStoragePathFieldEnd = offsetof(PluginApi, getStoragePath) + sizeof(Storage::GetPathFn);
inline constexpr uint32_t PluginApiReadConfigValueFieldEnd = offsetof(PluginApi, readConfigValue) + sizeof(Config::ReadValueFn);
inline constexpr uint32_t PluginApiWriteConfigValueFieldEnd = offsetof(PluginApi, writeConfigValue) + sizeof(Config::WriteValueFn);
inline constexpr uint32_t PluginApiRegisterConfigChangedListenerFieldEnd = offsetof(PluginApi, registerConfigChangedListener) + sizeof(Config::RegisterConfigChangedListenerFn);
inline constexpr uint32_t PluginApiUnregisterConfigChangedListenerFieldEnd = offsetof(PluginApi, unregisterConfigChangedListener) + sizeof(Config::UnregisterConfigChangedListenerFn);
inline constexpr uint32_t PluginApiGetLoaderSettingFieldEnd = offsetof(PluginApi, getLoaderSetting) + sizeof(Config::GetLoaderSettingFn);
inline constexpr uint32_t PluginApiFullSize = sizeof(PluginApi);

static_assert(sizeof(void*) == 8);
static_assert(PluginApiV2Size == 216);
static_assert(PluginApiSize == 224);
static_assert(offsetof(PluginApi, getStoragePath) == 224);
static_assert(offsetof(PluginApi, readConfigValue) == 232);
static_assert(offsetof(PluginApi, writeConfigValue) == 240);
static_assert(offsetof(PluginApi, registerConfigChangedListener) == 248);
static_assert(offsetof(PluginApi, unregisterConfigChangedListener) == 256);
static_assert(offsetof(PluginApi, getLoaderSetting) == 264);
static_assert(PluginApiFullSize == 272);

inline auto HasPluginApiField(const PluginApi* api, uint32_t fieldEndOffset) noexcept -> bool {
	return api != nullptr && api->apiSize >= fieldEndOffset;
}

inline auto HasApi(const PluginApi* api) noexcept -> bool {
	return HasPluginApiField(api, PluginApiSize);
}

inline auto ApiLogInfo(const PluginApi* api) noexcept -> LogFn {
	return HasApi(api) ? api->logInfo : nullptr;
}

inline auto ApiLogWarn(const PluginApi* api) noexcept -> LogFn {
	return HasApi(api) ? api->logWarn : nullptr;
}

inline auto ApiLogError(const PluginApi* api) noexcept -> LogFn {
	return HasApi(api) ? api->logError : nullptr;
}

inline auto ApiEnsureConfig(const PluginApi* api) noexcept -> EnsureConfigFn {
	return HasApi(api) ? api->ensureConfig : nullptr;
}

inline auto ApiReadConfig(const PluginApi* api) noexcept -> ReadConfigFn {
	return HasApi(api) ? api->readConfig : nullptr;
}

inline auto ApiWriteConfig(const PluginApi* api) noexcept -> WriteConfigFn {
	return HasApi(api) ? api->writeConfig : nullptr;
}

inline auto ApiPatchBytes(const PluginApi* api) noexcept -> PatchBytesFn {
	return HasApi(api) ? api->patchBytes : nullptr;
}

inline auto ApiPatchFill(const PluginApi* api) noexcept -> PatchFillFn {
	return HasApi(api) ? api->patchFill : nullptr;
}

inline auto ApiPatchWrite(const PluginApi* api) noexcept -> PatchWriteFn {
	return HasApi(api) ? api->patchWrite : nullptr;
}

inline auto ApiPatchRel32(const PluginApi* api) noexcept -> PatchRel32Fn {
	return HasApi(api) ? api->patchRel32 : nullptr;
}

inline auto ApiCheckExpectedBytes(const PluginApi* api) noexcept -> CheckExpectedBytesFn {
	return HasApi(api) ? api->checkExpectedBytes : nullptr;
}

inline auto ApiRegisterConsoleCommand(const PluginApi* api) noexcept -> RegisterConsoleCommandFn {
	return HasApi(api) ? api->registerConsoleCommand : nullptr;
}

inline auto ApiWriteConsoleMessage(const PluginApi* api) noexcept -> WriteConsoleMessageFn {
	return HasApi(api) ? api->writeConsoleMessage : nullptr;
}

inline auto ApiInstallInlineHook(const PluginApi* api) noexcept -> InstallInlineHookFn {
	return HasApi(api) ? api->installInlineHook : nullptr;
}

inline auto ApiQueryService(const PluginApi* api) noexcept -> QueryServiceFn {
	return HasPluginApiField(api, PluginApiQueryServiceSize) ? api->queryService : nullptr;
}

/// Holds the data and API table for one plugin. D2RLoader fills it and passes it to the plugin during load.
///
/// D2RLoader has already accepted abiVersion. Use contextSize to check which fields are present.
/// Keep the original context pointer for SDK calls. The context and its per-plugin strings belong to D2RLoader.
/// @origin d2rloader
/// @since 0.2.0
struct PluginContext {
	/// The number of bytes available in this structure.
	uint32_t         contextSize;
	/// The SDK ABI version that the plugin reported in PluginInfo and D2RLoader accepted.
	uint32_t         abiVersion;
	/// The loader's function table for SDK calls.
	const PluginApi* api;
	/// The global or mod scope from which D2RLoader loaded the plugin.
	LoadScope        loadScope;
	uint32_t         reserved0;
	/// The base address of the loaded D2R.exe image.
	uintptr_t        exeBase;
	/// The null-terminated ID from PluginInfo.
	const char*      pluginId;
	/// The null-terminated name of the active mod, or null when none is active.
	const char*      activeMod;
	/// The active mod's directory as a null-terminated wide string, or null when unavailable.
	const wchar_t*   modDirectory;
	/// The plugin's TOML config path as a null-terminated wide string, or null when unavailable.
	const wchar_t*   pluginConfigPath;
	/// The plugin's log path as a null-terminated wide string, or null when unavailable.
	const wchar_t*   pluginLogPath;
	uintptr_t        reserved[4];
	/// The root directory for this load scope as a null-terminated wide string, or null when unavailable.
	const wchar_t*   scopeRootDirectory;
	/// The directory containing the plugin DLL as a null-terminated wide string, or null when unavailable.
	const wchar_t*   pluginDirectory;
	/// The plugin DLL path as a null-terminated wide string.
	const wchar_t*   pluginPath;
	/// The active mod's D2RLoader support directory as a null-terminated wide string, or null when unavailable.
	const wchar_t*   modSupportDirectory;
	/// The game build version as a null-terminated string, or null when unavailable.
	const char*      buildVersion;
	/// The game build name as a null-terminated string, or null when unavailable.
	const char*      buildName;
	/// The flags that the launcher recorded for this game process.
	uint32_t         runtimeFlags;
	/// The launch platform value that the launcher recorded for this game process.
	uint32_t         launchPlatform;
	/// The mod data version's build number that the launcher recorded for this game process.
	uint32_t         modDataVersionBuild;
	/// The version of the running D2RLoader as one number that a plugin can compare:
	/// major * 65536 + minor * 256 + patch. MakeLoaderVersionNumber builds the same number.
	/// For example, D2RLoader 1.4.1 gives 0x010401. A D2RLoader older than 1.4.1 does not report its version and gives 0.
	/// @since 0.5.0
	uint32_t         loaderVersionNumber;
	/// The version text of the running D2RLoader, for example "1.4.1" or "1.4.1-preview.4".
	/// Use it for a log line or a message, and compare versions with loaderVersionNumber. The text stays valid until the
	/// process ends. A D2RLoader older than 1.4.1 gives null.
	/// @since 0.5.0
	const char*      loaderVersion;
	uintptr_t        reserved2[3];

	[[nodiscard]]
	auto GetApi() const noexcept -> const PluginApi* {
		const auto currentContextSize = static_cast<uint32_t>(sizeof(PluginContext));
		return contextSize >= currentContextSize && HasApi(api) ? api : nullptr;
	}

	[[nodiscard]]
	auto QueryService(ServiceId serviceId, uint32_t serviceVersion, const void** service) const noexcept -> ServiceQueryResult {
		if (service == nullptr) {
			return ServiceQueryResult::InvalidArgument;
		}

		*service                   = nullptr;
		const QueryServiceFn query = ApiQueryService(GetApi());
		return query != nullptr ? query(this, serviceId, serviceVersion, service) : ServiceQueryResult::Unavailable;
	}

	// The pointer type selects the service ID and ABI version. Check the result
	// and the service's available fields before calling its functions.
	template <typename Service>
	[[nodiscard]]
	auto QueryService(const Service** service) const noexcept -> ServiceQueryResult {
		static_assert(!std::is_void_v<Service>);
		if (service == nullptr) {
			return ServiceQueryResult::InvalidArgument;
		}

		*service                        = nullptr;
		const void*              raw    = nullptr;
		const ServiceQueryResult result = QueryService(Service::Id, Service::AbiVersion, &raw);
		if (result == ServiceQueryResult::Success) {
			*service = static_cast<const Service*>(raw);
		}
		return result;
	}

	void LogInfo(const char* message) const noexcept {
		const LogFn log = ApiLogInfo(GetApi());
		if (log != nullptr) {
			log(this, message);
		}
	}

	void LogWarn(const char* message) const noexcept {
		const LogFn log = ApiLogWarn(GetApi());
		if (log != nullptr) {
			log(this, message);
		}
	}

	void LogError(const char* message) const noexcept {
		const LogFn log = ApiLogError(GetApi());
		if (log != nullptr) {
			log(this, message);
		}
	}

	[[nodiscard]]
	auto PatchBytes(uint64_t rva, const void* expected, uint32_t expectedSize, const void* bytes, uint32_t size) const noexcept -> bool {
		const PatchBytesFn patch = ApiPatchBytes(GetApi());
		return patch != nullptr && patch(this, rva, expected, expectedSize, bytes, size);
	}

	[[nodiscard]]
	auto PatchFill(uint64_t rva, const void* expected, uint32_t expectedSize, uint8_t value, uint32_t size) const noexcept -> bool {
		const PatchFillFn patch = ApiPatchFill(GetApi());
		return patch != nullptr && patch(this, rva, expected, expectedSize, value, size);
	}

	[[nodiscard]]
	auto PatchNop(uint64_t rva, const void* expected, uint32_t expectedSize, uint32_t size) const noexcept -> bool {
		return PatchFill(rva, expected, expectedSize, 0x90, size);
	}

	[[nodiscard]]
	auto PatchWrite(uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t value, uint32_t size) const noexcept -> bool {
		const PatchWriteFn patch = ApiPatchWrite(GetApi());
		return patch != nullptr && patch(this, rva, expected, expectedSize, value, size);
	}

	[[nodiscard]]
	auto PatchWriteU8(uint64_t rva, const void* expected, uint32_t expectedSize, uint8_t value) const noexcept -> bool {
		return PatchWrite(rva, expected, expectedSize, value, sizeof(value));
	}

	[[nodiscard]]
	auto PatchWriteU16(uint64_t rva, const void* expected, uint32_t expectedSize, uint16_t value) const noexcept -> bool {
		return PatchWrite(rva, expected, expectedSize, value, sizeof(value));
	}

	[[nodiscard]]
	auto PatchWriteU32(uint64_t rva, const void* expected, uint32_t expectedSize, uint32_t value) const noexcept -> bool {
		return PatchWrite(rva, expected, expectedSize, value, sizeof(value));
	}

	[[nodiscard]]
	auto PatchWriteU64(uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t value) const noexcept -> bool {
		return PatchWrite(rva, expected, expectedSize, value, sizeof(value));
	}

	// Both RVAs must be inside the loaded D2R.exe image.
	// A plugin DLL function or VirtualAlloc relay is not a valid target.
	[[nodiscard]]
	auto PatchRel32(uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size, Rel32PatchKind kind) const noexcept -> bool {
		const PatchRel32Fn patch = ApiPatchRel32(GetApi());
		return patch != nullptr && patch(this, rva, expected, expectedSize, targetRva, size, kind);
	}

	[[nodiscard]]
	auto PatchJmpRel32(uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size = 5) const noexcept -> bool {
		return PatchRel32(rva, expected, expectedSize, targetRva, size, Rel32PatchKind::Jump);
	}

	[[nodiscard]]
	auto PatchCallRel32(uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size = 5) const noexcept -> bool {
		return PatchRel32(rva, expected, expectedSize, targetRva, size, Rel32PatchKind::Call);
	}

	[[nodiscard]]
	auto EnsureConfig(const char* defaultToml = "") const noexcept -> bool {
		const EnsureConfigFn ensure = ApiEnsureConfig(GetApi());
		return ensure != nullptr && ensure(this, defaultToml);
	}

	[[nodiscard]]
	auto ReadConfig(char* output, uint32_t outputSize, uint32_t* requiredSize = nullptr) const noexcept -> bool {
		const ReadConfigFn read = ApiReadConfig(GetApi());
		return read != nullptr && read(this, output, outputSize, requiredSize);
	}

	[[nodiscard]]
	auto WriteConfig(const char* tomlText) const noexcept -> bool {
		const WriteConfigFn write = ApiWriteConfig(GetApi());
		return write != nullptr && write(this, tomlText);
	}

	[[nodiscard]]
	auto CheckExpectedBytes(uint64_t rva, const void* expected, uint32_t expectedSize) const noexcept -> bool {
		const CheckExpectedBytesFn check = ApiCheckExpectedBytes(GetApi());
		return check != nullptr && check(this, rva, expected, expectedSize);
	}

	[[nodiscard]]
	auto RegisterConsoleCommand(ConsoleCommandRegistration command) const noexcept -> bool {
		if (command.registrationSize == 0) {
			command.registrationSize = ConsoleCommandRegistrationSize;
		}

		const RegisterConsoleCommandFn registerCommand = ApiRegisterConsoleCommand(GetApi());
		return registerCommand != nullptr && registerCommand(this, &command);
	}

	[[nodiscard]]
	auto RegisterConsoleCommand(const char* name, ConsoleCommandCallback callback, const char* description = nullptr, void* userData = nullptr) const noexcept -> bool {
		return RegisterConsoleCommand(MakeConsoleCommand(name, callback, description, userData));
	}

	void WriteConsoleMessage(const char* message, ConsoleMessageKind kind = ConsoleMessageKind::Output) const noexcept {
		const WriteConsoleMessageFn write = ApiWriteConsoleMessage(GetApi());
		if (write != nullptr) {
			write(this, message, kind);
		}
	}

	void WriteConsoleDebug(const char* message) const noexcept { WriteConsoleMessage(message, ConsoleMessageKind::Debug); }

	void WriteConsoleWarning(const char* message) const noexcept { WriteConsoleMessage(message, ConsoleMessageKind::Warning); }

	void WriteConsoleError(const char* message) const noexcept { WriteConsoleMessage(message, ConsoleMessageKind::Error); }

	[[nodiscard]]
	auto InstallInlineHook(InlineHookRegistration hook) const noexcept -> bool {
		if (hook.registrationSize == 0) {
			hook.registrationSize = InlineHookRegistrationSize;
		}

		const InstallInlineHookFn install = ApiInstallInlineHook(GetApi());
		return install != nullptr && install(this, &hook);
	}

	[[nodiscard]]
	auto InstallInlineHook(uint64_t rva, const void* expected, uint32_t expectedSize, void* target, void** original = nullptr) const noexcept -> bool {
		return InstallInlineHook(MakeInlineHook(rva, expected, expectedSize, target, original));
	}

	template <typename Function>
	[[nodiscard]]
	auto InstallInlineHook(uint64_t rva, const void* expected, uint32_t expectedSize, Function target, Function* original = nullptr) const noexcept -> bool {
		static_assert(std::is_pointer_v<Function>, "InstallInlineHook target must be a function pointer");
		static_assert(std::is_function_v<std::remove_pointer_t<Function>>, "InstallInlineHook target must be a function pointer");
		void*  originalAddress = nullptr;
		void** originalOutput  = original != nullptr ? &originalAddress : nullptr;
		void*  targetAddress   = reinterpret_cast<void*>(target);
		if (!InstallInlineHook(rva, expected, expectedSize, targetAddress, originalOutput)) {
			return false;
		}

		if (original != nullptr) {
			*original = reinterpret_cast<Function>(originalAddress);
		}
		return true;
	}
};

inline constexpr uint32_t PluginContextSize = static_cast<uint32_t>(sizeof(PluginContext));

inline auto HasContext(const PluginContext* ctx) noexcept -> bool {
	return ctx != nullptr && ctx->contextSize >= PluginContextSize;
}

inline auto GetApi(const PluginContext* ctx) noexcept -> const PluginApi* {
	return HasContext(ctx) ? ctx->GetApi() : nullptr;
}

inline auto QueryService(const PluginContext* ctx, ServiceId serviceId, uint32_t serviceVersion, const void** service) noexcept -> ServiceQueryResult {
	if (ctx == nullptr) {
		if (service != nullptr) {
			*service = nullptr;
		}
		return ServiceQueryResult::InvalidArgument;
	}

	return ctx->QueryService(serviceId, serviceVersion, service);
}

template <typename Service>
inline auto QueryService(const PluginContext* ctx, const Service** service) noexcept -> ServiceQueryResult {
	static_assert(!std::is_void_v<Service>);
	if (ctx == nullptr) {
		if (service != nullptr) {
			*service = nullptr;
		}
		return ServiceQueryResult::InvalidArgument;
	}

	return ctx->QueryService(service);
}

inline auto PatchBytes(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, const void* bytes, uint32_t size) noexcept -> bool {
	return ctx != nullptr && ctx->PatchBytes(rva, expected, expectedSize, bytes, size);
}

inline auto PatchFill(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint8_t value, uint32_t size) noexcept -> bool {
	return ctx != nullptr && ctx->PatchFill(rva, expected, expectedSize, value, size);
}

inline auto PatchNop(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint32_t size) noexcept -> bool {
	return ctx != nullptr && ctx->PatchNop(rva, expected, expectedSize, size);
}

inline auto PatchWrite(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t value, uint32_t size) noexcept -> bool {
	return ctx != nullptr && ctx->PatchWrite(rva, expected, expectedSize, value, size);
}

inline auto PatchWriteU8(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint8_t value) noexcept -> bool {
	return ctx != nullptr && ctx->PatchWriteU8(rva, expected, expectedSize, value);
}

inline auto PatchWriteU16(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint16_t value) noexcept -> bool {
	return ctx != nullptr && ctx->PatchWriteU16(rva, expected, expectedSize, value);
}

inline auto PatchWriteU32(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint32_t value) noexcept -> bool {
	return ctx != nullptr && ctx->PatchWriteU32(rva, expected, expectedSize, value);
}

inline auto PatchWriteU64(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t value) noexcept -> bool {
	return ctx != nullptr && ctx->PatchWriteU64(rva, expected, expectedSize, value);
}

inline auto PatchRel32(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size, Rel32PatchKind kind) noexcept -> bool {
	return ctx != nullptr && ctx->PatchRel32(rva, expected, expectedSize, targetRva, size, kind);
}

inline auto PatchJmpRel32(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size = 5) noexcept -> bool {
	return ctx != nullptr && ctx->PatchJmpRel32(rva, expected, expectedSize, targetRva, size);
}

inline auto PatchCallRel32(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t targetRva, uint32_t size = 5) noexcept -> bool {
	return ctx != nullptr && ctx->PatchCallRel32(rva, expected, expectedSize, targetRva, size);
}

inline auto EnsureConfig(const PluginContext* ctx, const char* defaultToml = "") noexcept -> bool {
	return ctx != nullptr && ctx->EnsureConfig(defaultToml);
}

inline auto ReadConfig(const PluginContext* ctx, char* output, uint32_t outputSize, uint32_t* requiredSize = nullptr) noexcept -> bool {
	return ctx != nullptr && ctx->ReadConfig(output, outputSize, requiredSize);
}

inline auto WriteConfig(const PluginContext* ctx, const char* tomlText) noexcept -> bool {
	return ctx != nullptr && ctx->WriteConfig(tomlText);
}

inline auto CheckExpectedBytes(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize) noexcept -> bool {
	return ctx != nullptr && ctx->CheckExpectedBytes(rva, expected, expectedSize);
}

inline auto RegisterConsoleCommand(const PluginContext* ctx, ConsoleCommandRegistration command) noexcept -> bool {
	return ctx != nullptr && ctx->RegisterConsoleCommand(command);
}

inline auto RegisterConsoleCommand(const PluginContext* ctx, const char* name, ConsoleCommandCallback callback, const char* description = nullptr, void* userData = nullptr) noexcept -> bool {
	return ctx != nullptr && ctx->RegisterConsoleCommand(name, callback, description, userData);
}

inline void WriteConsoleMessage(const PluginContext* ctx, const char* message, ConsoleMessageKind kind = ConsoleMessageKind::Output) noexcept {
	if (ctx != nullptr) {
		ctx->WriteConsoleMessage(message, kind);
	}
}

inline void WriteConsoleDebug(const PluginContext* ctx, const char* message) noexcept {
	WriteConsoleMessage(ctx, message, ConsoleMessageKind::Debug);
}

inline void WriteConsoleWarning(const PluginContext* ctx, const char* message) noexcept {
	WriteConsoleMessage(ctx, message, ConsoleMessageKind::Warning);
}

inline void WriteConsoleError(const PluginContext* ctx, const char* message) noexcept {
	WriteConsoleMessage(ctx, message, ConsoleMessageKind::Error);
}

inline auto InstallInlineHook(const PluginContext* ctx, InlineHookRegistration hook) noexcept -> bool {
	return ctx != nullptr && ctx->InstallInlineHook(hook);
}

inline auto InstallInlineHook(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, void* target, void** original = nullptr) noexcept -> bool {
	return ctx != nullptr && ctx->InstallInlineHook(rva, expected, expectedSize, target, original);
}

template <typename Function>
inline auto InstallInlineHook(const PluginContext* ctx, uint64_t rva, const void* expected, uint32_t expectedSize, Function target, Function* original = nullptr) noexcept -> bool {
	return ctx != nullptr && ctx->InstallInlineHook(rva, expected, expectedSize, target, original);
}

inline auto GetScopeRootDirectory(const PluginContext* ctx) noexcept -> const wchar_t* {
	return HasContext(ctx) ? ctx->scopeRootDirectory : nullptr;
}

inline auto GetPluginDirectory(const PluginContext* ctx) noexcept -> const wchar_t* {
	return HasContext(ctx) ? ctx->pluginDirectory : nullptr;
}

inline auto GetPluginPath(const PluginContext* ctx) noexcept -> const wchar_t* {
	return HasContext(ctx) ? ctx->pluginPath : nullptr;
}

inline auto GetModSupportDirectory(const PluginContext* ctx) noexcept -> const wchar_t* {
	return HasContext(ctx) ? ctx->modSupportDirectory : nullptr;
}

inline auto GetBuildVersion(const PluginContext* ctx) noexcept -> const char* {
	return HasContext(ctx) ? ctx->buildVersion : nullptr;
}

inline auto GetBuildName(const PluginContext* ctx) noexcept -> const char* {
	return HasContext(ctx) ? ctx->buildName : nullptr;
}

inline auto GetRuntimeFlags(const PluginContext* ctx) noexcept -> uint32_t {
	return HasContext(ctx) ? ctx->runtimeFlags : 0;
}

inline auto GetLaunchPlatform(const PluginContext* ctx) noexcept -> uint32_t {
	return HasContext(ctx) ? ctx->launchPlatform : 0;
}

inline auto GetModDataVersionBuild(const PluginContext* ctx) noexcept -> uint32_t {
	return HasContext(ctx) ? ctx->modDataVersionBuild : 0;
}

/// Builds the number that PluginContext::loaderVersionNumber holds for a D2RLoader version.
/// For example, GetLoaderVersionNumber(ctx) >= MakeLoaderVersionNumber(1, 4, 1) is true when the running D2RLoader
/// is version 1.4.1 or newer.
/// @param major The first part of the version.
/// @param minor The second part of the version, 0 to 255.
/// @param patch The third part of the version, 0 to 255.
/// @return major * 65536 + minor * 256 + patch.
/// @since 0.5.0
constexpr auto MakeLoaderVersionNumber(uint32_t major, uint32_t minor, uint32_t patch) noexcept -> uint32_t {
	return (major << 16U) | (minor << 8U) | patch;
}

/// Reads the version number of the running D2RLoader.
/// @param ctx The plugin context. It can be null.
/// @return The number, or 0 when ctx is null or D2RLoader is older than 1.4.1.
/// @since 0.5.0
inline auto GetLoaderVersionNumber(const PluginContext* ctx) noexcept -> uint32_t {
	return HasContext(ctx) ? ctx->loaderVersionNumber : 0;
}

/// Reads the version text of the running D2RLoader.
/// @param ctx The plugin context. It can be null.
/// @return The text, or null when ctx is null or D2RLoader is older than 1.4.1.
/// @since 0.5.0
inline auto GetLoaderVersion(const PluginContext* ctx) noexcept -> const char* {
	return HasContext(ctx) ? ctx->loaderVersion : nullptr;
}

}
