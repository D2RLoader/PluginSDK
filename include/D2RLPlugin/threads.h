#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Threads {

/// Reports whether D2RLoader queued a callback for a later update.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader queued the callback. This result does not mean the callback ran.
	Success         = 0,
	/// The context or callback pointer is null.
	InvalidArgument = 1,
	/// D2RLoader could not queue the callback, or no local authoritative game is available for game work.
	Unavailable     = 2,
	/// The selected queue already holds the maximum number of waiting callbacks of this plugin. Since 0.6.0 the limit
	/// is 256 waiting callbacks for each plugin and each queue. Before 0.6.0 it was 1,024 callbacks for all plugins.
	Busy            = 3,
	/// D2RLoader could not obtain access for an active plugin.
	OwnerInactive   = 4,
	/// D2RLoader caught a structured exception while processing the request, before any callback could run.
	CallbackFault   = 5,
	/// The plugin already holds the maximum number of registrations of this kind.
	/// @since 0.6.0
	LimitReached    = 6,
	/// The handle does not name a registered callback.
	/// @since 0.6.0
	NotFound        = 7,
	/// The registration belongs to a different plugin.
	/// @since 0.6.0
	OwnerMismatch   = 8,
};

/// Identifies a host frame callback or a client update callback that D2RLoader registered for the plugin.
/// Give it to unregisterCallback. InvalidCallbackHandle does not identify a registration.
/// @origin d2rloader
/// @since 0.6.0
using CallbackHandle = uint64_t;

inline constexpr CallbackHandle InvalidCallbackHandle = 0;

/// Describes one selected frame of the host game. D2RLoader fills it for a host frame callback.
/// The event pointer is valid only until the callback returns.
/// @origin d2rloader
/// @since 0.6.0
struct HostFrameEvent {
	/// The size in bytes. D2RLoader sets it to HostFrameEventSize.
	uint32_t structSize;
	/// Host frame event flags. D2RLoader sets this field to zero.
	uint32_t flags;
	/// The identity of the host game. It is the generation of SessionInfo and changes with each new game.
	uint64_t generation;
	/// The frame counter of the host game. The game adds one for each frame.
	uint32_t frame;
	/// The number of host frames since the last call of this registration in this game. The first call of a
	/// registration in a game gives everyFrames.
	uint32_t framesSinceLast;
};

/// Runs on the host game thread, one time for each selected frame of the host game.
/// @param context The context of the plugin that registered the callback.
/// @param event The frame. The event pointer is valid only during the call.
/// @param userData The pointer of the registration. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using HostFrameCallback = void(__cdecl*)(const PluginContext* context, const HostFrameEvent* event, void* userData) noexcept;

/// Describes a host frame callback. The plugin fills it and gives it to registerHostFrameCallback.
/// @origin d2rloader
/// @since 0.6.0
struct HostFrameCallbackRegistration {
	/// The size in bytes. Set it to HostFrameCallbackRegistrationSize.
	uint32_t          structSize;
	/// Registration flags. Set this field to zero.
	uint32_t          flags;
	/// The callback order. Higher values run first. Equal values run in plugin load order, then in registration order.
	int32_t           priority;
	/// Reserved. Set this field to zero.
	uint32_t          reserved;
	/// The frame interval. 1 runs the callback in each host frame. N runs it in each Nth host frame. It cannot be zero.
	uint32_t          everyFrames;
	/// Reserved. Set this field to zero.
	uint32_t          reserved2;
	/// The function to call. It cannot be null.
	HostFrameCallback callback;
	/// The pointer that D2RLoader gives to callback unchanged. It can be null.
	void*             userData;
};

// ClientUpdateEvent::flags
/// A game runs on this client.
/// @since 0.6.0
inline constexpr uint32_t ClientUpdateInGame           = 1U << 0;
/// The local player of the game is in the world.
/// @since 0.6.0
inline constexpr uint32_t ClientUpdateLocalPlayerReady = 1U << 1;

