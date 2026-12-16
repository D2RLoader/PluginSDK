#pragma once

#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

namespace ChatCommands {

// MaxReplyBytes is the number of bytes that the game shows of one local system chat line. D2RLoader refuses a
// longer text with InvalidArgument. SDK 0.4.0 had 512.
inline constexpr uint32_t MaxNameBytes             = 32;
inline constexpr uint32_t MaxReplyBytes            = 256;
inline constexpr uint32_t MaxChatLineTextBytes     = 255;
inline constexpr uint32_t MaxChatLineKeyBytes      = 255;
inline constexpr uint32_t MaxChatLineArgumentBytes = 255;
inline constexpr uint32_t MaxChatLineArguments     = 8;

/// Reports the result of a ChatCommandService call.
/// @origin d2rloader
/// @since 0.4.0
enum class Result : uint32_t {
	/// D2RLoader completed the requested operation.
	Success          = 0,
	/// A required argument is missing, or a name or message fails validation.
	InvalidArgument  = 1,
	/// The operation is unavailable in this context, or D2RLoader could not complete it.
	Unavailable      = 2,
	/// A plugin already registered the name, ignoring ASCII case.
	Conflict         = 3,
	/// D2RLoader could not find the command, the target client, or the unit.
	NotFound         = 4,
	/// D2RLoader could not obtain the required access for the plugin.
	OwnerInactive    = 5,
	/// A different plugin owns the command or player handle.
	OwnerMismatch    = 6,
	/// The plugin called postLocalLine from a thread other than the UI thread.
	/// @since 0.5.0
	Busy             = 7,
	/// The host operation was called outside the required thread.
	/// @since 0.6.0
	WrongThread      = 8,
	/// This process does not host the game.
	/// @since 0.6.0
	NotAuthoritative = 9,
	/// The handle is no longer valid for the current game.
	/// @since 0.6.0
	StaleHandle      = 10,
};

/// Describes a system chat line to send to one player or to all players. The plugin fills this structure.
///
/// Set exactly one of text and key. Keep all the strings and the argument array valid until the call returns.
/// @origin d2rloader
/// @since 0.6.0
struct ChatLineDescriptor {
	/// Set to ChatLineDescriptorSize.
	uint32_t           structSize;
	/// The number of arguments, from zero to MaxChatLineArguments. Set to zero for literal text.
	uint32_t           argumentCount;
	/// A player handle owned by this plugin, or InvalidPlayerHandle for all players in the game.
	PlayerHandle       target;
	/// Nonempty, null-terminated UTF-8 text of at most MaxChatLineTextBytes bytes, or null when using key.
	const char*        text;
	/// A null-terminated UTF-8 localization key, or null when using text. An unqualified key uses the plugin namespace.
	/// The qualified key must fit in MaxChatLineKeyBytes bytes, excluding the terminator.
	const char*        key;
	/// An array of argumentCount UTF-8 strings for the key. Each string is null-terminated and has at most
	/// MaxChatLineArgumentBytes bytes. Use null when argumentCount is zero. An argument can be an empty string.
	const char* const* arguments;
	/// A game font color index from 0 to 38. Zero is the default chat color.
	uint8_t            color;
	uint8_t            reserved[7];
};

/// Describes text to show above a unit. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct UnitSpeechDescriptor {
	/// Set to UnitSpeechDescriptorSize.
	uint32_t    structSize;
	uint32_t    reserved;
	/// Null-terminated UTF-8 text of at most MaxChatLineTextBytes bytes. An empty string clears the text above the unit.
	const char* text;
};

inline constexpr uint32_t ChatLineDescriptorColorFieldEnd  = static_cast<uint32_t>(offsetof(ChatLineDescriptor, color) + sizeof(uint8_t));
inline constexpr uint32_t ChatLineDescriptorRequiredSize   = ChatLineDescriptorColorFieldEnd;
inline constexpr uint32_t ChatLineDescriptorSize           = sizeof(ChatLineDescriptor);
inline constexpr uint32_t UnitSpeechDescriptorTextFieldEnd = static_cast<uint32_t>(offsetof(UnitSpeechDescriptor, text) + sizeof(const char*));
inline constexpr uint32_t UnitSpeechDescriptorRequiredSize = UnitSpeechDescriptorTextFieldEnd;
inline constexpr uint32_t UnitSpeechDescriptorSize         = sizeof(UnitSpeechDescriptor);

