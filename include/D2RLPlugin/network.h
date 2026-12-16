#pragma once

#include <D2RLPlugin/client_commands.h>
#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/server_commands.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Network {

/// Identifies a channel registered with registerChannel. InvalidChannelHandle identifies no channel.
/// @origin d2rloader
/// @since 0.2.0
using ChannelHandle = uint64_t;
/// Identifies one connection on a plugin channel. InvalidPeerHandle identifies no connection.
///
/// Do not reuse a peer handle after its connection closes or the game session ends.
/// @origin d2rloader
/// @since 0.2.0
using PeerHandle    = uint64_t;

inline constexpr ChannelHandle InvalidChannelHandle = 0;
inline constexpr PeerHandle    InvalidPeerHandle    = 0;

// The largest payload of one message, in bytes. One message travels in one
// network packet. The limit is the same for sendToHost and sendToClient. A call
// with a larger size returns Result::PayloadTooLarge, and D2RLoader sends nothing.
// For example, D2RLoader sends a payload of 4096 bytes. It refuses 4097 bytes.
// Older D2RLoader versions allowed at most 224 bytes.
inline constexpr uint32_t MaxPayloadSize = 4'096;

/// Reports the result of a NetworkService call. A successful send does not confirm delivery to a callback.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader completed or accepted the operation.
	Success           = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument   = 1,
	/// The operation is not supported. The current NetworkService does not return this value.
	Unsupported       = 2,
	/// The service could not complete the operation, for example because the session is not ready or a send failed.
	Unavailable       = 3,
	/// The plugin ID, load scope, and local channel ID already identify a registered channel.
	Conflict          = 4,
	/// The channel, observer, or wrapper handle has no matching registration.
	NotFound          = 5,
	/// The operation cannot run now, for example while a connection request is in its retry delay.
	Busy              = 6,
	/// D2RLoader could not obtain access for the plugin, or the operation requires an active channel or plugin.
	OwnerInactive     = 7,
	/// The registration belongs to another plugin, or the peer belongs to another channel.
	OwnerMismatch     = 8,
	/// The peer handle no longer identifies a connection in the current session.
	StaleHandle       = 9,
	/// D2RLoader caught a fault during the call, for example while reading plugin data or writing a result.
	CallbackFault     = 10,
	/// The message has more than MaxPayloadSize bytes. D2RLoader sends nothing.
	PayloadTooLarge   = 11,
	/// The required channel connection or peer is not available in the current session.
	NotConnected      = 12,
	/// The current game session does not have the host role that the operation requires.
	WrongRole         = 13,
	/// The operation is incompatible. The current NetworkService does not return this value.
	/// A channel token mismatch is reported as RejectionReason::Incompatible instead.
	Incompatible      = 14,
	/// The message would exceed the channel's message count or byte limit.
	RateLimited       = 15,
	/// An observer or wrapper registration would exceed a limit.
	/// Each plugin has separate limits of MaxClientCommandObserversPerPlugin and MaxServerCommandObserversPerPlugin.
	/// Wrappers check MaxCommandWrapperLayersPerOpcode. Sets also check MaxCommandWrapperSetsPerPlugin per direction.
	/// @since 0.4.0
	LimitReached      = 16,
	/// The plugin already has a wrapper of this kind for the opcode. Remove it before registering a replacement.
	/// This applies to wrapClientCommand, wrapServerCommand, and wrapOutgoingClientCommand. The set functions do not
	/// return it.
	/// @since 0.4.0
	AlreadyRegistered = 17,
	/// The call did not come from the thread that the function requires. D2RLoader did nothing.
	/// @since 0.6.0
	WrongThread       = 18,
	/// D2RLoader accepted the command but did not send it. The repeat check or the outgoing wrapper chain stopped it.
	/// @since 0.6.0
	Dropped           = 19,
};

/// Describes the channel registration, separate from its connection to the host.
/// @origin d2rloader
/// @since 0.2.0
enum class ChannelState : uint32_t {
	/// D2RLoader could not map the internal registration state to a public state.
	Unknown = 0,
	/// D2RLoader accepted the registration during plugin loading but has not activated it.
	Staged  = 1,
	/// D2RLoader activated the registration. The channel can participate in connections.
	Active  = 2,
	/// D2RLoader is closing the registration. It no longer delivers new callbacks for it.
	Closing = 3,
};

/// Describes the local client's connection to the host on one registered channel.
/// @origin d2rloader
/// @since 0.2.0
enum class ConnectionState : uint32_t {
	/// There is no connection or pending request. This is the initial state.
	Disconnected = 0,
	/// A TCP/IP connection request awaits a reply from the host.
	Connecting   = 1,
	/// The in-process or TCP/IP connection is ready for plugin messages.
	Connected    = 2,
	/// The host refused the request, or D2RLoader could not complete the connection attempt.
	Rejected     = 3,
};

/// Explains why a local channel connection failed or closed.
/// @origin d2rloader
/// @since 0.2.0
enum class RejectionReason : uint32_t {
	/// D2RLoader reports no failure or refusal for this state.
	None               = 0,
	/// The host has no channel registered for the requested plugin ID.
	UnknownPlugin      = 1,
	/// The host has a registration for the plugin and scope, but not for the requested local channel ID.
	UnknownChannel     = 2,
	/// The host knows the plugin ID but has no channel for it in the requested load scope.
	ScopeMismatch      = 3,
	/// The client and host registered different compatibility tokens for the same channel.
	Incompatible       = 4,
	/// Indicates different channel protocol versions. The current loader discards frames of another protocol version.
	ProtocolMismatch   = 5,
	/// D2RLoader could not send the request or a message, the request timed out, or the host could not assign a channel ID.
	HostUnavailable    = 6,
	/// The matching host registration was not active, or the host sent a close notice.
	RegistrationClosed = 7,
};

/// Reports a change in the local client's connection to the host. D2RLoader fills it for the connection callback.
///
/// The event is valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct ConnectionEvent {
	/// The size of this event in bytes. D2RLoader sets it to ConnectionEventSize.
	uint32_t        structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t        flags;
	/// The handle of the channel whose connection state changed.
	ChannelHandle   channel;
	/// The local connection's peer handle, or InvalidPeerHandle when it is not connected.
	PeerHandle      peer;
	/// The new connection state for the local client.
	ConnectionState state;
	/// The reason for the change if one is available, or None.
	RejectionReason reason;
};

/// Receives a plugin message from a connected client on the host.
///
/// For an in-process peer, D2RLoader can call this function before sendToHost returns, on the same thread.
/// For a remote peer, D2RLoader calls it while the host processes queued messages.
/// D2RLoader does not check the calling thread of sendToHost.
/// @param context The context of the plugin that registered the channel.
/// @param channel The handle of the receiving channel.
/// @param peer The sending peer's handle. Use it to reply with sendToClient.
/// @param messageId The plugin-defined message ID that the sender supplied.
/// @param data The read-only payload. It is valid only during the call and can be null when size is zero.
/// @param size The number of payload bytes, from zero to MaxPayloadSize.
/// @param userData The pointer supplied at channel registration. It may be null.
/// @side server
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.2.0
using HostMessageCallback = void(__cdecl*)(const PluginContext* context, ChannelHandle channel, PeerHandle peer, uint16_t messageId, const void* data, uint32_t size, void* userData) noexcept;

/// Receives a plugin message from the host at the client end of a channel.
///
/// For an in-process peer, D2RLoader can call this function before sendToClient returns, on the same thread.
/// This includes a host that connected to itself with connectToHost. D2RLoader does not check the calling thread.
/// For a remote host, D2RLoader calls it while the client processes queued messages.
/// @param context The context of the plugin that registered the channel.
/// @param channel The handle of the receiving channel.
/// @param messageId The plugin-defined message ID that the host supplied.
/// @param data The read-only payload. It is valid only during the call and can be null when size is zero.
/// @param size The number of payload bytes, from zero to MaxPayloadSize.
/// @param userData The pointer supplied at channel registration. It may be null.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.2.0
using ClientMessageCallback = void(__cdecl*)(const PluginContext* context, ChannelHandle channel, uint16_t messageId, const void* data, uint32_t size, void* userData) noexcept;

/// Receives a change in the local client's connection to the host, including an in-process connection on the host.
///
/// D2RLoader can call this function while it processes network traffic or a change to the game session.
/// It can also call it before a NetworkService call such as getChannelInfo or connectToHost returns, on the same thread.
/// D2RLoader does not check the calling thread of these calls.
/// @param context The context of the plugin that registered the channel.
/// @param event The change in the local connection. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied at channel registration. It may be null.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.2.0
using ConnectionStateCallback = void(__cdecl*)(const PluginContext* context, const ConnectionEvent* event, void* userData) noexcept;

// ---- Client command observers ----
//
// A client command is one message of the game's own protocol that a client sends
// to the host, for example "drop 120 gold". An observer is a callback that sees
// these commands after the host has handled them. See client_commands.h for the
// layouts of the commands that D2RLoader has checked.
//
// An observer only watches. It cannot change a command or its result, and it
// cannot stop a command.

/// Identifies a host-side client command observer. Pass this handle to unobserveClientCommands to remove it.
/// InvalidClientCommandObserverHandle identifies no observer.
/// @origin d2rloader
/// @since 0.4.0
using ClientCommandObserverHandle = uint64_t;

inline constexpr ClientCommandObserverHandle InvalidClientCommandObserverHandle = 0;

// The ninth client command observer of one plugin gives Result::LimitReached.
inline constexpr uint32_t MaxClientCommandObserversPerPlugin = 8;
// The former total for all plugins. D2RLoader no longer applies this limit.
inline constexpr uint32_t MaxClientCommandObservers          = 64;

// The value of ClientCommandEvent::clientId when the host knows no client for the
// command.
inline constexpr uint32_t InvalidClientCommandClientId = 0xFFFFFFFF;

/// Identifies who handled an incoming client command, or who decided not to handle it.
///
/// Compare individual values with == and keep a default branch for future values.
/// @origin d2rloader
/// @since 0.4.0
enum class ClientCommandOwner : uint32_t {
	/// The handler for the command belongs to the game.
	Native    = 1,
	/// The handler belongs to D2RLoader, or D2RLoader dropped the command without a handler.
	D2RLoader = 2,
	/// At least one plugin wrapper ran. See wrapClientCommand.
	Plugin    = 3,
};

/// Describes what happened to an incoming client command.
///
/// Each current event has exactly one of Handled, Dropped, or Ignored, and it can also have Modified. Test a flag with HasClientCommandFlag
/// rather than comparing the whole value, because a later version can add flags.
/// @origin d2rloader
/// @since 0.4.0
enum class ClientCommandFlags : uint32_t {
	/// No outcome flags are set.
	None     = 0,
	/// The handler or wrapper chain completed without marking the command as dropped. The base handler may not have run.
	/// The result is the handler or chain result. A game rule can still refuse the action. For example, the game can
	/// return 1 for a gold drop that exceeds the player's gold, and the event is still Handled.
	Handled  = 1,
	/// D2RLoader refused the command on its own checks or found no handler for it. Examples include a wrong command size
	/// and opcode 0x62 with a category the game cannot answer. These checks do not apply the command to the game.
	/// The result is the value the host returned, usually 0. The flag also applies when a wrapper returned Rejected
	/// without calling callNext. In that case the owner is Plugin.
	Dropped  = 2,
	/// The host did not run the handler because there was no player data or the player's state did not allow the command.
	/// For example, the player was dead, dying, or could not be interrupted. The result is 0.
	Ignored  = 4,
	/// A wrapper gave changed bytes to the layers below it with callNextWith. The event has the changed bytes.
	/// @since 0.6.0
	Modified = 8,
};

constexpr auto operator |(ClientCommandFlags left, ClientCommandFlags right) noexcept -> ClientCommandFlags {
	return static_cast<ClientCommandFlags>(static_cast<uint32_t>(left) | static_cast<uint32_t>(right));
}

constexpr auto HasClientCommandFlag(ClientCommandFlags flags, ClientCommandFlags flag) noexcept -> bool {
	return (static_cast<uint32_t>(flags) & static_cast<uint32_t>(flag)) != 0;
}

/// Describes one client command that reached the host. D2RLoader builds this event on the stack for each observer call.
///
/// The event and its bytes are valid only during the call. Copy what you need.
/// The first version includes fields through flags. Check structSize before reading a newer field.
/// @origin d2rloader
/// @since 0.4.0
struct ClientCommandEvent {
	/// The event size in bytes. Read player only if
	/// HasClientCommandEventField(event, offsetof(ClientCommandEvent, player) + sizeof(PlayerHandle)) is true.
	uint32_t           structSize;
	/// The game's client opcode, from 0 to 255. It equals bytes[0].
	uint32_t           opcode;
	/// The sender's game client ID, or InvalidClientCommandClientId if the host cannot identify the sender.
	uint32_t           clientId;
	/// The number of bytes in the client command, including its opcode byte.
	uint32_t           size;
	/// The read-only client command. It contains size bytes. Never write to it. If flags has Modified, these are the
	/// bytes that a wrapper gave with callNextWith, not the bytes that the client sent. When several layers gave
	/// changed bytes, these are only the last accepted ones (of the innermost layer that ran the layer below).
	const uint8_t*     bytes;
	/// The handler or wrapper chain result that the host returns. See ClientCommandFlags.
	int64_t            result;
	/// The owner of the handler, or Plugin if any wrapper ran. If there was no handler, this is D2RLoader.
	ClientCommandOwner owner;
	/// Whether the host treated the command as handled, dropped, or ignored.
	ClientCommandFlags flags;
	/// The sending player's handle. It belongs to the observing plugin. Use it like the handle from getPeerPlayer
	/// with ItemService and InventoryService on the game thread during the callback. Do not keep it after the command.
	/// Check for InvalidPlayerHandle. D2RLoader uses it when there is no handler or player data, or it cannot make
	/// a handle. This can happen when too many handles exist.
	/// @since 0.5.0
	PlayerHandle       player;
};

/// Observes a client command after the host finishes processing it, including commands that it drops or ignores.
///
/// D2RLoader calls the observer once per matching command. If plugins wrapped the opcode with wrapClientCommand,
/// the observer runs after the whole chain and sees its final result.
/// Return quickly. Do not wait for another thread, a lock, a file, or the network. The host waits for this call
/// before it processes the next command. The callback may call unobserveClientCommands for its own handle.
/// @param context The context of the plugin that registered the observer.
/// @param event The completed command event. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied at observer registration. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ClientCommandObserver = void(__cdecl*)(const PluginContext* context, const ClientCommandEvent* event, void* userData) noexcept;

/// Describes which incoming client commands to observe. The plugin fills it before calling observeClientCommands.
/// @origin d2rloader
/// @since 0.4.0
struct ClientCommandObserverRegistration {
	/// The registration size in bytes. Set it to ClientCommandObserverRegistrationSize.
	uint32_t                   structSize;
	/// Client command observer flags. Set this field to zero.
	uint32_t                   flags;
	/// Selects the incoming client opcodes to observe. Select at least one, for example with
	/// ClientCommands::MakeOpcodeMask(0x3A, 0x47).
	ClientCommands::OpcodeMask opcodes;
	/// The function that receives each matching client command event. It cannot be null.
	ClientCommandObserver      callback;
	/// A plugin pointer to pass to the host-side observer unchanged. It may be null.
	void*                      userData;
};

