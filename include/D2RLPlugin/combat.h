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
// example a skill or a curse. Burn and Poison are the fire and poison damage
// over time of every attack, skill, and item.
enum class Origin : uint32_t {
	Native           = 0,
	ItemCrushingBlow = 1,
	MirroredBlades   = 2,
	ItemOpenWounds   = 3,
	ItemSlow         = 4,
	Burn             = 5,
	Poison           = 6,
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
	// duration keeps the existing expiry. A changed level is also written.
	// Otherwise the state keeps its level. Without an existing state, this
	// works like Native.
	UpdateExisting = 2,
	// Remove the existing state and create a new one.
	ReplaceExisting = 3,
};

// Runs after the curse resistance and immunity checks, before the existing
// state rule. duration is in game frames; 25 frames are one second, and zero
// means no expiry. statId is -1 when the state has no stat value. Change value,
// duration, and action. existingValue is the stat value of the existing state,
// and existingFramesLeft its remaining frames (zero when it has no expiry).
//
// Burn (state 115) and Poison (state 2): value is the damage per frame, as a
// positive number in the 8.8 life format, and statId is 74. existingValue is
// the damage of the existing burn or poison. Poison has its skill id and
// level, burn has 0. The Native action refreshes the existing state only when
// value is at least existingValue. UpdateExisting also writes a lower damage.
// A value or duration of zero or less applies nothing, like Reject. With
// stacking poison, the existing state is the poison of the same source.
//
// From D2RLoader 1.4.1, the event has the fields below. Check
// HasTimedStateEventField with TimedStateEventRootOwnerFieldEnd first. An
// older D2RLoader sends a smaller event and ignores a changed level.
// - difficulty is the game difficulty: 0 Normal, 1 Nightmare, 2 Hell.
// - existingLevel is the level of the existing state, 0 without one. Burn has
//   level 0.
// - sourceRootOwner is the unit at the top of the source's owner chain: a
//   missile goes to the unit that fired it, and a minion, a summon, or a
//   hireling goes to its owner, until the owner is not a monster. A player's
//   summon and the missiles of that summon give the player. It is the source
//   itself when the source has no owner, and Invalid when there is no source.
//   sourceRootOwnerUnit is its native unit.
// - A listener can change level. The state keeps the level, so a plugin can
//   store a count in it. Native compares the changed level with existingLevel:
//   the same level refreshes, a lower level is rejected, and a higher level
//   replaces the state. Burn and poison ignore a changed level, because the
//   game finds a poison stack by its level.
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
	uint32_t                difficulty;
	int32_t                 existingLevel;
	Lifecycle::UnitIdentity sourceRootOwner;
	void*                   sourceRootOwnerUnit;
};

// The game's effect handler table has the handlers 1 to 40. ItemStatCost.txt
// selects them in itemeventfunc1 and itemeventfunc2, and skills use the same
// table.
inline constexpr uint32_t LastItemEffectHandler = 40;

enum class ItemEffectAction : uint32_t {
	// Run the handler.
	Native = 0,
	// Do not run the handler. Lower-priority listeners do not run.
	Skip   = 1,
};

// Runs before an effect handler runs. eventType is the unit event of the
// effect (itemevent1 or itemevent2 for an item stat). owner is the unit that
// has the effect, and target is the other unit of the event, or empty. damage
// points to the game's damage data of the event, or is null. For an item stat,
// argument is the stat key: the stat id in bits 32 to 47 and the layer in the
// low 32 bits. Mirrored Blades replaces handler 16 (Crushing Blow) with its own
// rule; that rule also sends this event with handler 16. Skip stops the handler
// and the handler returns zero.
struct ItemEffectEvent {
	uint32_t                structSize;
	uint32_t                flags;
	uint32_t                handler;
	uint32_t                eventType;
	Lifecycle::UnitIdentity owner;
	Lifecycle::UnitIdentity target;
	void*                   game;
	void*                   ownerUnit;
	void*                   targetUnit;
	const void*             damage;
	uint64_t                argument;
	int32_t                 arg1;
	int32_t                 arg2;
	ItemEffectAction        action;
	uint32_t                reserved;
};

