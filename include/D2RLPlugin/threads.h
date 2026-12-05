#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Threads {

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unavailable     = 2,
	Busy            = 3,
	OwnerInactive   = 4,
	CallbackFault   = 5,
};

using Callback = void(__cdecl*)(const PluginContext* context, void* userData) noexcept;
using RunFn    = Result(__cdecl*)(const PluginContext* context, Callback callback, void* userData) noexcept;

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

	uint32_t       serviceSize;
	uint32_t       serviceVersion;
	/// Queues a callback for a later update of the local game's root widget.
	///
	/// This call does not wait for the callback. D2RLoader runs it at most once and discards it if the plugin unloads first.
	/// @param context The context of the active plugin.
	/// @param callback The non-null function to run on the UI thread.
	/// @param userData A pointer passed unchanged to the callback. It can be null.
	/// @retval Success D2RLoader queued the callback.
	/// @retval Busy The UI queue already holds 1,024 callbacks.
	/// @retval InvalidArgument context or callback is null.
	/// @retval OwnerInactive D2RLoader could not get access to an active plugin for this context.
	/// @retval Unavailable D2RLoader could not add the callback to the queue.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread any
	/// @when active
	/// @since 0.2.0
	Threads::RunFn runOnUiThread;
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
	/// @retval Busy The game queue already holds 1,024 callbacks.
	/// @retval InvalidArgument context or callback is null.
	/// @retval OwnerInactive D2RLoader could not get access to an active plugin for this context.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side server
	/// @thread any
	/// @when active
	/// @since 0.2.0
	Threads::RunFn runOnGameThread;
};

inline constexpr uint32_t ThreadServiceSize         = static_cast<uint32_t>(sizeof(ThreadService));
inline constexpr uint32_t ThreadServiceRequiredSize = ThreadServiceSize;

inline auto HasThreadServiceField(const ThreadService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ThreadService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<ThreadService> && std::is_trivially_copyable_v<ThreadService>);
static_assert(sizeof(ThreadService) == 24);

}