// ---- Client command wrappers ----
//
// A wrapper is a callback that runs BEFORE the host handles a client command. It
// can log the command, stop it, or run the rest of the handling and look at the
// result. Use an observer (above) when you only want to watch.
//
// The layers. Several plugins may wrap the same opcode. wrapClientCommand wraps one
// opcode. wrapClientCommandSet wraps a set of opcodes with one registration, and
// each opcode of the set gets one layer. For one opcode, the layers run in this order:
//
//   the layer with the highest priority        <- the outer layer: sees the command first
//   ...                                        (equal priority: plugin load order,
//   ...                                         then registration order)
//   the handler of D2RLoader or of the game    <- the last layer, called the base
//
// A one-opcode registration has priority 0. A layer runs the layer below it when it
// calls `callNext` or `callNextWith` (see ClientCommandRequest).
//
// Rules that keep plugins compatible with each other:
// - Return Done or Rejected without `callNext` only when you mean to stop the
//   command. A command that you stop never reaches the layers below you. The
//   plugins below you do not see it. Observers still get an event.
// - PassThrough without `callNext` does not stop the command. D2RLoader then runs
//   the layers below you and returns their result.
// - Return an outcome that matches what you did (see ClientCommandOutcome). You
//   cannot return a raw number.
// - Return quickly. Do not wait for another thread, a lock, a file, or the network.
// - One layer, one command: `callNext` or `callNextWith` runs at most once for each
//   command.
//
// A wrapper can give changed bytes to the layers below it with `callNextWith`. The
// base handler checks these bytes exactly as bytes from a client, for example their
// size, their range, and the state of the player. D2RLoader adds no trust.

/// Identifies a host-side client command wrapper. Pass this handle to unwrapClientCommand to remove it.
/// InvalidClientCommandWrapperHandle identifies no wrapper.
/// @origin d2rloader
/// @since 0.4.0
using ClientCommandWrapperHandle = uint64_t;

inline constexpr ClientCommandWrapperHandle InvalidClientCommandWrapperHandle = 0;

// The limits of the wrapper registrations. They are the same for the three
// directions (client commands on the host, server commands on the client, and
// outgoing client commands on the client), and each direction counts separately.
// - One plugin can have at most MaxCommandWrapperSetsPerPlugin set registrations.
//   The sets of one plugin can overlap.
// - One plugin can have one one-opcode registration for each opcode. A second call
//   for the same opcode returns Result::AlreadyRegistered.
// - One opcode can have at most MaxCommandWrapperLayersPerOpcode layers of all
//   plugins together. This is a safety bound: one plugin can hold at most 9 of them.
// A call over a limit returns Result::LimitReached. No other limit applies to all
// plugins together.
inline constexpr uint32_t MaxCommandWrapperSetsPerPlugin   = 8;
inline constexpr uint32_t MaxCommandWrapperLayersPerOpcode = 64;

// The limits of SDK 0.4.0 and 0.5.0. D2RLoader does not apply them any more. See
// MaxCommandWrapperSetsPerPlugin and MaxCommandWrapperLayersPerOpcode.
inline constexpr uint32_t MaxClientCommandWrappersPerOpcode = 8;
inline constexpr uint32_t MaxClientCommandWrappers          = 64;

// `callNext` returns this value when D2RLoader did not run the layer below. That
// happens for a second call in the same layer, for a call after the callback has
// returned, and for a call from another thread. `callNextWith` also returns it for
// bytes that it refuses. It is the smallest int64_t. The
// handlers of the host return small numbers, so a real result does not look like
// this value. Example: a layer calls `callNext` twice. The second call returns
// ClientCommandCallNextError.
inline constexpr int64_t ClientCommandCallNextError = INT64_MIN;

/// Selects the result of a host-side wrapper layer. The preceding layer receives this result from callNext.
/// @origin d2rloader
/// @since 0.4.0
enum class ClientCommandOutcome : uint32_t {
	/// The layer returns 0. Use this after callNext to hide the lower result, or without callNext if the plugin
	/// handled the command.
	Done        = 1,
	/// The layer returns 1. If it did not call callNext, lower layers did not run and observers get Dropped.
	Rejected    = 2,
	/// The layer returns the callNext result unchanged. This preserves special handler results, such as a host retry.
	/// Without callNext, D2RLoader runs the layers below this layer and returns their result.
	/// D2RLoader treats an unknown outcome as PassThrough.
	PassThrough = 3,
};

struct ClientCommandRequest;

/// Runs the next host-side wrapper layer or the base handler with changed command bytes.
///
/// The layers below this layer, the base handler, and the observers get the given bytes. When a lower layer gives
/// other bytes, the observers see only that last accepted replacement. D2RLoader copies the bytes before the call
/// returns. The base handler checks them exactly as bytes from a client.
/// The call counts as the one callNext of this layer only when D2RLoader runs the next layer.
/// Call it during the wrapper callback on that callback's thread.
/// @param request The request received by the current wrapper callback. Do not keep it after the callback returns.
/// @param bytes The changed command. bytes[0] must equal request->opcode. It cannot be null.
/// @param size The number of bytes, including the opcode. It must equal the length that the game gives this command.
/// For a command with a fixed length, this is that length. For a command with a variable length, it is the length
/// that the length rule of the opcode gives for these bytes.
/// @return The result of the next layer, or ClientCommandCallNextError if D2RLoader did not run it.
/// D2RLoader refuses a changed opcode, a wrong size, and a null bytes pointer. After a refused call, the wrapper can
/// call callNext or callNextWith again. A second call after a run, a request for a different layer, or a call outside
/// the active callback cannot run the next layer.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using ClientCommandCallNextWith = int64_t(__cdecl*)(const ClientCommandRequest* request, const uint8_t* bytes, uint32_t size) noexcept;

/// Runs the next host-side wrapper layer or the base handler. D2RLoader lets each wrapper do this once per command.
///
/// Call it during the wrapper callback on that callback's thread.
/// @param request The request received by the current wrapper callback. Do not keep it after the callback returns.
/// @return The result of the next layer or ClientCommandCallNextError if D2RLoader did not run it.
/// A second call, a request for a different layer, or a call outside the active callback cannot run the next layer.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ClientCommandCallNext = int64_t(__cdecl*)(const ClientCommandRequest* request) noexcept;

/// Describes a client command before the next host-side layer runs. D2RLoader builds the request on the stack.
///
/// The request and its bytes are valid only during the wrapper call. Copy what you need.
/// The first version includes fields through callNextToken. Check structSize before reading a newer field.
/// @origin d2rloader
/// @since 0.4.0
struct ClientCommandRequest {
	/// The size in bytes of the host-side wrapper request. D2RLoader sets it to ClientCommandRequestSize.
	uint32_t                  structSize;
	/// The incoming client opcode, from 0 to 255. It equals bytes[0].
	uint32_t                  opcode;
	/// The sender's game client ID, or InvalidClientCommandClientId if no client ID is available.
	uint32_t                  clientId;
	/// The length of the incoming command in bytes, including its opcode.
	uint32_t                  size;
	/// The sending player's handle, owned by the plugin. Use it like the handle from getPeerPlayer on the game thread.
	/// Do not keep it after the command. Check for InvalidPlayerHandle, for example when too many handles exist.
	PlayerHandle              player;
	/// A read-only view of the incoming command. It contains size bytes. Never write to it.
	const uint8_t*            bytes;
	/// Runs the next host-side layer with this request. See ClientCommandCallNext for the call rules.
	ClientCommandCallNext     callNext;
	/// The value D2RLoader uses to identify this active host-side layer. Do not change it.
	uint64_t                  callNextToken;
	/// Runs the next host-side layer with changed bytes. See ClientCommandCallNextWith for the call rules.
	/// Read it only if HasClientCommandRequestField(request, ClientCommandRequestCallNextWithFieldEnd) is true.
	/// @since 0.6.0
	ClientCommandCallNextWith callNextWith;
};

/// Wraps an incoming client command before the next host-side layer runs.
///
/// The callback may call unwrapClientCommand for its own handle. Do not keep the request or use callNext after this call.
/// @param context The context of the plugin that registered the host-side wrapper.
/// @param request The command at this layer. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied at wrapper registration. It may be null.
/// @retval Done D2RLoader returns 0 for this layer, regardless of the result of callNext.
/// @retval Rejected D2RLoader returns 1. It marks the command as dropped if this layer did not call callNext.
/// @retval PassThrough D2RLoader preserves the callNext result. Without callNext, it runs the layers below and returns their result.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ClientCommandWrapper = ClientCommandOutcome(__cdecl*)(const PluginContext* context, const ClientCommandRequest* request, void* userData) noexcept;

/// Describes a wrapper for one incoming client opcode. The plugin fills it before calling wrapClientCommand.
/// @origin d2rloader
/// @since 0.4.0
struct ClientCommandWrapperRegistration {
	/// The registration size in bytes. Set it to ClientCommandWrapperRegistrationSize.
	uint32_t             structSize;
	/// A client opcode with a host handler, 0x01 to 0x63 or 0x65. Other opcodes give InvalidArgument.
	/// For example, set ClientCommands::DropGoldOpcode (0x47) to wrap gold drops.
	uint32_t             opcode;
	/// The function that wraps this command on the host. It cannot be null.
	ClientCommandWrapper callback;
	/// A plugin pointer to pass to the host-side wrapper unchanged. It may be null.
	void*                userData;
};

/// Describes a wrapper for a set of incoming client opcodes. The plugin fills it before calling wrapClientCommandSet.
/// @origin d2rloader
/// @since 0.6.0
struct ClientCommandWrapperSetRegistration {
	/// The registration size in bytes. Set it to ClientCommandWrapperSetRegistrationSize.
	uint32_t                   structSize;
	/// Registration flags. Set this field to zero.
	uint32_t                   flags;
	/// The order of this layer. Higher values run first (outer). Equal values run in plugin load order, then in
	/// registration order. A wrapClientCommand registration has priority 0.
	int32_t                    priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                   reserved;
	/// The client opcodes to wrap. Select at least one. Each opcode must have a host handler (0x01 to 0x63, or 0x65).
	/// ClientCommands::AllGameOpcodes() selects all of them.
	ClientCommands::OpcodeMask opcodes;
	/// The function that wraps each selected command on the host. It cannot be null. request->opcode names the command.
	ClientCommandWrapper       callback;
	/// A plugin pointer to pass to the host-side wrapper unchanged. It may be null.
	void*                      userData;
};

// ---- Server command observers ----
//
// A server command is one message of the game's own protocol that the host sends to
// a game client, for example "a new room" or "the path of your player was wrong".
// (A client command goes the other way: a client sends it to the host.) An observer
// is a callback that sees these commands after the client has handled them. See
// server_commands.h for the layouts of the commands that D2RLoader has checked.
//
// An observer only watches. It cannot change a command, and it cannot stop it.
// There is no client ID in an event, because the host is always the sender. There is
// no result either, because the handlers of the client return nothing.

/// Identifies a client-side observer of server commands. Pass this handle to unobserveServerCommands to remove it.
/// InvalidServerCommandObserverHandle identifies no observer.
/// @origin d2rloader
/// @since 0.4.0
using ServerCommandObserverHandle = uint64_t;

inline constexpr ServerCommandObserverHandle InvalidServerCommandObserverHandle = 0;

// The ninth server command observer of one plugin gives Result::LimitReached.
// Client command observers do not count toward this limit.
inline constexpr uint32_t MaxServerCommandObserversPerPlugin = 8;
// The former total for all plugins. D2RLoader no longer applies this limit.
inline constexpr uint32_t MaxServerCommandObservers          = 64;

/// Identifies who handled a server command, or who decided not to handle it.
///
/// Compare individual values with == and keep a default branch for future values.
/// @origin d2rloader
/// @since 0.4.0
enum class ServerCommandOwner : uint32_t {
	/// The client handler belongs to the game. It may have no work to do.
	Native    = 1,
	/// D2RLoader owns the client handler or made the decision without one. This includes its empty replacement handlers.
	D2RLoader = 2,
	/// At least one plugin wrapper ran on the client. See wrapServerCommand.
	Plugin    = 3,
};

/// Describes what happened to a server command on the receiving client.
///
/// Each current event has exactly one of Handled, Dropped, or Ignored. Test a flag with HasServerCommandFlag
/// rather than comparing the whole value, because a later version can add flags.
/// @origin d2rloader
/// @since 0.4.0
enum class ServerCommandFlags : uint32_t {
	/// No outcome flags are set.
	None    = 0,
	/// The handler or wrapper chain completed without marking the command as dropped. The base handler may not have run.
	/// For deferred unit updates such as 0x0C to 0x10, the handler is empty. The event reports that the client queued
	/// the update for later. It does not wait for the client to apply the update.
	Handled = 1,
	/// A D2RLoader handler refused the command, for example a path correction (0x2B) with more than 50 points.
	/// A wrapper that returns Rejected without calling callNext also sets this flag. In that case the owner is Plugin.
	/// A drop does not undo work the dispatcher already did, such as queuing a deferred unit update.
	Dropped = 2,
	/// The client did not run a handler, for example because the command size did not fit the opcode or no handler existed.
	/// All current game opcodes have a handler in the game table.
	/// It also ignores a unit update that fails validation. Examples include a unit type of 6 or more and a command
	/// too short for the unit lookup. The client does not queue an invalid update.
	Ignored = 4,
};

constexpr auto operator |(ServerCommandFlags left, ServerCommandFlags right) noexcept -> ServerCommandFlags {
	return static_cast<ServerCommandFlags>(static_cast<uint32_t>(left) | static_cast<uint32_t>(right));
}

constexpr auto HasServerCommandFlag(ServerCommandFlags flags, ServerCommandFlags flag) noexcept -> bool {
	return (static_cast<uint32_t>(flags) & static_cast<uint32_t>(flag)) != 0;
}

/// Describes one server command that reached the client. D2RLoader builds this event on the stack for each observer call.
///
/// The event and its bytes are valid only during the call. Copy what you need. The event comes after dispatch,
/// including any copy of a unit update that the client saves in the unit queue before running the handler.
/// The first version includes fields through owner and flags. Check structSize before reading a newer field.
/// @origin d2rloader
/// @since 0.4.0
struct ServerCommandEvent {
	/// The event size in bytes. D2RLoader sets it to ServerCommandEventSize.
	uint32_t           structSize;
	/// The game's server opcode, from 0x00 to 0xAE. It equals bytes[0].
	uint32_t           opcode;
	/// The number of bytes in the server command, including its opcode byte.
	uint32_t           size;
	/// The read-only server command. It contains size bytes. Never write to it. If the heartbeat (0x8F) reached
	/// the handler stage, bytes 13 to 16 contain the client's tick count, not the value that the host sent.
	const uint8_t*     bytes;
	/// The owner of the client handler, or Plugin if a wrapper ran. If there was no handler, this is D2RLoader.
	ServerCommandOwner owner;
	/// Whether the client treated the command as handled, dropped, or ignored.
	ServerCommandFlags flags;
};

/// Observes a server command after the client finishes processing and counting it.
///
/// D2RLoader calls the observer once per matching command, in command order. If plugins wrapped the opcode
/// with wrapServerCommand, the observer runs after the whole chain.
/// Return quickly. Do not wait for another thread, a lock, a file, or the network. The client waits for this call
/// before it processes the next command. The callback may call unobserveServerCommands for its own handle.
/// @param context The context of the plugin that registered the observer.
/// @param event The completed server command event. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied at observer registration. It may be null.
/// @side client
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ServerCommandObserver = void(__cdecl*)(const PluginContext* context, const ServerCommandEvent* event, void* userData) noexcept;

