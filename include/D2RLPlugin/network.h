#pragma once

#include <D2RLPlugin/client_commands.h>
#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Network {

using ChannelHandle = uint64_t;
using PeerHandle    = uint64_t;

inline constexpr ChannelHandle InvalidChannelHandle = 0;
inline constexpr PeerHandle    InvalidPeerHandle    = 0;

// The largest payload of one message, in bytes. One message travels in one
// network packet. The limit is the same for sendToHost and sendToClient. A call
// with a larger size returns Result::PayloadTooLarge, and D2RLoader sends nothing.
// For example, D2RLoader sends a payload of 4096 bytes. It refuses 4097 bytes.
// Older D2RLoader versions allowed at most 224 bytes.
inline constexpr uint32_t MaxPayloadSize = 4096;

enum class Result : uint32_t {
	Success           = 0,
	InvalidArgument   = 1,
	Unsupported       = 2,
	Unavailable       = 3,
	Conflict          = 4,
	NotFound          = 5,
	Busy              = 6,
	OwnerInactive     = 7,
	OwnerMismatch     = 8,
	StaleHandle       = 9,
	CallbackFault     = 10,
	PayloadTooLarge   = 11,
	NotConnected      = 12,
	WrongRole         = 13,
	Incompatible      = 14,
	RateLimited       = 15,
	// observeClientCommands returns this when the plugin already has
	// MaxClientCommandObserversPerPlugin observers, or all plugins together have
	// MaxClientCommandObservers. wrapClientCommand returns it when the opcode
	// already has MaxClientCommandWrappersPerOpcode wrappers, or all plugins
	// together have MaxClientCommandWrappers.
	LimitReached      = 16,
	// wrapClientCommand returns this when the plugin already has a wrapper for the
	// same opcode. Remove the old wrapper first.
	AlreadyRegistered = 17,
};

enum class ChannelState : uint32_t {
	Unknown = 0,
	Staged  = 1,
	Active  = 2,
	Closing = 3,
};

enum class ConnectionState : uint32_t {
	Disconnected = 0,
	Connecting   = 1,
	Connected    = 2,
	Rejected     = 3,
};

enum class RejectionReason : uint32_t {
	None               = 0,
	UnknownPlugin      = 1,
	UnknownChannel     = 2,
	ScopeMismatch      = 3,
	Incompatible       = 4,
	ProtocolMismatch   = 5,
	HostUnavailable    = 6,
	RegistrationClosed = 7,
};

struct ConnectionEvent {
	uint32_t        structSize;
	uint32_t        flags;
	ChannelHandle   channel;
	PeerHandle      peer;
	ConnectionState state;
	RejectionReason reason;
};

using HostMessageCallback = void(__cdecl*)(const PluginContext* context, ChannelHandle channel, PeerHandle peer, uint16_t messageId, const void* data, uint32_t size, void* userData) noexcept;

using ClientMessageCallback = void(__cdecl*)(const PluginContext* context, ChannelHandle channel, uint16_t messageId, const void* data, uint32_t size, void* userData) noexcept;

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

using ClientCommandObserverHandle = uint64_t;

inline constexpr ClientCommandObserverHandle InvalidClientCommandObserverHandle = 0;

// One plugin may register at most 8 observers. All plugins together may register
// at most 64. A call over a limit returns Result::LimitReached.
inline constexpr uint32_t MaxClientCommandObserversPerPlugin = 8;
inline constexpr uint32_t MaxClientCommandObservers          = 64;

// The value of ClientCommandEvent::clientId when the host knows no client for the
// command.
inline constexpr uint32_t InvalidClientCommandClientId = 0xFFFFFFFF;

// Who handled a command. A later version may add more values, so compare with ==
// and keep a default branch.
enum class ClientCommandOwner : uint32_t {
	Native    = 1, // The game's own handler.
	D2RLoader = 2, // A handler of D2RLoader, or D2RLoader itself dropped the command.
	Plugin    = 3, // At least one plugin wrapper ran for the command. See wrapClientCommand.
};

