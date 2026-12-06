#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

namespace ChatCommands {

// MaxReplyBytes is the number of bytes that the game shows of one local system chat line. D2RLoader refuses a
// longer text with InvalidArgument. SDK 0.4.0 had 512.
inline constexpr uint32_t MaxNameBytes  = 32;
inline constexpr uint32_t MaxReplyBytes = 256;

/// Reports the result of registering or removing a chat command or posting local chat text.
/// @origin d2rloader
/// @since 0.4.0
enum class Result : uint32_t {
	/// D2RLoader registered or removed the command, or posted the text to local chat.
	Success         = 0,
	/// A required argument is missing, or a name or message fails validation.
	InvalidArgument = 1,
	/// D2RLoader could not store a registration, or the call has no required chat callback or local game.
	Unavailable     = 2,
	/// A plugin already registered the name, ignoring ASCII case.
	Conflict        = 3,
	/// No plugin registered the name to remove.
	NotFound        = 4,
	/// D2RLoader could not obtain the required access for the plugin.
	OwnerInactive   = 5,
	/// A different plugin owns the command to remove.
	OwnerMismatch   = 6,
	/// The plugin called postLocalLine from a thread other than the UI thread.
	/// @since 0.5.0
	Busy            = 7,
};

/// Handles a registered command on the local client's UI thread, during chat command dispatch.
/// @param context The context of the plugin that registered the command.
/// @param arguments Borrowed UTF-8 text valid only during the callback. The text starts after the whitespace that separates
/// the command and its arguments. It can be empty. D2RLoader does not change the rest of the text.
/// @param userData The pointer the plugin supplied at registration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.4.0
using Callback = void(__cdecl*)(const PluginContext* context, const char* arguments, void* userData) noexcept;

// Use ASCII letters, digits, '_' or '-', without the slash. The loader copies
// name. Names match without regard to ASCII case. Native commands take priority.
// Registrations made during load become visible only after load succeeds.
using RegisterCommandFn = Result(__cdecl*)(const PluginContext* context, const char* name, Callback callback, void* userData) noexcept;

// Stops future calls. An invocation that already started can finish. Keep
// userData alive until those invocations return. Unload drains them first.
using UnregisterCommandFn = Result(__cdecl*)(const PluginContext* context, const char* name) noexcept;

// Call from this plugin's chat callback. Posts nonempty, null-terminated UTF-8
// text of at most MaxReplyBytes bytes to local system chat. Sends no packet.
using ReplyFn = Result(__cdecl*)(const PluginContext* context, const char* text) noexcept;

// Call on the UI thread while the local player is in a game. Posts nonempty,
// null-terminated UTF-8 text of at most MaxReplyBytes bytes to local system chat.
// Sends no packet. It does not need a chat callback.
using PostLocalLineFn = Result(__cdecl*)(const PluginContext* context, const char* text) noexcept;

}

// Clients only. A headless process returns ServiceQueryResult::Unavailable.
struct ChatCommandService {
	static constexpr ServiceId Id         = ServiceId::ChatCommand;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                          serviceSize;
	uint32_t                          serviceVersion;
	/// Registers a slash command for the local player's chat input.
	///
	/// D2RLoader copies the name and matches it without regard to ASCII case. Native commands take priority even if
	/// a plugin registers the same name.
	/// A command registered during load becomes visible only after the plugin loads successfully.
	/// The chat input suggests plugin commands as the player types. Plugin commands do not appear in /help.
	/// The callback receives the unchanged UTF-8 text after the whitespace that separates the command and its arguments.
	/// The text can be empty and is valid only until the callback returns.
	/// D2RLoader removes the registration if the plugin fails to load or unloads.
	///
	/// @param context The plugin context.
	/// @param name A null-terminated name of 1 to MaxNameBytes bytes. Use ASCII letters, digits, underscores, or hyphens.
	/// Omit the slash.
	/// @param callback A non-null function that runs on the client chat thread when the player enters the command.
	/// @param userData A pointer that D2RLoader passes unchanged to the callback. It can be null.
	/// @retval Success D2RLoader registered the command.
	/// @retval Conflict A plugin already registered the name, regardless of ASCII case.
	/// @retval InvalidArgument callback is null, or name is null, empty, unreadable, too long, or uses a character outside
	/// the allowed set.
	/// @retval OwnerInactive D2RLoader could not obtain access for context. The context must belong to a loading or active
	/// plugin.
	/// @retval Unavailable D2RLoader caught an exception while it tried to add the registration.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	ChatCommands::RegisterCommandFn   registerCommand;

