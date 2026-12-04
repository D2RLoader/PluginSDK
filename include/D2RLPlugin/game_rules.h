#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/inventory.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace GameRules {

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unsupported     = 2,
	Unavailable     = 3,
	NotFound        = 4,
	Busy            = 5,
	OwnerInactive   = 6,
	StaleHandle     = 7,
	CallbackFault   = 8,
};

using GetMaxSocketsFn           = Result(__cdecl*)(const PluginContext* context, ItemHandle item, uint32_t* maximum) noexcept;
using GetTotalMaxStackFn        = Result(__cdecl*)(const PluginContext* context, ItemHandle item, uint32_t* maximum) noexcept;
using GetRuntimeMaxSkillLevelFn = Result(__cdecl*)(const PluginContext* context, uint32_t skillId, uint32_t* maximum) noexcept;
using CanAllocateSkillFn        = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, uint32_t skillId, bool* allowed) noexcept;

// These return the final rules after table data and D2RLoader changes. Ordinary
// reads run on the UI thread or in a scheduled game-thread callback.
// canAllocateSkill needs the game-thread callback and only checks the result; it
// never spends a point.

using TownRuleHandle = uint64_t;

// The game chooses the town where a player arrives in one act: after a
// restart, through a town portal, a Portal Shrine, or a preset blue portal.
// act is zero-based. defaultTown is the town that the game uses without
// rules. town starts as the result of the rule before this one, or as
// defaultTown for the first rule. Set town to a stock town or a registered
// town of the same act. Another value gives defaultTown, and D2RLoader logs
// one warning for the rule. player is InvalidPlayerHandle for a preset blue
// portal. sourceLevelId is the level where the player is, or the level of the
// portal object for a preset blue portal. game is the D2R Game object, valid
// only until the callback returns.
struct TownRuleEvent {
	uint32_t     structSize;
	uint32_t     flags;
	void*        game;
	PlayerHandle player;
	uint32_t     sourceLevelId;
	uint32_t     act;
	uint32_t     defaultTown;
	uint32_t     town;
};

// Rules run inline on the game server thread, highest priority first, then in
// registration order. The rules run one time for each arrival. Later questions
// about the town of the same act during that arrival get the same town. A rule
// that faults changes nothing. Do not start game actions from the callback.
using TownRuleCallback = void(__cdecl*)(const PluginContext* context, TownRuleEvent* event, void* userData) noexcept;

// Set flags and reserved to zero.
struct TownRule {
	uint32_t         structSize;
	uint32_t         flags;
	int32_t          priority;
	uint32_t         reserved;
	TownRuleCallback callback;
	void*            userData;
};

// registerTownLevel makes a level a town for each game check that asks whether
// a level is a town, and a valid result of a town rule for the act of the
// level. Call it only while the plugin loads.
// Another time returns Unavailable. levelId must be 1 to 65535. A stock town
// returns Success and changes nothing. The level stays a town until each
// plugin that registered it unloads.
//
// Rule registrations made during load start after load succeeds. D2RLoader
// removes every rule when its owner plugin unloads. A rule may unregister
// itself from its callback.
using RegisterTownLevelFn  = Result(__cdecl*)(const PluginContext* context, uint32_t levelId) noexcept;
using RegisterTownRuleFn   = Result(__cdecl*)(const PluginContext* context, const TownRule* rule, TownRuleHandle* handle) noexcept;
using UnregisterTownRuleFn = Result(__cdecl*)(const PluginContext* context, TownRuleHandle handle) noexcept;

inline constexpr uint32_t TownRuleEventSize    = static_cast<uint32_t>(sizeof(TownRuleEvent));
inline constexpr uint32_t TownRuleSize         = static_cast<uint32_t>(sizeof(TownRule));
inline constexpr uint32_t TownRuleRequiredSize = TownRuleSize;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<TownRuleEvent> && std::is_trivially_copyable_v<TownRuleEvent>);
static_assert(std::is_standard_layout_v<TownRule> && std::is_trivially_copyable_v<TownRule>);
static_assert(sizeof(TownRuleEvent) == 40);
static_assert(offsetof(TownRuleEvent, game) == 8);
static_assert(offsetof(TownRuleEvent, player) == 16);
static_assert(offsetof(TownRuleEvent, town) == 36);
static_assert(sizeof(TownRule) == 32);
static_assert(offsetof(TownRule, callback) == 16);

}

struct GameRuleService {
	static constexpr ServiceId Id         = ServiceId::GameRule;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                             serviceSize;
	uint32_t                             serviceVersion;
	GameRules::GetMaxSocketsFn           getMaxSockets;
	GameRules::GetTotalMaxStackFn        getTotalMaxStack;
	GameRules::GetRuntimeMaxSkillLevelFn getRuntimeMaxSkillLevel;
	GameRules::CanAllocateSkillFn        canAllocateSkill;
	GameRules::RegisterTownLevelFn       registerTownLevel;
	GameRules::RegisterTownRuleFn        registerTownRule;
	GameRules::UnregisterTownRuleFn      unregisterTownRule;
};

inline constexpr uint32_t GameRuleServiceSize                       = static_cast<uint32_t>(sizeof(GameRuleService));
inline constexpr uint32_t GameRuleServiceRequiredSize               = 40;
inline constexpr uint32_t GameRuleServiceRegisterTownLevelFieldEnd  = static_cast<uint32_t>(offsetof(GameRuleService, registerTownLevel) + sizeof(GameRules::RegisterTownLevelFn));
inline constexpr uint32_t GameRuleServiceRegisterTownRuleFieldEnd   = static_cast<uint32_t>(offsetof(GameRuleService, registerTownRule) + sizeof(GameRules::RegisterTownRuleFn));
inline constexpr uint32_t GameRuleServiceUnregisterTownRuleFieldEnd = static_cast<uint32_t>(offsetof(GameRuleService, unregisterTownRule) + sizeof(GameRules::UnregisterTownRuleFn));

inline auto HasGameRuleServiceField(const GameRuleService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == GameRuleService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<GameRuleService> && std::is_trivially_copyable_v<GameRuleService>);
static_assert(sizeof(GameRuleService) == 64);
static_assert(offsetof(GameRuleService, registerTownLevel) == 40);
static_assert(offsetof(GameRuleService, registerTownRule) == 48);
static_assert(offsetof(GameRuleService, unregisterTownRule) == 56);
static_assert(GameRuleServiceRegisterTownLevelFieldEnd == 48);
static_assert(GameRuleServiceRegisterTownRuleFieldEnd == 56);
static_assert(GameRuleServiceUnregisterTownRuleFieldEnd == 64);

}