// What happened to a command. Today each event has exactly one of Handled,
// Dropped, and Ignored. A later version may add more flags, so test a flag with
// HasClientCommandFlag and do not compare the whole value.
enum class ClientCommandFlags : uint32_t {
	None    = 0,
	// The handler ran, and D2RLoader did not drop the command. `result` is the
	// result of the handler. A handler may still answer "no" by a game rule, for
	// example a gold drop with more gold than the player has. The game gives that
	// answer as a result (1 in this example), and the event still has Handled.
	Handled = 1,
	// D2RLoader refused the command because of a check of its own, for example a
	// command of the wrong size, or opcode 0x62 with a category that the game
	// cannot answer. The command changed nothing in the game. `result` is the value
	// that the host returned for it (0 in most cases). A command that no handler
	// can run also has this flag. A command that a plugin wrapper refused (it
	// returned Rejected and did not call callNext) has this flag too. Then `owner`
	// is Plugin.
	Dropped = 2,
	// The host did not run the handler. The player was dead or dying, could not be
	// interrupted, or had no player data. `result` is 0.
	Ignored = 4,
};

constexpr auto operator |(ClientCommandFlags left, ClientCommandFlags right) noexcept -> ClientCommandFlags {
	return static_cast<ClientCommandFlags>(static_cast<uint32_t>(left) | static_cast<uint32_t>(right));
}

constexpr auto HasClientCommandFlag(ClientCommandFlags flags, ClientCommandFlags flag) noexcept -> bool {
	return (static_cast<uint32_t>(flags) & static_cast<uint32_t>(flag)) != 0;
}

// One client command that reached the host. D2RLoader builds the event on the
// stack for each call and passes a pointer to it. The pointer, and `bytes`, are
// valid only during the call. Copy what you need.
//
// Check structSize before you read a field that a later version may add. The
// first version has the fields up to and including `flags`.
struct ClientCommandEvent {
	uint32_t           structSize;
	uint32_t           opcode;   // 0 to 255. The same as bytes[0].
	uint32_t           clientId; // The sender, or InvalidClientCommandClientId.
	uint32_t           size;     // The size of the command in bytes, with the opcode byte.
	const uint8_t*     bytes;    // Read-only. size bytes. Never write to them.
	int64_t            result;   // The result of the handler. See ClientCommandFlags.
	ClientCommandOwner owner;
	ClientCommandFlags flags;
};

// D2RLoader calls this on the game thread, after the handler has run, once for
// each command whose opcode is in the observer's mask. If plugins wrapped the
// opcode (see wrapClientCommand), the observer runs after the whole chain, and
// `result` is the final result. The callback must return
// quickly. It must not wait for another thread, a lock, a file, or the network.
// The host waits for it before it handles the next command.
// A callback may call unobserveClientCommands for its own handle.
using ClientCommandObserver = void(__cdecl*)(const PluginContext* context, const ClientCommandEvent* event, void* userData) noexcept;

// flags must be 0. opcodes must hold at least one opcode. callback must not be
// null. Example: a mask for opcodes 0x3A and 0x47 is
// ClientCommands::MakeOpcodeMask(0x3A, 0x47).
struct ClientCommandObserverRegistration {
	uint32_t                   structSize;
	uint32_t                   flags;
	ClientCommands::OpcodeMask opcodes;
	ClientCommandObserver      callback;
	void*                      userData;
};

// ---- Client command wrappers ----
//
// A wrapper is a callback that runs BEFORE the host handles a client command. It
// can log the command, stop it, or run the rest of the handling and look at the
// result. Use an observer (above) when you only want to watch.
//
// The layers. Several plugins may wrap the same opcode. For one opcode, the layers
// are the wrappers in plugin load order, and then the handler:
//
//   wrapper of the plugin that loaded first    <- the outer layer: sees the command first
//   wrapper of the plugin that loaded second
//   ...
//   the handler of D2RLoader or of the game    <- the last layer, called the base
//
// A layer runs the layer below it when it calls `callNext` (see ClientCommandRequest).
// Do not depend on your place in the chain. A plugin cannot choose its place.
//
// Rules that keep plugins compatible with each other:
// - Call `callNext` unless you mean to stop the command. A command that you stop
//   (you return without `callNext`) never reaches the layers below you. The plugins
//   below you do not see it. Observers still get an event.
// - Return an outcome that matches what you did (see ClientCommandOutcome). You
//   cannot return a raw number.
// - Return quickly. Do not wait for another thread, a lock, a file, or the network.
// - One layer, one command: `callNext` runs at most once for each command.
//
// A wrapper cannot change the bytes of a command. When the chain reaches the base
// handler, the handler checks the real bytes, for example their size.

using ClientCommandWrapperHandle = uint64_t;

