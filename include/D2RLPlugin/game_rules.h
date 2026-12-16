#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/inventory.h>
#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace GameRules {

/// Identifies a game rule configured in the d2rcore.game_rules table.
/// @origin d2rloader
/// @since 0.6.0
enum class Rule : uint32_t {
	/// hit_chance_min_percent: lowest chance to hit. Range: 0 to 100. Default: 5.
	HitChanceMinPercent   = 1,
	/// hit_chance_max_percent: highest chance to hit. Range: 0 to 100. Default: 95.
	HitChanceMaxPercent   = 2,
	/// running_block_percent: percent of block chance kept while running. Range: 0 to 100.
	/// Default: 33, which uses the stock division by three.
	RunningBlockPercent   = 3,
	/// running_defense_percent: percent of defense kept while running. Range: 0 to 100.
	/// Default: 0, which skips the hit roll for a melee attack on a running player.
	RunningDefensePercent = 4,
	/// avoid_chance_max_percent: highest chance for Avoid to work. Range: 0 to 100. Default: 100.
	AvoidChanceMaxPercent = 5,
	/// dodge_chance_max_percent: highest chance for Dodge to work. Range: 0 to 100. Default: 100.
	DodgeChanceMaxPercent = 6,
	/// evade_chance_max_percent: highest chance for Evade to work. Range: 0 to 100. Default: 100.
	EvadeChanceMaxPercent = 7,
	/// The starting item limit for a monster death roll.
	/// @since 0.6.0
	MonsterDropItemCap = 8,
	/// Controls how much Magic Find contributes to a Unique roll.
	/// @since 0.6.0
	MagicFindUniqueFactor = 9,
	/// Controls how much Magic Find contributes to a Set roll.
	/// @since 0.6.0
	MagicFindSetFactor = 10,
	/// Controls how much Magic Find contributes to a Rare roll.
	/// @since 0.6.0
	MagicFindRareFactor = 11,
	/// The largest value accepted by the offline players command.
	/// @since 0.6.0
	PlayersCommandMax = 12,
	/// Caps the count used for the monster life bonus, including the count from a Terror Zone.
	/// @since 0.6.0
	MonsterLifePlayersMax = 13,
	/// Caps the count used for the monster experience bonus, including the count from a Terror Zone.
	/// @since 0.6.0
	MonsterExperiencePlayersMax = 14,
	/// Scales the random monster density of each level.
	/// @since 0.6.0
	MonsterDensityPercent = 15,
	/// Scales the minimum and maximum pack thresholds of each level.
	/// @since 0.6.0
	UniquePackCountPercent = 16,
	/// The number of frames Baal waits between preparing and starting the next wave.
	/// @since 0.6.0
	BaalWaveDelayFrames = 17,
	/// The largest number of offers the game tries to place in a gamble inventory.
	/// @since 0.6.0
	GambleOfferMax = 18,
	/// death_gold_loss_percent: percent of carried and stash gold used to calculate the loss at death.
	/// Range: -1 to 100. Default: -1 uses the stock rule. The host's setting applies in a joined game.
	/// @since 0.6.0
	DeathGoldLossPercent = 19,
	/// carried_gold_limit: most gold a character can carry per level. Range: 0 to 338933.
	/// Default: 0 uses the stock limit of 10000 per level. This setting must match the host's setting to join.
	/// @since 0.6.0
	CarriedGoldLimit = 20,
	/// personal_stash_gold_limit: most gold the personal stash can hold. Range: 0 to 33554431.
	/// Default: 0 uses the stock limit of 2500000. This setting must match the host's setting to join.
	/// @since 0.6.0
	PersonalStashGoldLimit = 21,
};