static_assert(std::is_standard_layout_v<ChatLineDescriptor> && std::is_trivially_copyable_v<ChatLineDescriptor>);
static_assert(offsetof(ChatLineDescriptor, structSize) == 0);
static_assert(offsetof(ChatLineDescriptor, argumentCount) == 4);
static_assert(offsetof(ChatLineDescriptor, target) == 8);
static_assert(offsetof(ChatLineDescriptor, text) == 16);
static_assert(offsetof(ChatLineDescriptor, key) == 24);
static_assert(offsetof(ChatLineDescriptor, arguments) == 32);
static_assert(ChatLineDescriptorColorFieldEnd == 41);
static_assert(ChatLineDescriptorSize == 48);
static_assert(std::is_standard_layout_v<UnitSpeechDescriptor> && std::is_trivially_copyable_v<UnitSpeechDescriptor>);
static_assert(offsetof(UnitSpeechDescriptor, structSize) == 0);
static_assert(offsetof(UnitSpeechDescriptor, text) == 8);
static_assert(UnitSpeechDescriptorTextFieldEnd == 16);
static_assert(UnitSpeechDescriptorSize == 16);

/// Handles a registered command when the local player enters it in chat.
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
using PostLocalLineFn  = Result(__cdecl*)(const PluginContext* context, const char* text) noexcept;
using SendChatLineFn   = Result(__cdecl*)(const PluginContext* context, const ChatLineDescriptor* descriptor) noexcept;
using ShowUnitSpeechFn = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, const UnitSpeechDescriptor* descriptor) noexcept;

}

// Available on clients and hosts, including a headless host.
struct ChatCommandService {
	static constexpr ServiceId Id         = ServiceId::ChatCommand;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                        serviceSize;
	uint32_t                        serviceVersion;
	/// Registers a slash command for the local player's chat input.
	///
	/// D2RLoader copies the name and matches it without regard to ASCII case. A native command with the same name
	/// takes priority. A command registered during load becomes visible only after the plugin loads successfully.
	/// The chat input suggests plugin commands as the player types, but /help does not list them.
	/// The callback receives the unchanged UTF-8 text after the whitespace that separates the command and its arguments.
	/// The text can be empty and is valid only until the callback returns.
	/// D2RLoader removes the registration if the plugin fails to load or unloads.
	///
	/// @param context The plugin context.
	/// @param name A null-terminated name of 1 to MaxNameBytes bytes. Use ASCII letters, digits, underscores, or hyphens.
	/// Omit the slash.
	/// @param callback A non-null function that D2RLoader calls when the player enters the command.
	/// @param userData A pointer that D2RLoader passes unchanged to the callback. It can be null.
	/// @retval Success D2RLoader registered the command.
	/// @retval Conflict A plugin already registered the name, regardless of ASCII case.
	/// @retval InvalidArgument callback is null, or name is null, empty, unreadable, too long, or uses a character outside
	/// the allowed set.
	/// @retval OwnerInactive D2RLoader could not obtain access for context. The context must belong to a loading or active
	/// plugin.
	/// @retval Unavailable The process is a headless host, or D2RLoader could not store the registration.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	ChatCommands::RegisterCommandFn registerCommand;

	/// Removes a chat command that this plugin registered.
	///
	/// An invocation that D2RLoader already accepted can still run after this function returns. Keep its user data
	/// valid until the invocation returns. D2RLoader waits for these invocations before it unloads the plugin.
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
	/// @retval Unavailable The process is a headless host. No registration changes.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	ChatCommands::UnregisterCommandFn unregisterCommand;

	/// Posts a message to the local player's system chat. It sends no network packet.
	///
	/// Call it from this plugin's chat command callback, on the same thread, before the callback returns.
	/// A callback that has already started can still reply while the plugin unloads.
	///
	/// @param context The plugin context that the callback received.
	/// @param text A nonempty, null-terminated UTF-8 string of at most MaxReplyBytes bytes.
	/// @retval Success D2RLoader passed the message to local system chat.
	/// @retval InvalidArgument context is null, or text is null, empty, unreadable, too long, or not valid UTF-8.
	/// @retval Unavailable The process is a headless host, the call does not come from this plugin's current chat command
	/// callback, or D2RLoader could not post the text.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.4.0
	ChatCommands::ReplyFn reply;

	/// Posts one line to the local player's system chat from any plugin code. It sends no network packet.
	///
	/// Use it for a message that does not answer a chat command, for example from a timer, a network message, or a
	/// thread service task. Only the local player sees the line. D2RLoader passes the text to the game unchanged and
	/// does not keep a line for later. From another thread, queue a UI task with ThreadService and post the line there.
	///
	/// @param context The plugin context.
	/// @param text A nonempty, null-terminated UTF-8 string of at most MaxReplyBytes bytes.
	/// @retval Success D2RLoader passed the line to local system chat.
	/// @retval InvalidArgument context is null, or text is null, empty, unreadable, too long, or not valid UTF-8.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval Unavailable The process is a headless host, the local player is not in a game, or D2RLoader could not post the line.
	/// @retval OwnerInactive D2RLoader could not obtain access for context. The context must belong to a loading or active
	/// plugin.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.5.0
	ChatCommands::PostLocalLineFn postLocalLine;