/// Describes one client update. D2RLoader fills it for a client update callback.
/// The event pointer is valid only until the callback returns.
/// @origin d2rloader
/// @since 0.6.0
struct ClientUpdateEvent {
	/// The size in bytes. D2RLoader sets it to ClientUpdateEventSize.
	uint32_t structSize;
	/// ClientUpdateInGame and ClientUpdateLocalPlayerReady.
	uint32_t flags;
	/// The identity of the current game, as the generation of SessionInfo. It is zero outside a game.
	uint64_t generation;
	/// The milliseconds since the last call of this registration. The first call gives zero.
	uint32_t elapsedMs;
	/// Reserved. D2RLoader sets this field to zero.
	uint32_t reserved;
};

/// Runs on the client thread during the root update of the game UI.
/// @param context The context of the plugin that registered the callback.
/// @param event The update. The event pointer is valid only during the call.
/// @param userData The pointer of the registration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using ClientUpdateCallback = void(__cdecl*)(const PluginContext* context, const ClientUpdateEvent* event, void* userData) noexcept;

/// Describes a client update callback. The plugin fills it and gives it to registerClientUpdateCallback.
/// @origin d2rloader
/// @since 0.6.0
struct ClientUpdateCallbackRegistration {
	/// The size in bytes. Set it to ClientUpdateCallbackRegistrationSize.
	uint32_t             structSize;
	/// Registration flags. Set this field to zero.
	uint32_t             flags;
	/// The callback order. Higher values run first. Equal values run in plugin load order, then in registration order.
	int32_t              priority;
	/// Reserved. Set this field to zero.
	uint32_t             reserved;
	/// The minimum time between two calls, in milliseconds. Zero runs the callback in each client update.
	uint32_t             minIntervalMs;
	/// Reserved. Set this field to zero.
	uint32_t             reserved2;
	/// The function to call. It cannot be null.
	ClientUpdateCallback callback;
	/// The pointer that D2RLoader gives to callback unchanged. It can be null.
	void*                userData;
};

inline constexpr uint32_t HostFrameEventSize                   = static_cast<uint32_t>(sizeof(HostFrameEvent));
inline constexpr uint32_t HostFrameCallbackRegistrationSize    = static_cast<uint32_t>(sizeof(HostFrameCallbackRegistration));
inline constexpr uint32_t ClientUpdateEventSize                = static_cast<uint32_t>(sizeof(ClientUpdateEvent));
inline constexpr uint32_t ClientUpdateCallbackRegistrationSize = static_cast<uint32_t>(sizeof(ClientUpdateCallbackRegistration));

/// The maximum number of host frame callbacks, and separately of client update callbacks, of one plugin.
/// @since 0.6.0
inline constexpr uint32_t MaxCallbackRegistrationsPerPlugin = 8;
/// The maximum number of waiting one-time callbacks of one plugin in one queue, with and without a delay.
/// @since 0.6.0
inline constexpr uint32_t MaxQueuedCallbacksPerPlugin       = 256;

/// Runs work that a plugin queued for a later UI or game update.
///
/// A callback queued by runOnUiThread runs on the local client's UI thread during a root widget update.
/// A callback queued by runOnGameThread runs on the host's authoritative game thread during a game update.
/// D2RLoader calls each queued entry at most once and discards it if the plugin unloads first.
/// For game work, D2RLoader also discards an entry when its saved game runtime does not match the current runtime.
/// @param context The context of the plugin that queued the work.
/// @param userData The pointer the plugin supplied when it queued the work. It can be null.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.2.0
using Callback                       = void(__cdecl*)(const PluginContext* context, void* userData) noexcept;
using RunFn                          = Result(__cdecl*)(const PluginContext* context, Callback callback, void* userData) noexcept;
using RunAfterFn                     = Result(__cdecl*)(const PluginContext* context, uint32_t delay, Callback callback, void* userData) noexcept;
using RegisterHostFrameCallbackFn    = Result(__cdecl*)(const PluginContext* context, const HostFrameCallbackRegistration* registration, CallbackHandle* handle) noexcept;
using RegisterClientUpdateCallbackFn = Result(__cdecl*)(const PluginContext* context, const ClientUpdateCallbackRegistration* registration, CallbackHandle* handle) noexcept;
using UnregisterCallbackFn           = Result(__cdecl*)(const PluginContext* context, CallbackHandle handle) noexcept;