/// Describes which server commands the client observes. The plugin fills it before calling observeServerCommands.
/// @origin d2rloader
/// @since 0.4.0
struct ServerCommandObserverRegistration {
	/// The registration size in bytes. Set it to ServerCommandObserverRegistrationSize.
	uint32_t                   structSize;
	/// Server command observer flags. Set this field to zero.
	uint32_t                   flags;
	/// Selects server opcodes to observe. Select at least one and only from 0x00 to 0xAE, for example with
	/// ServerCommands::MakeOpcodeMask(0x2B, 0x2C).
	ClientCommands::OpcodeMask opcodes;
	/// The function that receives each matching server command event. It cannot be null.
	ServerCommandObserver      callback;
	/// A plugin pointer to pass to the server command observer unchanged. It may be null.
	void*                      userData;
};

// ---- Server command wrappers ----
//
// A wrapper is a callback that runs BEFORE the client calls the handler of a server
// command. It can log the command, stop the handler, or run the rest of the handling
// and look at what happens. Use an observer (above) when you only want to watch.
//
// WARNING. A server command keeps the game of the client in step with the host. If a
// wrapper stops a command, the client does not do what the host told it to do, and
// the client and the host no longer agree. The serious cases are the commands that
// change items (the inventory of the client becomes wrong, and the host may refuse
// the next item action) and the commands that change the act or the level. Stop a
// command only when you fully understand what it does.
//
// The layers. Several plugins may wrap the same opcode. wrapServerCommand wraps one
// opcode. wrapServerCommandSet wraps a set of opcodes with one registration, and
// each opcode of the set gets one layer. For one opcode, the layers run in this order:
//
//   the layer with the highest priority        <- the outer layer: sees the command first
//   ...                                        (equal priority: plugin load order,
//   ...                                         then registration order)
//   the handler of D2RLoader or of the game    <- the last layer, called the base
//
// A one-opcode registration has priority 0. A layer runs the layer below it when it
// calls `callNext` (see ServerCommandRequest). The limits are the limits of the client
// command wrappers (MaxCommandWrapperSetsPerPlugin and
// MaxCommandWrapperLayersPerOpcode), counted separately for server commands.
//
// A host item update (opcode 0x9C or 0x9D) of more than 252 bytes reaches the client
// in a D2RLoader packet. D2RLoader runs the wrappers and the observers of its opcode
// with the full bytes, as for a smaller item update.
//
// What a wrapper wraps. A wrapper wraps only the call of the handler. The client
// dispatcher does its other work as it always did, in the same order, and a wrapper
// cannot stop it:
// - A command with a size that does not fit its opcode never reaches a wrapper.
// - For a unit update (for example opcode 0x0C), the dispatcher saves a copy of the
//   command in the queue of the unit BEFORE the wrappers run. The game applies the
//   copy later, when it updates the unit. The handler of these commands is an empty
//   function. So a wrapper that stops such a command does NOT stop the change of the
//   unit. See the README for the list of these opcodes.
// - For opcode 0x8F (the heartbeat), the dispatcher writes the tick count of the
//   client into the bytes 13 to 16 before the wrappers run.
// - The game counts the command (its statistics) after the chain, also when a wrapper
//   stopped the command.
// The system messages of the game (opcodes 0xAF and above) and the private messages
// of D2RLoader never reach a wrapper.
//
// Rules that keep plugins compatible with each other:
// - Return Done or Rejected without `callNext` only when you mean to stop the
//   command. A command that you stop never reaches the layers below you. The
//   plugins below you do not see it. Observers still get an event.
// - PassThrough without `callNext` does not stop the command. D2RLoader then runs
//   the layers below you and reports their result.
// - Return an outcome that matches what you did (see ServerCommandOutcome). You
//   cannot return a raw number.
// - Return quickly. Do not wait for another thread, a lock, a file, or the network.
// - One layer, one command: `callNext` runs at most once for each command.
//
// A wrapper cannot change the bytes of a command. For opcode 0x2B, the base is a
// handler of D2RLoader. It drops a path correction with more than 50 points when the
// chain reaches it. A wrapper sees such a command first.

/// Identifies a client-side wrapper of a server command. Pass this handle to unwrapServerCommand to remove it.
/// InvalidServerCommandWrapperHandle identifies no wrapper.
/// @origin d2rloader
/// @since 0.4.0
using ServerCommandWrapperHandle = uint64_t;

inline constexpr ServerCommandWrapperHandle InvalidServerCommandWrapperHandle = 0;

// The limits of SDK 0.4.0 and 0.5.0. D2RLoader does not apply them any more. See
// MaxCommandWrapperSetsPerPlugin and MaxCommandWrapperLayersPerOpcode.
inline constexpr uint32_t MaxServerCommandWrappersPerOpcode = 8;
inline constexpr uint32_t MaxServerCommandWrappers          = 64;

// `callNext` returns this value when D2RLoader did not run the layer below. That
// happens for a second call in the same layer, for a call after the callback has
// returned, and for a call from another thread. It is the smallest int64_t. A real
// result is 0 or 1, so it does not look like this value. Example: a layer calls
// `callNext` twice. The second call returns ServerCommandCallNextError.
inline constexpr int64_t ServerCommandCallNextError = INT64_MIN;

/// Selects the result of a server command wrapper layer. The client handler returns no result of its own.
/// D2RLoader gives the preceding layer a number from callNext so that it can tell what happened.
/// @origin d2rloader
/// @since 0.4.0
enum class ServerCommandOutcome : uint32_t {
	/// The layer reports 0. Use it if the plugin handled the command or does not need to report a more specific outcome.
	Done        = 1,
	/// The layer reports 1. Without callNext, lower layers did not run and observers get Dropped.
	/// Stopping the client handler can leave the client out of sync with the host.
	Rejected    = 2,
	/// The layer reports the callNext result. Without callNext, D2RLoader runs the layers below this layer and
	/// reports their result.
	/// D2RLoader treats an unknown server wrapper outcome as PassThrough.
	PassThrough = 3,
};

struct ServerCommandRequest;

/// Runs the next server command wrapper layer or the client handler. Each wrapper can do this once per command.
///
/// Call it during the wrapper callback on that callback's thread.
/// @param request The request received by the current server command wrapper. Do not keep it after the callback returns.
/// @return 0 for the client handler or a lower layer that reports Done, and 1 for Rejected. A lower layer can also
/// pass through its own result from callNext. ServerCommandCallNextError means this call did not run the next layer.
/// This includes a second call, a request for a different layer, or a call outside the active callback.
/// @side client
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ServerCommandCallNext = int64_t(__cdecl*)(const ServerCommandRequest* request) noexcept;

/// Describes a server command before the next client-side layer runs. D2RLoader builds the request on the stack.
///
/// The request and its bytes are valid only during the wrapper call. Copy what you need.
/// There is no sender client ID because the host always sends these commands.
/// The first version includes fields through callNextToken. Check structSize before reading a newer field.
/// @origin d2rloader
/// @since 0.4.0
struct ServerCommandRequest {
	/// The size in bytes of the incoming server command request. D2RLoader sets it to ServerCommandRequestSize.
	uint32_t              structSize;
	/// The incoming server opcode, from 0x00 to 0xAE. It equals bytes[0].
	uint32_t              opcode;
	/// The length of this server command in bytes, including its opcode.
	uint32_t              size;
	/// The local client's player handle, owned by the plugin. Use it like the result of InventoryService getLocalPlayer
	/// on the game thread. Do not keep it after the command. Check for InvalidPlayerHandle when no local player exists
	/// or D2RLoader cannot create a handle, for example because the handle limit was reached.
	/// To identify a different unit that the command refers to, read its ID with a layout from server_commands.h.
	PlayerHandle          player;
	/// A read-only view of size bytes. Never write to it. For a heartbeat (0x8F), bytes 13 to 16 already contain
	/// the client's tick count.
	const uint8_t*        bytes;
	/// Runs the next server command layer with this request. See ServerCommandCallNext for the call rules.
	ServerCommandCallNext callNext;
	/// The value D2RLoader uses to identify this active server command layer. Do not change it.
	uint64_t              callNextToken;
};

/// Wraps a server command before the next client-side layer runs. It can stop the handler but not the dispatcher's prepass.
///
/// The callback may call unwrapServerCommand for its own handle. Do not keep the request or use callNext after this call.
/// @param context The context of the plugin that registered the server command wrapper.
/// @param request The server command at this layer. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied at wrapper registration. It may be null.
/// @retval Done D2RLoader reports 0 for this layer, even if it called callNext.
/// @retval Rejected D2RLoader reports 1. It marks the command as dropped if this layer did not call callNext.
/// @retval PassThrough D2RLoader reports the callNext result. Without callNext, it runs the layers below and reports their result.
/// @side client
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ServerCommandWrapper = ServerCommandOutcome(__cdecl*)(const PluginContext* context, const ServerCommandRequest* request, void* userData) noexcept;

/// Describes a client-side wrapper for one server opcode. The plugin fills it before calling wrapServerCommand.
/// @origin d2rloader
/// @since 0.4.0
struct ServerCommandWrapperRegistration {
	/// The registration size in bytes. Set it to ServerCommandWrapperRegistrationSize.
	uint32_t             structSize;
	/// A server opcode with a client handler, from 0x00 to 0xAE. wrapServerCommand returns InvalidArgument for opcodes
	/// without a handler and for 0xAF and above, including game system messages and private D2RLoader messages.
	/// For example, set ServerCommands::CorrectPathOpcode (0x2B) to wrap path corrections.
	uint32_t             opcode;
	/// The function that wraps this server command on the client. It cannot be null.
	ServerCommandWrapper callback;
	/// A plugin pointer to pass to the server command wrapper unchanged. It may be null.
	void*                userData;
};

/// Describes a client-side wrapper for a set of server opcodes. The plugin fills it before calling wrapServerCommandSet.
/// @origin d2rloader
/// @since 0.6.0
struct ServerCommandWrapperSetRegistration {
	/// The registration size in bytes. Set it to ServerCommandWrapperSetRegistrationSize.
	uint32_t                   structSize;
	/// Registration flags. Set this field to zero.
	uint32_t                   flags;
	/// The order of this layer. Higher values run first (outer). Equal values run in plugin load order, then in
	/// registration order. A wrapServerCommand registration has priority 0.
	int32_t                    priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                   reserved;
	/// The server opcodes to wrap. Select at least one. Each opcode must have a client handler, from 0x00 to 0xAE.
	/// ServerCommands::AllGameOpcodes() selects all of them.
	ClientCommands::OpcodeMask opcodes;
	/// The function that wraps each selected server command on the client. It cannot be null. request->opcode names the command.
	ServerCommandWrapper       callback;
	/// A plugin pointer to pass to the server command wrapper unchanged. It may be null.
	void*                      userData;
};

// ---- Outgoing client command wrappers ----
//
// A wrapper is a callback that runs on the client BEFORE a client command leaves
// that client. It can log the command, stop it, or let it go on to the host. It is
// the client side of the client command wrappers above: wrapClientCommand runs on the
// host, where the command arrives, and wrapOutgoingClientCommand runs on the client
// that sends it. Use it when the client must refuse an action before the host gets
// the command. Example: refuse a deposit into the Advanced Stash (opcode 0x63) and
// show the player a message.
//
// WARNING. The game does not know that a wrapper stopped a command. The code of the
// game that runs before and after the send still runs, and the game may wait for an
// answer of the host that never comes. Stop a command only when you fully understand
// what the game does around it.
//
// An Advanced Stash deposit (opcode 0x63, AdvancedStashMove) leaves nothing behind
// when you stop it. This is true for a deposit from the inventory (param2 is 0) and
// for a deposit from a shared stash page (param2 not 0). D2RLoader raises the mark of
// the stash category tab only when the host answers, so a stopped command leaves no
// mark, and the item stays in its place.
//
// A wrapper is not a security check. A player without your plugin still sends the
// command. If the host must refuse it, also wrap the command on the host
// (wrapClientCommand).
//
// The layers. Several plugins may wrap the same opcode. wrapOutgoingClientCommand
// wraps one opcode. wrapOutgoingClientCommandSet wraps a set of opcodes with one
// registration, and each opcode of the set gets one layer. For one opcode, the layers
// run in this order:
//
//   the layer with the highest priority        <- the outer layer: sees the command first
//   ...                                        (equal priority: plugin load order,
//   ...                                         then registration order)
//   the sender of D2RLoader                    <- the last layer, called the base
//
// A one-opcode registration has priority 0. A layer runs the layer below it when it
// calls `callNext` or `callNextWith` (see OutgoingClientCommandRequest). The base
// checks any replacement before it sends the command. The limits are the same as
// for client command wrappers (MaxCommandWrapperSetsPerPlugin and
// MaxCommandWrapperLayersPerOpcode), counted separately for outgoing commands.
//
// What a wrapper sees:
// - The client commands that the game sends (opcodes with a handler on the host, the
//   same opcodes as for wrapClientCommand), and the commands that D2RLoader sends in
//   place of the game (for example the Advanced Stash deposit and the gold pickup).
// - The sender checks the original bytes before the first wrapper. It normally skips
//   a repeat of the last command in the same packet generation. Stat changes (0x3A)
//   can repeat. For vendor subscriptions (0x38), only the 9-byte requests for a vendor
//   stock refresh (0xD2520001) or the monster HUD (0xD2520002) bypass this check.
// - A later layer can stop the command. If any layer used `callNextWith`, the base
//   checks the final bytes for a repeat before it writes them. A stopped command does
//   not replace the last command in the repeat check. Neither a callback nor its
//   result proves that the sender wrote the command.
// - The commands that a plugin sends with sendClientCommand.
// - A large command (more than 512 bytes, for example a transmute with many items)
//   whole, before D2RLoader packs it for the connection. A replacement with
//   `callNextWith` must be 512 bytes or less.
// - Not private plugin channel messages or the system messages of the game (opcodes
//   0x67 and above, for example the join).
//
// Rules that keep plugins compatible with each other:
// - Return Done or Rejected without running the next layer only when you mean to
//   stop the command. This does not undo a send that already ran.
// - PassThrough runs the layers below you if neither `callNext` nor `callNextWith`
//   ran them. It reports their result.
// - Return an outcome that matches what you did (see OutgoingClientCommandOutcome).
//   Return Rejected when you stop a command, so that the layer above you can tell.
// - Return quickly. Do not wait for another thread, a lock, a file, or the network.
// - One layer, one command: `callNext` or `callNextWith` runs at most once for each
//   command.
//
// A wrapper can give changed bytes to the layers below it with `callNextWith`. The
// host checks these bytes exactly as bytes from a client without plugins.

/// Identifies a wrapper for an outgoing client command. Pass this handle to unwrapOutgoingClientCommand to remove it.
/// InvalidOutgoingClientCommandWrapperHandle identifies no outgoing wrapper.
/// @origin d2rloader
/// @since 0.5.0
using OutgoingClientCommandWrapperHandle = uint64_t;

inline constexpr OutgoingClientCommandWrapperHandle InvalidOutgoingClientCommandWrapperHandle = 0;

// The limits of SDK 0.5.0. D2RLoader does not apply them any more. See
// MaxCommandWrapperSetsPerPlugin and MaxCommandWrapperLayersPerOpcode.
inline constexpr uint32_t MaxOutgoingClientCommandWrappersPerOpcode = 8;
inline constexpr uint32_t MaxOutgoingClientCommandWrappers          = 64;

// `callNext` returns this value when D2RLoader did not run the layer below. That
// happens for a second call in the same layer, for a call after the callback has
// returned, and for a call from another thread. `callNextWith` also returns it for
// bytes that it refuses. It is the smallest int64_t. A real result is 0 or 1, so it
// does not look like this value.
inline constexpr int64_t OutgoingClientCommandCallNextError = INT64_MIN;