enum class ProcAction : uint32_t {
	Native = 0,
	// Do not cast the skill. Lower-priority listeners do not run.
	Cancel = 1,
};

enum class ProcResult : uint32_t {
	// The first call, before the cast.
	Pending   = 0,
	// The game's cast function reported success.
	Cast      = 1,
	// The game's cast function reported a failure.
	Failed    = 2,
	// A listener cancelled the cast.
	Cancelled = 3,
};

// An item skill proc: handler 20 (on hit or attack), 21 (when struck), or 30
// (on death). D2RLoader calls each listener two times for one proc:
// - The first call comes after a successful roll, before the cast, with result
//   Pending. Set action to Cancel to stop the cast.
// - The second call comes after the cast, with result Cast, Failed, or
//   Cancelled. Every listener gets it, also a listener that did not get the
//   first call because a listener before it cancelled. D2RLoader ignores
//   changes in this call.
// Cast means that the skill setup and its start handlers ran. A skill that
// starts and then has no effect still counts as Cast. owner is the unit with
// the item stat. caster is the owner, or the target for a skill with ItemTgtDo.
// A proc of an ItemTgtDo skill without a target sends no event. statId and
// layer name the item stat of the proc. gameFrame is the current game frame;
// 25 frames are one second.
struct ProcCastEvent {
	uint32_t                structSize;
	uint32_t                flags;
	uint32_t                handler;
	uint32_t                skillId;
	Lifecycle::UnitIdentity owner;
	Lifecycle::UnitIdentity caster;
	Lifecycle::UnitIdentity target;
	void*                   game;
	void*                   ownerUnit;
	void*                   casterUnit;
	void*                   targetUnit;
	uint32_t                gameFrame;
	int32_t                 level;
	uint32_t                statId;
	uint32_t                layer;
	int32_t                 chance;
	ProcAction              action;
	ProcResult              result;
	uint32_t                reserved;
};

// The retail result flags of reflected damage.
inline constexpr uint32_t NativeReflectedResultFlags = 0x4021;

// Damage that an item stat returns to the attacker: handler 6 (physical), 10
// (lightning), 11 (fire), or 12 (cold). Runs before the game applies the
// damage. owner is the unit with the item stat, and attacker takes the damage.
// A listener can set damage (the game's 8.8 fixed-point format, so 256 is one
// point of life), duration, and resultFlags. When damage is zero or less after
// the listeners, the game applies no damage. duration is the cold length in
// frames and is used only for handler 12 (cold); it is 0 for the other
// handlers. resultFlags are the damage result flags that the game applies the
// damage with. A value above 0xFFFF is invalid.
struct ReflectedDamageEvent {
	uint32_t                structSize;
	uint32_t                flags;
	uint32_t                handler;
	uint32_t                resultFlags;
	Lifecycle::UnitIdentity owner;
	Lifecycle::UnitIdentity attacker;
	void*                   game;
	void*                   ownerUnit;
	void*                   attackerUnit;
	int32_t                 damage;
	int32_t                 duration;
};

enum class SkillCostPhase : uint32_t {
	// The game checks whether the player can pay, before the skill starts.
	Check   = 0,
	// The game pays the cost.
	Payment = 1,
};

enum class SkillCostAction : uint32_t {
	Native  = 0,
	// Only in the Payment phase: D2RLoader pays nothing, because the plugin
	// pays the cost itself. Lower-priority listeners do not run.
	Handled = 1,
};

