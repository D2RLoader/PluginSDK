#pragma once

#include <D2RLPlugin/lifecycle_events.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Combat {

using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unsupported     = 2,
	Unavailable     = 3,
	NotFound        = 4,
	OwnerInactive   = 5,
	OwnerMismatch   = 6,
	CallbackFault   = 7,
};

// The game path that started the effect. Native is a call from D2R code, for
// example a skill or a curse.
enum class Origin : uint32_t {
	Native           = 0,
	ItemCrushingBlow = 1,
	MirroredBlades   = 2,
	ItemOpenWounds   = 3,
	ItemSlow         = 4,
};

// Life values use the game's 8.8 fixed-point format: 256 is one hit point.
// divisor is the final divisor after the target type, boss, player count, and
// ranged rules. nativeDamage is the life that the retail rule removes after
// physical resistance. Set damage to the life to remove. Zero cancels the
// proc. A listener that sets nonzero damage to zero stops lower-priority
// listeners. A negative value counts as zero.
// D2RLoader writes the life, marks a kill, and shows the proc overlay.
struct CrushingBlowEvent {
	uint32_t                structSize;
	uint32_t                flags;
	Origin                  origin;
	uint32_t                ranged;
	Lifecycle::UnitIdentity attacker;
	Lifecycle::UnitIdentity target;
	void*                   game;
	void*                   attackerUnit;
	void*                   targetUnit;
	int32_t                 divisor;
	int32_t                 life;
	int32_t                 resistance;
	int32_t                 nativeDamage;
	int32_t                 damage;
	uint32_t                reserved;
};

enum class StateAction : uint32_t {
	// Keep the retail rule: the same skill and level refresh the duration, a
	// lower level is rejected, and anything else replaces the existing state.
	// A refresh also writes a changed value.
	Native = 0,
	// Do not apply the state. Lower-priority listeners do not run.
	Reject = 1,
	// Keep the existing state and write value and duration into it. A zero
	// duration keeps the existing expiry. Without an existing state, this works
	// like Native.
	UpdateExisting = 2,
	// Remove the existing state and create a new one.
	ReplaceExisting = 3,
};

// Runs after the curse resistance and immunity checks, before the existing
// state rule. duration is in game frames; 25 frames are one second, and zero
// means no expiry. statId is -1 when the state has no stat value. Change value,
// duration, and action. existingValue is the stat value of the existing state,
// and existingFramesLeft its remaining frames (zero when it has no expiry).
struct TimedStateEvent {
	uint32_t                structSize;
	uint32_t                flags;
	Origin                  origin;
	uint32_t                stateId;
	Lifecycle::UnitIdentity source;
	Lifecycle::UnitIdentity target;
	void*                   game;
	void*                   sourceUnit;
	void*                   targetUnit;
	uint32_t                skillId;
	int32_t                 level;
	int32_t                 statId;
	int32_t                 value;
	int32_t                 duration;
	uint32_t                hasExisting;
	int32_t                 existingValue;
	uint32_t                existingFramesLeft;
	StateAction             action;
	uint32_t                reserved;
};

// Listeners run on the game server thread inside the effect, highest priority
// first, then in registration order. Each listener sees the changes of the
// listeners before it. The native pointers are D2R Game and Unit objects that
// stay valid only until the callback returns. Do not free units or start a new
// effect on the same target from the callback. Only the hosting process runs
// these rules; a multiplayer client does not.
using CrushingBlowCallback = void(__cdecl*)(const PluginContext* context, CrushingBlowEvent* event, void* userData) noexcept;
using TimedStateCallback   = void(__cdecl*)(const PluginContext* context, TimedStateEvent* event, void* userData) noexcept;

struct CrushingBlowListener {
	uint32_t             structSize;
	uint32_t             flags;
	int32_t              priority;
	uint32_t             reserved;
	CrushingBlowCallback callback;
	void*                userData;
};

// stateId selects one state. AnyState receives every timed state.
inline constexpr uint32_t AnyState = 0xFFFFFFFFU;

struct TimedStateListener {
	uint32_t           structSize;
	uint32_t           flags;
	int32_t            priority;
	uint32_t           stateId;
	TimedStateCallback callback;
	void*              userData;
};

// Set flags and reserved fields to zero. Registrations made during load start
// after load succeeds. D2RLoader removes every listener when its owner plugin
// unloads. A listener may unregister itself from its callback.
using RegisterCrushingBlowListenerFn = Result(__cdecl*)(const PluginContext* context, const CrushingBlowListener* listener, ListenerHandle* handle) noexcept;
using RegisterTimedStateListenerFn   = Result(__cdecl*)(const PluginContext* context, const TimedStateListener* listener, ListenerHandle* handle) noexcept;
using UnregisterListenerFn           = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

inline constexpr uint32_t CrushingBlowEventSize            = static_cast<uint32_t>(sizeof(CrushingBlowEvent));
inline constexpr uint32_t TimedStateEventSize              = static_cast<uint32_t>(sizeof(TimedStateEvent));
inline constexpr uint32_t CrushingBlowListenerSize         = static_cast<uint32_t>(sizeof(CrushingBlowListener));
inline constexpr uint32_t CrushingBlowListenerRequiredSize = CrushingBlowListenerSize;
inline constexpr uint32_t TimedStateListenerSize           = static_cast<uint32_t>(sizeof(TimedStateListener));
inline constexpr uint32_t TimedStateListenerRequiredSize   = TimedStateListenerSize;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Origin) == sizeof(uint32_t));
static_assert(sizeof(StateAction) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<CrushingBlowEvent> && std::is_trivially_copyable_v<CrushingBlowEvent>);
static_assert(std::is_standard_layout_v<TimedStateEvent> && std::is_trivially_copyable_v<TimedStateEvent>);
static_assert(std::is_standard_layout_v<CrushingBlowListener> && std::is_trivially_copyable_v<CrushingBlowListener>);
static_assert(std::is_standard_layout_v<TimedStateListener> && std::is_trivially_copyable_v<TimedStateListener>);
static_assert(sizeof(CrushingBlowEvent) == 96);
static_assert(offsetof(CrushingBlowEvent, game) == 48);
static_assert(offsetof(CrushingBlowEvent, damage) == 88);
static_assert(sizeof(TimedStateEvent) == 112);
static_assert(offsetof(TimedStateEvent, game) == 48);
static_assert(offsetof(TimedStateEvent, action) == 104);
static_assert(sizeof(CrushingBlowListener) == 32);
static_assert(sizeof(TimedStateListener) == 32);

}

// Available in every process that runs game logic, including the headless
// server. Listeners run only where the game logic runs.
struct CombatService {
	static constexpr ServiceId Id         = ServiceId::Combat;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                               serviceSize;
	uint32_t                               serviceVersion;
	Combat::RegisterCrushingBlowListenerFn registerCrushingBlowListener;
	Combat::RegisterTimedStateListenerFn   registerTimedStateListener;
	Combat::UnregisterListenerFn           unregisterListener;
};

inline constexpr uint32_t CombatServiceSize         = static_cast<uint32_t>(sizeof(CombatService));
inline constexpr uint32_t CombatServiceRequiredSize = CombatServiceSize;

inline auto HasCombatServiceField(const CombatService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == CombatService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<CombatService> && std::is_trivially_copyable_v<CombatService>);
static_assert(sizeof(CombatService) == 32);

}