// Both calls queue work and return right away. UI callbacks run during a later
// root-widget update. Game callbacks run during a later authoritative game
// update; this is the only supported place for item mutation and native item
// access. A remote TCP/IP client has no local authoritative game thread, so
// runOnGameThread returns Unavailable there. Unload discards all queued work,
// and a session change also discards queued game work.

static_assert(sizeof(Result) == sizeof(uint32_t));

}

struct ThreadService {
	static constexpr ServiceId Id         = ServiceId::Thread;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                serviceSize;
	uint32_t                                serviceVersion;
	/// Queues a callback for a later update of the local game's root widget.
	///
	/// This call does not wait for the callback. D2RLoader runs it at most once and discards it if the plugin unloads first.
	/// @param context The context of the active plugin.
	/// @param callback The non-null function to run on the UI thread.
	/// @param userData A pointer passed unchanged to the callback. It can be null.
	/// Since 0.6.0 a plugin can call it from its load on. A callback queued before the first client update runs at the
	/// first client update after the plugin becomes active. Before 0.6.0 a call during load returned OwnerInactive.
	/// @retval Success D2RLoader queued the callback.
	/// @retval Busy The UI queue already holds 256 waiting callbacks of this plugin.
	/// @retval InvalidArgument context or callback is null.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable D2RLoader could not add the callback to the queue.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Threads::RunFn                          runOnUiThread;
	/// Queues a callback for a later update of the current game on the host.
	///
	/// This call does not wait for the callback. D2RLoader runs it at most once and discards it if the plugin unloads first.
	/// D2RLoader also discards it if the game session no longer matches when it processes the queue.
	/// Change items and use native item pointers only from a game callback. A remote TCP/IP client must ask the host.
	/// @param context The context of the active plugin.
	/// @param callback The non-null function to run on the game thread.
	/// @param userData A pointer passed unchanged to the callback. It can be null.
	/// @retval Success D2RLoader queued the callback for the current game session.
	/// @retval Unavailable There is no active game, the caller is a remote TCP/IP client, or D2RLoader could not queue the
	/// callback.
	/// @retval Busy The game queue already holds 256 waiting callbacks of this plugin.
	/// @retval InvalidArgument context or callback is null.
	/// @retval OwnerInactive D2RLoader could not get access to an active plugin for this context.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side server
	/// @thread any
	/// @when active
	/// @since 0.2.0
	Threads::RunFn                          runOnGameThread;
	/// Registers a callback for the frames of the host game.
	///
	/// The callback runs on the host game thread in host scope, one time for each selected frame, after the game ran the
	/// unit events and the AI of the frame, and before it updates the clients and saves. The callbacks of runOnGameThread
	/// run first at this point, then the frame callbacks by priority. The callback can use each host function of the SDK.
	/// Use UnitService::forEachPlayer for work for each player.
	///
	/// Without a host game the callback does not run. On a joined TCP/IP client it never runs. The registration succeeds
	/// on each side, because a plugin does not know its role at load. A registration at load starts when the plugin
	/// becomes active. A plugin can hold 8 host frame callbacks. D2RLoader removes them when the plugin unloads.
	/// A fault in the callback writes a log line, and D2RLoader removes the registration after its third fault.
	/// @param context The context of the plugin.
	/// @param registration The registration to copy. Set structSize to HostFrameCallbackRegistrationSize and flags,
	/// reserved, and reserved2 to zero. everyFrames cannot be zero. callback cannot be null.
	/// @param handle Receives the handle of the registration.
	/// @retval Success D2RLoader registered the callback and wrote its handle.
	/// @retval InvalidArgument A pointer argument or callback is null, structSize is below
	/// HostFrameCallbackRegistrationSize, flags or a reserved field is not zero, or everyFrames is zero.
	/// @retval LimitReached The plugin already holds 8 host frame callbacks.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable D2RLoader could not save the registration.
	/// @retval CallbackFault D2RLoader could not read registration or write handle, or caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Threads::RegisterHostFrameCallbackFn    registerHostFrameCallback;
	/// Registers a callback for the root update of the game UI on the client.
	///
	/// The callback runs on the client thread in client scope, after the callbacks of runOnUiThread. It runs in the menus
	/// and in a game, also without a drawn tooltip or overlay. Do not expect calls while the window is minimized or while
	/// a loading screen shows: D2RLoader does not guarantee the root update there.
	/// Use this callback to calculate values at your own interval, and draw the kept values in an overlay callback.
	///
	/// A registration at load starts when the plugin becomes active. A plugin can hold 8 client update callbacks.
	/// D2RLoader removes them when the plugin unloads. A fault in the callback writes a log line, and D2RLoader removes
	/// the registration after its third fault.
	/// @param context The context of the plugin.
	/// @param registration The registration to copy. Set structSize to ClientUpdateCallbackRegistrationSize and flags,
	/// reserved, and reserved2 to zero. callback cannot be null.
	/// @param handle Receives the handle of the registration.
	/// @retval Success D2RLoader registered the callback and wrote its handle.
	/// @retval InvalidArgument A pointer argument or callback is null, structSize is below
	/// ClientUpdateCallbackRegistrationSize, or flags or a reserved field is not zero.
	/// @retval LimitReached The plugin already holds 8 client update callbacks.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable D2RLoader could not save the registration.
	/// @retval CallbackFault D2RLoader could not read registration or write handle, or caught a fault during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Threads::RegisterClientUpdateCallbackFn registerClientUpdateCallback;
	/// Removes a host frame callback or a client update callback of this plugin.
	///
	/// The call waits for a running call of the callback on another thread. A callback can remove its own registration,
	/// and then the call does not wait. A plugin can also remove a registration when its phase is Faulted or Closing.
	/// @param context The context of the plugin.
	/// @param handle The handle from registerHostFrameCallback or registerClientUpdateCallback.
	/// @retval Success D2RLoader removed the registration.
	/// @retval InvalidArgument context is null or handle is InvalidCallbackHandle.
	/// @retval NotFound The handle does not name a registered callback.
	/// @retval OwnerMismatch The registration belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Threads::UnregisterCallbackFn           unregisterCallback;
	/// Queues a callback for the host frame that is delayFrames frames later.
	///
	/// This works as runOnGameThread, but the callback runs at the point of the host frame callbacks, in the host frame
	/// delayFrames frames after the next host frame. Zero runs it in the next host frame, as runOnGameThread. D2RLoader
	/// discards the callback when the host game changes or the plugin unloads. Callbacks with and without a delay share
	/// the limit of 256 waiting callbacks of this plugin.
	/// @param context The context of the active plugin.
	/// @param delayFrames The number of host frames to wait.
	/// @param callback The non-null function to run on the game thread.
	/// @param userData A pointer passed unchanged to the callback. It can be null.
	/// @retval Success D2RLoader queued the callback for the current host game.
	/// @retval Unavailable There is no host game, the caller is a joined TCP/IP client, or D2RLoader could not queue the
	/// callback.
	/// @retval Busy The game queue already holds 256 waiting callbacks of this plugin.
	/// @retval InvalidArgument context or callback is null.
	/// @retval OwnerInactive D2RLoader could not get access to an active plugin for this context.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side server
	/// @thread any
	/// @when active
	/// @since 0.6.0
	Threads::RunAfterFn                     runOnGameThreadAfter;
	/// Queues a callback for the first client update after delayMs milliseconds.
	///
	/// This works as runOnUiThread, and a plugin can call it from its load on. The delay starts at the call. D2RLoader
	/// discards the callback when the plugin unloads. Callbacks with and without a delay share the limit of 256 waiting
	/// callbacks of this plugin.
	/// @param context The context of the plugin.
	/// @param delayMs The milliseconds to wait.
	/// @param callback The non-null function to run on the client thread.
	/// @param userData A pointer passed unchanged to the callback. It can be null.
	/// @retval Success D2RLoader queued the callback.
	/// @retval Busy The UI queue already holds 256 waiting callbacks of this plugin.
	/// @retval InvalidArgument context or callback is null.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable D2RLoader could not add the callback to the queue.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Threads::RunAfterFn                     runOnUiThreadAfter;
};