// The cost of a skill for a player. D2RLoader sends the event in two phases
// for one cast. In the Check phase, the skill starts only when the resource is
// at least the cost. Use the same rule in both phases, so that the check and
// the payment agree. cost uses the game's 8.8 fixed-point format: 256 is one
// point. resourceStat is 6 (life) or 8 (mana). bloodMana is 1 when the player
// has the Blood Mana state; then the native resource is life, and the retail
// Blood Mana rule pays a life cost. Set cost and resourceStat. A cost of zero
// or less costs nothing. A life cost without Blood Mana needs more life than
// the cost, so the player keeps some life. D2RLoader ignores action in the
// Check phase. Charged
// item skills send no event. The client checks the cost for its skill display
// with its own code, so a plugin that moves a cost from mana to life must also
// handle that display.
struct SkillCostEvent {
	uint32_t                structSize;
	uint32_t                flags;
	SkillCostPhase          phase;
	uint32_t                skillId;
	Lifecycle::UnitIdentity caster;
	void*                   game;
	void*                   casterUnit;
	int32_t                 level;
	int32_t                 cost;
	uint32_t                resourceStat;
	uint32_t                bloodMana;
	SkillCostAction         action;
	uint32_t                reserved;
};

enum class DamageType : uint32_t {
	Physical  = 0,
	Fire      = 1,
	Lightning = 2,
	Cold      = 3,
	Magic     = 4,
	Poison    = 5,
};

// One damage type of a hit, after the game applied resistance and absorb for
// that type, and before it adds all types into the total damage of the hit.
// D2RLoader sends one event for each type that has damage above zero before
// resistance, so a listener also sees a hit on an immune target. Amounts use
// the game's 8.8 fixed-point format: 256 is one point of life. baseDamage is
// the amount before resistance. Set damage to the amount that the game uses
// for this type. A negative value counts as zero. attacker is the unit that
// deals the hit: for a missile hit, it is the missile. When the game gives no
// attacker, attacker.type is Invalid and attackerUnit is null. Poison is the
// poison damage of the hit, which the game then applies over time.
struct DamageEvent {
	uint32_t                structSize;
	uint32_t                flags;
	DamageType              type;
	uint32_t                reserved;
	Lifecycle::UnitIdentity attacker;
	Lifecycle::UnitIdentity target;
	void*                   game;
	void*                   attackerUnit;
	void*                   targetUnit;
	int32_t                 baseDamage;
	int32_t                 damage;
};

// Listeners run on the game server thread inside the effect, highest priority
// first, then in registration order. Each listener sees the changes of the
// listeners before it. The native pointers are D2R Game and Unit objects that
// stay valid only until the callback returns. Do not free units or start a new
// effect on the same target from the callback. Only the hosting process runs
// these rules; a multiplayer client does not.
using CrushingBlowCallback    = void(__cdecl*)(const PluginContext* context, CrushingBlowEvent* event, void* userData) noexcept;
using TimedStateCallback      = void(__cdecl*)(const PluginContext* context, TimedStateEvent* event, void* userData) noexcept;
using ItemEffectCallback      = void(__cdecl*)(const PluginContext* context, ItemEffectEvent* event, void* userData) noexcept;
using ProcCastCallback        = void(__cdecl*)(const PluginContext* context, ProcCastEvent* event, void* userData) noexcept;
using ReflectedDamageCallback = void(__cdecl*)(const PluginContext* context, ReflectedDamageEvent* event, void* userData) noexcept;
using SkillCostCallback       = void(__cdecl*)(const PluginContext* context, SkillCostEvent* event, void* userData) noexcept;
using DamageCallback          = void(__cdecl*)(const PluginContext* context, DamageEvent* event, void* userData) noexcept;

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

// handler selects one handler, 1 to LastItemEffectHandler. AnyHandler
// receives every handler.
inline constexpr uint32_t AnyHandler = 0xFFFFFFFFU;

struct ItemEffectListener {
	uint32_t           structSize;
	uint32_t           flags;
	int32_t            priority;
	uint32_t           handler;
	ItemEffectCallback callback;
	void*              userData;
};

struct ProcCastListener {
	uint32_t         structSize;
	uint32_t         flags;
	int32_t          priority;
	uint32_t         reserved;
	ProcCastCallback callback;
	void*            userData;
};

struct ReflectedDamageListener {
	uint32_t                structSize;
	uint32_t                flags;
	int32_t                 priority;
	uint32_t                reserved;
	ReflectedDamageCallback callback;
	void*                   userData;
};

struct SkillCostListener {
	uint32_t          structSize;
	uint32_t          flags;
	int32_t           priority;
	uint32_t          reserved;
	SkillCostCallback callback;
	void*             userData;
};

