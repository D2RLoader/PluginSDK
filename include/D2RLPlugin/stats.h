#pragma once

#include <D2RLPlugin/lifecycle_events.h>
#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Stats {

/// Identifies a stat rule that D2RLoader registered for a plugin. InvalidHandle identifies no rule.
/// @origin d2rloader
/// @since 0.4.0
using RuleHandle = uint64_t;

inline constexpr RuleHandle InvalidHandle = 0;

// Stat ids are rows of ItemStatCost.txt, from 0 to MaxStatId.
inline constexpr uint32_t MaxStatId       = 32'767;
inline constexpr uint32_t MaxDependencies = 8;

/// Reports the outcome of a StatService call.
/// @origin d2rloader
/// @since 0.4.0
enum class Result : uint32_t {
	/// D2RLoader completed the requested operation.
	Success          = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument  = 1,
	/// D2RLoader does not support the option or cannot apply the operation to this unit or value.
	Unsupported      = 2,
	/// The thread, callback or a pending change prevents the operation, or D2RLoader encountered an internal error.
	Unavailable      = 3,
	/// No registered stat rule matches the handle, or the unit or the stat list is not in the copy that the call reads.
	NotFound         = 4,
	/// D2RLoader could not obtain access for the plugin.
	OwnerInactive    = 5,
	/// The registered rule belongs to a different plugin context or load generation.
	OwnerMismatch    = 6,
	/// D2RLoader caught a fault during the call, for example while accessing plugin memory.
	CallbackFault    = 7,
	/// The call came from a thread that is neither the host game thread nor the UI thread. D2RLoader read and changed nothing.
	/// @since 0.6.0
	WrongThread      = 8,
	/// The call needs the host copy of the unit, but it came from client scope. D2RLoader changed nothing.
	/// @since 0.6.0
	NotAuthoritative = 9,
	/// The UnitHandle belongs to a game session that ended.
	/// @since 0.6.0
	StaleHandle      = 10,
};