inline constexpr uint32_t ThreadServiceSize                              = static_cast<uint32_t>(sizeof(ThreadService));
inline constexpr uint32_t ThreadServiceRequiredSize                      = 24;
inline constexpr uint32_t ThreadServiceRegisterHostFrameCallbackFieldEnd = static_cast<uint32_t>(offsetof(ThreadService, registerHostFrameCallback) + sizeof(Threads::RegisterHostFrameCallbackFn));
inline constexpr uint32_t ThreadServiceRegisterClientUpdateCallbackFieldEnd
    = static_cast<uint32_t>(offsetof(ThreadService, registerClientUpdateCallback) + sizeof(Threads::RegisterClientUpdateCallbackFn));
inline constexpr uint32_t ThreadServiceUnregisterCallbackFieldEnd   = static_cast<uint32_t>(offsetof(ThreadService, unregisterCallback) + sizeof(Threads::UnregisterCallbackFn));
inline constexpr uint32_t ThreadServiceRunOnGameThreadAfterFieldEnd = static_cast<uint32_t>(offsetof(ThreadService, runOnGameThreadAfter) + sizeof(Threads::RunAfterFn));
inline constexpr uint32_t ThreadServiceRunOnUiThreadAfterFieldEnd   = static_cast<uint32_t>(offsetof(ThreadService, runOnUiThreadAfter) + sizeof(Threads::RunAfterFn));