struct DamageListener {
	uint32_t       structSize;
	uint32_t       flags;
	int32_t        priority;
	uint32_t       reserved;
	DamageCallback callback;
	void*          userData;
};

// Set flags and reserved fields to zero. Registrations made during load start
// after load succeeds. D2RLoader removes every listener when its owner plugin
// unloads. A listener may unregister itself from its callback.
using RegisterCrushingBlowListenerFn    = Result(__cdecl*)(const PluginContext* context, const CrushingBlowListener* listener, ListenerHandle* handle) noexcept;
using RegisterTimedStateListenerFn      = Result(__cdecl*)(const PluginContext* context, const TimedStateListener* listener, ListenerHandle* handle) noexcept;
using RegisterItemEffectListenerFn      = Result(__cdecl*)(const PluginContext* context, const ItemEffectListener* listener, ListenerHandle* handle) noexcept;
using RegisterProcCastListenerFn        = Result(__cdecl*)(const PluginContext* context, const ProcCastListener* listener, ListenerHandle* handle) noexcept;
using RegisterReflectedDamageListenerFn = Result(__cdecl*)(const PluginContext* context, const ReflectedDamageListener* listener, ListenerHandle* handle) noexcept;
using RegisterSkillCostListenerFn       = Result(__cdecl*)(const PluginContext* context, const SkillCostListener* listener, ListenerHandle* handle) noexcept;
using RegisterDamageListenerFn          = Result(__cdecl*)(const PluginContext* context, const DamageListener* listener, ListenerHandle* handle) noexcept;
using UnregisterListenerFn              = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

inline constexpr uint32_t CrushingBlowEventSize               = static_cast<uint32_t>(sizeof(CrushingBlowEvent));
inline constexpr uint32_t TimedStateEventSize                 = static_cast<uint32_t>(sizeof(TimedStateEvent));
inline constexpr uint32_t TimedStateEventRootOwnerFieldEnd    = static_cast<uint32_t>(offsetof(TimedStateEvent, sourceRootOwnerUnit) + sizeof(void*));
inline constexpr uint32_t ItemEffectEventSize                 = static_cast<uint32_t>(sizeof(ItemEffectEvent));
inline constexpr uint32_t ProcCastEventSize                   = static_cast<uint32_t>(sizeof(ProcCastEvent));
inline constexpr uint32_t ReflectedDamageEventSize            = static_cast<uint32_t>(sizeof(ReflectedDamageEvent));
inline constexpr uint32_t SkillCostEventSize                  = static_cast<uint32_t>(sizeof(SkillCostEvent));
inline constexpr uint32_t DamageEventSize                     = static_cast<uint32_t>(sizeof(DamageEvent));
inline constexpr uint32_t CrushingBlowListenerSize            = static_cast<uint32_t>(sizeof(CrushingBlowListener));
inline constexpr uint32_t CrushingBlowListenerRequiredSize    = CrushingBlowListenerSize;
inline constexpr uint32_t TimedStateListenerSize              = static_cast<uint32_t>(sizeof(TimedStateListener));
inline constexpr uint32_t TimedStateListenerRequiredSize      = TimedStateListenerSize;
inline constexpr uint32_t ItemEffectListenerSize              = static_cast<uint32_t>(sizeof(ItemEffectListener));
inline constexpr uint32_t ItemEffectListenerRequiredSize      = ItemEffectListenerSize;
inline constexpr uint32_t ProcCastListenerSize                = static_cast<uint32_t>(sizeof(ProcCastListener));
inline constexpr uint32_t ProcCastListenerRequiredSize        = ProcCastListenerSize;
inline constexpr uint32_t ReflectedDamageListenerSize         = static_cast<uint32_t>(sizeof(ReflectedDamageListener));
inline constexpr uint32_t ReflectedDamageListenerRequiredSize = ReflectedDamageListenerSize;
inline constexpr uint32_t SkillCostListenerSize               = static_cast<uint32_t>(sizeof(SkillCostListener));
inline constexpr uint32_t SkillCostListenerRequiredSize       = SkillCostListenerSize;
inline constexpr uint32_t DamageListenerSize                  = static_cast<uint32_t>(sizeof(DamageListener));
inline constexpr uint32_t DamageListenerRequiredSize          = DamageListenerSize;