/// Selects which value readUnitStat reads for one stat and layer.
/// @origin d2rloader
/// @since 0.4.0
enum class ValueKind : uint32_t {
	/// The unit's own value before bonuses from items, states, and stat calculations.
	Base      = 0,
	/// The value the game uses after applying bonuses and plugin rules.
	Effective = 1,
	/// The game's value without applying the plugin rules for this stat. D2RLoader does not store the result of this read.
	/// With no active rule for this stat, the read returns Effective. Otherwise it may calculate the value again.
	/// This read can apply a minimum that D2RLoader has not yet applied to StatRuleEvent::nativeValue.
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

/// Describes one stat calculation. D2RLoader fills this structure for each matching rule callback.
///
/// The structure and ownerUnit are valid only during the callback. D2RLoader uses only changes to value.
/// @origin d2rloader
/// @since 0.4.0
struct StatRuleEvent {
	/// The size of this structure in bytes. D2RLoader sets it to StatRuleEventSize.
	uint32_t                structSize;
	/// D2RLoader sets StatRuleClientUnit for a client copy of a unit. Otherwise it sets this field to zero.
	uint32_t                flags;
	/// The ItemStatCost.txt row ID of the stat that D2RLoader is calculating, from 0 to MaxStatId.
	uint32_t                statId;
	/// The game's parameter for this stat, such as the skill ID for a skill bonus. Most stats use layer zero.
	uint32_t                layer;
	/// The unit type, unit ID, and class ID of the player or monster that owns the stat.
	Lifecycle::UnitIdentity owner;
	/// The game Unit object that owns the stat. This pointer is non-null and valid only during the callback.
	Native::Unit*           ownerUnit;
	/// The result of the game's calculation before D2RLoader applies plugin rules for this stat.
	int32_t                 nativeValue;
	/// The proposed effective value. The first callback receives nativeValue. Later callbacks receive the last
	/// accepted value. Change this field to supply a new value or leave it unchanged to keep the current value.
	int32_t                 value;
};

/// Lets a plugin change the proposed effective value of a stat during its calculation.
///
/// D2RLoader calls it on the thread that calculates the stat, which is the thread that owns the unit.
/// For a unit of the host, that is the game thread.
/// D2RLoader calls higher-priority rules first and calls equal-priority rules in registration order.
/// D2RLoader ignores edits from a callback that faults. A calculation inside a rule skips plugin stat rules.
/// Use only the event and readUnitStat to determine the result. Do not change stats or start game actions here.
/// During item preparation, readUnitStat sees the values prepared so far. A rule can run even if the change
/// later fails. A notice sent when the game applies the change can arrive after this calculation. Removing a
/// rule from that notice does not change the value it already supplied.
/// @param context The context of the plugin that registered the rule.
/// @param event The current calculation. Set its value field to change the result. It is valid only during this call.
/// @param userData The pointer supplied with the rule. It may be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.4.0
using StatRuleCallback = void(__cdecl*)(const PluginContext* context, StatRuleEvent* event, void* userData) noexcept;

/// Defines a rule for the effective value of one stat. The plugin fills this structure before registerStatRule.
/// @origin d2rloader
/// @since 0.4.0
struct StatRule {
	/// The size of this structure in bytes. Set it to StatRuleSize.
	uint32_t         structSize;
	/// Rule flags. Set this field to zero.
	uint32_t         flags;
	/// The callback order. Higher values run first. Equal values run in registration order.
	int32_t          priority;
	/// The ItemStatCost.txt row ID of the stat to change, from 0 to MaxStatId.
	uint32_t         statId;
	/// The eligible unit types. Use RulePlayers, RuleMonsters, or both. Zero selects both.
	uint32_t         unitMask;
	/// The number of dependency stat IDs to use, from 0 to MaxDependencies. Zero means no dependencies.
	uint32_t         dependencyCount;
	/// D2RLoader recalculates the target stat when a change to one of the first dependencyCount stats
	/// propagates to the unit. Use IDs from 0 to MaxStatId. Do not include statId itself.
	uint32_t         dependencies[MaxDependencies];
	/// The plugin function that can change the effective value. This pointer cannot be null.
	StatRuleCallback callback;
	/// The optional pointer that D2RLoader passes to callback unchanged.
	void*            userData;
};

// forEachStatList: stateFilter value that selects each list of the unit.
inline constexpr uint32_t AllStatLists = 0xFFFFFFFFU;
// StatListInfo::stateId: the list has no state.
inline constexpr uint32_t NoState      = 0xFFFFFFFFU;

/// Identifies the stat list that a forEachStatList callback got. Zero identifies no list.
///
/// The value is valid only during that callback, for readListStat and forEachListStat. After the callback returns,
/// these functions refuse it. It is not a native pointer that a plugin can read.
/// @origin d2rloader
/// @since 0.6.0
using StatListRef = uint64_t;

// StatVitals::flags
inline constexpr uint32_t VitalsClientCopy = 1U << 0;

/// The life, mana, and stamina of a unit with their maximums, as the game calculates them. The plugin sets structSize.
///
/// Each value is in the units of the game: 256 is one point. The client copy can differ from the host copy.
/// @origin d2rloader
/// @since 0.6.0
struct StatVitals {
	/// The size of this structure in bytes. Set it to StatVitalsSize. D2RLoader writes back the size that it filled.
	uint32_t structSize;
	/// D2RLoader sets VitalsClientCopy when it read the client copy of the unit. Otherwise it sets zero.
	uint32_t flags;
	/// The current life (stat 6), effective value.
	int32_t  life;
	/// The maximum life (stat 7), effective value with all attached lists.
	int32_t  maxLife;
	/// The current mana (stat 8), effective value.
	int32_t  mana;
	/// The maximum mana (stat 9), effective value with all attached lists.
	int32_t  maxMana;
	/// The current stamina (stat 10), effective value.
	int32_t  stamina;
	/// The maximum stamina (stat 11), effective value with all attached lists.
	int32_t  maxStamina;
};

/// One stat of a unit or of a stat list. D2RLoader fills it for each StatCallback call.
/// @origin d2rloader
/// @since 0.6.0
struct StatEntry {
	/// The ItemStatCost.txt row ID, from 0 to MaxStatId.
	uint32_t statId;
	/// The layer of the stat, for example a skill ID for a skill stat. Most stats use layer zero.
	uint32_t layer;
	/// The value in the units of the game. It is the value that readStat or readListStat gives for this stat and layer.
	int32_t  value;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t reserved;
};

// StatListInfo::flags
inline constexpr uint32_t ListTimed          = 1U << 0;
inline constexpr uint32_t ListHasState       = 1U << 1;
inline constexpr uint32_t ListHasSourceSkill = 1U << 2;
inline constexpr uint32_t ListClientCopy     = 1U << 3;

/// A copy of the header of one stat list of a unit. D2RLoader fills it. A plugin that calls getStateInfo sets structSize.
///
/// A unit has one stat list for each state, item, and effect that changes its stats. A stacked state has more than one
/// list. The client copy can differ from the host copy, for example in the expiry.
/// @origin d2rloader
/// @since 0.6.0
struct StatListInfo {
	/// The size of this structure in bytes. Set it to StatListInfoSize. D2RLoader writes back the size that it filled.
	uint32_t                structSize;
	/// ListTimed, ListHasState, ListHasSourceSkill, and ListClientCopy.
	uint32_t                flags;
	/// The States.txt row of the list, or NoState when ListHasState is not set.
	uint32_t                stateId;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t                reserved;
	/// The unit that applied the list, from the owner fields of the list. The class ID is InvalidUnitId when that
	/// unit is not in the read copy.
	Lifecycle::UnitIdentity source;
	/// The Skills.txt row of the skill that applied the list, or InvalidUnitId when ListHasSourceSkill is not set.
	///
	/// D2RLoader knows the skill only for a poison list and for a list of the timed effect builder with its standard
	/// removal. For each other list, ListHasSourceSkill is not set.
	uint32_t                sourceSkillId;
	/// The level of that skill, or zero when ListHasSourceSkill is not set.
	uint32_t                sourceSkillLevel;
	/// The frame at which the list ends, or zero when ListTimed is not set.
	uint32_t                expireFrame;
	/// The frames from the frame of the read copy to expireFrame, or zero when the list has no time left.
	uint32_t                remainingFrames;
	/// The identity of the list: nonzero, and the same value while the list exists. A list of the client copy has a
	/// different value than the list of the host copy. Combat events and CombatService functions use the same value.
	/// Before you read it, check that structSize is at least StatListInfoListIdFieldEnd.
	/// @since 0.6.0
	uint64_t                listId;
};

/// Receives one stat of forEachStat or forEachListStat. Do not change stats or units here.
/// @param context The context of the plugin that called the list function.
/// @param entry A copy of the stat. It is valid only during this call.
/// @param userData The pointer that the plugin gave to the list function.
/// @retval Continue Visit the next stat, if any.
/// @retval Stop End the list. The list function returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using StatCallback = Units::Visit(__cdecl*)(const PluginContext* context, const StatEntry* entry, void* userData) noexcept;

/// Receives one active state of forEachState. Do not change states or units here.
/// @param context The context of the plugin that called forEachState.
/// @param stateId The States.txt row of the active state.
/// @param userData The pointer that the plugin gave to forEachState.
/// @retval Continue Visit the next active state, if any.
/// @retval Stop End the list. forEachState returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using StateCallback = Units::Visit(__cdecl*)(const PluginContext* context, uint32_t stateId, void* userData) noexcept;

/// Receives one stat list of forEachStatList. Do not change stats, states, or units here.
/// @param context The context of the plugin that called forEachStatList.
/// @param info A copy of the list header. It is valid only during this call.
/// @param list The list for readListStat and forEachListStat. It is valid only during this call.
/// @param userData The pointer that the plugin gave to forEachStatList.
/// @retval Continue Visit the next list, if any.
/// @retval Stop End the list. forEachStatList returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using StatListCallback = Units::Visit(__cdecl*)(const PluginContext* context, const StatListInfo* info, StatListRef list, void* userData) noexcept;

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
using ReadUnitStatFn       = Result(__cdecl*)(const PluginContext* context, Native::Unit* unit, uint32_t statId, uint32_t layer, ValueKind kind, int32_t* value) noexcept;
using RefreshUnitStatFn    = Result(__cdecl*)(const PluginContext* context, Native::Unit* unit, uint32_t statId) noexcept;
using SetUnitStatFn        = Result(__cdecl*)(const PluginContext* context, Native::Unit* unit, uint32_t statId, uint32_t layer, int32_t value) noexcept;
using ReadStatFn           = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t statId, uint32_t layer, ValueKind kind, int32_t* value) noexcept;
using ReadVitalsFn         = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, StatVitals* vitals) noexcept;
using ForEachStatFn        = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, ValueKind kind, StatCallback callback, void* userData, uint32_t* count) noexcept;
using RefreshStatFn        = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t statId) noexcept;
using SetStatFn            = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t statId, uint32_t layer, int32_t value) noexcept;
using AddStatFn            = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t statId, uint32_t layer, int32_t delta, int32_t* newValue) noexcept;
using HasStateFn           = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t stateId, bool* active) noexcept;
using ForEachStateFn       = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, StateCallback callback, void* userData, uint32_t* count) noexcept;
using GetStateInfoFn       = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t stateId, StatListInfo* info) noexcept;
using ReadStateStatFn      = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t stateId, uint32_t statId, uint32_t layer, int32_t* value) noexcept;
using ForEachStatListFn    = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t stateFilter, StatListCallback callback, void* userData, uint32_t* count) noexcept;
using ReadListStatFn       = Result(__cdecl*)(const PluginContext* context, StatListRef list, uint32_t statId, uint32_t layer, int32_t* value) noexcept;
using ForEachListStatFn    = Result(__cdecl*)(const PluginContext* context, StatListRef list, StatCallback callback, void* userData, uint32_t* count) noexcept;