/// Reports the outcome of a GameRuleService call.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader completed the operation. A successful skill allocation query may still report that allocation is not allowed.
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// D2RLoader does not support an option such as nonzero town rule flags.
	Unsupported     = 2,
	/// The required game or plugin state is unavailable, or D2RLoader encountered an internal error.
	Unavailable     = 3,
	/// The requested game rule, skill record, act town, or town registration does not exist.
	NotFound        = 4,
	/// An item or skill query came from a thread that cannot perform the operation.
	Busy            = 5,
	/// D2RLoader could not obtain access for the plugin.
	OwnerInactive   = 6,
	/// A handle no longer identifies an object in this context, or it belongs to a different plugin or load generation.
	StaleHandle     = 7,
	/// D2RLoader caught a fault during the call, for example while reading a rule or writing an output.
	CallbackFault   = 8,
	/// The call came from a thread that the function does not accept.
	/// @since 0.6.0
	WrongThread     = 9,
};

using GetMaxSocketsFn           = Result(__cdecl*)(const PluginContext* context, ItemHandle item, uint32_t* maximum) noexcept;
using GetTotalMaxStackFn        = Result(__cdecl*)(const PluginContext* context, ItemHandle item, uint32_t* maximum) noexcept;
using GetRuntimeMaxSkillLevelFn = Result(__cdecl*)(const PluginContext* context, uint32_t skillId, uint32_t* maximum) noexcept;
using CanAllocateSkillFn        = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, uint32_t skillId, bool* allowed) noexcept;
using GetGameRuleFn             = Result(__cdecl*)(const PluginContext* context, Rule rule, int32_t* value) noexcept;
using IsTownLevelFn = Result(__cdecl*)(const PluginContext* context, uint32_t levelId, bool* town) noexcept;
using GetActTownFn = Result(__cdecl*)(const PluginContext* context, uint32_t act, uint32_t* levelId) noexcept;

// These return the final rules after table data and D2RLoader changes. Ordinary
// reads run on the UI thread or in a scheduled game-thread callback.
// canAllocateSkill needs the game-thread callback and only checks the result; it
// never spends a point.

/// Identifies a town rule that D2RLoader registered for a plugin. Zero identifies no rule.
/// @origin d2rloader
/// @since 0.5.0
using TownRuleHandle = uint64_t;

/// Describes a town choice that D2RLoader gives to a rule callback for one act.
///
/// The choice applies to a restart, a town portal, a Portal Shrine, or a preset blue portal.
/// The event and game pointer are valid only during the callback. D2RLoader uses only changes to town.
/// @origin d2rloader
/// @since 0.5.0
struct TownRuleEvent {
	/// The size of this structure in bytes. D2RLoader sets it to TownRuleEventSize.
	uint32_t      structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// The game Game object for the arrival. This pointer is valid only during the callback.
	Native::Game* game;
	/// The arrival player's handle for this plugin. It is InvalidPlayerHandle for a preset blue portal
	/// or when D2RLoader cannot supply a handle.
	PlayerHandle  player;
	/// The Levels.txt ID of the player's current level, or of the portal object's level for a preset blue portal.
	uint32_t      sourceLevelId;
	/// The game's index of the act whose town is being chosen, from 0 to 4.
	uint32_t      act;
	/// The town level ID from ActInfo.txt that the game uses for this act without plugin rules.
	uint32_t      defaultTown;
	/// The current destination level ID. The first rule receives defaultTown. Later rules receive the last result.
	/// Use defaultTown or a stock or registered town with a Levels.txt row for this act.
	/// An invalid choice resets the destination to defaultTown. D2RLoader logs at most one warning per registered rule.
	uint32_t      town;
};

/// Lets a plugin choose the destination town during arrival processing on the game server thread.
///
/// D2RLoader runs the rules once per act during an arrival and reuses the choice for that act.
/// Higher priorities run first. Rules with the same priority run in registration order.
/// D2RLoader ignores edits from a callback that faults. Do not start game actions here.
/// @param context The context of the plugin that registered the rule.
/// @param event The town choice. Set its town field to change the destination. It is valid only during this call.
/// @param userData The pointer supplied with the rule. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.5.0
using TownRuleCallback = void(__cdecl*)(const PluginContext* context, TownRuleEvent* event, void* userData) noexcept;

