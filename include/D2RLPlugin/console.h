#pragma once

#include <cstddef>
#include <cstdint>

namespace D2R::Game {

struct Client;

}

namespace D2RL {

struct PluginContext;

/// Reports how a console command ran. The plugin returns one of these values from its callback.
/// @origin d2rloader
/// @since 0.2.0
enum class ConsoleCommandResult : uint32_t {
	/// The command ran without an error for D2RLoader to report.
	Handled          = 0,
	/// The arguments are invalid. D2RLoader shows the command usage if the plugin supplied it.
	InvalidArguments = 1,
	/// The command failed. D2RLoader reports the failure in the console.
	Failed           = 2,
};

/// Selects how the console labels a message. The plugin passes one of these values to WriteConsoleMessage.
/// @origin d2rloader
/// @since 0.2.0
enum class ConsoleMessageKind : uint32_t {
	/// Labels ordinary output as informational (INF).
	Output  = 1,
	/// Labels diagnostic output as debug (DBG).
	Debug   = 2,
	/// Labels a failure as an error (ERR).
	Error   = 3,
	/// Labels a warning as WRN.
	Warning = 4,
};

/// Selects whether a console command can run on a remote host. The plugin sets this in ConsoleCommandRegistration.
/// @origin d2rloader
/// @since 0.2.0
enum class ConsoleCommandScope : uint32_t {
	/// Runs only where the local console submits the command. D2RLoader rejects requests from remote players.
	LocalOnly     = 0,
	/// Lets a TCP/IP client send the command to its host instead of running it locally.
	/// The host must also register the command with RemoteAllowed and applies its own access rule.
	RemoteAllowed = 1,
};

/// Selects who can run a console command. The plugin sets this in ConsoleCommandRegistration.
/// @origin d2rloader
/// @since 0.2.0
enum class ConsoleCommandAccess : uint32_t {
	/// Requires no host or operator permission. The scope rule still applies.
	Any      = 0,
	/// Requires the host's server-side client, which has client ID zero.
	Host     = 1,
	/// Allows the host or a player whom D2RLoader recognizes as a cheat operator.
	Operator = 2,
};

inline constexpr uint32_t ConsoleCommandHidden       = 0x00000001U;
inline constexpr uint32_t ConsoleCommandSuppressEcho = 0x00000002U;

/// Holds the command input and the plugin context. D2RLoader fills this structure for the command callback.
///
/// The structure and its text are valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct ConsoleCommandContext {
	/// The structure size in bytes. D2RLoader sets it to ConsoleCommandContextSize.
	uint32_t             contextSize;
	/// The input length in bytes, excluding the null terminator. D2RLoader reports at most 512 bytes.
	uint32_t             inputLength;
	/// The length in bytes of the primary command name, excluding the null terminator. The maximum is 64 bytes.
	uint32_t             nameLength;
	/// The number of bytes in args. Zero means no arguments.
	uint32_t             argsLength;
	/// The original command line before parsing. Use inputLength as the byte count.
	const char*          input;
	/// The registered primary name in ASCII lowercase, even if the player entered an alias. It is null-terminated.
	const char*          name;
	/// The text after the command name, with surrounding ASCII whitespace removed.
	/// Read only argsLength bytes. There may be no null terminator at the end of the arguments.
	const char*          args;
	/// The context of the plugin that registered the command. It cannot be null.
	const PluginContext* plugin;
	/// Reserved for future use. D2RLoader sets these values to zero.
	uint32_t             reserved[4];
};

/// Runs a registered console command. D2RLoader calls it only while the plugin is active.
///
/// Local commands run on the UI thread. Commands that the host receives from a remote player run on the game thread.
/// @param client The player's server-side game client. It can be null if no server-side client is available.
/// @param command The input and plugin context. This pointer cannot be null and is valid only during the call.
/// @param userData The pointer that the plugin supplied when it registered the command. It may be null.
/// @retval Handled D2RLoader reports no command error.
/// @retval InvalidArguments D2RLoader shows the command usage if available, or reports invalid arguments.
/// @retval Failed D2RLoader reports that the command failed.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.2.0
using ConsoleCommandCallback = ConsoleCommandResult(__cdecl*)(D2R::Game::Client* client, const ConsoleCommandContext* command, void* userData) noexcept;