inline constexpr uint32_t StatRuleEventSize          = static_cast<uint32_t>(sizeof(StatRuleEvent));
inline constexpr uint32_t StatRuleSize               = static_cast<uint32_t>(sizeof(StatRule));
inline constexpr uint32_t StatRuleRequiredSize       = StatRuleSize;
inline constexpr uint32_t StatVitalsSize             = static_cast<uint32_t>(sizeof(StatVitals));
inline constexpr uint32_t StatVitalsRequiredSize     = StatVitalsSize;
inline constexpr uint32_t StatListInfoSize           = static_cast<uint32_t>(sizeof(StatListInfo));
inline constexpr uint32_t StatListInfoRequiredSize   = static_cast<uint32_t>(offsetof(StatListInfo, remainingFrames) + sizeof(uint32_t));
inline constexpr uint32_t StatListInfoListIdFieldEnd = static_cast<uint32_t>(offsetof(StatListInfo, listId) + sizeof(uint64_t));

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
static_assert(std::is_standard_layout_v<StatVitals> && std::is_trivially_copyable_v<StatVitals>);
static_assert(std::is_standard_layout_v<StatEntry> && std::is_trivially_copyable_v<StatEntry>);
static_assert(std::is_standard_layout_v<StatListInfo> && std::is_trivially_copyable_v<StatListInfo>);
static_assert(sizeof(StatListRef) == sizeof(uint64_t));
static_assert(sizeof(StatVitals) == 32);
static_assert(offsetof(StatVitals, life) == 8);
static_assert(offsetof(StatVitals, maxStamina) == 28);
static_assert(sizeof(StatEntry) == 16);
static_assert(offsetof(StatEntry, value) == 8);
static_assert(StatListInfoRequiredSize == 48);
static_assert(offsetof(StatListInfo, listId) == 48);
static_assert(StatListInfoListIdFieldEnd == 56);
static_assert(sizeof(StatListInfo) == 56);
static_assert(offsetof(StatListInfo, stateId) == 8);
static_assert(offsetof(StatListInfo, source) == 16);
static_assert(offsetof(StatListInfo, sourceSkillId) == 32);
static_assert(offsetof(StatListInfo, sourceSkillLevel) == 36);
static_assert(offsetof(StatListInfo, expireFrame) == 40);
static_assert(offsetof(StatListInfo, remainingFrames) == 44);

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

	uint32_t                  serviceSize;
	uint32_t                  serviceVersion;
	/// Registers a rule that changes the effective value of one stat for players or monsters.
	/// A rule does not change the base value or the saved character.
	///
	/// The game stores the result. It calls rules when it calculates the stat, including when a listed dependency changes.
	/// Rules run in priority order, highest first, then in registration order. A fault leaves the previous value unchanged.
	/// The third fault removes the rule.
	/// Rules run on the host and on a multiplayer client. Run the plugin on both sides to keep their values consistent.
	/// A registration made during load starts after load succeeds. D2RLoader removes the rule when the plugin unloads.
	/// @param context The plugin context. It cannot be null.
	/// @param rule The rule to copy. Set structSize to StatRuleSize and flags to zero.
	/// Zero unitMask selects both unit types.
	/// @param handle Receives the rule handle. It cannot be null.
	/// @retval Success handle has the new rule handle.
	/// @retval Unsupported flags is not zero or unitMask has bits other than RulePlayers and RuleMonsters.
	/// @retval InvalidArgument rule, handle, or rule.callback is null, or structSize is less than StatRuleRequiredSize.
	/// A stat ID is above 32,767, dependencyCount is above 8, or a dependency is the stat itself.
	/// @retval OwnerInactive context is null or unknown, or the plugin is neither loading nor active.
	/// @retval Unavailable D2RLoader could not store the rule, or activating it would change a reserved calculation
	/// or one of its dependencies. In the latter case, wait until the pending change ends before trying again.
	/// @retval CallbackFault D2RLoader caught a fault during registration, for example while reading rule or writing handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Stats::RegisterStatRuleFn registerStatRule;

	/// Removes a stat rule. The game uses the remaining rules the next time it calculates the stat.
	/// Removal can also skip a rule selected for a calculation if its callback has not started yet.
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
	/// D2RLoader does not check the calling thread. For a server unit, the thread that owns the unit is the game thread.
	/// Outside a stat rule, prefer readStat: it takes a UnitHandle and checks the thread.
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
	Stats::ReadUnitStatFn readUnitStat;

	/// Recalculates all layers of one stat on a player or monster, including a client copy.
	///
	/// Use it when a condition that is not a stat changes, for example a state or an area.
	/// D2RLoader does not check the calling thread. For a server unit, the thread that owns the unit is the game thread.
	/// Prefer refreshStat: it takes a UnitHandle and checks the thread.
	/// @param context The plugin context. It cannot be null.
	/// @param unit A valid D2R Unit pointer for a player or monster.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @retval Success D2RLoader recalculated the stat or made no change because the stat has no table row.
	/// @retval Unsupported unit is not a player or monster, or has no extended stat list.
	/// @retval Unavailable The call came from a stat rule, a pending change blocks the calculation or its effects,
	/// or D2RLoader caught an exception during the calculation.
	/// @retval InvalidArgument context or unit is null, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.4.0
	Stats::RefreshUnitStatFn refreshUnitStat;

	/// Sets the base value of one stat layer on a server unit.
	///
	/// The game updates the effective value and its dependent stats as it does for its own writes.
	/// Normal game rules apply to sending the change to clients and saving it with a character.
	/// Prefer setStat: it takes a UnitHandle and tells a client copy apart with NotAuthoritative.
	/// @param context The plugin context. It cannot be null.
	/// @param unit A valid D2R Unit pointer for a server unit.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param value The new base value in the game's units. For life, 256 is one hit point.
	/// @retval Success The write changed the base value.
	/// @retval Unsupported The unit is a client copy or has no stat list, a game guard blocks the decrease,
	/// or the requested value would not change the base value.
	/// @retval Unavailable The call came from a stat rule or outside the server game thread.
	/// This also applies if a pending change blocks the write or its effects, or the write threw an exception.
	/// @retval InvalidArgument context or unit is null, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.4.0
	Stats::SetUnitStatFn setUnitStat;

	/// Reads one stat layer of a unit by its handle: the base, effective, or native value, as readUnitStat does.
	///
	/// The call reads the copy of its scope: the host copy on the game thread and the client copy on the UI thread.
	/// The client copy can differ from the host copy, for example in a state stat that the host does not send.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param kind Selects the base, effective, or native value.
	/// @param value Receives the stat value in the game's units. It cannot be null.
	/// @retval Success value has the stat value. It is zero if the unit has no stat list, the stat has no table row,
	/// or a stored value has no entry for the layer.
	/// @retval Unsupported kind is not Base, Effective, or Native.
	/// @retval InvalidArgument context or value is null, unit is InvalidUnitHandle or malformed, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or wrote value.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::ReadStatFn readStat;

	/// Copies the life, mana, and stamina of a unit with their maximums, as the game calculates them.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param vitals Receives the values. Set structSize to StatVitalsSize. It cannot be null.
	/// @retval Success vitals has the values. A unit without a stat list gives zero values.
	/// @retval InvalidArgument context or vitals is null, unit is InvalidUnitHandle or malformed, or structSize is less
	/// than StatVitalsRequiredSize.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or vitals, or wrote vitals.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::ReadVitalsFn readVitals;

	/// Calls callback one time for each stat entry of the base list or of the effective list of a unit, before it returns.
	///
	/// Use it to find the layers of a stat without knowing them. D2RLoader copies the entries before the first call, so a
	/// change of a stat in callback does not change the list. The value of each entry is the value that readStat gives.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param kind Base or Effective.
	/// @param callback Receives each entry. It cannot be null.
	/// @param userData A value that D2RLoader passes to callback unchanged. It can be null.
	/// @param count Receives the number of visited entries. It can be null.
	/// @retval Success The list ended, also when callback returned Stop. A unit without a stat list has no entries.
	/// @retval Unsupported kind is not Base or Effective.
	/// @retval InvalidArgument context or callback is null, or unit is InvalidUnitHandle or malformed.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call, or D2RLoader could not copy the entries.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval CallbackFault callback faulted or returned an unknown value, or D2RLoader caught a fault while it read the
	/// unit or wrote count.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::ForEachStatFn forEachStat;

	/// Recalculates all layers of one stat of a player or monster by its handle, as refreshUnitStat does.
	///
	/// Use it when a condition that is not a stat changes, for example a state or an area.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of a player or monster.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @retval Success D2RLoader recalculated the stat or made no change because the stat has no table row.
	/// @retval Unsupported The unit is not a player or monster, or has no extended stat list.
	/// @retval InvalidArgument context is null, unit is InvalidUnitHandle or malformed, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active, the call came from a stat rule, a pending change blocks
	/// the calculation or its effects, or D2RLoader caught an exception during the calculation.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval CallbackFault D2RLoader caught a fault while it looked up the unit.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::RefreshStatFn refreshStat;

	/// Sets the base value of one stat layer of a host unit by its handle, as setUnitStat does.
	///
	/// The game updates the effective value and its dependent stats as it does for its own writes.
	/// Normal game rules apply to sending the change to clients and saving it with a character.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param value The new base value in the game's units. For life, 256 is one hit point.
	/// @retval Success The write changed the base value.
	/// @retval NotAuthoritative The call came from the UI thread. The client copy did not change.
	/// @retval Unsupported The unit has no stat list, a game guard blocks the decrease, or the requested value would not
	/// change the base value.
	/// @retval InvalidArgument context is null, unit is InvalidUnitHandle or malformed, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No host game is active, the call came from a stat rule, a pending change blocks the
	/// write or its effects, or the write threw an exception.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the host copy.
	/// @retval CallbackFault D2RLoader caught a fault while it looked up the unit.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.6.0
	Stats::SetStatFn setStat;

	/// Adds delta to the base value of one stat layer of a host unit in one step, and gives the new base value.
	///
	/// The game applies its own rules for an addition: life, mana, and stamina stop at the storage limit, and a debug
	/// guard can block a decrease. The effective value, the clients, and the saved character change as for setStat.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param delta The amount to add in the game's units. It can be negative. Zero changes nothing.
	/// @param newValue Receives the base value after the addition. It can be null.
	/// @retval Success The addition ran. newValue has the base value after it.
	/// @retval NotAuthoritative The call came from the UI thread. The client copy did not change.
	/// @retval Unsupported The unit has no stat list.
	/// @retval InvalidArgument context is null, unit is InvalidUnitHandle or malformed, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No host game is active, the call came from a stat rule, a pending change blocks the
	/// addition or its effects, or the addition threw an exception.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the host copy.
	/// @retval CallbackFault D2RLoader caught a fault while it looked up the unit or wrote newValue.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.6.0
	Stats::AddStatFn addStat;

	/// Tells whether a state is active on a unit. This is the state bit of the unit, also for a state without a stat list.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param stateId The States.txt row number, from 0 to 32,767.
	/// @param active Receives true when the state is active. It cannot be null.
	/// @retval Success active has the state bit. A unit without an extended stat list, or a state ID beyond the
	/// States.txt rows of the data bank of the unit, gives false.
	/// @retval InvalidArgument context or active is null, unit is InvalidUnitHandle or malformed, or stateId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or wrote active.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::HasStateFn hasState;

	/// Calls callback one time for each active state of a unit, in the order of the state IDs, before it returns.
	///
	/// D2RLoader copies the state bits before the first call, so a state change in callback does not change the list.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param callback Receives each active state. It cannot be null.
	/// @param userData A value that D2RLoader passes to callback unchanged. It can be null.
	/// @param count Receives the number of visited states. It can be null.
	/// @retval Success The list ended, also when callback returned Stop. A unit without an extended stat list has no state.
	/// @retval InvalidArgument context or callback is null, or unit is InvalidUnitHandle or malformed.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval CallbackFault callback faulted or returned an unknown value, or D2RLoader caught a fault while it read the
	/// unit or wrote count.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::ForEachStateFn forEachState;

	/// Copies the header of the stat list of a state: the list that the game finds first for that state.
	///
	/// A stacked state has more than one list. Use forEachStatList to see each of them.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param stateId The States.txt row number, from 1 to 32,767.
	/// @param info Receives the copy. Set structSize to StatListInfoSize. It cannot be null.
	/// @retval Success info has the copy.
	/// @retval NotFound The unit is not in the read copy, or the state has no stat list on the unit.
	/// @retval InvalidArgument context or info is null, unit is InvalidUnitHandle or malformed, stateId is 0 or above
	/// 32,767, or structSize is less than StatListInfoRequiredSize.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit, the list, or info, or wrote info.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::GetStateInfoFn getStateInfo;

	/// Reads one stat of the stat list of a state: the list that getStateInfo describes.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param stateId The States.txt row number, from 1 to 32,767.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param value Receives the value that the list adds to the unit. It cannot be null.
	/// @retval Success value has the value. It is zero if the list has no entry for the stat and layer.
	/// @retval NotFound The unit is not in the read copy, or the state has no stat list on the unit.
	/// @retval InvalidArgument context or value is null, unit is InvalidUnitHandle or malformed, stateId is 0 or above
	/// 32,767, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or the list, or wrote value.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::ReadStateStatFn readStateStat;

	/// Calls callback one time for each stat list of a unit, before it returns: the lists of states, items, and effects.
	///
	/// A stacked state gives each of its lists. Inside callback, readListStat and forEachListStat read the list.
	/// callback must not change stats, states, or units.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param stateFilter AllStatLists for each list, or a States.txt row number from 1 to 32,767 for the lists of
	/// that state.
	/// @param callback Receives each list. It cannot be null.
	/// @param userData A value that D2RLoader passes to callback unchanged. It can be null.
	/// @param count Receives the number of visited lists. It can be null.
	/// @retval Success The list ended, also when callback returned Stop. A unit without an extended stat list has no list.
	/// @retval InvalidArgument context or callback is null, unit is InvalidUnitHandle or malformed, or stateFilter is 0
	/// or above 32,767 and not AllStatLists.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval Unavailable No game session is active in the scope of the call, or no unused StatListRef values remain.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval CallbackFault callback faulted or returned an unknown value, or D2RLoader caught a fault while it read a
	/// list or wrote count.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Stats::ForEachStatListFn forEachStatList;

	/// Reads one stat of the stat list that a forEachStatList callback got.
	/// @param context The plugin context. It cannot be null.
	/// @param list The list value of the running forEachStatList callback.
	/// @param statId The ItemStatCost.txt row number, from 0 to 32,767.
	/// @param layer The layer, for example a skill ID for a skill stat. Use 0 for most stats.
	/// @param value Receives the value that the list adds to the unit. It cannot be null.
	/// @retval Success value has the value. It is zero if the list has no entry for the stat and layer.
	/// @retval InvalidArgument context or value is null, statId is above 32,767, or list is not the list of a running
	/// forEachStatList callback on this thread.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the list or wrote value.
	/// @side shared
	/// @thread callback
	/// @when any
	/// @since 0.6.0
	Stats::ReadListStatFn readListStat;

	/// Calls callback one time for each stat entry of the stat list that a forEachStatList callback got, before it returns.
	///
	/// D2RLoader copies the entries before the first call. The value of each entry is the value that readListStat gives.
	/// @param context The plugin context. It cannot be null.
	/// @param list The list value of the running forEachStatList callback.
	/// @param callback Receives each entry. It cannot be null.
	/// @param userData A value that D2RLoader passes to callback unchanged. It can be null.
	/// @param count Receives the number of visited entries. It can be null.
	/// @retval Success The list ended, also when callback returned Stop.
	/// @retval InvalidArgument context or callback is null, or list is not the list of a running forEachStatList
	/// callback on this thread.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval Unavailable D2RLoader could not copy the entries.
	/// @retval CallbackFault callback faulted or returned an unknown value, or D2RLoader caught a fault while it read the
	/// list or wrote count.
	/// @side shared
	/// @thread callback
	/// @when any
	/// @since 0.6.0
	Stats::ForEachListStatFn forEachListStat;
};