inline auto HasThreadServiceField(const ThreadService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ThreadService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<ThreadService> && std::is_trivially_copyable_v<ThreadService>);
static_assert(offsetof(ThreadService, runOnUiThread) == 8);
static_assert(offsetof(ThreadService, runOnGameThread) == 16);
static_assert(offsetof(ThreadService, registerHostFrameCallback) == 24);
static_assert(offsetof(ThreadService, registerClientUpdateCallback) == 32);
static_assert(offsetof(ThreadService, unregisterCallback) == 40);
static_assert(offsetof(ThreadService, runOnGameThreadAfter) == 48);
static_assert(offsetof(ThreadService, runOnUiThreadAfter) == 56);
static_assert(ThreadServiceRequiredSize == 24);
static_assert(ThreadServiceRegisterHostFrameCallbackFieldEnd == 32);
static_assert(ThreadServiceRegisterClientUpdateCallbackFieldEnd == 40);
static_assert(ThreadServiceUnregisterCallbackFieldEnd == 48);
static_assert(ThreadServiceRunOnGameThreadAfterFieldEnd == 56);
static_assert(ThreadServiceRunOnUiThreadAfterFieldEnd == 64);
static_assert(sizeof(ThreadService) == 64);

namespace Threads {

static_assert(sizeof(CallbackHandle) == sizeof(uint64_t));
static_assert(std::is_standard_layout_v<HostFrameEvent> && std::is_trivially_copyable_v<HostFrameEvent>);
static_assert(std::is_standard_layout_v<HostFrameCallbackRegistration> && std::is_trivially_copyable_v<HostFrameCallbackRegistration>);
static_assert(std::is_standard_layout_v<ClientUpdateEvent> && std::is_trivially_copyable_v<ClientUpdateEvent>);
static_assert(std::is_standard_layout_v<ClientUpdateCallbackRegistration> && std::is_trivially_copyable_v<ClientUpdateCallbackRegistration>);
static_assert(offsetof(HostFrameEvent, generation) == 8);
static_assert(offsetof(HostFrameEvent, frame) == 16);
static_assert(offsetof(HostFrameEvent, framesSinceLast) == 20);
static_assert(sizeof(HostFrameEvent) == 24);
static_assert(offsetof(HostFrameCallbackRegistration, priority) == 8);
static_assert(offsetof(HostFrameCallbackRegistration, everyFrames) == 16);
static_assert(offsetof(HostFrameCallbackRegistration, callback) == 24);
static_assert(offsetof(HostFrameCallbackRegistration, userData) == 32);
static_assert(sizeof(HostFrameCallbackRegistration) == 40);
static_assert(offsetof(ClientUpdateEvent, generation) == 8);
static_assert(offsetof(ClientUpdateEvent, elapsedMs) == 16);
static_assert(sizeof(ClientUpdateEvent) == 24);
static_assert(offsetof(ClientUpdateCallbackRegistration, priority) == 8);
static_assert(offsetof(ClientUpdateCallbackRegistration, minIntervalMs) == 16);
static_assert(offsetof(ClientUpdateCallbackRegistration, callback) == 24);
static_assert(offsetof(ClientUpdateCallbackRegistration, userData) == 32);
static_assert(sizeof(ClientUpdateCallbackRegistration) == 40);

}

}