/// Selects the result of an outgoing client command wrapper layer. The result does not confirm a send.
/// A layer can run the next layer with callNext or callNextWith. Its outcome cannot undo a send.
/// @origin d2rloader
/// @since 0.5.0
enum class OutgoingClientCommandOutcome : uint32_t {
	/// The layer reports 0. If it did not run the next layer, the command is not sent.
	Done        = 1,
	/// The layer reports 1. If it did not run the next layer, the command is not sent. The game may still wait for a reply.
	Rejected    = 2,
	/// The layer reports the result of the next layer. D2RLoader runs it if this layer did not.
	/// D2RLoader treats an unknown outgoing wrapper outcome as PassThrough.
	PassThrough = 3,
};

struct OutgoingClientCommandRequest;

/// Runs the next outgoing wrapper layer or the base sender with changed command bytes.
///
/// D2RLoader copies the bytes for the next layer before the call returns. A later layer can replace them again or
/// stop the command. The base sender checks the final replacement for a repeat before it writes the command.
/// The call counts as the one callNext of this layer only when D2RLoader runs the next layer.
/// Call it during the wrapper callback on that callback's thread.
/// @param request The request received by the current outgoing wrapper. Do not keep it after the callback returns.
/// @param bytes The changed command. bytes[0] must equal request->opcode. It cannot be null.
/// @param size The number of bytes, including the opcode. It must equal the length that the game gives this command.
/// For a command with a fixed length, this is that length. For a command with a variable length, it is the length
/// that the length rule of the opcode gives for these bytes. It can be at most 512, also when the original command
/// is larger (for example a transmute with many items).
/// @return The result of the next layer, or OutgoingClientCommandCallNextError if D2RLoader did not run it.
/// The result does not tell you whether the sender wrote the command.
/// D2RLoader refuses a changed opcode, a wrong size, and a null bytes pointer. After a refused call, the wrapper can
/// call callNext or callNextWith again. A second call after a run, a request for a different layer, or a call outside
/// the active callback cannot run the next layer.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using OutgoingClientCommandCallNextWith = int64_t(__cdecl*)(const OutgoingClientCommandRequest* request, const uint8_t* bytes, uint32_t size) noexcept;

/// Runs the next outgoing wrapper layer or the base sender. Each wrapper can do this once per command.
///
/// Call it during the wrapper callback on that callback's thread.
/// @param request The request received by the current outgoing wrapper. Do not keep it after the callback returns.
/// @return 0 for the base sender or a lower layer that reports Done, and 1 for Rejected. The base also returns 0
/// when the repeat check stops a replacement. A lower layer can pass through its result from callNext.
/// OutgoingClientCommandCallNextError means this call did not run the next layer. This includes a second call,
/// a request for a different layer, or a call outside the active callback.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.5.0
using OutgoingClientCommandCallNext = int64_t(__cdecl*)(const OutgoingClientCommandRequest* request) noexcept;

/// Describes an outgoing client command before the sender runs. D2RLoader builds the request on the stack for each wrapper.
///
/// The request and its bytes are valid only during the wrapper call. Copy what you need.
/// The first version includes fields through callNextToken. Check structSize before reading a newer field.
/// @origin d2rloader
/// @since 0.5.0
struct OutgoingClientCommandRequest {
	/// The size in bytes of this outgoing request. D2RLoader sets it to OutgoingClientCommandRequestSize.
	uint32_t                          structSize;
	/// The opcode the client is about to send. It equals bytes[0].
	uint32_t                          opcode;
	/// The length of the whole outgoing command in bytes, including its opcode.
	uint32_t                          size;
	/// The sending client's local player handle, owned by the plugin. Use it like the result of InventoryService
	/// getLocalPlayer on the UI thread. Do not keep it after the command. Check for InvalidPlayerHandle when
	/// no local player exists or D2RLoader cannot create a handle, for example because the handle limit was reached.
	PlayerHandle                      player;
	/// A read-only view of size bytes before the sender packs the command. Read it with a layout from client_commands.h.
	/// Never write to it.
	const uint8_t*                    bytes;
	/// Runs the next outgoing layer with this request. See OutgoingClientCommandCallNext for the call rules.
	OutgoingClientCommandCallNext     callNext;
	/// The value D2RLoader uses to identify this active outgoing wrapper layer. Do not change it.
	uint64_t                          callNextToken;
	/// Runs the next outgoing layer with changed bytes. See OutgoingClientCommandCallNextWith for the call rules.
	/// Read it only if HasOutgoingClientCommandRequestField(request, OutgoingClientCommandRequestCallNextWithFieldEnd)
	/// is true.
	/// @since 0.6.0
	OutgoingClientCommandCallNextWith callNextWith;
};

/// Wraps a client command on the sending thread before the next layer can send it to the host.
///
/// The callback may call unwrapOutgoingClientCommand for its own handle. Do not keep the request or use callNext
/// after this call.
/// @param context The context of the plugin that registered the outgoing wrapper.
/// @param request The outgoing command at this layer. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied at wrapper registration. It may be null.
/// @retval Done Reports 0. Stops the command if this layer has not run the next layer.
/// @retval Rejected Reports 1. Stops the command if this layer has not run the next layer.
/// @retval PassThrough Reports the result of the next layer. D2RLoader runs it if this layer did not.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.5.0
using OutgoingClientCommandWrapper = OutgoingClientCommandOutcome(__cdecl*)(const PluginContext* context, const OutgoingClientCommandRequest* request, void* userData) noexcept;

/// Describes a wrapper for one outgoing client opcode. The plugin fills it before calling wrapOutgoingClientCommand.
/// @origin d2rloader
/// @since 0.5.0
struct OutgoingClientCommandWrapperRegistration {
	/// The registration size in bytes. Set it to OutgoingClientCommandWrapperRegistrationSize.
	uint32_t                     structSize;
	/// The outgoing opcode must have a host handler. wrapOutgoingClientCommand returns InvalidArgument for other
	/// opcodes, including 0x00, 0x64, 0x66, and 0x67 and above.
	/// For example, set ClientCommands::AdvancedStashItemOpcode (0x63) to wrap Advanced Stash commands.
	uint32_t                     opcode;
	/// The function that runs before the next outgoing layer. It cannot be null.
	OutgoingClientCommandWrapper callback;
	/// A plugin pointer to pass to the outgoing wrapper unchanged. It may be null.
	void*                        userData;
};

/// Describes a wrapper for a set of outgoing client opcodes. The plugin fills it before calling
/// wrapOutgoingClientCommandSet.
/// @origin d2rloader
/// @since 0.6.0
struct OutgoingClientCommandWrapperSetRegistration {
	/// The registration size in bytes. Set it to OutgoingClientCommandWrapperSetRegistrationSize.
	uint32_t                     structSize;
	/// Registration flags. Set this field to zero.
	uint32_t                     flags;
	/// The order of this layer. Higher values run first (outer). Equal values run in plugin load order, then in
	/// registration order. A wrapOutgoingClientCommand registration has priority 0.
	int32_t                      priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                     reserved;
	/// The outgoing opcodes to wrap. Select at least one. Each opcode must have a host handler (0x01 to 0x63, or 0x65).
	/// ClientCommands::AllGameOpcodes() selects all of them.
	ClientCommands::OpcodeMask   opcodes;
	/// The function that runs before the next outgoing layer of each selected command. It cannot be null.
	/// request->opcode names the command.
	OutgoingClientCommandWrapper callback;
	/// A plugin pointer to pass to the outgoing wrapper unchanged. It may be null.
	void*                        userData;
};

/// Describes a private plugin channel. The plugin fills this structure before calling registerChannel.
///
/// Set reserved and reserved2 to zero. Supply at least one of hostMessage and clientMessage.
/// @origin d2rloader
/// @since 0.2.0
struct ChannelRegistration {
	/// The registration size in bytes. Set it to ChannelRegistrationSize.
	uint32_t                structSize;
	/// Channel registration flags. Set this field to zero.
	uint32_t                flags;
	/// A nonzero channel ID within the plugin's load scope. D2RLoader combines it with the plugin ID and load scope,
	/// so two plugins can use the same local ID.
	uint16_t                localChannelId;
	uint16_t                reserved;
	uint32_t                reserved2;
	/// A plugin-defined compatibility value. The client and host must supply exactly the same value for the channel.
	uint64_t                compatibilityToken;
	/// Receives messages from clients on the host. Set it to null if the channel has no host message handler.
	HostMessageCallback     hostMessage;
	/// Receives messages from the host on the local client. Set it to null if the channel has no client message handler.
	ClientMessageCallback   clientMessage;
	/// Receives changes to the local client's connection. Set it to null to skip these notifications.
	ConnectionStateCallback connectionState;
	/// A plugin pointer to pass unchanged to each channel callback. It may be null.
	void*                   userData;
};

/// Holds a channel snapshot. The plugin supplies the buffer size and D2RLoader fills the buffer in getChannelInfo.
/// @origin d2rloader
/// @since 0.2.0
struct ChannelInfo {
	/// On input, the buffer size in bytes, at least ChannelInfoRequiredSize. D2RLoader writes up to the smaller of the
	/// supplied size and ChannelInfoSize. On output, this field contains the number of bytes that D2RLoader wrote.
	uint32_t        structSize;
	/// Channel information flags. D2RLoader sets this field to zero.
	uint32_t        flags;
	/// The handle assigned to the registration by registerChannel.
	ChannelHandle   handle;
	/// The owner generation of the plugin instance that registered this channel.
	uint64_t        ownerGeneration;
	/// The compatibility token that the plugin supplied when it registered the channel.
	uint64_t        compatibilityToken;
	/// The channel ID that the plugin supplied within its own load scope.
	uint16_t        localChannelId;
	uint16_t        reserved;
	/// The current state of the channel registration, separate from the local connection state.
	ChannelState    state;
	/// The state of the local client's connection to the host on this channel.
	ConnectionState connectionState;
	/// The reason the local connection failed or closed, or None if the state has no such reason.
	RejectionReason rejectionReason;
	uint32_t        reserved2;
};