inline constexpr uint32_t StatServiceSize                    = static_cast<uint32_t>(sizeof(StatService));
inline constexpr uint32_t StatServiceRequiredSize            = static_cast<uint32_t>(offsetof(StatService, setUnitStat) + sizeof(Stats::SetUnitStatFn));
inline constexpr uint32_t StatServiceReadStatFieldEnd        = static_cast<uint32_t>(offsetof(StatService, readStat) + sizeof(Stats::ReadStatFn));
inline constexpr uint32_t StatServiceReadVitalsFieldEnd      = static_cast<uint32_t>(offsetof(StatService, readVitals) + sizeof(Stats::ReadVitalsFn));
inline constexpr uint32_t StatServiceForEachStatFieldEnd     = static_cast<uint32_t>(offsetof(StatService, forEachStat) + sizeof(Stats::ForEachStatFn));
inline constexpr uint32_t StatServiceRefreshStatFieldEnd     = static_cast<uint32_t>(offsetof(StatService, refreshStat) + sizeof(Stats::RefreshStatFn));
inline constexpr uint32_t StatServiceSetStatFieldEnd         = static_cast<uint32_t>(offsetof(StatService, setStat) + sizeof(Stats::SetStatFn));
inline constexpr uint32_t StatServiceAddStatFieldEnd         = static_cast<uint32_t>(offsetof(StatService, addStat) + sizeof(Stats::AddStatFn));
inline constexpr uint32_t StatServiceHasStateFieldEnd        = static_cast<uint32_t>(offsetof(StatService, hasState) + sizeof(Stats::HasStateFn));
inline constexpr uint32_t StatServiceForEachStateFieldEnd    = static_cast<uint32_t>(offsetof(StatService, forEachState) + sizeof(Stats::ForEachStateFn));
inline constexpr uint32_t StatServiceGetStateInfoFieldEnd    = static_cast<uint32_t>(offsetof(StatService, getStateInfo) + sizeof(Stats::GetStateInfoFn));
inline constexpr uint32_t StatServiceReadStateStatFieldEnd   = static_cast<uint32_t>(offsetof(StatService, readStateStat) + sizeof(Stats::ReadStateStatFn));
inline constexpr uint32_t StatServiceForEachStatListFieldEnd = static_cast<uint32_t>(offsetof(StatService, forEachStatList) + sizeof(Stats::ForEachStatListFn));
inline constexpr uint32_t StatServiceReadListStatFieldEnd    = static_cast<uint32_t>(offsetof(StatService, readListStat) + sizeof(Stats::ReadListStatFn));
inline constexpr uint32_t StatServiceForEachListStatFieldEnd = static_cast<uint32_t>(offsetof(StatService, forEachListStat) + sizeof(Stats::ForEachListStatFn));

inline auto HasStatServiceField(const StatService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == StatService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<StatService> && std::is_trivially_copyable_v<StatService>);
static_assert(StatServiceRequiredSize == 48);
static_assert(offsetof(StatService, setUnitStat) == 40);
static_assert(offsetof(StatService, readStat) == 48);
static_assert(offsetof(StatService, readVitals) == 56);
static_assert(offsetof(StatService, forEachStat) == 64);
static_assert(offsetof(StatService, refreshStat) == 72);
static_assert(offsetof(StatService, setStat) == 80);
static_assert(offsetof(StatService, addStat) == 88);
static_assert(offsetof(StatService, hasState) == 96);
static_assert(offsetof(StatService, forEachState) == 104);
static_assert(offsetof(StatService, getStateInfo) == 112);
static_assert(offsetof(StatService, readStateStat) == 120);
static_assert(offsetof(StatService, forEachStatList) == 128);
static_assert(offsetof(StatService, readListStat) == 136);
static_assert(offsetof(StatService, forEachListStat) == 144);
static_assert(StatServiceForEachListStatFieldEnd == 152);
static_assert(sizeof(StatService) == 152);

}