inline constexpr ClientCommandWrapperHandle InvalidClientCommandWrapperHandle = 0;

// One opcode can have at most 8 wrappers. All plugins together may register at most
// 64 wrappers. A call over a limit returns Result::LimitReached. One plugin may
// have only one wrapper for each opcode. A second call for the same opcode returns
// Result::AlreadyRegistered.
inline constexpr uint32_t MaxClientCommandWrappersPerOpcode = 8;
inline constexpr uint32_t MaxClientCommandWrappers          = 64;

// `callNext` returns this value when D2RLoader did not run the layer below. That
// happens for a second call in the same layer, for a call after the callback has
// returned, and for a call from another thread. It is the smallest int64_t. The
// handlers of the host return small numbers, so a real result does not look like
// this value. Example: a layer calls `callNext` twice. The second call returns
// ClientCommandCallNextError.
inline constexpr int64_t ClientCommandCallNextError = INT64_MIN;

// How a wrapper ends its layer. D2RLoader turns the outcome into the result of the
// layer. The layer above you sees that result as the return value of its `callNext`.
enum class ClientCommandOutcome : uint32_t {
	// The layer handled the command. The result of the layer is 0. Return this
	// after `callNext` when you want to hide the result of the layers below.
	// Return it without `callNext` when your plugin handled the command itself.
	Done        = 1,
	// The layer refused the command. The result of the layer is 1. If you did not
	// call `callNext`, the layers below did not run, and the observers get the flag
	// Dropped.
	Rejected    = 2,
	// Return the result of `callNext` unchanged. This keeps special results of the
	// handler, for example the result that makes the host retry the command. If you
	// did not call `callNext`, D2RLoader treats the outcome as Done, because there is
	// no result to return, and writes one log line for your wrapper. A value that
	// D2RLoader does not know is handled like PassThrough.
	PassThrough = 3,
};

struct ClientCommandRequest;

// Runs the layer below the caller, and returns its result. Pass the request that
// the wrapper callback got. D2RLoader runs the layer below at most once for each
// layer and each command. A second call returns ClientCommandCallNextError. After
// the callback returns, `callNext` does nothing and returns the same value. Call it
// only on the thread that runs the callback.
using ClientCommandCallNext = int64_t(__cdecl*)(const ClientCommandRequest* request) noexcept;

// One client command that reaches your layer. D2RLoader builds the request on the
// stack for each call. The pointer, and `bytes`, are valid only during the call.
// Copy what you need.
//
// Check structSize before you read a field that a later version may add. The
// first version has the fields up to and including `callNextToken`.
struct ClientCommandRequest {
	uint32_t              structSize;
	uint32_t              opcode;        // 0 to 255. The same as bytes[0].
	uint32_t              clientId;      // The sender, or InvalidClientCommandClientId.
	uint32_t              size;          // The size of the command in bytes, with the opcode byte.
	PlayerHandle          player;        // The sender's player, or InvalidPlayerHandle. See below.
	const uint8_t*        bytes;         // Read-only. size bytes. Never write to them.
	ClientCommandCallNext callNext;      // Runs the layer below. See ClientCommandCallNext.
	uint64_t              callNextToken; // D2RLoader uses this value to find your layer. Do not change it.
};

// The callback of a wrapper. The host game thread calls it before the layers below
// run. See ClientCommandOutcome for what to return. A callback may call
// unwrapClientCommand for its own handle. Do not keep the request: `callNext` works
// only until the callback returns.
//
// `request->player` is a handle for the player that sent the command. It belongs
// to your plugin and works like the handle from getPeerPlayer: use it only on the
// game thread, and do not keep it after the command. D2RLoader may give
// InvalidPlayerHandle if it cannot make a handle (for example, when too many
// handles exist), so check it.
using ClientCommandWrapper = ClientCommandOutcome(__cdecl*)(const PluginContext* context, const ClientCommandRequest* request, void* userData) noexcept;

// opcode must be the opcode of a command that has a handler: 0x01 to 0x63, or
// 0x65. The opcodes 0x00, 0x64, 0x66, and 0x67 or more have no handler, so
// wrapClientCommand returns InvalidArgument for them. callback must not be null.
// Example: to wrap gold drops, set opcode to ClientCommands::DropGoldOpcode (0x47).
struct ClientCommandWrapperRegistration {
	uint32_t             structSize;
	uint32_t             opcode;
	ClientCommandWrapper callback;
	void*                userData;
};