inline auto HasTimedStateEventField(const TimedStateEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Origin) == sizeof(uint32_t));
static_assert(sizeof(StateAction) == sizeof(uint32_t));
static_assert(sizeof(ItemEffectAction) == sizeof(uint32_t));
static_assert(sizeof(ProcAction) == sizeof(uint32_t));
static_assert(sizeof(ProcResult) == sizeof(uint32_t));
static_assert(sizeof(SkillCostPhase) == sizeof(uint32_t));
static_assert(sizeof(SkillCostAction) == sizeof(uint32_t));
static_assert(sizeof(DamageType) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<CrushingBlowEvent> && std::is_trivially_copyable_v<CrushingBlowEvent>);
static_assert(std::is_standard_layout_v<TimedStateEvent> && std::is_trivially_copyable_v<TimedStateEvent>);
static_assert(std::is_standard_layout_v<ItemEffectEvent> && std::is_trivially_copyable_v<ItemEffectEvent>);
static_assert(std::is_standard_layout_v<ProcCastEvent> && std::is_trivially_copyable_v<ProcCastEvent>);
static_assert(std::is_standard_layout_v<ReflectedDamageEvent> && std::is_trivially_copyable_v<ReflectedDamageEvent>);
static_assert(std::is_standard_layout_v<SkillCostEvent> && std::is_trivially_copyable_v<SkillCostEvent>);
static_assert(std::is_standard_layout_v<DamageEvent> && std::is_trivially_copyable_v<DamageEvent>);
static_assert(std::is_standard_layout_v<CrushingBlowListener> && std::is_trivially_copyable_v<CrushingBlowListener>);
static_assert(std::is_standard_layout_v<TimedStateListener> && std::is_trivially_copyable_v<TimedStateListener>);
static_assert(std::is_standard_layout_v<ItemEffectListener> && std::is_trivially_copyable_v<ItemEffectListener>);
static_assert(std::is_standard_layout_v<ProcCastListener> && std::is_trivially_copyable_v<ProcCastListener>);
static_assert(std::is_standard_layout_v<ReflectedDamageListener> && std::is_trivially_copyable_v<ReflectedDamageListener>);
static_assert(std::is_standard_layout_v<SkillCostListener> && std::is_trivially_copyable_v<SkillCostListener>);
static_assert(std::is_standard_layout_v<DamageListener> && std::is_trivially_copyable_v<DamageListener>);
static_assert(sizeof(CrushingBlowEvent) == 96);
static_assert(offsetof(CrushingBlowEvent, game) == 48);
static_assert(offsetof(CrushingBlowEvent, damage) == 88);
static_assert(sizeof(TimedStateEvent) == 144);
static_assert(offsetof(TimedStateEvent, game) == 48);
static_assert(offsetof(TimedStateEvent, action) == 104);
static_assert(offsetof(TimedStateEvent, difficulty) == 112);
static_assert(offsetof(TimedStateEvent, existingLevel) == 116);
static_assert(offsetof(TimedStateEvent, sourceRootOwner) == 120);
static_assert(offsetof(TimedStateEvent, sourceRootOwnerUnit) == 136);
static_assert(TimedStateEventRootOwnerFieldEnd == 144);
static_assert(sizeof(ItemEffectEvent) == 104);
static_assert(offsetof(ItemEffectEvent, game) == 48);
static_assert(offsetof(ItemEffectEvent, argument) == 80);
static_assert(offsetof(ItemEffectEvent, action) == 96);
static_assert(sizeof(ProcCastEvent) == 128);
static_assert(offsetof(ProcCastEvent, game) == 64);
static_assert(offsetof(ProcCastEvent, gameFrame) == 96);
static_assert(offsetof(ProcCastEvent, action) == 116);
static_assert(offsetof(ProcCastEvent, result) == 120);
static_assert(sizeof(ReflectedDamageEvent) == 80);
static_assert(offsetof(ReflectedDamageEvent, resultFlags) == 12);
static_assert(offsetof(ReflectedDamageEvent, game) == 48);
static_assert(offsetof(ReflectedDamageEvent, damage) == 72);
static_assert(offsetof(ReflectedDamageEvent, duration) == 76);
static_assert(sizeof(SkillCostEvent) == 72);
static_assert(offsetof(SkillCostEvent, game) == 32);
static_assert(offsetof(SkillCostEvent, cost) == 52);
static_assert(offsetof(SkillCostEvent, action) == 64);
static_assert(sizeof(DamageEvent) == 80);
static_assert(offsetof(DamageEvent, type) == 8);
static_assert(offsetof(DamageEvent, game) == 48);
static_assert(offsetof(DamageEvent, baseDamage) == 72);
static_assert(offsetof(DamageEvent, damage) == 76);
static_assert(sizeof(CrushingBlowListener) == 32);
static_assert(sizeof(TimedStateListener) == 32);
static_assert(sizeof(ItemEffectListener) == 32);
static_assert(sizeof(ProcCastListener) == 32);
static_assert(sizeof(ReflectedDamageListener) == 32);
static_assert(sizeof(SkillCostListener) == 32);
static_assert(sizeof(DamageListener) == 32);

}