	/// Sends a system chat line to one player or to all players in the game.
	///
	/// For a key, each receiving client uses its own language and substitutes the arguments for successive %s markers.
	/// A client without D2RLoader shows nothing for that form. A receiving client omits the line if the key is missing or
	/// the result is empty or longer than MaxChatLineTextBytes bytes.
	/// D2RLoader checks the side first, then the thread, then arguments and handles.
	/// @param context The plugin context.
	/// @param descriptor The line to send. It must not be null.
	/// @retval Success D2RLoader sent the text or queued the key for clients that support it. This does not confirm display.
	/// @retval StaleHandle The player handle is unknown, is from a game that ended, or no longer resolves to a player.
	/// @retval NotFound The player handle resolves, but the player has no active client in this game.
	/// @retval OwnerMismatch Another plugin owns the player handle.
	/// @retval NotAuthoritative This process does not host a running game.
	/// @retval WrongThread This process hosts a running game, but the call is outside its game thread.
	/// @retval InvalidArgument context or descriptor is null, or the descriptor or one of its strings is invalid.
	/// @retval OwnerInactive D2RLoader could not obtain access for context. The plugin must be loading or active.
	/// @retval Unavailable D2RLoader could not prepare the key, queue it for at least one client, or resolve the target.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.6.0
	ChatCommands::SendChatLineFn sendChatLine;

	/// Sends text to show above a unit. Each client that has the unit shows the text. Other clients ignore it.
	///
	/// The text replaces any previous text above the unit. Empty text clears it.
	/// D2RLoader checks the side first, then the thread, then arguments and handles.
	/// @param context The plugin context.
	/// @param unit The unit that displays the text. It must not be InvalidUnitHandle.
	/// @param descriptor The text to show. It must not be null.
	/// @retval Success D2RLoader submitted the text. This does not confirm that a client displayed it.
	/// @retval StaleHandle The unit handle is from a game that ended.
	/// @retval NotFound The handle is for the current game, but the unit is no longer present on the host.
	/// @retval NotAuthoritative This process does not host a running game.
	/// @retval WrongThread This process hosts a running game, but the call is outside its game thread.
	/// @retval InvalidArgument context or descriptor is null, or the unit handle, descriptor, or text is invalid.
	/// @retval OwnerInactive D2RLoader could not obtain access for context. The plugin must be loading or active.
	/// @retval Unavailable D2RLoader could not send the text.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.6.0
	ChatCommands::ShowUnitSpeechFn showUnitSpeech;
};

inline constexpr uint32_t ChatCommandServiceSize                   = static_cast<uint32_t>(sizeof(ChatCommandService));
inline constexpr uint32_t ChatCommandServiceReplyFieldEnd          = static_cast<uint32_t>(offsetof(ChatCommandService, reply) + sizeof(ChatCommands::ReplyFn));
inline constexpr uint32_t ChatCommandServicePostLocalLineFieldEnd  = static_cast<uint32_t>(offsetof(ChatCommandService, postLocalLine) + sizeof(ChatCommands::PostLocalLineFn));
inline constexpr uint32_t ChatCommandServiceSendChatLineFieldEnd   = static_cast<uint32_t>(offsetof(ChatCommandService, sendChatLine) + sizeof(ChatCommands::SendChatLineFn));
inline constexpr uint32_t ChatCommandServiceShowUnitSpeechFieldEnd = static_cast<uint32_t>(offsetof(ChatCommandService, showUnitSpeech) + sizeof(ChatCommands::ShowUnitSpeechFn));
// The part of the service that SDK 0.4.0 has: registerCommand, unregisterCommand, and reply.
inline constexpr uint32_t ChatCommandServiceRequiredSize           = ChatCommandServiceReplyFieldEnd;

inline auto HasChatCommandServiceField(const ChatCommandService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ChatCommandService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<ChatCommandService> && std::is_trivially_copyable_v<ChatCommandService>);
static_assert(ChatCommandServiceRequiredSize == 32);
static_assert(ChatCommandServicePostLocalLineFieldEnd == 40);
static_assert(ChatCommandServiceSendChatLineFieldEnd == 48);
static_assert(ChatCommandServiceShowUnitSpeechFieldEnd == 56);
static_assert(sizeof(ChatCommandService) == 56);

}
