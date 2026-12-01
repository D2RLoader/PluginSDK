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
	Stats::RegisterStatRuleFn   registerStatRule;
	Stats::UnregisterStatRuleFn unregisterStatRule;
	Stats::ReadUnitStatFn       readUnitStat;
	Stats::RefreshUnitStatFn    refreshUnitStat;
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