// Available in every process that runs game logic, including the headless
// server. Listeners run only where the game logic runs.
struct CombatService {
	static constexpr ServiceId Id         = ServiceId::Combat;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                  serviceSize;
	uint32_t                                  serviceVersion;
	/// Registers a listener that can change how much life Crushing Blow removes.
	///
	/// This covers the item stat, Mirrored Blades, and native calls to the shared Crushing Blow function.
	/// Set damage in 8.8 fixed-point units. A value of 256 removes one hit point. Negative damage counts as zero.
	/// Zero cancels the proc. Changing nonzero damage to zero also stops the remaining listeners.
	///
	/// Combat callbacks run on the host's game thread, including in single-player and on a headless server.
	/// Higher priority runs first. Equal priority runs in registration order. Each listener sees earlier accepted changes.
	/// D2RLoader ignores changes from a callback that faults and logs the fault.
	/// Game and unit pointers are valid only during the callback.
	/// Do not free units or start a new effect on the same target from the callback.
	/// A registration made during load starts after load succeeds. D2RLoader removes it when the plugin unloads.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to CrushingBlowListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterCrushingBlowListenerFn    registerCrushingBlowListener;

	/// Registers a listener that can change a timed state after curse resistance and immunity checks.
	/// This includes Open Wounds, Slow, curses, burn, and poison.
	///
	/// Set value, duration, or action. Duration is in game frames. There are 25 frames per second.
	/// Reject stops the state and the remaining listeners. UpdateExisting writes the new value and keeps the expiry when
	/// duration is zero. Without an existing state it works like Native. ReplaceExisting replaces the state.
	/// For ordinary timed states, Native refreshes an existing state from the same skill at the same level and writes a
	/// changed value. It rejects a lower level from the same skill and otherwise replaces the state. A new state with a
	/// duration of zero does not expire.
	///
	/// For Burn (state 115) and Poison (state 2), value is damage per frame in 8.8 fixed-point units.
	/// Zero or less for value or duration applies no state. Native refreshes only when the new damage is at least as high.
	/// UpdateExisting can also write lower damage. Stacking poison matches the source, skill ID, level, and contributor ID.
	///
	/// From D2RLoader 1.4.1, a listener can also change level on ordinary timed states. Burn and poison ignore a changed
	/// level. Use HasTimedStateEventField with TimedStateEventRootOwnerFieldEnd before using the new event fields.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to TimedStateListenerSize and flags to zero. Set stateId to one
	/// state or AnyState for all states.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterTimedStateListenerFn      registerTimedStateListener;