/// Describes a console command. The plugin fills this structure before it registers the command.
///
/// D2RLoader copies the text during the call. It stores the callback and userData pointer for later calls.
/// @origin d2rloader
/// @since 0.2.0
struct ConsoleCommandRegistration {
	/// The size of this structure in bytes. Set it to ConsoleCommandRegistrationSize.
	uint32_t               registrationSize;
	/// Zero uses normal behavior. Use ConsoleCommandHidden to omit the command from lists and completion.
	/// Use ConsoleCommandSuppressEcho to omit the console line that shows the command and its arguments.
	uint32_t               flags;
	/// The primary name as a null-terminated string of 1 to 64 bytes with no ASCII whitespace.
	/// D2RLoader matches names without regard to ASCII case.
	const char*            name;
	/// The description shown in help. Supply null or a null-terminated string. D2RLoader keeps at most 512 bytes.
	const char*            description;
	/// The function that runs the command. It cannot be null.
	ConsoleCommandCallback callback;
	/// A plugin-owned pointer that D2RLoader passes unchanged to the callback. It may be null.
	void*                  userData;
	/// The argument syntax shown in help and for invalid arguments. Supply null or a null-terminated string.
	/// D2RLoader keeps at most 256 bytes.
	const char*            usage;
	/// Alternate names separated by commas or ASCII whitespace. Supply null or a null-terminated string.
	/// D2RLoader keeps at most 512 bytes and applies the primary name rules to each alias.
	const char*            aliases;
	/// Whether the command can run on a remote host. Zero selects LocalOnly.
	ConsoleCommandScope    scope;
	/// The permission required to run the command. Zero selects Any.
	ConsoleCommandAccess   access;
	uintptr_t              reserved[3];
};

inline constexpr uint32_t ConsoleCommandContextSize              = static_cast<uint32_t>(sizeof(ConsoleCommandContext));
inline constexpr uint32_t ConsoleCommandRegistrationSize         = static_cast<uint32_t>(sizeof(ConsoleCommandRegistration));
inline constexpr uint32_t ConsoleCommandRegistrationRequiredSize = static_cast<uint32_t>(offsetof(ConsoleCommandRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ConsoleCommandRegistrationUsageSize    = static_cast<uint32_t>(offsetof(ConsoleCommandRegistration, usage) + sizeof(const char*));
inline constexpr uint32_t ConsoleCommandRegistrationAliasesSize  = static_cast<uint32_t>(offsetof(ConsoleCommandRegistration, aliases) + sizeof(const char*));
inline constexpr uint32_t ConsoleCommandRegistrationScopeSize    = static_cast<uint32_t>(offsetof(ConsoleCommandRegistration, scope) + sizeof(ConsoleCommandScope));
inline constexpr uint32_t ConsoleCommandRegistrationAccessSize   = static_cast<uint32_t>(offsetof(ConsoleCommandRegistration, access) + sizeof(ConsoleCommandAccess));

inline auto HasConsoleCommandRegistrationField(const ConsoleCommandRegistration* command, uint32_t fieldEndOffset) noexcept -> bool {
	return command != nullptr && command->registrationSize >= fieldEndOffset;
}

inline auto ConsoleCommandUsage(const ConsoleCommandRegistration* command) noexcept -> const char* {
	return HasConsoleCommandRegistrationField(command, ConsoleCommandRegistrationUsageSize) ? command->usage : nullptr;
}

inline auto ConsoleCommandAliases(const ConsoleCommandRegistration* command) noexcept -> const char* {
	return HasConsoleCommandRegistrationField(command, ConsoleCommandRegistrationAliasesSize) ? command->aliases : nullptr;
}

inline auto ConsoleCommandScopeValue(const ConsoleCommandRegistration* command) noexcept -> ConsoleCommandScope {
	return HasConsoleCommandRegistrationField(command, ConsoleCommandRegistrationScopeSize) ? command->scope : ConsoleCommandScope::LocalOnly;
}

inline auto ConsoleCommandAccessValue(const ConsoleCommandRegistration* command) noexcept -> ConsoleCommandAccess {
	return HasConsoleCommandRegistrationField(command, ConsoleCommandRegistrationAccessSize) ? command->access : ConsoleCommandAccess::Any;
}

inline auto MakeConsoleCommand(const char* name, ConsoleCommandCallback callback, const char* description = nullptr, void* userData = nullptr) noexcept -> ConsoleCommandRegistration {
	return {
		.registrationSize = ConsoleCommandRegistrationSize,
		.name             = name,
		.description      = description,
		.callback         = callback,
		.userData         = userData,
	};
}

using RegisterConsoleCommandFn = bool(__cdecl*)(const PluginContext* ctx, const ConsoleCommandRegistration* command) noexcept;
using WriteConsoleMessageFn    = void(__cdecl*)(const PluginContext* ctx, const char* message, ConsoleMessageKind kind) noexcept;

}
