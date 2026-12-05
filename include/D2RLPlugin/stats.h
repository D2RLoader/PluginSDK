#pragma once

#include <D2RLPlugin/lifecycle_events.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Stats {

using RuleHandle = uint64_t;

inline constexpr RuleHandle InvalidHandle = 0;

// Stat ids are rows of ItemStatCost.txt, from 0 to MaxStatId.
inline constexpr uint32_t MaxStatId       = 32'767;
inline constexpr uint32_t MaxDependencies = 8;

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

// Base is the unit's own value, without items, states, and calculations.
// Effective is the value that the game uses, with every bonus and every rule.
// Native is the result of the game's own calculation of the stat, without the
// plugin rules of that stat: the nativeValue that a rule sees. D2RLoader
// calculates it at each call and does not store it. Without a rule, it is
// equal to Effective.
enum class ValueKind : uint32_t {
	Base      = 0,
	Effective = 1,
	Native    = 2,
};

// The units that a rule applies to. Zero selects players and monsters. A rule
// never applies to the stats of an item, because the game adds the stats of an
// item to the unit that has the item.
inline constexpr uint32_t RulePlayers  = 1U << 0;
inline constexpr uint32_t RuleMonsters = 1U << 1;

// Set in StatRuleEvent::flags when the unit is a client copy. A multiplayer
// client calculates the stats of its units for its own display.
inline constexpr uint32_t StatRuleClientUnit = 1U << 0;

// The game calculated a new effective value of one stat. nativeValue is the
// result of the game's rule. value starts as the result of the rule before this
// one, or as nativeValue for the first rule. Set value to the effective value
// that the unit gets. layer is the stat layer, for example the skill id of a
// skill stat, and 0 for most stats. ownerUnit is the D2R Unit object, valid
// only until the callback returns.
struct StatRuleEvent {
	uint32_t                structSize;
	uint32_t                flags;
	uint32_t                statId;
	uint32_t                layer;
	Lifecycle::UnitIdentity owner;
	void*                   ownerUnit;
	int32_t                 nativeValue;
	int32_t                 value;
};

// Rules run on the game thread that calculates the stat, highest priority
// first, then in registration order. A rule that faults changes nothing. Use
// only the event and readUnitStat to make the result. Do not change stats or
// start game actions from the callback.
using StatRuleCallback = void(__cdecl*)(const PluginContext* context, StatRuleEvent* event, void* userData) noexcept;

// Set flags to zero. statId selects one stat. D2RLoader calculates the stat
// again when one of the first dependencyCount stats in dependencies changes on
// the unit. A dependency cannot be the stat itself.
struct StatRule {
	uint32_t         structSize;
	uint32_t         flags;
	int32_t          priority;
	uint32_t         statId;
	uint32_t         unitMask;
	uint32_t         dependencyCount;
	uint32_t         dependencies[MaxDependencies];
	StatRuleCallback callback;
	void*            userData;
};

// Registrations made during load start after load succeeds. D2RLoader removes
// every rule when its owner plugin unloads. A rule may unregister itself from
// its callback.
//
// readUnitStat with Base or Effective returns the stored value and never
// starts a calculation, so a rule can call it. With Native, it calculates the
// value without the plugin rules of the stat and changes nothing.
// refreshUnitStat calculates every layer of one stat of the unit again, for a
// condition that is not a stat, for example a state or an area. Call it on the
// game thread that owns the unit, not from a rule.
//
// setUnitStat sets the base value of one stat layer, the same way as the game
// does. The effective value and the stats that depend on it change as for a
// native write, and the game sends the change to the clients. Call it only on
// the game server thread and only for a server unit. Another thread returns
// Unavailable, a client unit returns Unsupported, and neither changes the
// unit. The game saves a stat that it saves for a character, for example a
// player's base stats, with the new value.
using RegisterStatRuleFn   = Result(__cdecl*)(const PluginContext* context, const StatRule* rule, RuleHandle* handle) noexcept;
using UnregisterStatRuleFn = Result(__cdecl*)(const PluginContext* context, RuleHandle handle) noexcept;
using ReadUnitStatFn       = Result(__cdecl*)(const PluginContext* context, void* unit, uint32_t statId, uint32_t layer, ValueKind kind, int32_t* value) noexcept;
using RefreshUnitStatFn    = Result(__cdecl*)(const PluginContext* context, void* unit, uint32_t statId) noexcept;
using SetUnitStatFn        = Result(__cdecl*)(const PluginContext* context, void* unit, uint32_t statId, uint32_t layer, int32_t value) noexcept;

inline constexpr uint32_t StatRuleEventSize    = static_cast<uint32_t>(sizeof(StatRuleEvent));
inline constexpr uint32_t StatRuleSize         = static_cast<uint32_t>(sizeof(StatRule));
inline constexpr uint32_t StatRuleRequiredSize = StatRuleSize;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(ValueKind) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<StatRuleEvent> && std::is_trivially_copyable_v<StatRuleEvent>);
static_assert(std::is_standard_layout_v<StatRule> && std::is_trivially_copyable_v<StatRule>);
static_assert(sizeof(StatRuleEvent) == 48);
static_assert(offsetof(StatRuleEvent, owner) == 16);
static_assert(offsetof(StatRuleEvent, ownerUnit) == 32);
static_assert(offsetof(StatRuleEvent, value) == 44);
static_assert(sizeof(StatRule) == 72);
static_assert(offsetof(StatRule, dependencies) == 24);
static_assert(offsetof(StatRule, callback) == 56);

}