inline constexpr uint32_t ConnectionEventSize             = static_cast<uint32_t>(sizeof(ConnectionEvent));
inline constexpr uint32_t ConnectionEventRequiredSize     = ConnectionEventSize;
inline constexpr uint32_t ChannelRegistrationSize         = static_cast<uint32_t>(sizeof(ChannelRegistration));
inline constexpr uint32_t ChannelRegistrationRequiredSize = static_cast<uint32_t>(offsetof(ChannelRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ChannelInfoSize                 = static_cast<uint32_t>(sizeof(ChannelInfo));
inline constexpr uint32_t ChannelInfoRequiredSize         = static_cast<uint32_t>(offsetof(ChannelInfo, reserved2));

inline constexpr uint32_t ClientCommandEventSize                        = static_cast<uint32_t>(sizeof(ClientCommandEvent));
inline constexpr uint32_t ClientCommandEventRequiredSize                = static_cast<uint32_t>(offsetof(ClientCommandEvent, flags) + sizeof(ClientCommandFlags));
inline constexpr uint32_t ClientCommandObserverRegistrationSize         = static_cast<uint32_t>(sizeof(ClientCommandObserverRegistration));
inline constexpr uint32_t ClientCommandObserverRegistrationRequiredSize = static_cast<uint32_t>(offsetof(ClientCommandObserverRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ClientCommandRequestSize                      = static_cast<uint32_t>(sizeof(ClientCommandRequest));
inline constexpr uint32_t ClientCommandRequestRequiredSize              = static_cast<uint32_t>(offsetof(ClientCommandRequest, callNextToken) + sizeof(uint64_t));
inline constexpr uint32_t ClientCommandRequestCallNextWithFieldEnd      = static_cast<uint32_t>(offsetof(ClientCommandRequest, callNextWith) + sizeof(ClientCommandCallNextWith));
inline constexpr uint32_t ClientCommandWrapperRegistrationSize          = static_cast<uint32_t>(sizeof(ClientCommandWrapperRegistration));
inline constexpr uint32_t ClientCommandWrapperRegistrationRequiredSize  = static_cast<uint32_t>(offsetof(ClientCommandWrapperRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ClientCommandWrapperSetRegistrationSize       = static_cast<uint32_t>(sizeof(ClientCommandWrapperSetRegistration));
inline constexpr uint32_t ServerCommandEventSize                        = static_cast<uint32_t>(sizeof(ServerCommandEvent));
inline constexpr uint32_t ServerCommandEventRequiredSize                = static_cast<uint32_t>(offsetof(ServerCommandEvent, flags) + sizeof(ServerCommandFlags));
inline constexpr uint32_t ServerCommandObserverRegistrationSize         = static_cast<uint32_t>(sizeof(ServerCommandObserverRegistration));
inline constexpr uint32_t ServerCommandObserverRegistrationRequiredSize = static_cast<uint32_t>(offsetof(ServerCommandObserverRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ServerCommandRequestSize                      = static_cast<uint32_t>(sizeof(ServerCommandRequest));
inline constexpr uint32_t ServerCommandRequestRequiredSize              = static_cast<uint32_t>(offsetof(ServerCommandRequest, callNextToken) + sizeof(uint64_t));
inline constexpr uint32_t ServerCommandWrapperRegistrationSize          = static_cast<uint32_t>(sizeof(ServerCommandWrapperRegistration));
inline constexpr uint32_t ServerCommandWrapperRegistrationRequiredSize  = static_cast<uint32_t>(offsetof(ServerCommandWrapperRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ServerCommandWrapperSetRegistrationSize       = static_cast<uint32_t>(sizeof(ServerCommandWrapperSetRegistration));

inline constexpr uint32_t OutgoingClientCommandRequestSize                 = static_cast<uint32_t>(sizeof(OutgoingClientCommandRequest));
inline constexpr uint32_t OutgoingClientCommandRequestRequiredSize         = static_cast<uint32_t>(offsetof(OutgoingClientCommandRequest, callNextToken) + sizeof(uint64_t));
inline constexpr uint32_t OutgoingClientCommandRequestCallNextWithFieldEnd = static_cast<uint32_t>(offsetof(OutgoingClientCommandRequest, callNextWith) + sizeof(OutgoingClientCommandCallNextWith));
inline constexpr uint32_t OutgoingClientCommandWrapperRegistrationSize     = static_cast<uint32_t>(sizeof(OutgoingClientCommandWrapperRegistration));
inline constexpr uint32_t OutgoingClientCommandWrapperRegistrationRequiredSize = static_cast<uint32_t>(offsetof(OutgoingClientCommandWrapperRegistration, userData) + sizeof(void*));
inline constexpr uint32_t OutgoingClientCommandWrapperSetRegistrationSize      = static_cast<uint32_t>(sizeof(OutgoingClientCommandWrapperSetRegistration));

inline auto HasOutgoingClientCommandRequestField(const OutgoingClientCommandRequest* request, uint32_t fieldEndOffset) noexcept -> bool {
	return request != nullptr && request->structSize >= fieldEndOffset;
}

inline auto HasServerCommandRequestField(const ServerCommandRequest* request, uint32_t fieldEndOffset) noexcept -> bool {
	return request != nullptr && request->structSize >= fieldEndOffset;
}

inline auto HasServerCommandEventField(const ServerCommandEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasClientCommandEventField(const ClientCommandEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasClientCommandRequestField(const ClientCommandRequest* request, uint32_t fieldEndOffset) noexcept -> bool {
	return request != nullptr && request->structSize >= fieldEndOffset;
}

inline auto HasConnectionEventField(const ConnectionEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasChannelRegistrationField(const ChannelRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

inline auto HasChannelInfoField(const ChannelInfo* info, uint32_t fieldEndOffset) noexcept -> bool {
	return info != nullptr && info->structSize >= fieldEndOffset;
}

using RegisterChannelFn   = Result(__cdecl*)(const PluginContext* context, const ChannelRegistration* registration, ChannelHandle* handle) noexcept;
using UnregisterChannelFn = Result(__cdecl*)(const PluginContext* context, ChannelHandle handle) noexcept;
using GetChannelInfoFn    = Result(__cdecl*)(const PluginContext* context, ChannelHandle handle, ChannelInfo* info) noexcept;
// A TCP client may receive Busy until it processes the host's transport packet;
// retry later. A host with a different channel token does not make this call
// fail: the connection state later reports RejectionReason::Incompatible.
using ConnectToHostFn     = Result(__cdecl*)(const PluginContext* context, ChannelHandle handle) noexcept;
// sendToHost and sendToClient send one message of at most MaxPayloadSize bytes.
// D2RLoader copies the data before the call returns.
using SendToHostFn        = Result(__cdecl*)(const PluginContext* context, ChannelHandle handle, uint16_t messageId, const void* data, uint32_t size) noexcept;
using SendToClientFn      = Result(__cdecl*)(const PluginContext* context, ChannelHandle handle, PeerHandle peer, uint16_t messageId, const void* data, uint32_t size) noexcept;
// Resolves one connected peer to that player's authoritative server unit. Call
// this from a scheduled host game-thread callback. Clients cannot resolve peers.
using GetPeerPlayerFn     = Result(__cdecl*)(const PluginContext* context, ChannelHandle handle, PeerHandle peer, PlayerHandle* player) noexcept;

// Starts to observe the client commands whose opcodes are in the registration. The
// host game thread calls the callback after the handler has run (see
// ClientCommandObserver). Any thread may call this function. A plugin may call it
// while it loads or later. A registration made while the plugin loads waits until
// the plugin is active, and then gets events. D2RLoader removes the observers of a
// plugin when the plugin unloads.
//
// Only the host sees client commands. In a game that you join as a client, the
// callback gets no event. A local game has a host, so the callback gets the
// commands of the local player.
//
// Returns Success and writes the handle. Returns InvalidArgument for a null
// pointer, a small structSize, flags that are not 0, an empty opcode mask, or a
// null callback. Returns LimitReached when this plugin has 8 client command
// observers, and OwnerInactive when the plugin is unloading.
using ObserveClientCommandsFn   = Result(__cdecl*)(const PluginContext* context, const ClientCommandObserverRegistration* registration, ClientCommandObserverHandle* handle) noexcept;
// Stops an observer. When it returns, the callback is not running and is never
// called again. If another thread is inside the callback, the call waits until
// that callback returns. So do not call it while you hold a lock that the
// callback also takes. A callback may unregister itself: the call then returns
// at once, and the callback finishes normally. Returns NotFound for a handle that
// is not registered (for example, after a second call) and OwnerMismatch for a
// handle of another plugin.
using UnobserveClientCommandsFn = Result(__cdecl*)(const PluginContext* context, ClientCommandObserverHandle handle) noexcept;

// Adds your wrapper to the chain of one opcode. The host game thread calls the
// callback before the layers below run (see ClientCommandWrapper). Any thread may
// call this function. A plugin may call it while it loads or later. The wrapper has
// priority 0. Among layers of equal priority, it takes its place by the load order
// of your plugin, then by registration order. D2RLoader removes the wrappers of a
// plugin when the plugin unloads.
//
// When you add or remove a wrapper, D2RLoader tries to log the chain of that opcode.
// A logging failure does not change the result. Example:
//   Client command 0x47: wrappers plugin-a -> plugin-b -> D2RLoader handler
//
// Only the host sees client commands. In a game that you join as a client, the
// callback gets no call. A local game has a host, so the callback gets the
// commands of the local player.
//
// The chain runs again for a command that the host retries. The host retries a
// command when its handler returns the result 4. This happens for some move, skill,
// and item commands. Treat every command as one that the host may retry. Your
// wrapper then sees the same command more than once, so it must not count the
// command twice. Return PassThrough to keep the result 4.
//
// Returns Success and writes the handle. Returns InvalidArgument for a null
// pointer, a small structSize, an opcode without a handler, or a null callback.
// Returns AlreadyRegistered when your plugin already has a one-opcode wrapper for
// this opcode (a set registration does not count), LimitReached when a limit is
// used up, and OwnerInactive when the plugin is unloading.
using WrapClientCommandFn   = Result(__cdecl*)(const PluginContext* context, const ClientCommandWrapperRegistration* registration, ClientCommandWrapperHandle* handle) noexcept;
// Removes a wrapper. After Success, no new call can start, even for a command
// already in progress. Removal waits for calls on other threads. Do not hold
// a lock that the callback needs. A callback can remove its own wrapper. Keep
// userData until all calls on this thread return. NotFound means the handle
// is absent, not that a concurrent removal has finished. OwnerMismatch means
// the wrapper belongs to another plugin.
using UnwrapClientCommandFn = Result(__cdecl*)(const PluginContext* context, ClientCommandWrapperHandle handle) noexcept;

// Starts to observe the server commands whose opcodes are in the registration. The
// game thread of the client calls the callback after the handler has run (see
// ServerCommandObserver). Any thread may call this function. A plugin may call it
// while it loads or later. A registration made while the plugin loads waits until
// the plugin is active, and then gets events. D2RLoader removes the observers of a
// plugin when the plugin unloads.
//
// Only a client sees server commands. In a game that you host without a local
// player (a dedicated host), the callback gets no event. A local game has a client
// in the same process, so the callback gets the commands that the local player
// receives.
//
// Returns Success and writes the handle. Returns InvalidArgument for a null
// pointer, a small structSize, flags that are not 0, an empty opcode mask, a mask
// that holds an opcode of 0xAF or more, or a null callback. Returns LimitReached
// when this plugin has 8 server command observers, and OwnerInactive when the
// plugin is unloading.
using ObserveServerCommandsFn   = Result(__cdecl*)(const PluginContext* context, const ServerCommandObserverRegistration* registration, ServerCommandObserverHandle* handle) noexcept;
// Stops an observer. When it returns, the callback is not running and is never
// called again. If another thread is inside the callback, the call waits until that
// callback returns. So do not call it while you hold a lock that the callback also
// takes. A callback may unregister itself: the call then returns at once, and the
// callback finishes normally. Returns NotFound for a handle that is not registered
// (for example, after a second call) and OwnerMismatch for a handle of another
// plugin.
using UnobserveServerCommandsFn = Result(__cdecl*)(const PluginContext* context, ServerCommandObserverHandle handle) noexcept;

// Adds your wrapper to the chain of one opcode. The game thread of the client calls
// the callback before the layers below run (see ServerCommandWrapper). Any thread may
// call this function. A plugin may call it while it loads or later. The wrapper has
// priority 0. Among layers of equal priority, it takes its place by the load order of
// your plugin, then by registration order. D2RLoader removes the wrappers of a plugin
// when the plugin unloads.
//
// When you add or remove a wrapper, D2RLoader tries to log the chain of that opcode.
// A logging failure does not change the result. Example:
//   Server command 0x2B: wrappers plugin-a -> plugin-b -> D2RLoader handler
//
// Only a client sees server commands. In a game that you host without a local player
// (a dedicated host), the callback gets no call. A local game has a client in the
// same process, so the callback gets the commands that the local player receives.
//
// Read the WARNING and "What a wrapper wraps" above the wrapper types before you stop
// a command.
//
// Returns Success and writes the handle. Returns InvalidArgument for a null pointer,
// a small structSize, an opcode of 0xAF or more, or a null callback. Returns
// AlreadyRegistered when your plugin already has a one-opcode wrapper for this
// opcode (a set registration does not count), LimitReached when a limit is used up,
// and OwnerInactive when the plugin is unloading.
using WrapServerCommandFn   = Result(__cdecl*)(const PluginContext* context, const ServerCommandWrapperRegistration* registration, ServerCommandWrapperHandle* handle) noexcept;
// Removes a wrapper. After Success, no new call can start, even for a command
// already in progress. Removal waits for calls on other threads. Do not hold
// a lock that the callback needs. A callback can remove its own wrapper. Keep
// userData until all calls on this thread return. NotFound means the handle
// is absent, not that a concurrent removal has finished. OwnerMismatch means
// the wrapper belongs to another plugin.
using UnwrapServerCommandFn = Result(__cdecl*)(const PluginContext* context, ServerCommandWrapperHandle handle) noexcept;

// Adds your wrapper to the chain of one opcode of the outgoing client commands. The
// thread that sends a command calls the callback before the layers below run (see
// OutgoingClientCommandWrapper). Any thread may call this function. A plugin may call
// it while it loads or later. The wrapper has priority 0. Among layers of equal
// priority, it takes its place by the load order of your plugin, then by registration
// order. D2RLoader removes the wrappers of a plugin when the plugin unloads.
//
// When you add or remove a wrapper, D2RLoader tries to log the chain of that opcode.
// A logging failure does not change the result. Example:
//   Outgoing client command 0x63: wrappers plugin-a -> plugin-b -> sender
//
// Only a client sends client commands. In a game that you host without a local player
// (a dedicated host), the callback gets no call. A local game has a client in the same
// process, so the callback gets the commands that the local player sends.
//
// Read the WARNING and "What a wrapper sees" above the wrapper types before you stop
// a command.
//
// Returns Success and writes the handle. Returns InvalidArgument for a null pointer,
// a small structSize, an opcode without a handler on the host, or a null callback.
// Returns AlreadyRegistered when your plugin already has a one-opcode wrapper for
// this opcode (a set registration does not count), LimitReached when a limit is used
// up, and OwnerInactive when the plugin is unloading.
using WrapOutgoingClientCommandFn   = Result(__cdecl*)(const PluginContext* context, const OutgoingClientCommandWrapperRegistration* registration, OutgoingClientCommandWrapperHandle* handle) noexcept;
// Removes a wrapper. After Success, no new call can start, even for a command
// already in progress. Removal waits for calls on other threads. Do not hold
// a lock that the callback needs. A callback can remove its own wrapper. Keep
// userData until all calls on this thread return. NotFound means the handle
// is absent, not that a concurrent removal has finished. OwnerMismatch means
// the wrapper belongs to another plugin.
using UnwrapOutgoingClientCommandFn = Result(__cdecl*)(const PluginContext* context, OutgoingClientCommandWrapperHandle handle) noexcept;

using WrapClientCommandSetFn = Result(__cdecl*)(const PluginContext* context, const ClientCommandWrapperSetRegistration* registration, ClientCommandWrapperHandle* handle) noexcept;
using WrapServerCommandSetFn = Result(__cdecl*)(const PluginContext* context, const ServerCommandWrapperSetRegistration* registration, ServerCommandWrapperHandle* handle) noexcept;
using WrapOutgoingClientCommandSetFn
    = Result(__cdecl*)(const PluginContext* context, const OutgoingClientCommandWrapperSetRegistration* registration, OutgoingClientCommandWrapperHandle* handle) noexcept;
using SendClientCommandFn = Result(__cdecl*)(const PluginContext* context, const uint8_t* bytes, uint32_t size) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(ChannelHandle) == sizeof(uint64_t));
static_assert(sizeof(PeerHandle) == sizeof(uint64_t));
static_assert(sizeof(ChannelState) == sizeof(uint32_t));
static_assert(sizeof(ConnectionState) == sizeof(uint32_t));
static_assert(sizeof(RejectionReason) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ConnectionEvent>);
static_assert(std::is_trivially_copyable_v<ConnectionEvent>);
static_assert(std::is_standard_layout_v<ChannelRegistration>);
static_assert(std::is_trivially_copyable_v<ChannelRegistration>);
static_assert(std::is_standard_layout_v<ChannelInfo>);
static_assert(std::is_trivially_copyable_v<ChannelInfo>);
static_assert(offsetof(ConnectionEvent, structSize) == 0);
static_assert(offsetof(ConnectionEvent, flags) == 4);
static_assert(offsetof(ConnectionEvent, channel) == 8);
static_assert(offsetof(ConnectionEvent, peer) == 16);
static_assert(offsetof(ConnectionEvent, state) == 24);
static_assert(offsetof(ConnectionEvent, reason) == 28);
static_assert(sizeof(ConnectionEvent) == 32);
static_assert(offsetof(ChannelRegistration, structSize) == 0);
static_assert(offsetof(ChannelRegistration, flags) == 4);
static_assert(offsetof(ChannelRegistration, localChannelId) == 8);
static_assert(offsetof(ChannelRegistration, reserved) == 10);
static_assert(offsetof(ChannelRegistration, reserved2) == 12);
static_assert(offsetof(ChannelRegistration, compatibilityToken) == 16);
static_assert(offsetof(ChannelRegistration, hostMessage) == 24);
static_assert(offsetof(ChannelRegistration, clientMessage) == 32);
static_assert(offsetof(ChannelRegistration, connectionState) == 40);
static_assert(offsetof(ChannelRegistration, userData) == 48);
static_assert(ChannelRegistrationRequiredSize == 56);
static_assert(sizeof(ChannelRegistration) == 56);
static_assert(offsetof(ChannelInfo, structSize) == 0);
static_assert(offsetof(ChannelInfo, flags) == 4);
static_assert(offsetof(ChannelInfo, handle) == 8);
static_assert(offsetof(ChannelInfo, ownerGeneration) == 16);
static_assert(offsetof(ChannelInfo, compatibilityToken) == 24);
static_assert(offsetof(ChannelInfo, localChannelId) == 32);
static_assert(offsetof(ChannelInfo, reserved) == 34);
static_assert(offsetof(ChannelInfo, state) == 36);
static_assert(offsetof(ChannelInfo, connectionState) == 40);
static_assert(offsetof(ChannelInfo, rejectionReason) == 44);
static_assert(offsetof(ChannelInfo, reserved2) == 48);
static_assert(ChannelInfoRequiredSize == 48);
static_assert(sizeof(ChannelInfo) == 56);
static_assert(static_cast<uint32_t>(Result::LimitReached) == 16);
static_assert(sizeof(ClientCommandObserverHandle) == sizeof(uint64_t));
static_assert(sizeof(ClientCommandOwner) == sizeof(uint32_t));
static_assert(sizeof(ClientCommandFlags) == sizeof(uint32_t));
static_assert(static_cast<uint32_t>(ClientCommandOwner::Native) == 1);
static_assert(static_cast<uint32_t>(ClientCommandOwner::D2RLoader) == 2);
static_assert(static_cast<uint32_t>(ClientCommandOwner::Plugin) == 3);
static_assert(static_cast<uint32_t>(ClientCommandFlags::Handled) == 1);
static_assert(static_cast<uint32_t>(ClientCommandFlags::Dropped) == 2);
static_assert(static_cast<uint32_t>(ClientCommandFlags::Ignored) == 4);
static_assert(MaxClientCommandObserversPerPlugin == 8);
static_assert(MaxClientCommandObservers == 64);
static_assert(std::is_standard_layout_v<ClientCommandEvent>);
static_assert(std::is_trivially_copyable_v<ClientCommandEvent>);
static_assert(std::is_standard_layout_v<ClientCommandObserverRegistration>);
static_assert(std::is_trivially_copyable_v<ClientCommandObserverRegistration>);
static_assert(offsetof(ClientCommandEvent, structSize) == 0);
static_assert(offsetof(ClientCommandEvent, opcode) == 4);
static_assert(offsetof(ClientCommandEvent, clientId) == 8);
static_assert(offsetof(ClientCommandEvent, size) == 12);
static_assert(offsetof(ClientCommandEvent, bytes) == 16);
static_assert(offsetof(ClientCommandEvent, result) == 24);
static_assert(offsetof(ClientCommandEvent, owner) == 32);
static_assert(offsetof(ClientCommandEvent, flags) == 36);
static_assert(offsetof(ClientCommandEvent, player) == 40);
static_assert(ClientCommandEventRequiredSize == 40);
static_assert(sizeof(ClientCommandEvent) == 48);
static_assert(offsetof(ClientCommandObserverRegistration, structSize) == 0);
static_assert(offsetof(ClientCommandObserverRegistration, flags) == 4);
static_assert(offsetof(ClientCommandObserverRegistration, opcodes) == 8);
static_assert(offsetof(ClientCommandObserverRegistration, callback) == 40);
static_assert(offsetof(ClientCommandObserverRegistration, userData) == 48);
static_assert(ClientCommandObserverRegistrationRequiredSize == 56);
static_assert(sizeof(ClientCommandObserverRegistration) == 56);
static_assert(static_cast<uint32_t>(Result::AlreadyRegistered) == 17);
static_assert(sizeof(ClientCommandWrapperHandle) == sizeof(uint64_t));
static_assert(sizeof(ClientCommandOutcome) == sizeof(uint32_t));
static_assert(static_cast<uint32_t>(ClientCommandOutcome::Done) == 1);
static_assert(static_cast<uint32_t>(ClientCommandOutcome::Rejected) == 2);
static_assert(static_cast<uint32_t>(ClientCommandOutcome::PassThrough) == 3);
static_assert(MaxClientCommandWrappersPerOpcode == 8);
static_assert(MaxClientCommandWrappers == 64);
static_assert(ClientCommandCallNextError == INT64_MIN);
static_assert(std::is_standard_layout_v<ClientCommandRequest>);
static_assert(std::is_trivially_copyable_v<ClientCommandRequest>);
static_assert(std::is_standard_layout_v<ClientCommandWrapperRegistration>);
static_assert(std::is_trivially_copyable_v<ClientCommandWrapperRegistration>);
static_assert(offsetof(ClientCommandRequest, structSize) == 0);
static_assert(offsetof(ClientCommandRequest, opcode) == 4);
static_assert(offsetof(ClientCommandRequest, clientId) == 8);
static_assert(offsetof(ClientCommandRequest, size) == 12);
static_assert(offsetof(ClientCommandRequest, player) == 16);
static_assert(offsetof(ClientCommandRequest, bytes) == 24);
static_assert(offsetof(ClientCommandRequest, callNext) == 32);
static_assert(offsetof(ClientCommandRequest, callNextToken) == 40);
static_assert(offsetof(ClientCommandRequest, callNextWith) == 48);
static_assert(ClientCommandRequestRequiredSize == 48);
static_assert(ClientCommandRequestCallNextWithFieldEnd == 56);
static_assert(sizeof(ClientCommandRequest) == 56);
static_assert(offsetof(ClientCommandWrapperRegistration, structSize) == 0);
static_assert(offsetof(ClientCommandWrapperRegistration, opcode) == 4);
static_assert(offsetof(ClientCommandWrapperRegistration, callback) == 8);
static_assert(offsetof(ClientCommandWrapperRegistration, userData) == 16);
static_assert(ClientCommandWrapperRegistrationRequiredSize == 24);
static_assert(sizeof(ClientCommandWrapperRegistration) == 24);
static_assert(std::is_standard_layout_v<ClientCommandWrapperSetRegistration>);
static_assert(std::is_trivially_copyable_v<ClientCommandWrapperSetRegistration>);
static_assert(offsetof(ClientCommandWrapperSetRegistration, structSize) == 0);
static_assert(offsetof(ClientCommandWrapperSetRegistration, flags) == 4);
static_assert(offsetof(ClientCommandWrapperSetRegistration, priority) == 8);
static_assert(offsetof(ClientCommandWrapperSetRegistration, reserved) == 12);
static_assert(offsetof(ClientCommandWrapperSetRegistration, opcodes) == 16);
static_assert(offsetof(ClientCommandWrapperSetRegistration, callback) == 48);
static_assert(offsetof(ClientCommandWrapperSetRegistration, userData) == 56);
static_assert(sizeof(ClientCommandWrapperSetRegistration) == 64);
static_assert(static_cast<uint32_t>(Result::WrongThread) == 18);
static_assert(static_cast<uint32_t>(Result::Dropped) == 19);
static_assert(static_cast<uint32_t>(ClientCommandFlags::Modified) == 8);
static_assert(MaxCommandWrapperSetsPerPlugin == 8);
static_assert(MaxCommandWrapperLayersPerOpcode == 64);
static_assert(sizeof(ServerCommandObserverHandle) == sizeof(uint64_t));
static_assert(sizeof(ServerCommandOwner) == sizeof(uint32_t));
static_assert(sizeof(ServerCommandFlags) == sizeof(uint32_t));
static_assert(static_cast<uint32_t>(ServerCommandOwner::Native) == 1);
static_assert(static_cast<uint32_t>(ServerCommandOwner::D2RLoader) == 2);
static_assert(static_cast<uint32_t>(ServerCommandOwner::Plugin) == 3);
static_assert(static_cast<uint32_t>(ServerCommandFlags::Handled) == 1);
static_assert(static_cast<uint32_t>(ServerCommandFlags::Dropped) == 2);
static_assert(static_cast<uint32_t>(ServerCommandFlags::Ignored) == 4);
static_assert(MaxServerCommandObserversPerPlugin == 8);
static_assert(MaxServerCommandObservers == 64);
static_assert(std::is_standard_layout_v<ServerCommandEvent>);
static_assert(std::is_trivially_copyable_v<ServerCommandEvent>);
static_assert(std::is_standard_layout_v<ServerCommandObserverRegistration>);
static_assert(std::is_trivially_copyable_v<ServerCommandObserverRegistration>);
static_assert(offsetof(ServerCommandEvent, structSize) == 0);
static_assert(offsetof(ServerCommandEvent, opcode) == 4);
static_assert(offsetof(ServerCommandEvent, size) == 8);
static_assert(offsetof(ServerCommandEvent, bytes) == 16);
static_assert(offsetof(ServerCommandEvent, owner) == 24);
static_assert(offsetof(ServerCommandEvent, flags) == 28);
static_assert(ServerCommandEventRequiredSize == 32);
static_assert(sizeof(ServerCommandEvent) == 32);
static_assert(offsetof(ServerCommandObserverRegistration, structSize) == 0);
static_assert(offsetof(ServerCommandObserverRegistration, flags) == 4);
static_assert(offsetof(ServerCommandObserverRegistration, opcodes) == 8);
static_assert(offsetof(ServerCommandObserverRegistration, callback) == 40);
static_assert(offsetof(ServerCommandObserverRegistration, userData) == 48);
static_assert(ServerCommandObserverRegistrationRequiredSize == 56);
static_assert(sizeof(ServerCommandObserverRegistration) == 56);
static_assert(sizeof(ServerCommandWrapperHandle) == sizeof(uint64_t));
static_assert(sizeof(ServerCommandOutcome) == sizeof(uint32_t));
static_assert(static_cast<uint32_t>(ServerCommandOutcome::Done) == 1);
static_assert(static_cast<uint32_t>(ServerCommandOutcome::Rejected) == 2);
static_assert(static_cast<uint32_t>(ServerCommandOutcome::PassThrough) == 3);
static_assert(MaxServerCommandWrappersPerOpcode == 8);
static_assert(MaxServerCommandWrappers == 64);
static_assert(ServerCommandCallNextError == INT64_MIN);
static_assert(std::is_standard_layout_v<ServerCommandRequest>);
static_assert(std::is_trivially_copyable_v<ServerCommandRequest>);
static_assert(std::is_standard_layout_v<ServerCommandWrapperRegistration>);
static_assert(std::is_trivially_copyable_v<ServerCommandWrapperRegistration>);
static_assert(offsetof(ServerCommandRequest, structSize) == 0);
static_assert(offsetof(ServerCommandRequest, opcode) == 4);
static_assert(offsetof(ServerCommandRequest, size) == 8);
static_assert(offsetof(ServerCommandRequest, player) == 16);
static_assert(offsetof(ServerCommandRequest, bytes) == 24);
static_assert(offsetof(ServerCommandRequest, callNext) == 32);
static_assert(offsetof(ServerCommandRequest, callNextToken) == 40);
static_assert(ServerCommandRequestRequiredSize == 48);
static_assert(sizeof(ServerCommandRequest) == 48);
static_assert(offsetof(ServerCommandWrapperRegistration, structSize) == 0);
static_assert(offsetof(ServerCommandWrapperRegistration, opcode) == 4);
static_assert(offsetof(ServerCommandWrapperRegistration, callback) == 8);
static_assert(offsetof(ServerCommandWrapperRegistration, userData) == 16);
static_assert(ServerCommandWrapperRegistrationRequiredSize == 24);
static_assert(sizeof(ServerCommandWrapperRegistration) == 24);
static_assert(std::is_standard_layout_v<ServerCommandWrapperSetRegistration>);
static_assert(std::is_trivially_copyable_v<ServerCommandWrapperSetRegistration>);
static_assert(offsetof(ServerCommandWrapperSetRegistration, structSize) == 0);
static_assert(offsetof(ServerCommandWrapperSetRegistration, flags) == 4);
static_assert(offsetof(ServerCommandWrapperSetRegistration, priority) == 8);
static_assert(offsetof(ServerCommandWrapperSetRegistration, reserved) == 12);
static_assert(offsetof(ServerCommandWrapperSetRegistration, opcodes) == 16);
static_assert(offsetof(ServerCommandWrapperSetRegistration, callback) == 48);
static_assert(offsetof(ServerCommandWrapperSetRegistration, userData) == 56);
static_assert(sizeof(ServerCommandWrapperSetRegistration) == 64);
static_assert(sizeof(OutgoingClientCommandWrapperHandle) == sizeof(uint64_t));
static_assert(sizeof(OutgoingClientCommandOutcome) == sizeof(uint32_t));
static_assert(static_cast<uint32_t>(OutgoingClientCommandOutcome::Done) == 1);
static_assert(static_cast<uint32_t>(OutgoingClientCommandOutcome::Rejected) == 2);
static_assert(static_cast<uint32_t>(OutgoingClientCommandOutcome::PassThrough) == 3);
static_assert(MaxOutgoingClientCommandWrappersPerOpcode == 8);
static_assert(MaxOutgoingClientCommandWrappers == 64);
static_assert(OutgoingClientCommandCallNextError == INT64_MIN);
static_assert(std::is_standard_layout_v<OutgoingClientCommandRequest>);
static_assert(std::is_trivially_copyable_v<OutgoingClientCommandRequest>);
static_assert(std::is_standard_layout_v<OutgoingClientCommandWrapperRegistration>);
static_assert(std::is_trivially_copyable_v<OutgoingClientCommandWrapperRegistration>);
static_assert(offsetof(OutgoingClientCommandRequest, structSize) == 0);
static_assert(offsetof(OutgoingClientCommandRequest, opcode) == 4);
static_assert(offsetof(OutgoingClientCommandRequest, size) == 8);
static_assert(offsetof(OutgoingClientCommandRequest, player) == 16);
static_assert(offsetof(OutgoingClientCommandRequest, bytes) == 24);
static_assert(offsetof(OutgoingClientCommandRequest, callNext) == 32);
static_assert(offsetof(OutgoingClientCommandRequest, callNextToken) == 40);
static_assert(offsetof(OutgoingClientCommandRequest, callNextWith) == 48);
static_assert(OutgoingClientCommandRequestRequiredSize == 48);
static_assert(OutgoingClientCommandRequestCallNextWithFieldEnd == 56);
static_assert(sizeof(OutgoingClientCommandRequest) == 56);
static_assert(offsetof(OutgoingClientCommandWrapperRegistration, structSize) == 0);
static_assert(offsetof(OutgoingClientCommandWrapperRegistration, opcode) == 4);
static_assert(offsetof(OutgoingClientCommandWrapperRegistration, callback) == 8);
static_assert(offsetof(OutgoingClientCommandWrapperRegistration, userData) == 16);
static_assert(OutgoingClientCommandWrapperRegistrationRequiredSize == 24);
static_assert(sizeof(OutgoingClientCommandWrapperRegistration) == 24);
static_assert(std::is_standard_layout_v<OutgoingClientCommandWrapperSetRegistration>);
static_assert(std::is_trivially_copyable_v<OutgoingClientCommandWrapperSetRegistration>);
static_assert(offsetof(OutgoingClientCommandWrapperSetRegistration, structSize) == 0);
static_assert(offsetof(OutgoingClientCommandWrapperSetRegistration, flags) == 4);
static_assert(offsetof(OutgoingClientCommandWrapperSetRegistration, priority) == 8);
static_assert(offsetof(OutgoingClientCommandWrapperSetRegistration, reserved) == 12);
static_assert(offsetof(OutgoingClientCommandWrapperSetRegistration, opcodes) == 16);
static_assert(offsetof(OutgoingClientCommandWrapperSetRegistration, callback) == 48);
static_assert(offsetof(OutgoingClientCommandWrapperSetRegistration, userData) == 56);
static_assert(sizeof(OutgoingClientCommandWrapperSetRegistration) == 64);

}

struct NetworkService {
	static constexpr ServiceId Id         = ServiceId::Network;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers a private message channel for local and TCP/IP games. It becomes active after the plugin loads.
	///
	/// D2RLoader identifies the channel by the plugin ID, load scope, and localChannelId. A remote host must register
	/// the same channel with the same compatibilityToken. Either message callback can be null, but not both, and
	/// the connection state callback is optional. Callback data is valid only during the callback, so copy what
	/// you need. The plugin ID must have 1 to 63 bytes.
	/// @param context The plugin context.
	/// @param registration The channel settings. Set structSize to ChannelRegistrationSize.
	/// Set flags, reserved, and reserved2 to 0.
	/// @param handle Receives the channel handle.
	/// @retval Success handle has the new channel handle.
	/// @retval Conflict This plugin ID and load scope already have a channel with this localChannelId.
	/// @retval InvalidArgument A pointer is null, structSize is too small, flags or a reserved field is not 0,
	/// localChannelId is 0, or both message callbacks are null. This also applies if the scope is not Mod or Global,
	/// or if D2RLoader could not copy the plugin ID.
	/// @retval Busy The plugin is already active. Register the channel while the plugin loads.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not create or save the registration.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side shared
	/// @thread any
	/// @when load
	/// @since 0.2.0
	Network::RegisterChannelFn registerChannel;

	/// Removes a channel and closes its connections.
	///
	/// Outside a network callback, the call waits for running calls to the channel's callbacks to finish, so do not
	/// hold a lock that a callback needs. Inside a network callback, the removal does not wait. D2RLoader tries to
	/// notify remote peers, and Success does not confirm that they received the notice.
	///
	/// D2RLoader does not check the calling thread. The notice uses the packet functions of the game, which have
	/// no lock. The game may end the process when another thread calls them.
	/// @param context The plugin context.
	/// @param handle The channel to remove.
	/// @retval Success D2RLoader removed the channel.
	/// @retval NotFound No channel has this handle.
	/// @retval OwnerMismatch The channel belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidChannelHandle.
	/// @retval OwnerInactive D2RLoader could not get a cleanup lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.2.0
	Network::UnregisterChannelFn unregisterChannel;

	/// Reads the channel state, the local client's connection state, and the reason for a rejection.
	///
	/// The call can refresh the session and run a connection state callback on the calling thread before it
	/// returns. D2RLoader does not check the calling thread, and the call reads the game session without a lock.
	/// @param context The plugin context.
	/// @param handle The channel to read.
	/// @param info Receives the channel information. Set structSize to the buffer size in bytes,
	/// at least ChannelInfoRequiredSize.
	/// @retval Success info contains the channel information up to the smaller of the supplied size and ChannelInfoSize.
	/// @retval NotFound No channel has this handle.
	/// @retval OwnerMismatch The channel belongs to another plugin.
	/// @retval InvalidArgument context or info is null, handle is InvalidChannelHandle, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not get a cleanup lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the query.
	/// @retval CallbackFault A structured exception occurred, for example because info is unreadable or unwritable.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.2.0
	Network::GetChannelInfoFn getChannelInfo;

	/// Connects a channel to the host of the current game.
	///
	/// Local games and TCP/IP hosts connect within the same process. A TCP/IP client starts a handshake. Read the
	/// result with getChannelInfo or the connection state callback, and retry after a timeout or HostUnavailable.
	/// A different compatibility token gives a Rejected connection with the reason Incompatible.
	///
	/// D2RLoader does not check the calling thread. The packet functions of the game have no lock, and the game
	/// may end the process when another thread calls them.
	/// @param context The plugin context.
	/// @param handle The channel to connect.
	/// @retval Success The channel is connected, or D2RLoader accepted a TCP/IP connection request for sending.
	/// @retval Busy The channel is not active, or the last TCP/IP request is pending and its retry delay is not over.
	/// Wait 500 milliseconds between attempts.
	/// @retval Unavailable No supported session is ready, or the session is ending. This also applies if D2RLoader
	/// could not prepare or send the connection request.
	/// @retval NotFound No channel has this handle.
	/// @retval OwnerMismatch The channel belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidChannelHandle.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Network::ConnectToHostFn connectToHost;

	/// Sends one plugin message to the host on a connected channel.
	///
	/// D2RLoader copies the payload before the call returns. A remote message uses one packet. In the same process,
	/// the host message callback can run before the call returns.
	///
	/// D2RLoader does not check the calling thread. The packet functions of the game have no lock, and the game
	/// may end the process when another thread calls them.
	/// @param context The plugin context.
	/// @param handle The connected channel.
	/// @param messageId The plugin-defined message ID.
	/// @param data The payload. It can be null only if size is 0.
	/// @param size The payload size in bytes, from 0 to MaxPayloadSize (4,096).
	/// @retval Success D2RLoader accepted the message. This does not confirm that the host callback ran.
	/// @retval PayloadTooLarge size exceeds MaxPayloadSize. D2RLoader sends nothing.
	/// @retval NotConnected The channel has no host connection in the current game.
	/// @retval RateLimited The message would exceed the traffic limit in bytes or messages. Send it again later.
	/// @retval Busy The local network callback depth is already 2 or more.
	/// @retval NotFound No channel has this handle.
	/// @retval OwnerMismatch The channel belongs to another plugin.
	/// @retval InvalidArgument context is null, handle is InvalidChannelHandle, or data is null for a nonempty payload.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin, or the channel is not active.
	/// @retval Unavailable The session is ending, or D2RLoader could not prepare or send the message.
	/// @retval CallbackFault A structured exception occurred, for example because the payload is unreadable.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Network::SendToHostFn sendToHost;

	/// Sends one plugin message from the host to a connected peer.
	///
	/// D2RLoader copies the payload before the call returns. A remote message uses one packet. The local client's
	/// callback can run before the call returns. A reply to a remote sender from its host message callback on the
	/// same channel waits until the callback dispatch ends.
	///
	/// D2RLoader does not check the calling thread. The packet functions of the game have no lock, and the game
	/// may end the process when another thread calls them.
	/// @param context The plugin context.
	/// @param handle The channel that owns the peer connection.
	/// @param peer The connected peer. Use the peer handle from the host message callback to reply.
	/// @param messageId The plugin-defined message ID.
	/// @param data The payload. It can be null only if size is 0.
	/// @param size The payload size in bytes, from 0 to MaxPayloadSize (4,096).
	/// @retval Success D2RLoader accepted the message. This does not confirm that the client callback ran.
	/// @retval PayloadTooLarge size exceeds MaxPayloadSize. D2RLoader sends nothing.
	/// @retval WrongRole The game is a TCP/IP client.
	/// @retval StaleHandle The peer has no live connection in the current game.
	/// @retval RateLimited The message would exceed the traffic limit in bytes or messages. Send it again later.
	/// @retval Busy The local network callback depth is already 3 or more.
	/// @retval NotFound No channel has this handle.
	/// @retval OwnerMismatch The channel belongs to another plugin, or the remote peer belongs to a different channel.
	/// @retval InvalidArgument context is null, handle is InvalidChannelHandle, peer is InvalidPeerHandle,
	/// or data is null for a nonempty payload.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin, or the channel is not active.
	/// @retval Unavailable The session is ending, or D2RLoader could not prepare or queue the message.
	/// @retval CallbackFault A structured exception occurred, for example because the payload is unreadable.
	/// @side server
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Network::SendToClientFn sendToClient;

	/// Finds the host's player unit for a connected peer and returns a player handle for your plugin.
	///
	/// The peer may be a remote player. Keep the peer handle and schedule a host game callback to look up the player.
	/// @param context The plugin context.
	/// @param handle The channel that owns the peer connection.
	/// @param peer The connected peer whose player you need.
	/// @param player Receives the player handle. D2RLoader first writes InvalidPlayerHandle to this output.
	/// @retval Success player has the handle of the connected player's server unit.
	/// @retval WrongRole The session is neither a local game nor a host game.
	/// @retval NotConnected The peer has no connection on this channel or no matching player in the current game.
	/// @retval Busy The call did not come from the game thread with a current game, or the channel is not active.
	/// @retval NotFound No channel has this handle.
	/// @retval OwnerMismatch The channel belongs to another plugin.
	/// @retval InvalidArgument context or player is null, handle is InvalidChannelHandle, or peer is InvalidPeerHandle.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin, or the plugin is not active.
	/// @retval Unavailable D2RLoader could not create a handle for the player.
	/// @retval CallbackFault A structured exception occurred, for example because player is unwritable.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Network::GetPeerPlayerFn getPeerPlayer;

	/// Registers a read-only observer for selected client commands on the host.
	///
	/// D2RLoader calls observers on the host game thread in registration order after it handles, drops, or ignores
	/// the command. If a wrapper ran, the event reports owner Plugin and the final result of the chain. A local
	/// game also has a host, but a remote client gets no events. The event and its bytes are valid only during the
	/// callback. Return quickly. An observer registered during load starts after the plugin loads, and D2RLoader
	/// removes it when the plugin unloads.
	/// @param context The plugin context.
	/// @param registration The opcode mask and callback. Set structSize to ClientCommandObserverRegistrationSize
	/// and flags to 0.
	/// @param handle Receives the observer handle.
	/// @retval Success handle has the new observer handle.
	/// @retval LimitReached This plugin already has 8 client command observers.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, flags is not 0,
	/// or the opcode mask is empty.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not create or save the observer.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::ObserveClientCommandsFn observeClientCommands;

	/// Removes a client command observer and waits for its callback to finish if it runs on another thread.
	///
	/// Do not hold a lock that the callback needs. A callback can remove itself without waiting.
	/// @param context The plugin context.
	/// @param handle The observer to remove.
	/// @retval Success D2RLoader removed the observer. It will not call it again.
	/// @retval NotFound No observer has this handle.
	/// @retval OwnerMismatch The observer belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidClientCommandObserverHandle.
	/// @retval OwnerInactive D2RLoader could not get a cleanup lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::UnobserveClientCommandsFn unobserveClientCommands;

	/// Adds a wrapper to one client command on the host. The wrapper can run the next layer or stop the command.
	///
	/// The host game thread runs wrappers by priority (this wrapper has priority 0), then plugin load order, then
	/// registration order, and calls the handler if the chain reaches it. A local game also has a host, but a remote
	/// client gets no calls. The request and its bytes are read-only and valid only during the callback. Call
	/// callNext or callNextWith at most once and only on that thread. Return PassThrough to keep the result of
	/// callNext, or to continue the chain without a call. The host can retry a command, so the wrapper can see it
	/// again.
	///
	/// Return quickly, without waiting. A wrapper registered during load starts after the plugin loads, and
	/// D2RLoader removes it when the plugin unloads. A failed call adds no wrapper. D2RLoader tries to log the
	/// chain when a wrapper is added or removed. A logging failure does not change the result.
	/// @param context The plugin context.
	/// @param registration The opcode and callback. Set structSize to ClientCommandWrapperRegistrationSize.
	/// @param handle Receives the wrapper handle.
	/// @retval Success handle has the new wrapper handle.
	/// @retval AlreadyRegistered This plugin already has a one-opcode wrapper for this opcode. Remove that wrapper
	/// first. A set registration of this plugin that holds the opcode does not cause this result.
	/// @retval LimitReached This opcode already has MaxCommandWrapperLayersPerOpcode layers.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, or the opcode has no handler.
	/// Use an opcode from 0x01 to 0x63, or 0x65.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::WrapClientCommandFn wrapClientCommand;

	/// Removes a client command wrapper and waits for its callback to finish if it runs on another thread.
	///
	/// Do not hold a lock that the callback needs. Removal does not wait for calls on this thread. After Success,
	/// you can release this wrapper's userData once all its calls on this thread return.
	/// A command already in progress keeps its chain, but skips the removed wrapper if it has not started.
	/// @param context The plugin context.
	/// @param handle The wrapper to remove.
	/// @retval Success D2RLoader removed the wrapper. It will not call it again.
	/// @retval NotFound No wrapper has this handle. Another removal may still be waiting for a callback.
	/// @retval OwnerMismatch The wrapper belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidClientCommandWrapperHandle.
	/// @retval OwnerInactive D2RLoader could not get a cleanup lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::UnwrapClientCommandFn unwrapClientCommand;

	/// Registers a read-only observer for selected server commands on the game client.
	///
	/// The client's game thread calls observers in registration order after command handling and statistics.
	/// The event can also report a dropped or ignored command, and an empty native handler can have owner D2RLoader.
	/// A local game has a client, but a dedicated host gets no events. The event and its bytes are valid only during
	/// the callback. Return quickly. An observer registered during load starts after the plugin loads, and D2RLoader
	/// removes it when the plugin unloads.
	/// @param context The plugin context.
	/// @param registration The opcode mask and callback. Set structSize to ServerCommandObserverRegistrationSize
	/// and flags to 0.
	/// @param handle Receives the observer handle.
	/// @retval Success handle has the new observer handle.
	/// @retval LimitReached This plugin already has 8 server command observers.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, flags is not 0,
	/// or the opcode mask is empty or contains an opcode above 0xAE.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not create or save the observer.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::ObserveServerCommandsFn observeServerCommands;

	/// Removes a server command observer and waits for its callback to finish if it runs on another thread.
	///
	/// Do not hold a lock that the callback needs. A callback can remove itself without waiting.
	/// @param context The plugin context.
	/// @param handle The observer to remove.
	/// @retval Success D2RLoader removed the observer. It will not call it again.
	/// @retval NotFound No observer has this handle.
	/// @retval OwnerMismatch The observer belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidServerCommandObserverHandle.
	/// @retval OwnerInactive D2RLoader could not get a cleanup lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::UnobserveServerCommandsFn unobserveServerCommands;

	/// Adds a wrapper to one server command on the game client. The wrapper can run the next layer or stop the handler.
	///
	/// Stopping a handler can make the client and host disagree, and it does not stop an update that the client
	/// already queued for a unit. The client's game thread runs wrappers by priority (this wrapper has priority 0),
	/// then plugin load order, then registration order. A local game has a client, but a dedicated host gets no
	/// calls. The request and its bytes are read-only and valid only during the callback. Call callNext at most once
	/// and only on that thread. PassThrough without callNext continues the chain.
	///
	/// Return quickly, without waiting. A wrapper registered during load starts after the plugin loads, and
	/// D2RLoader removes it when the plugin unloads. A failed call adds no wrapper. D2RLoader tries to log the
	/// chain when a wrapper is added or removed. A logging failure does not change the result.
	/// @param context The plugin context.
	/// @param registration The opcode and callback. Set structSize to ServerCommandWrapperRegistrationSize.
	/// @param handle Receives the wrapper handle.
	/// @retval Success handle has the new wrapper handle.
	/// @retval AlreadyRegistered This plugin already has a one-opcode wrapper for this opcode. Remove that wrapper
	/// first. A set registration of this plugin that holds the opcode does not cause this result.
	/// @retval LimitReached This opcode already has MaxCommandWrapperLayersPerOpcode layers.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, or the opcode is above 0xAE
	/// or has no handler.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::WrapServerCommandFn wrapServerCommand;

	/// Removes a server command wrapper and waits for its callback to finish if it runs on another thread.
	///
	/// Do not hold a lock that the callback needs. Removal does not wait for calls on this thread. After Success,
	/// you can release this wrapper's userData once all its calls on this thread return.
	/// A command already in progress keeps its chain, but skips the removed wrapper if it has not started.
	/// @param context The plugin context.
	/// @param handle The wrapper to remove.
	/// @retval Success D2RLoader removed the wrapper. It will not call it again.
	/// @retval NotFound No wrapper has this handle. Another removal may still be waiting for a callback.
	/// @retval OwnerMismatch The wrapper belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidServerCommandWrapperHandle.
	/// @retval OwnerInactive D2RLoader could not get a cleanup lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Network::UnwrapServerCommandFn unwrapServerCommand;

	/// Adds a wrapper for one outgoing client command. The wrapper can change, stop, or pass the command to the next layer.
	///
	/// Before it runs wrappers on the UI thread, the client normally skips a command whose bytes repeat the last
	/// send in the same packet generation. Stat changes (0x3A) bypass this check. For vendor subscriptions (0x38),
	/// only the 9-byte requests for a vendor stock refresh (request type 0xD2520001) or the monster HUD
	/// (0xD2520002) bypass it.
	///
	/// A later wrapper can stop the command. If a wrapper replaces the bytes, the sender checks the final bytes
	/// for a repeat before it writes them. A callback does not prove that the client sent the command. For a call to
	/// sendClientCommand, check its result. A stop does not undo earlier changes to the game and can leave it
	/// waiting for a reply.
	///
	/// Wrappers run by priority (this wrapper has priority 0), then plugin load order, then registration order.
	/// A local game has a client. A dedicated host gets no calls. Private plugin channel messages bypass the wrappers.
	/// The request and its bytes are read-only and valid only during the callback. Run the next layer at most once,
	/// with callNext or callNextWith on that thread. PassThrough continues the chain if neither ran the next layer.
	///
	/// Return quickly, without waiting. A wrapper registered during load starts after the plugin loads, and
	/// D2RLoader removes it when the plugin unloads. A failed call adds no wrapper. D2RLoader tries to log the
	/// chain when a wrapper is added or removed. A logging failure does not change the result.
	/// @param context The plugin context.
	/// @param registration The opcode and callback. Set structSize to OutgoingClientCommandWrapperRegistrationSize.
	/// @param handle Receives the wrapper handle.
	/// @retval Success handle has the new wrapper handle.
	/// @retval AlreadyRegistered This plugin already has a one-opcode wrapper for this opcode. Remove that wrapper
	/// first. A set registration of this plugin that holds the opcode does not cause this result.
	/// @retval LimitReached This opcode already has MaxCommandWrapperLayersPerOpcode layers.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, or the opcode has no handler
	/// on the host.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.5.0
	Network::WrapOutgoingClientCommandFn wrapOutgoingClientCommand;

	/// Removes an outgoing client command wrapper and waits for its callback to finish if it runs on another thread.
	///
	/// Do not hold a lock that the callback needs. Removal does not wait for calls on this thread. After Success,
	/// you can release this wrapper's userData once all its calls on this thread return.
	/// A command already in progress keeps its chain, but skips the removed wrapper if it has not started.
	/// @param context The plugin context.
	/// @param handle The wrapper to remove.
	/// @retval Success D2RLoader removed the wrapper. It will not call it again.
	/// @retval NotFound No wrapper has this handle. Another removal may still be waiting for a callback.
	/// @retval OwnerMismatch The wrapper belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidOutgoingClientCommandWrapperHandle.
	/// @retval OwnerInactive D2RLoader could not get a cleanup lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.5.0
	Network::UnwrapOutgoingClientCommandFn unwrapOutgoingClientCommand;

	/// Adds one host-side wrapper for a set of client opcodes. Each selected opcode gets one layer in its chain.
	///
	/// The callback, the request, and the outcomes are those of wrapClientCommand. Remove the wrapper with
	/// unwrapClientCommand. A wrapper registered during load starts after the plugin loads, and D2RLoader removes it
	/// when the plugin unloads. A failed call adds no layer. D2RLoader tries to log each selected chain on registration
	/// and removal. A logging failure does not change the result.
	/// As for wrapClientCommand, D2RLoader catches a structured exception in the callback, logs it, and runs the layers
	/// below. After the third fault, counted over all opcodes of the set, it removes the whole registration.
	/// Example: wrap all host commands with priority 10.
	///
	///     ClientCommandWrapperSetRegistration registration {};
	///     registration.structSize = ClientCommandWrapperSetRegistrationSize;
	///     registration.priority   = 10;
	///     registration.opcodes    = ClientCommands::AllGameOpcodes();
	///     registration.callback   = &OnClientCommand;
	///     network->wrapClientCommandSet(context, &registration, &handle);
	/// @param context The plugin context.
	/// @param registration The priority, the opcode set, and the callback. Set structSize to
	/// ClientCommandWrapperSetRegistrationSize.
	/// @param handle Receives the wrapper handle.
	/// @retval Success handle has the new wrapper handle.
	/// @retval LimitReached This plugin already has MaxCommandWrapperSetsPerPlugin set registrations for client
	/// commands, or a selected opcode already has MaxCommandWrapperLayersPerOpcode layers. D2RLoader adds no layer.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, flags or reserved is not
	/// zero, the set is empty, or the set has an opcode without a host handler.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Network::WrapClientCommandSetFn wrapClientCommandSet;

	/// Adds one client-side wrapper for a set of server opcodes. Each selected opcode gets one layer in its chain.
	///
	/// The callback, the request, and the outcomes are those of wrapServerCommand. Remove the wrapper with
	/// unwrapServerCommand. A wrapper registered during load starts after the plugin loads, and D2RLoader removes it
	/// when the plugin unloads. A failed call adds no layer. D2RLoader tries to log each selected chain on registration
	/// and removal. A logging failure does not change the result.
	/// As for wrapServerCommand, D2RLoader catches a structured exception in the callback, logs it, and runs the layers
	/// below. After the third fault, counted over all opcodes of the set, it removes the whole registration.
	/// Read the WARNING above the server command wrapper types before you stop a command.
	/// @param context The plugin context.
	/// @param registration The priority, the opcode set, and the callback. Set structSize to
	/// ServerCommandWrapperSetRegistrationSize.
	/// @param handle Receives the wrapper handle.
	/// @retval Success handle has the new wrapper handle.
	/// @retval LimitReached This plugin already has MaxCommandWrapperSetsPerPlugin set registrations for server
	/// commands, or a selected opcode already has MaxCommandWrapperLayersPerOpcode layers. D2RLoader adds no layer.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, flags or reserved is not
	/// zero, the set is empty, or the set has an opcode without a client handler, for example 0xAF or above.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Network::WrapServerCommandSetFn wrapServerCommandSet;

	/// Adds one wrapper for a set of outgoing client opcodes. Each selected opcode gets one layer in its chain.
	///
	/// The callback, the request, and the outcomes are those of wrapOutgoingClientCommand. Remove the wrapper with
	/// unwrapOutgoingClientCommand. A wrapper registered during load starts after the plugin loads, and D2RLoader
	/// removes it when the plugin unloads. A failed call adds no layer. D2RLoader tries to log each selected chain on
	/// registration and removal. A logging failure does not change the result.
	/// As for wrapOutgoingClientCommand, D2RLoader catches a structured exception in the callback, logs it, and
	/// runs the layers below. After the third fault, counted over all opcodes of the set, it removes the whole
	/// registration.
	/// @param context The plugin context.
	/// @param registration The priority, the opcode set, and the callback. Set structSize to
	/// OutgoingClientCommandWrapperSetRegistrationSize.
	/// @param handle Receives the wrapper handle.
	/// @retval Success handle has the new wrapper handle.
	/// @retval LimitReached This plugin already has MaxCommandWrapperSetsPerPlugin set registrations for outgoing
	/// client commands, or a selected opcode already has MaxCommandWrapperLayersPerOpcode layers. D2RLoader adds no
	/// layer.
	/// @retval InvalidArgument A pointer or the callback is null, structSize is too small, flags or reserved is not
	/// zero, the set is empty, or the set has an opcode without a host handler.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault A structured exception occurred, for example when reading registration or writing handle.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Network::WrapOutgoingClientCommandSetFn wrapOutgoingClientCommandSet;

	/// Sends one game client command from the local client to the host, as the game sends it.
	///
	/// The client checks for a repeat before it runs outgoing wrappers and again on the final bytes if a wrapper
	/// replaces them. See wrapOutgoingClientCommand for the repeat exceptions. Only a command that reaches the write
	/// counts in the send statistics. The host handles it as a command from a client without plugins.
	/// D2RLoader copies the bytes before the call returns.
	/// Example: send a stat point for Strength (stat 0).
	///
	///     ClientCommands::StatChangeCommand command {};
	///     command.opcode = ClientCommands::StatChangeOpcode;
	///     network->sendClientCommand(context, reinterpret_cast<const uint8_t*>(&command), ClientCommands::StatChangeCommandSize);
	/// @param context The plugin context.
	/// @param bytes The command. bytes[0] is the opcode. It must have a host handler (0x01 to 0x63, or 0x65).
	/// @param size The number of bytes, including the opcode. It must equal the length that the game gives this
	/// command, and it can be at most 512.
	/// @retval Success D2RLoader gave the command to the connection. This does not confirm that the host handled it.
	/// @retval Dropped The repeat check or the outgoing wrapper chain stopped the command. Nothing was sent.
	/// @retval InvalidArgument context or bytes is null, the opcode has no host handler, or size is not the length of
	/// the command.
	/// @retval NotConnected There is no game connection or no local player.
	/// @retval Busy The call came from inside an outgoing client command wrapper. Nothing was sent.
	/// @retval WrongThread The call did not come from the UI thread (the thread that sends the game's client commands).
	/// Nothing was sent.
	/// @retval OwnerInactive D2RLoader could not get a live lease for the plugin.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading bytes.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Network::SendClientCommandFn sendClientCommand;
};

inline constexpr uint32_t NetworkServiceSize                              = static_cast<uint32_t>(sizeof(NetworkService));
// The end of the first V1 table. This value does not grow when a field is added.
// Check the FieldEnd value of a newer field before you use that field.
inline constexpr uint32_t NetworkServiceRequiredSize                      = static_cast<uint32_t>(offsetof(NetworkService, getPeerPlayer) + sizeof(Network::GetPeerPlayerFn));
inline constexpr uint32_t NetworkServiceRegisterChannelFieldEnd           = static_cast<uint32_t>(offsetof(NetworkService, registerChannel) + sizeof(Network::RegisterChannelFn));
inline constexpr uint32_t NetworkServiceUnregisterChannelFieldEnd         = static_cast<uint32_t>(offsetof(NetworkService, unregisterChannel) + sizeof(Network::UnregisterChannelFn));
inline constexpr uint32_t NetworkServiceGetChannelInfoFieldEnd            = static_cast<uint32_t>(offsetof(NetworkService, getChannelInfo) + sizeof(Network::GetChannelInfoFn));
inline constexpr uint32_t NetworkServiceConnectToHostFieldEnd             = static_cast<uint32_t>(offsetof(NetworkService, connectToHost) + sizeof(Network::ConnectToHostFn));
inline constexpr uint32_t NetworkServiceSendToHostFieldEnd                = static_cast<uint32_t>(offsetof(NetworkService, sendToHost) + sizeof(Network::SendToHostFn));
inline constexpr uint32_t NetworkServiceSendToClientFieldEnd              = static_cast<uint32_t>(offsetof(NetworkService, sendToClient) + sizeof(Network::SendToClientFn));
inline constexpr uint32_t NetworkServiceGetPeerPlayerFieldEnd             = static_cast<uint32_t>(offsetof(NetworkService, getPeerPlayer) + sizeof(Network::GetPeerPlayerFn));
inline constexpr uint32_t NetworkServiceObserveClientCommandsFieldEnd     = static_cast<uint32_t>(offsetof(NetworkService, observeClientCommands) + sizeof(Network::ObserveClientCommandsFn));
inline constexpr uint32_t NetworkServiceUnobserveClientCommandsFieldEnd   = static_cast<uint32_t>(offsetof(NetworkService, unobserveClientCommands) + sizeof(Network::UnobserveClientCommandsFn));
inline constexpr uint32_t NetworkServiceWrapClientCommandFieldEnd         = static_cast<uint32_t>(offsetof(NetworkService, wrapClientCommand) + sizeof(Network::WrapClientCommandFn));
inline constexpr uint32_t NetworkServiceUnwrapClientCommandFieldEnd       = static_cast<uint32_t>(offsetof(NetworkService, unwrapClientCommand) + sizeof(Network::UnwrapClientCommandFn));
inline constexpr uint32_t NetworkServiceObserveServerCommandsFieldEnd     = static_cast<uint32_t>(offsetof(NetworkService, observeServerCommands) + sizeof(Network::ObserveServerCommandsFn));
inline constexpr uint32_t NetworkServiceUnobserveServerCommandsFieldEnd   = static_cast<uint32_t>(offsetof(NetworkService, unobserveServerCommands) + sizeof(Network::UnobserveServerCommandsFn));
inline constexpr uint32_t NetworkServiceWrapServerCommandFieldEnd         = static_cast<uint32_t>(offsetof(NetworkService, wrapServerCommand) + sizeof(Network::WrapServerCommandFn));
inline constexpr uint32_t NetworkServiceUnwrapServerCommandFieldEnd       = static_cast<uint32_t>(offsetof(NetworkService, unwrapServerCommand) + sizeof(Network::UnwrapServerCommandFn));
inline constexpr uint32_t NetworkServiceWrapOutgoingClientCommandFieldEnd = static_cast<uint32_t>(offsetof(NetworkService, wrapOutgoingClientCommand) + sizeof(Network::WrapOutgoingClientCommandFn));
inline constexpr uint32_t NetworkServiceUnwrapOutgoingClientCommandFieldEnd
    = static_cast<uint32_t>(offsetof(NetworkService, unwrapOutgoingClientCommand) + sizeof(Network::UnwrapOutgoingClientCommandFn));
inline constexpr uint32_t NetworkServiceWrapClientCommandSetFieldEnd = static_cast<uint32_t>(offsetof(NetworkService, wrapClientCommandSet) + sizeof(Network::WrapClientCommandSetFn));
inline constexpr uint32_t NetworkServiceWrapServerCommandSetFieldEnd = static_cast<uint32_t>(offsetof(NetworkService, wrapServerCommandSet) + sizeof(Network::WrapServerCommandSetFn));
inline constexpr uint32_t NetworkServiceWrapOutgoingClientCommandSetFieldEnd
    = static_cast<uint32_t>(offsetof(NetworkService, wrapOutgoingClientCommandSet) + sizeof(Network::WrapOutgoingClientCommandSetFn));
inline constexpr uint32_t NetworkServiceSendClientCommandFieldEnd = static_cast<uint32_t>(offsetof(NetworkService, sendClientCommand) + sizeof(Network::SendClientCommandFn));

inline auto HasNetworkServiceField(const NetworkService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == NetworkService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<NetworkService>);
static_assert(std::is_trivially_copyable_v<NetworkService>);
static_assert(offsetof(NetworkService, registerChannel) == 8);
static_assert(offsetof(NetworkService, unregisterChannel) == 16);
static_assert(offsetof(NetworkService, getChannelInfo) == 24);
static_assert(offsetof(NetworkService, connectToHost) == 32);
static_assert(offsetof(NetworkService, sendToHost) == 40);
static_assert(offsetof(NetworkService, sendToClient) == 48);
static_assert(offsetof(NetworkService, getPeerPlayer) == 56);
static_assert(NetworkServiceRegisterChannelFieldEnd == 16);
static_assert(NetworkServiceUnregisterChannelFieldEnd == 24);
static_assert(NetworkServiceGetChannelInfoFieldEnd == 32);
static_assert(NetworkServiceConnectToHostFieldEnd == 40);
static_assert(NetworkServiceSendToHostFieldEnd == 48);
static_assert(NetworkServiceSendToClientFieldEnd == 56);
static_assert(NetworkServiceGetPeerPlayerFieldEnd == 64);
static_assert(offsetof(NetworkService, observeClientCommands) == 64);
static_assert(offsetof(NetworkService, unobserveClientCommands) == 72);
static_assert(NetworkServiceObserveClientCommandsFieldEnd == 72);
static_assert(NetworkServiceUnobserveClientCommandsFieldEnd == 80);
static_assert(offsetof(NetworkService, wrapClientCommand) == 80);
static_assert(offsetof(NetworkService, unwrapClientCommand) == 88);
static_assert(NetworkServiceWrapClientCommandFieldEnd == 88);
static_assert(NetworkServiceUnwrapClientCommandFieldEnd == 96);
static_assert(offsetof(NetworkService, observeServerCommands) == 96);
static_assert(offsetof(NetworkService, unobserveServerCommands) == 104);
static_assert(NetworkServiceObserveServerCommandsFieldEnd == 104);
static_assert(NetworkServiceUnobserveServerCommandsFieldEnd == 112);
static_assert(offsetof(NetworkService, wrapServerCommand) == 112);
static_assert(offsetof(NetworkService, unwrapServerCommand) == 120);
static_assert(NetworkServiceWrapServerCommandFieldEnd == 120);
static_assert(NetworkServiceUnwrapServerCommandFieldEnd == 128);
static_assert(offsetof(NetworkService, wrapOutgoingClientCommand) == 128);
static_assert(offsetof(NetworkService, unwrapOutgoingClientCommand) == 136);
static_assert(NetworkServiceWrapOutgoingClientCommandFieldEnd == 136);
static_assert(NetworkServiceUnwrapOutgoingClientCommandFieldEnd == 144);
static_assert(offsetof(NetworkService, wrapClientCommandSet) == 144);
static_assert(offsetof(NetworkService, wrapServerCommandSet) == 152);
static_assert(offsetof(NetworkService, wrapOutgoingClientCommandSet) == 160);
static_assert(offsetof(NetworkService, sendClientCommand) == 168);
static_assert(NetworkServiceWrapClientCommandSetFieldEnd == 152);
static_assert(NetworkServiceWrapServerCommandSetFieldEnd == 160);
static_assert(NetworkServiceWrapOutgoingClientCommandSetFieldEnd == 168);
static_assert(NetworkServiceSendClientCommandFieldEnd == 176);
static_assert(NetworkServiceRequiredSize == 64);
static_assert(sizeof(NetworkService) == 176);

}