/// Defines a rule that can change the destination town. The plugin fills this structure before registerTownRule.
/// @origin d2rloader
/// @since 0.5.0
struct TownRule {
	/// The size of this structure in bytes. Set it to TownRuleSize.
	uint32_t         structSize;
	/// Rule flags. Set this field to zero.
	uint32_t         flags;
	/// The callback order. Higher values run first. Equal values run in registration order.
	int32_t          priority;
	/// Reserved. Set this field to zero.
	uint32_t         reserved;
	/// The plugin function that can choose the destination town. This pointer cannot be null.
	TownRuleCallback callback;
	/// The optional pointer that D2RLoader passes to callback unchanged.
	void*            userData;
};

// registerTownLevel makes a level a town for each game check that asks whether
// a level is a town, and a valid result of a town rule for the act of the
// level. Call it while the plugin loads, or since 0.6.0 also in a data tables
// loaded listener. Another time returns Unavailable. levelId must be 1 to 65535. A stock town
// returns Success and changes nothing. The level stays a town until each
// plugin that registered it unloads.
//
// Rule registrations made during load start after load succeeds. D2RLoader
// removes every rule when its owner plugin unloads. A rule may unregister
// itself from its callback.
using RegisterTownLevelFn   = Result(__cdecl*)(const PluginContext* context, uint32_t levelId) noexcept;
using RegisterTownRuleFn    = Result(__cdecl*)(const PluginContext* context, const TownRule* rule, TownRuleHandle* handle) noexcept;
using UnregisterTownRuleFn  = Result(__cdecl*)(const PluginContext* context, TownRuleHandle handle) noexcept;
using UnregisterTownLevelFn = Result(__cdecl*)(const PluginContext* context, uint32_t levelId) noexcept;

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
	/// Reads the maximum number of sockets for an item under the current game rules.
	///
	/// The limit includes the rules for Larzuk and applicable Horadric Cube recipes.
	/// @param context The plugin context. It must not be null.
	/// @param item The item handle owned by this plugin.
	/// @param maximum Receives the socket count. It must point to writable memory.
	/// @retval Success maximum has the socket count. It is zero if the item data needed for the calculation is missing.
	/// @retval InvalidArgument context or maximum is null, or item is InvalidItemHandle.
	/// @retval StaleHandle item belongs to another plugin, is no longer valid, or does not identify an item on this side.
	/// @retval Busy The call did not come from the UI thread or from the game thread with a current game.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin. It must be loading or active.
	/// @retval Unavailable D2RLoader could not read the item handle table.
	/// @retval CallbackFault D2RLoader could not write to maximum or caught a fault during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.2.0
	GameRules::GetMaxSocketsFn           getMaxSockets;
	/// Reads the maximum total stack size for an item under the current game rules.
	/// @param context The plugin context. It must not be null.
	/// @param item The item handle owned by this plugin.
	/// @param maximum Receives the maximum number of items in the stack. It must point to writable memory.
	/// @retval Success maximum has the maximum total stack size.
	/// @retval Unavailable The game gave a negative stack limit, or D2RLoader could not read the item handle table.
	/// @retval InvalidArgument context or maximum is null, or item is InvalidItemHandle.
	/// @retval StaleHandle item belongs to another plugin, is no longer valid, or does not identify an item on this side.
	/// @retval Busy The call did not come from the UI thread or from the game thread with a current game.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin. It must be loading or active.
	/// @retval CallbackFault D2RLoader could not write to maximum or caught a fault during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.2.0
	GameRules::GetTotalMaxStackFn        getTotalMaxStack;
	/// Reads the maximum base level for a skill in the current game. A zero maxlvl in Skills.txt gives a limit of 20.
	/// @param context The plugin context. It must not be null.
	/// @param skillId The skill ID in the current game's skill table.
	/// @param maximum Receives the skill level limit. It must point to writable memory.
	/// @retval Success maximum has the skill level limit.
	/// @retval NotFound The current game's skill table has no record for skillId.
	/// @retval Unavailable D2RLoader could not determine the current game version.
	/// @retval InvalidArgument maximum is null.
	/// @retval Busy The call did not come from the UI thread or from the game thread with a current game.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin. It must be loading or active.
	/// @retval CallbackFault context is null, D2RLoader could not write to maximum, or it caught a fault during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.2.0
	GameRules::GetRuntimeMaxSkillLevelFn getRuntimeMaxSkillLevel;
	/// Checks whether a player can spend points to raise a skill. It does not spend points.
	///
	/// The check uses the player's class, skill prerequisites, and attribute requirements. It checks the base skill level
	/// against maxlvl in Skills.txt, or 20 if maxlvl is zero. The cost is one point unless the skill has a skpoints formula.
	/// The formula uses the current effective skill level. A negative cost does not allow allocation.
	/// @param context The plugin context. It must not be null.
	/// @param player The player handle owned by this plugin.
	/// @param skillId The skill ID in the player's skill table.
	/// @param allowed Receives true if the player can raise the skill. It must point to writable memory.
	/// @retval Success allowed has the result of the check, which can be false.
	/// @retval NotFound The player's skill table has no record for skillId.
	/// @retval InvalidArgument allowed is null or player is InvalidPlayerHandle.
	/// @retval StaleHandle player belongs to another plugin, has expired, or does not identify a player in this game.
	/// @retval Busy The call did not come from the game thread with a current game.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin. It must be loading or active.
	/// @retval Unavailable D2RLoader could not read the player handle table.
	/// @retval CallbackFault context is null, D2RLoader could not write to allowed, or it caught a fault during the call.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.2.0
	GameRules::CanAllocateSkillFn        canAllocateSkill;
	/// Registers a level as a town for the game's town checks.
	///
	/// The level stays a town until all plugins that registered it unload or remove it with unregisterTownLevel. A town
	/// rule can choose the level if it has a Levels.txt row for the act of the arrival.
	///
	/// Call it while the plugin loads, or since 0.6.0 also in a listener of registerDataTablesLoadedListener, also after
	/// a reload of the tables. A plugin can then read its towns from a table.
	/// @param context The plugin context. It must not be null.
	/// @param levelId The level ID, from 1 to 65535 inclusive.
	/// @retval Success D2RLoader accepted the registration. Stock towns 1, 40, 75, 103, and 109 need no change.
	/// @retval InvalidArgument context is null or levelId is outside 1 to 65535.
	/// @retval Unavailable The plugin is not loading and the call is not in its data tables loaded listener, or D2RLoader
	/// could not get access to it or save the registration.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when load
	/// @since 0.5.0
	GameRules::RegisterTownLevelFn       registerTownLevel;
	/// Registers a callback that can choose the town of an act for a player restart, town portal, Portal Shrine,
	/// or preset blue portal.
	///
	/// Rules run inline on the game server thread, highest priority first, and equal priorities run in registration order.
	/// The game reuses the final town for later queries for the same act during that arrival. Do not start game actions
	/// from a rule.
	///
	/// The first rule sees defaultTown. Each later rule sees the town left by the previous rule. Set town to defaultTown,
	/// or to a stock or registered town with a Levels.txt row for the act. An invalid choice restores defaultTown and
	/// logs one warning for the rule. If a rule faults, D2RLoader logs the fault and ignores the change.
	/// The third fault removes the rule.
	///
	/// A rule registered during load can run after the load succeeds. D2RLoader removes the rule when its plugin unloads.
	/// TownRuleEvent describes the other event fields.
	/// @param context The plugin context. It must not be null.
	/// @param rule The rule to copy. It must not be null. Set structSize to TownRuleSize and flags and reserved to zero.
	/// The callback must not be null. userData can be null.
	/// @param handle Receives the rule handle. It must point to writable memory.
	/// @retval Success handle has the registered rule's handle.
	/// @retval Unsupported rule has nonzero flags.
	/// @retval InvalidArgument rule or handle is null, structSize is below TownRuleRequiredSize, reserved is nonzero,
	/// or callback is null.
	/// @retval OwnerInactive context is null, the plugin is neither loading nor active, or D2RLoader could not get access.
	/// @retval Unavailable D2RLoader could not create or save the registration.
	/// @retval CallbackFault D2RLoader could not read rule, could not write to handle, or caught a fault during the call.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.5.0
	GameRules::RegisterTownRuleFn        registerTownRule;
	/// Removes a town rule owned by this plugin. A rule can remove itself from its callback.
	///
	/// A call from outside that rule's callback waits for any running call of the rule to finish.
	/// A plugin can also remove a rule when its phase is Faulted or Closing.
	/// @param context The plugin context. It must not be null.
	/// @param handle The handle returned by registerTownRule. It must not be zero.
	/// @retval Success D2RLoader removed the rule.
	/// @retval NotFound There is no registered rule with this handle.
	/// @retval StaleHandle The registered rule belongs to another plugin.
	/// @retval InvalidArgument context is null or handle is zero.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable An exception prevented D2RLoader from completing the removal.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.5.0
	GameRules::UnregisterTownRuleFn      unregisterTownRule;
	/// Removes the town registration of a level that this plugin made with registerTownLevel.
	///
	/// The level stays a town while another plugin keeps its registration. Call it while the plugin loads, or in a
	/// listener of registerDataTablesLoadedListener, also after a reload of the tables.
	/// @param context The plugin context. It must not be null.
	/// @param levelId The level ID, from 1 to 65535 inclusive.
	/// @retval Success D2RLoader removed the registration of this plugin. A stock town gives Success and does not change.
	/// @retval NotFound This plugin has no registration for levelId.
	/// @retval InvalidArgument context is null or levelId is outside 1 to 65535.
	/// @retval Unavailable The plugin is not loading and the call is not in its data tables loaded listener, or D2RLoader
	/// could not get access to it.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when load
	/// @since 0.6.0
	GameRules::UnregisterTownLevelFn     unregisterTownLevel;
	/// Reads the game rule in force. A client in a joined game reads the host's rule value.
	///
	/// A plugin cannot set a rule value.
	/// The monster drop limit is 1 to 99. The offline players command maximum is 1 to 8.
	/// Magic Find factors and monster life or experience caps are 0 to 2147483647.
	/// A zero factor turns its reduction off. A zero cap keeps the game's count.
	/// A positive life or experience cap also limits the count that a Terror Zone gives.
	/// The density and pack percentages are 0 to 1000. The scaled density stops at 10000 and the pack thresholds at 255.
	/// Baal's wave delay is 0 to 32767 frames. The gamble offer limit is 1 to 100.
	/// @param context The plugin context. It must not be null.
	/// @param rule The rule to read.
	/// @param value Receives the rule value. It must not be null.
	/// @retval Success D2RLoader wrote the rule value.
	/// @retval NotFound rule does not identify a game rule. This includes zero.
	/// @retval InvalidArgument context or value is null.
	/// @retval CallbackFault D2RLoader could not write to value.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	GameRules::GetGameRuleFn             getGameRule;

	/// Checks whether the game treats a level as a town, including plugin registrations.
	/// @param context The plugin context.
	/// @param levelId The level ID to check.
	/// @param town Receives the answer. It must be writable.
	/// @retval Success D2RLoader wrote the answer.
	/// @retval InvalidArgument The context, output, or level ID is invalid.
	/// @retval Unavailable The plugin context is inactive.
	/// @retval CallbackFault D2RLoader could not write the answer.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	GameRules::IsTownLevelFn isTownLevel;

	/// Reads the town level from the ActInfo row for the current game version. Town rules do not change this value.
	/// @param context The plugin context.
	/// @param act The zero-based act number, from 0 to 255.
	/// @param levelId Receives the level ID on success. It must be writable.
	/// @retval Success D2RLoader wrote the town level.
	/// @retval NotFound The tables for this version are missing or do not define a town for this act.
	/// @retval InvalidArgument context or levelId is null, or act exceeds 255.
	/// @retval Unavailable D2RLoader could not get a live plugin lease or determine the current game version.
	/// @retval WrongThread The call came from neither the UI thread nor the game thread with a current game.
	/// D2RLoader leaves levelId unchanged.
	/// @retval CallbackFault D2RLoader caught a fault during the lookup or could not write to levelId.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	GameRules::GetActTownFn getActTown;
};