// A rule changes the effective value of a stat. The game stores the result, so
// each read of the stat returns it with no callback. The base value and the
// saved character do not change. After a rule is removed, the stat gets its
// normal value at its next calculation. Rules run in each process that
// calculates the stat, also in a multiplayer client for its own display, so
// each side of a multiplayer game must run the plugin.
struct StatService {
	static constexpr ServiceId Id         = ServiceId::Stat;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                    serviceSize;
	uint32_t                    serviceVersion;
	/// Registers a rule that changes the effective value of one stat for players or monsters.
	/// A rule does not change the base value or the saved character.
	///
	/// The game stores the result. It calls rules when it calculates the stat, including when a listed dependency changes.
	/// Rules run in priority order, highest first, then in registration order. A fault leaves the previous value unchanged.
	/// Rules run on the host and on a multiplayer client. Run the plugin on both sides to keep their values consistent.
	/// A registration made during load starts after load succeeds. D2RLoader removes the rule when the plugin unloads.
	/// @param context The plugin context. It cannot be null.
	/// @param rule The rule to copy. Set structSize to StatRuleSize and flags to zero. Zero unitMask selects both unit types.
	/// @param handle Receives the rule handle. It cannot be null.
	/// @retval Success handle has the new rule handle.
	/// @retval Unsupported flags is not zero or unitMask has bits other than RulePlayers and RuleMonsters.
	/// @retval InvalidArgument rule, handle, or rule.callback is null, or structSize is less than StatRuleRequiredSize.
	/// A stat ID is above 32,767, dependencyCount is above 8, or a dependency is the stat itself.
	/// @retval OwnerInactive context is null or unknown, or the plugin is neither loading nor active.
	/// @retval Unavailable D2RLoader could not create or store the registration.
	/// @retval CallbackFault D2RLoader caught a fault during registration, for example while reading rule or writing handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Stats::RegisterStatRuleFn   registerStatRule;

	/// Removes a stat rule. The game uses the remaining rules the next time it calculates the stat.
	///
	/// A rule can remove itself from its callback. Otherwise, this call waits for running callbacks of that rule to finish.
	/// @param context The plugin context. It cannot be null.
	/// @param handle The handle of a rule that this plugin registered. It cannot be InvalidHandle.
	/// @retval Success D2RLoader removed the rule.
	/// @retval NotFound No registered rule has this handle.
	/// @retval OwnerMismatch The handle belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin or its current phase does not permit cleanup.
	/// @retval Unavailable D2RLoader caught an exception while removing the rule or waiting for its callbacks.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Stats::UnregisterStatRuleFn unregisterStatRule;

	/// Reads one stat layer from a game unit, including a client copy.
	///
	/// Base and Effective read the stored values without starting a calculation. A rule can read them in its callback.
	/// Native reads the game's result without applying the rules of that stat. It uses the effective value when no rule
	/// for the stat is active. When it calculates a value, it does not store it. The calculation can apply rules of other
	/// stats outside a stat rule callback. Native applies the game's read minimum, so it can differ from nativeValue.
	/// Call it on the thread that owns the unit. For a server unit, that is the game thread.
	/// D2RLoader does not check the calling thread.
	/// @param context The plugin context. It cannot be null.
	/// @param unit A valid D2R Unit pointer. A rule can use its event's ownerUnit until the callback returns.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param kind Selects the base, effective, or native value.
	/// @param value Receives the stat value in the game's units. It cannot be null.
	/// @retval Success value has the stat value. It is zero if the unit has no stat list or the stat has no table row.
	/// A read of a stored value also gives zero if the layer has no entry.
	/// @retval Unsupported kind is not Base, Effective, or Native.
	/// @retval InvalidArgument context, unit, or value is null, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while reading the stat or writing value.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.4.0
	Stats::ReadUnitStatFn       readUnitStat;

	/// Recalculates all layers of one stat on a player or monster, including a client copy.
	///
	/// Use this when a condition that is not a stat changes, for example a state or an area.
	/// Call it on the thread that owns the unit. For a server unit, that is the game thread.
	/// D2RLoader does not check the thread, but it refuses calls from a rule.
	/// @param context The plugin context. It cannot be null.
	/// @param unit A valid D2R Unit pointer for a player or monster.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @retval Success D2RLoader recalculated the stat or made no change because the stat has no table row.
	/// @retval Unsupported unit is not a player or monster, or has no extended stat list.
	/// @retval Unavailable The call came from a stat rule, or D2RLoader caught an exception during the calculation.
	/// @retval InvalidArgument context or unit is null, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.4.0
	Stats::RefreshUnitStatFn    refreshUnitStat;

	/// Sets the base value of one stat layer on a server unit.
	///
	/// The game updates the effective value and its dependent stats as it does for its own writes.
	/// Normal game rules apply to sending the change to clients and saving it with a character.
	/// @param context The plugin context. It cannot be null.
	/// @param unit A valid D2R Unit pointer for a server unit.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param value The new base value in the game's units. For life, 256 is one hit point.
	/// @retval Success The write changed the base value.
	/// @retval Unsupported The unit is a client copy or has no stat list, a game guard blocks the decrease,
	/// or the requested value would not change the base value.
	/// @retval Unavailable The call came from a stat rule or outside the server game thread.
	/// This result also applies if the write threw an exception.
	/// @retval InvalidArgument context or unit is null, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.4.0
	Stats::SetUnitStatFn        setUnitStat;
};

inline constexpr uint32_t StatServiceSize         = static_cast<uint32_t>(sizeof(StatService));
inline constexpr uint32_t StatServiceRequiredSize = StatServiceSize;

inline auto HasStatServiceField(const StatService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == StatService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<StatService> && std::is_trivially_copyable_v<StatService>);
static_assert(sizeof(StatService) == 48);

}