	/// Removes a combat listener that belongs to the calling plugin.
	///
	/// A listener can remove itself from its callback. Other removals wait for running calls to that listener to finish.
	/// Cleanup also accepts a plugin that is faulted or closing.
	/// @param context The plugin context.
	/// @param handle The handle from a successful combat listener registration.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound No current registration has this handle.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive The context is unknown or D2RLoader could not access the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an exception during removal.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::UnregisterListenerFn              unregisterListener;

	/// Registers a listener that can skip a game effect handler before it runs.
	///
	/// ItemStatCost.txt selects the handlers in itemeventfunc1 and itemeventfunc2. Skills use the same handler table.
	/// For an item stat, argument holds the stat ID in bits 32 to 47 and the layer in the low 32 bits.
	/// Mirrored Blades sends this event as handler 16. Set action to Skip to stop the handler and the remaining listeners.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to ItemEffectListenerSize and flags to zero. Set handler to a
	/// value from 1 to 40 or AnyHandler for all handlers.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval InvalidArgument handler is outside 1 to 40 and is not AnyHandler. Also returned if listener, its callback,
	/// or handle is null, or structSize is too small.
	/// @retval Unsupported flags is not zero.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterItemEffectListenerFn      registerItemEffectListener;

	/// Registers a listener that can cancel an item skill proc and receive its result.
	///
	/// This covers handlers 20 (on hit or attack), 21 (when struck), and 30 (on death).
	/// After a successful roll and before the cast, result is Pending. Set action to Cancel to stop the cast and the rest
	/// of the Pending callbacks. The second event reports Cast, Failed, or Cancelled. It also reaches registered
	/// listeners that missed Pending because a listener cancelled the cast. D2RLoader ignores changes in the second event.
	///
	/// Cast means skill setup and start handlers ran, even if the skill has no effect. The caster owns the item stat
	/// unless the skill uses ItemTgtDo. Then the target casts it. An ItemTgtDo proc without a target sends no event.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to ProcCastListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterProcCastListenerFn        registerProcCastListener;

	/// Registers a listener that can change damage an item stat returns to the attacker before the game applies it.
	///
	/// This covers handlers 6 (physical), 10 (lightning), 11 (fire), and 12 (cold). Set damage in 8.8 fixed-point units.
	/// A value of 256 is one hit point. Only cold uses duration, in game frames. Set resultFlags to at most 0xFFFF.
	/// The retail flags are NativeReflectedResultFlags (0x4021). If damage is zero or less after all listeners, the game
	/// applies no damage. Later listeners can still change damage that an earlier listener removed.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to ReflectedDamageListenerSize and flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterReflectedDamageListenerFn registerReflectedDamageListener;

	/// Registers a listener that can change the cost of a player's skill during Check and Payment.
	///
	/// Set resourceStat to 6 for life or 8 for mana. Set cost in 8.8 fixed-point units, where 256 is one point.
	/// Use the same rule in Check and Payment. A life cost must leave life above zero unless Blood Mana applies.
	/// In Payment, set action to Handled if the plugin pays the cost. This stops the remaining listeners and skips
	/// the game's payment. Check ignores action. Charged item skills send no cost event.
	/// The client uses its own cost checks for the skill display. If the plugin moves a cost from mana to life, it must
	/// also handle the display.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillCostListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterSkillCostListenerFn       registerSkillCostListener;

	/// Registers a listener that can change one damage type of a hit after resistance and absorb, before the hit total.
	///
	/// This covers physical, fire, lightning, cold, magic, and poison damage. A type sends an event only if baseDamage
	/// was positive before resistance. This includes hits against immune targets. Set damage in 8.8 fixed-point units.
	/// A value of 256 is one hit point. Negative damage counts as zero. For a missile hit, attacker is the missile.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to DamageListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterDamageListenerFn          registerDamageListener;
};

inline constexpr uint32_t CombatServiceSize         = static_cast<uint32_t>(sizeof(CombatService));
inline constexpr uint32_t CombatServiceRequiredSize = CombatServiceSize;

inline auto HasCombatServiceField(const CombatService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == CombatService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<CombatService> && std::is_trivially_copyable_v<CombatService>);
static_assert(sizeof(CombatService) == 72);

}