inline constexpr uint32_t GameRuleServiceSize                        = static_cast<uint32_t>(sizeof(GameRuleService));
inline constexpr uint32_t GameRuleServiceRequiredSize                = 40;
inline constexpr uint32_t GameRuleServiceRegisterTownLevelFieldEnd   = static_cast<uint32_t>(offsetof(GameRuleService, registerTownLevel) + sizeof(GameRules::RegisterTownLevelFn));
inline constexpr uint32_t GameRuleServiceRegisterTownRuleFieldEnd    = static_cast<uint32_t>(offsetof(GameRuleService, registerTownRule) + sizeof(GameRules::RegisterTownRuleFn));
inline constexpr uint32_t GameRuleServiceUnregisterTownRuleFieldEnd  = static_cast<uint32_t>(offsetof(GameRuleService, unregisterTownRule) + sizeof(GameRules::UnregisterTownRuleFn));
inline constexpr uint32_t GameRuleServiceUnregisterTownLevelFieldEnd = static_cast<uint32_t>(offsetof(GameRuleService, unregisterTownLevel) + sizeof(GameRules::UnregisterTownLevelFn));
inline constexpr uint32_t GameRuleServiceGetGameRuleFieldEnd         = static_cast<uint32_t>(offsetof(GameRuleService, getGameRule) + sizeof(GameRules::GetGameRuleFn));
inline constexpr uint32_t GameRuleServiceIsTownLevelFieldEnd = offsetof(GameRuleService, isTownLevel) + sizeof(GameRules::IsTownLevelFn);
inline constexpr uint32_t GameRuleServiceGetActTownFieldEnd = offsetof(GameRuleService, getActTown) + sizeof(GameRules::GetActTownFn);

inline auto HasGameRuleServiceField(const GameRuleService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == GameRuleService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<GameRuleService> && std::is_trivially_copyable_v<GameRuleService>);
static_assert(sizeof(GameRuleService) == 96);
static_assert(offsetof(GameRuleService, isTownLevel) == 80);
static_assert(offsetof(GameRuleService, getActTown) == 88);
static_assert(offsetof(GameRuleService, registerTownLevel) == 40);
static_assert(offsetof(GameRuleService, registerTownRule) == 48);
static_assert(offsetof(GameRuleService, unregisterTownRule) == 56);
static_assert(offsetof(GameRuleService, unregisterTownLevel) == 64);
static_assert(offsetof(GameRuleService, getGameRule) == 72);
static_assert(GameRuleServiceRegisterTownLevelFieldEnd == 48);
static_assert(GameRuleServiceRegisterTownRuleFieldEnd == 56);
static_assert(GameRuleServiceUnregisterTownRuleFieldEnd == 64);
static_assert(GameRuleServiceUnregisterTownLevelFieldEnd == 72);
static_assert(GameRuleServiceGetGameRuleFieldEnd == 80);

}