// localChannelId is private to this plugin. D2RLoader also adds the PluginContext
// id and load scope, so two plugins may use the same number.
// compatibilityToken must match exactly between client and host.
struct ChannelRegistration {
	uint32_t                structSize;
	uint32_t                flags;
	uint16_t                localChannelId;
	uint16_t                reserved;
	uint32_t                reserved2;
	uint64_t                compatibilityToken;
	HostMessageCallback     hostMessage;
	ClientMessageCallback   clientMessage;
	ConnectionStateCallback connectionState;
	void*                   userData;
};

struct ChannelInfo {
	uint32_t        structSize;
	uint32_t        flags;
	ChannelHandle   handle;
	uint64_t        ownerGeneration;
	uint64_t        compatibilityToken;
	uint16_t        localChannelId;
	uint16_t        reserved;
	ChannelState    state;
	ConnectionState connectionState;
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
inline constexpr uint32_t ClientCommandWrapperRegistrationSize          = static_cast<uint32_t>(sizeof(ClientCommandWrapperRegistration));
inline constexpr uint32_t ClientCommandWrapperRegistrationRequiredSize  = static_cast<uint32_t>(offsetof(ClientCommandWrapperRegistration, userData) + sizeof(void*));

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
// retry later. Incompatible means the host uses a different D2RLoader transport
// and no plugin-network packet was sent.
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
// while it loads or later. D2RLoader removes the observers of a plugin when the
// plugin unloads.
//
// Only the host sees client commands. In a game that you join as a client, the
// callback gets no event. A local game has a host, so the callback gets the
// commands of the local player.
//
// Returns Success and writes the handle. Returns InvalidArgument for a null
// pointer, a small structSize, flags that are not 0, an empty opcode mask, or a
// null callback. Returns LimitReached when a limit is used up, and OwnerInactive
// when the plugin is unloading.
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
// call this function. A plugin may call it while it loads or later. The wrapper
// takes its place in the chain by the load order of your plugin, not by the time of
// the call. D2RLoader removes the wrappers of a plugin when the plugin unloads.
//
// When you add or remove a wrapper, D2RLoader writes one Info line to its log that
// shows the chain of that opcode. Example:
//   Client command 0x47: wrappers plugin-a -> plugin-b -> D2RLoader handler
//
// Only the host sees client commands. In a game that you join as a client, the
// callback gets no call. A local game has a host, so the callback gets the
// commands of the local player.
//
// The chain runs again for a command that the host retries. The host retries a
// command when its handler returns the result 4. This happens for the opcodes
// 0x13, 0x40, 0x41, and 0x4B. Your wrapper then sees the same command more than
// once, so it must not count the command twice. Return PassThrough to keep the
// result 4.
//
// Returns Success and writes the handle. Returns InvalidArgument for a null
// pointer, a small structSize, an opcode without a handler, or a null callback.
// Returns AlreadyRegistered when your plugin already wraps this opcode,
// LimitReached when a limit is used up, and OwnerInactive when the plugin is
// unloading.
using WrapClientCommandFn   = Result(__cdecl*)(const PluginContext* context, const ClientCommandWrapperRegistration* registration, ClientCommandWrapperHandle* handle) noexcept;
// Removes a wrapper. When it returns, the callback is not running and is never
// called again. If another thread is inside the callback, the call waits until that
// callback returns. So do not call it while you hold a lock that the callback also
// takes. A callback may remove its own wrapper: the call then returns at once, and
// the callback finishes normally. A command that is already running keeps the
// layers that it started with, except for a layer that was removed. D2RLoader
// does not call a removed layer again. Returns NotFound for a handle that is not registered (for
// example, after a second call) and OwnerMismatch for a handle of another plugin.
using UnwrapClientCommandFn = Result(__cdecl*)(const PluginContext* context, ClientCommandWrapperHandle handle) noexcept;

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
static_assert(ClientCommandEventRequiredSize == 40);
static_assert(sizeof(ClientCommandEvent) == 40);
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
static_assert(ClientCommandRequestRequiredSize == 48);
static_assert(sizeof(ClientCommandRequest) == 48);
static_assert(offsetof(ClientCommandWrapperRegistration, structSize) == 0);
static_assert(offsetof(ClientCommandWrapperRegistration, opcode) == 4);
static_assert(offsetof(ClientCommandWrapperRegistration, callback) == 8);
static_assert(offsetof(ClientCommandWrapperRegistration, userData) == 16);
static_assert(ClientCommandWrapperRegistrationRequiredSize == 24);
static_assert(sizeof(ClientCommandWrapperRegistration) == 24);

}