	/// Removes a chat command that this plugin registered.
	///
	/// An invocation that D2RLoader already accepted can still run after this function returns.
	/// Keep its user data valid until the invocation returns.
	/// D2RLoader waits for these invocations before it unloads the plugin.
	///
	/// @param context The plugin context.
	/// @param name The registered name without the slash. Use a null-terminated string of 1 to MaxNameBytes bytes.
	/// The lookup ignores ASCII case.
	/// @retval Success D2RLoader removed the registration.
	/// @retval NotFound No plugin has a registration for this name.
	/// @retval OwnerMismatch A different plugin owns the registration.
	/// @retval InvalidArgument name is null, empty, unreadable, or longer than MaxNameBytes bytes.
	/// @retval OwnerInactive D2RLoader could not obtain access for context. The context must belong to a loading, active,
	/// faulted, or closing plugin.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	ChatCommands::UnregisterCommandFn unregisterCommand;

	/// Posts a message to the local player's system chat. It sends no network packet.
	///
	/// Call this function from this plugin's chat command callback, on the same thread, before the callback returns.
	/// A callback that has already started can still reply while the plugin unloads.
	///
	/// @param context The plugin context that the callback received.
	/// @param text A nonempty, null-terminated UTF-8 string of at most MaxReplyBytes bytes.
	/// @retval Success D2RLoader passed the message to local system chat.
	/// @retval InvalidArgument context is null, or text is null, empty, unreadable, too long, or not valid UTF-8.
	/// @retval Unavailable The call does not come from the current chat command callback for this context.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.4.0
	ChatCommands::ReplyFn             reply;

	/// Posts one line to the local player's system chat from any plugin code. It sends no network packet.
	///
	/// Use this function for a message that does not answer a chat command, for example from a timer, a network
	/// message, or a task of the thread service. Only the local player sees the line.
	/// The function works on the UI thread only. On another thread, queue a UI task with ThreadService and call it there.
	/// D2RLoader does not keep a line for later. When the function does not return Success, the line is not shown.
	/// D2RLoader passes the text to the game unchanged.
	/// Check HasChatCommandServiceField with ChatCommandServicePostLocalLineFieldEnd before the call. D2RLoader 1.4.0
	/// does not have this function.
	///
	/// @param context The plugin context.
	/// @param text A nonempty, null-terminated UTF-8 string of at most MaxReplyBytes bytes.
	/// @retval Success D2RLoader passed the line to local system chat.
	/// @retval InvalidArgument context is null, or text is null, empty, unreadable, too long, or not valid UTF-8.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval Unavailable The local player is not in a game.
	/// @retval OwnerInactive D2RLoader could not obtain access for context. The context must belong to a loading or active
	/// plugin.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.5.0
	ChatCommands::PostLocalLineFn     postLocalLine;
};

inline constexpr uint32_t ChatCommandServiceSize                  = static_cast<uint32_t>(sizeof(ChatCommandService));
inline constexpr uint32_t ChatCommandServiceReplyFieldEnd         = static_cast<uint32_t>(offsetof(ChatCommandService, reply) + sizeof(ChatCommands::ReplyFn));
inline constexpr uint32_t ChatCommandServicePostLocalLineFieldEnd = static_cast<uint32_t>(offsetof(ChatCommandService, postLocalLine) + sizeof(ChatCommands::PostLocalLineFn));
// The part of the service that SDK 0.4.0 has: registerCommand, unregisterCommand, and reply.
inline constexpr uint32_t ChatCommandServiceRequiredSize          = ChatCommandServiceReplyFieldEnd;

inline auto HasChatCommandServiceField(const ChatCommandService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ChatCommandService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<ChatCommandService> && std::is_trivially_copyable_v<ChatCommandService>);
static_assert(ChatCommandServiceRequiredSize == 32);
static_assert(ChatCommandServicePostLocalLineFieldEnd == 40);
static_assert(sizeof(ChatCommandService) == 40);

}