struct NetworkService {
	static constexpr ServiceId Id         = ServiceId::Network;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                           serviceSize;
	uint32_t                           serviceVersion;
	Network::RegisterChannelFn         registerChannel;
	Network::UnregisterChannelFn       unregisterChannel;
	Network::GetChannelInfoFn          getChannelInfo;
	Network::ConnectToHostFn           connectToHost;
	Network::SendToHostFn              sendToHost;
	Network::SendToClientFn            sendToClient;
	Network::GetPeerPlayerFn           getPeerPlayer;
	// These four functions came after the first V1 table. An older D2RLoader has a
	// smaller table. Before you call one of them, check its FieldEnd value with
	// HasNetworkServiceField (NetworkServiceObserveClientCommandsFieldEnd,
	// NetworkServiceUnobserveClientCommandsFieldEnd,
	// NetworkServiceWrapClientCommandFieldEnd, and
	// NetworkServiceUnwrapClientCommandFieldEnd).
	Network::ObserveClientCommandsFn   observeClientCommands;
	Network::UnobserveClientCommandsFn unobserveClientCommands;
	Network::WrapClientCommandFn       wrapClientCommand;
	Network::UnwrapClientCommandFn     unwrapClientCommand;
};

inline constexpr uint32_t NetworkServiceSize                            = static_cast<uint32_t>(sizeof(NetworkService));
// The end of the first V1 table. This value does not grow when a field is added.
// Check the FieldEnd value of a newer field before you use that field.
inline constexpr uint32_t NetworkServiceRequiredSize                    = static_cast<uint32_t>(offsetof(NetworkService, getPeerPlayer) + sizeof(Network::GetPeerPlayerFn));
inline constexpr uint32_t NetworkServiceRegisterChannelFieldEnd         = static_cast<uint32_t>(offsetof(NetworkService, registerChannel) + sizeof(Network::RegisterChannelFn));
inline constexpr uint32_t NetworkServiceUnregisterChannelFieldEnd       = static_cast<uint32_t>(offsetof(NetworkService, unregisterChannel) + sizeof(Network::UnregisterChannelFn));
inline constexpr uint32_t NetworkServiceGetChannelInfoFieldEnd          = static_cast<uint32_t>(offsetof(NetworkService, getChannelInfo) + sizeof(Network::GetChannelInfoFn));
inline constexpr uint32_t NetworkServiceConnectToHostFieldEnd           = static_cast<uint32_t>(offsetof(NetworkService, connectToHost) + sizeof(Network::ConnectToHostFn));
inline constexpr uint32_t NetworkServiceSendToHostFieldEnd              = static_cast<uint32_t>(offsetof(NetworkService, sendToHost) + sizeof(Network::SendToHostFn));
inline constexpr uint32_t NetworkServiceSendToClientFieldEnd            = static_cast<uint32_t>(offsetof(NetworkService, sendToClient) + sizeof(Network::SendToClientFn));
inline constexpr uint32_t NetworkServiceGetPeerPlayerFieldEnd           = static_cast<uint32_t>(offsetof(NetworkService, getPeerPlayer) + sizeof(Network::GetPeerPlayerFn));
inline constexpr uint32_t NetworkServiceObserveClientCommandsFieldEnd   = static_cast<uint32_t>(offsetof(NetworkService, observeClientCommands) + sizeof(Network::ObserveClientCommandsFn));
inline constexpr uint32_t NetworkServiceUnobserveClientCommandsFieldEnd = static_cast<uint32_t>(offsetof(NetworkService, unobserveClientCommands) + sizeof(Network::UnobserveClientCommandsFn));
inline constexpr uint32_t NetworkServiceWrapClientCommandFieldEnd       = static_cast<uint32_t>(offsetof(NetworkService, wrapClientCommand) + sizeof(Network::WrapClientCommandFn));
inline constexpr uint32_t NetworkServiceUnwrapClientCommandFieldEnd     = static_cast<uint32_t>(offsetof(NetworkService, unwrapClientCommand) + sizeof(Network::UnwrapClientCommandFn));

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
static_assert(NetworkServiceRequiredSize == 64);
static_assert(sizeof(NetworkService) == 96);

}
