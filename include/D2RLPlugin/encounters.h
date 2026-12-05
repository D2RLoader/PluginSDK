#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2R::Game {

struct Client;

}

namespace D2RL {

struct PluginContext;

namespace Encounters {

/// Identifies a provider registration. D2RLoader assigns it in registerProvider.
/// InvalidProviderHandle does not identify a provider.
/// @origin d2rloader
/// @since 0.2.0
using ProviderHandle = uint64_t;

inline constexpr ProviderHandle InvalidProviderHandle               = 0;
inline constexpr uint32_t       RequestForced                       = 1U << 0U;
inline constexpr uint32_t       HeraldDecisionReplace               = 1U << 0U;
inline constexpr uint32_t       HeraldDecisionOverrideTreasureClass = 1U << 1U;
inline constexpr uint32_t       HeraldDecisionOverrideBossHealth    = 1U << 2U;
inline constexpr uint32_t       HeraldDecisionOverrideModifiers     = 1U << 3U;
// The Herald replacement counts as a prime evil for the prime evil threat
// rule. Needs plugin ABI 5.
inline constexpr uint32_t       HeraldDecisionMarkPrimeEvil         = 1U << 4U;
inline constexpr uint32_t       BossDecisionApplyHeraldModifiers    = 1U << 0U;
// The boss and its clones count as prime evils for the prime evil threat
// rule. Needs plugin ABI 5.
inline constexpr uint32_t       BossDecisionMarkPrimeEvil           = 1U << 1U;
inline constexpr uint8_t        TestSpawnHealthBoostCapped          = 1U << 0U;
// AuraRequest flags.
inline constexpr uint32_t       AuraRequestBound                    = 1U << 0U;
inline constexpr uint32_t       AuraRequestHerald                   = 1U << 1U;
inline constexpr uint32_t       AuraRequestHasPolicy                = 1U << 2U;

/// Reports the outcome of an encounter service call or a provider callback.
/// The service call or callback supplies the value.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// The service completed the operation, or the callback supplied a decision for D2RLoader to check.
	Success         = 0,
	/// An argument or a requested encounter setting is invalid.
	InvalidArgument = 1,
	/// The requested operation is not supported.
	Unsupported     = 2,
	/// No registered provider matches the given handle.
	NotFound        = 3,
	/// A provider occupies the registration slot, or the test spawn call is not on the game thread with a current game.
	Busy            = 4,
	/// D2RLoader could not obtain access to the plugin in a phase that permits the operation.
	OwnerInactive   = 5,
	/// The provider belongs to a different plugin or to an earlier load of the plugin.
	OwnerMismatch   = 6,
	/// The call encountered a fault, for example when it tried to write the output.
	CallbackFault   = 7,
	/// D2RLoader could not access or store the registration, for example if allocation failed.
	Unavailable     = 8,
	/// The client has no usable game, player, movement path, or room context for the test.
	NotInGame       = 9,
	/// The player's area is not an active Terror Zone.
	NotTerrorZone   = 10,
	/// The game has no positive Herald tier for the test spawn.
	NoHeraldTier    = 11,
	/// The test spawned no monsters, or an exception interrupted boss group setup.
	SpawnFailed     = 12,
};

/// Describes a Herald spawn. D2RLoader fills it for decideHerald.
/// The request pointer is valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct HeraldRequest {
	/// The size in bytes. D2RLoader sets it to HeraldRequestSize.
	uint32_t structSize;
	/// RequestForced marks a test spawn that needs a replacement. Zero marks a normal spawn.
	uint32_t flags;
	/// The act number, starting at 1. A nonzero test override takes precedence over the area's act.
	uint32_t act;
	/// The game's Herald tier selected for this spawn.
	int32_t  heraldTier;
	/// The game's level ID for the area where the Herald would spawn.
	int32_t  levelId;
	/// The MonStats.txt row of the monster whose death triggered the Herald. D2RLoader supplies zero for a test spawn.
	int32_t  originalMonsterIndex;
	uint32_t reserved[2];
};

// Added modifiers only. Boss-native skills and existing modifiers are retained.
// Modifier bits are monumod IDs. Aura bits follow AuraSkillIds below.
inline constexpr int32_t  AuraSkillIds[] = { 98, 368, 108, 365, 123, 122, 369, 113, 115, 428 };
inline constexpr uint32_t SupportedModifierMask
    = (1U << 5) | (1U << 6) | (1U << 7) | (1U << 8) | (1U << 9) | (1U << 17) | (1U << 18) | (1U << 25) | (1U << 26) | (1U << 27) | (1U << 28) | (1U << 29) | (1U << 30);
inline constexpr uint32_t SupportedAuraMask = (1U << 10) - 1;

/// Controls extra modifiers, auras, and tier damage. The plugin fills it in a Herald or boss decision.
/// Boss-native skills and existing modifiers stay in place.
/// @origin d2rloader
/// @since 0.2.0
struct ModifierPolicy {
	/// Eligible MonUMod.txt IDs, one bit per ID. Use only bits in SupportedModifierMask. Zero adds no modifiers.
	uint32_t allowedModifierMask;
	/// The lower end of the roll for added modifiers. It cannot exceed maxModifiers.
	/// The number added can be lower if there are too few eligible modifiers or free slots.
	uint32_t minModifiers;
	/// The upper end of the roll for added modifiers, from 0 to 9. Zero adds no modifiers.
	uint32_t maxModifiers;
	/// Eligible auras, with bit positions from AuraSkillIds. Use only bits in SupportedAuraMask. Zero allows none.
	uint32_t allowedAuraMask;
	/// The lower end of the roll for auras. It cannot exceed maxAuras.
	/// The number selected can be lower if there are too few eligible auras.
	uint32_t minAuras;
	/// The upper end of the roll for auras, from 0 to 2. Zero selects no policy auras.
	uint32_t maxAuras;
	/// The level cap for policy auras, from 1 to 99. Zero keeps the policy's formula and uses the native cap of 99.
	uint32_t maxAuraLevel;
	/// Added tier damage as a percentage, from 0 to 10,000. Zero disables the tier damage bonus.
	int32_t  damageBoostPercent;
};

/// Describes a replacement Herald. The plugin fills the fields it needs in decideHerald.
/// D2RLoader starts with no flags set and no custom minions. Leave flags zero to decline a replacement.
/// The decision pointer is valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct HeraldDecision {
	/// The size in bytes. D2RLoader sets it to HeraldDecisionSize. Keep it at least this large.
	uint32_t       structSize;
	/// Set HeraldDecisionReplace to select a replacement. The other HeraldDecision bits control its loot source,
	/// boss health bonus, modifier policy, and prime evil threat mark.
	/// Use plugin ABI 5 or newer for HeraldDecisionMarkPrimeEvil.
	uint32_t       flags;
	/// The replacement's MonStats.txt row, from 0 to 32,767. The initial value is -1, which names no row.
	int32_t        replacementMonsterIndex;
	/// The number of custom minions in the replacement's active tier, from 0 to 3. Zero requests none.
	uint32_t       minionCount;
	/// The MonStats.txt row for each minion. Supply valid rows in the first minionCount entries.
	int32_t        minionMonsterIndices[3];
	/// The MonStats.txt row to use for terrorized unique loot when HeraldDecisionOverrideTreasureClass is set.
	/// If that row has no such treasure class for the difficulty, D2RLoader uses the native loot selection.
	int32_t        treasureClassMonsterIndex;
	/// The added health percentage for a boss replacement with HeraldDecisionOverrideBossHealth set.
	/// Zero disables the boost. D2RLoader rejects negative values and can limit the boost to fit the health stat.
	int32_t        bossHealthBoostPercent;
	uint32_t       reserved;
	/// The policy for added modifiers, auras, and damage when HeraldDecisionOverrideModifiers is set.
	ModifierPolicy modifiers;
};

/// Describes a monster for which the provider can request a boss group. D2RLoader fills it for decideBoss.
///
/// A natural spawn need not be a boss to reach the callback. The plugin chooses which monsters to use for boss groups.
/// The request pointer is valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct BossRequest {
	/// The size in bytes. D2RLoader sets it to BossRequestSize.
	uint32_t structSize;
	/// RequestForced marks a HeraldBossGroup test. Zero marks natural spawn processing.
	uint32_t flags;
	/// The MonStats.txt row of the spawned monster or the requested test monster.
	int32_t  monsterIndex;
	/// The game's current positive Herald tier.
	int32_t  heraldTier;
	/// The game's level ID for the area of the spawn.
	int32_t  levelId;
	/// The game's difficulty number: 0 for Normal, 1 for Nightmare, or 2 for Hell.
	uint32_t difficulty;
	uint32_t reserved[2];
};

/// Describes the changes for a monster and its clones. The plugin fills it in decideBoss.
/// D2RLoader starts with no clones and no flags set. The decision pointer is valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct BossDecision {
	/// The size in bytes. D2RLoader sets it to BossDecisionSize. Keep it at least this large.
	uint32_t       structSize;
	/// BossDecisionApplyHeraldModifiers opts into tier bonuses and added modifiers for a natural spawn.
	/// BossDecisionMarkPrimeEvil marks the monster and its clones for the prime evil threat rule.
	/// Use plugin ABI 5 or newer for this mark.
	uint32_t       flags;
	/// The number of extra monsters to attempt for a natural spawn, from 0 to 32. Zero requests no clones.
	/// A HeraldBossGroup test takes the clone count from TestSpawnRequest instead.
	uint32_t       cloneCount;
	uint32_t       reserved;
	uint64_t       reserved2[2];
	/// The added modifier, aura, and damage policy. A HeraldBossGroup test checks it and uses it for an available tier
	/// even if BossDecisionApplyHeraldModifiers is clear.
	ModifierPolicy modifiers;
};

/// Describes one aura slot. D2RLoader supplies the initial choice and the plugin can supply a different choice.
/// @origin d2rloader
/// @since 0.4.0
struct Aura {
	/// The aura's Skills.txt row. Use -1 to skip this slot. This does not remove a previously assigned aura.
	int32_t skillId;
	/// The aura's skill level, from 1 to 99. D2RLoader ignores the level if skillId is -1.
	int32_t level;
};

/// Describes the aura choices for a unique monster with Aura Enchanted. D2RLoader fills it for decideAura.
///
/// The game can roll again for the same monster, for example when it binds a demon or loads a saved bound demon.
/// Use only the request to choose auras, for example by using seed for a weighted roll.
/// The request and its game and unit pointers are valid only during the callback.
/// @origin d2rloader
/// @since 0.4.0
struct AuraRequest {
	/// The size in bytes. D2RLoader sets it to AuraRequestSize.
	uint32_t structSize;
	/// AuraRequestBound means the Bind Demon replacement rule applies. AuraRequestHerald marks a Herald.
	/// AuraRequestHasPolicy means the initial aura choices came from a ModifierPolicy.
	uint32_t flags;
	/// The game's unit ID for this monster.
	uint32_t unitId;
	/// The monster's class ID, which identifies its MonStats.txt row.
	uint32_t classId;
	/// The monster's level stat, with a minimum of 1.
	int32_t  monsterLevel;
	/// The seed for the initial aura choice. The native rule uses the name seed.
	/// The policy roll uses the exclusive OR of unitId and the game's initial seed.
	uint32_t seed;
	/// A borrowed pointer to the host's D2R::Game::Game.
	void*    game;
	/// A borrowed pointer to the monster's D2R::Game::Unit.
	void*    unit;
	/// The initial choices from the retail rule or the modifier policy. Slot 0 is the primary aura.
	/// Slot 1 can hold a secondary aura for a Herald or when a modifier policy is present.
	Aura     nativeAuras[2];
	uint32_t reserved[2];
};

/// Holds the aura choices after decideAura. D2RLoader fills it with the request's choices before the callback.
///
/// Change the choices and return Success to use them. An invalid choice or a different result keeps the initial choices
/// if play continues. The decision pointer is valid only during the callback.
/// @origin d2rloader
/// @since 0.4.0
struct AuraDecision {
	/// The size in bytes. D2RLoader sets it to AuraDecisionSize. Keep it at least this large to change the choices.
	uint32_t structSize;
	uint32_t reserved;
	/// The primary and secondary choices, in that order. D2RLoader accepts both entries or keeps both initial choices.
	/// A plugin can supply a secondary aura even for a monster that is not a Herald and has no modifier policy.
	Aura     auras[2];
};

/// Chooses whether to replace a Herald when the host processes a queued Herald spawn.
/// The host also calls it for HeraldReplacement tests.
///
/// To decline, keep flags zero. In that case a natural spawn uses the original choice and a forced spawn fails.
/// A result that is not Success also declines. D2RLoader then ignores the contents of the decision.
/// D2RLoader does not check the calling thread on the queued spawn path.
/// @param context The context of the plugin that registered the provider.
/// @param request The spawn details. This pointer is valid only during the callback.
/// @param decision The replacement settings to fill. This pointer is valid only during the callback.
/// @param userData The pointer from ProviderRegistration. It may be null.
/// @retval Success D2RLoader checks the decision and attempts to spawn any valid replacement it selects.
/// @retval InvalidArgument D2RLoader skips replacement validation.
/// @retval Unsupported D2RLoader skips replacement validation.
/// @retval NotFound D2RLoader skips replacement validation.
/// @retval Busy D2RLoader skips replacement validation.
/// @retval OwnerInactive D2RLoader skips replacement validation.
/// @retval OwnerMismatch D2RLoader skips replacement validation.
/// @retval CallbackFault D2RLoader reports a plugin failure. During active gameplay this triggers a crash report.
/// @retval Unavailable D2RLoader skips replacement validation.
/// @retval NotInGame D2RLoader skips replacement validation.
/// @retval NotTerrorZone D2RLoader skips replacement validation.
/// @retval NoHeraldTier D2RLoader skips replacement validation.
/// @retval SpawnFailed D2RLoader skips replacement validation.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.2.0
using DecideHeraldFn = Result(__cdecl*)(const PluginContext* context, const HeraldRequest* request, HeraldDecision* decision, void* userData) noexcept;
/// Chooses changes for a natural monster spawn in an active Terror Zone with a positive Herald tier.
/// The host also calls it for HeraldBossGroup tests.
///
/// A failure leaves a natural spawn unchanged and rejects a HeraldBossGroup test.
/// D2RLoader does not check the calling thread on the natural spawn path.
/// @param context The context of the plugin that registered the provider.
/// @param request The monster and area details. This pointer is valid only during the callback.
/// @param decision The group settings to fill. This pointer is valid only during the callback.
/// @param userData The pointer from ProviderRegistration. It may be null.
/// @retval Success D2RLoader checks the decision and uses it if valid.
/// @retval InvalidArgument D2RLoader ignores the decision.
/// @retval Unsupported D2RLoader ignores the decision.
/// @retval NotFound D2RLoader ignores the decision.
/// @retval Busy D2RLoader ignores the decision.
/// @retval OwnerInactive D2RLoader ignores the decision.
/// @retval OwnerMismatch D2RLoader ignores the decision.
/// @retval CallbackFault D2RLoader reports a plugin failure. During active gameplay this triggers a crash report.
/// @retval Unavailable D2RLoader ignores the decision.
/// @retval NotInGame D2RLoader ignores the decision.
/// @retval NotTerrorZone D2RLoader ignores the decision.
/// @retval NoHeraldTier D2RLoader ignores the decision.
/// @retval SpawnFailed D2RLoader ignores the decision.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.2.0
using DecideBossFn   = Result(__cdecl*)(const PluginContext* context, const BossRequest* request, BossDecision* decision, void* userData) noexcept;
/// Chooses auras when the host applies Aura Enchanted. Use only the request to choose auras for a repeatable result.
/// D2RLoader does not check the calling thread when it selects auras.
/// @param context The context of the plugin that registered the provider.
/// @param request The monster and its initial aura choices. This pointer is valid only during the callback.
/// @param decision The prefilled choices that the plugin can change. This pointer is valid only during the callback.
/// @param userData The pointer from ProviderRegistration. It may be null.
/// @retval Success D2RLoader uses both entries if the decision is valid. Otherwise it keeps the initial choices.
/// @retval InvalidArgument D2RLoader keeps the initial choices.
/// @retval Unsupported D2RLoader keeps the initial choices.
/// @retval NotFound D2RLoader keeps the initial choices.
/// @retval Busy D2RLoader keeps the initial choices.
/// @retval OwnerInactive D2RLoader keeps the initial choices.
/// @retval OwnerMismatch D2RLoader keeps the initial choices.
/// @retval CallbackFault D2RLoader reports a plugin failure. During active gameplay this triggers a crash report.
/// @retval Unavailable D2RLoader keeps the initial choices.
/// @retval NotInGame D2RLoader keeps the initial choices.
/// @retval NotTerrorZone D2RLoader keeps the initial choices.
/// @retval NoHeraldTier D2RLoader keeps the initial choices.
/// @retval SpawnFailed D2RLoader keeps the initial choices.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using DecideAuraFn   = Result(__cdecl*)(const PluginContext* context, const AuraRequest* request, AuraDecision* decision, void* userData) noexcept;

/// Describes the encounter callbacks and their user data. The plugin fills it before calling registerProvider.
/// D2RLoader copies the callback pointers and userData. It does not keep a pointer to this structure.
/// @origin d2rloader
/// @since 0.2.0
struct ProviderRegistration {
	/// The size in bytes. Set it to ProviderRegistrationSize.
	uint32_t       structSize;
	/// Registration flags. D2RLoader does not read this field. Set it to zero.
	uint32_t       flags;
	/// The function that chooses a Herald replacement. It must not be null.
	DecideHeraldFn decideHerald;
	/// The function that chooses changes to a monster and its clones. It must not be null.
	DecideBossFn   decideBoss;
	/// An optional plugin pointer that D2RLoader passes unchanged to all three callbacks. It may be null.
	void*          userData;
	/// The optional function that chooses auras. Use null for no override.
	/// D2RLoader reads it only with plugin ABI 5 or newer.
	/// @since 0.4.0
	DecideAuraFn   decideAura;
	uint64_t       reserved;
};

/// Selects the kind of test encounter. The plugin sets it in TestSpawnRequest.
/// @origin d2rloader
/// @since 0.2.0
enum class TestAction : uint32_t {
	/// Asks decideHerald to select one replacement. A test without a replacement fails.
	HeraldReplacement = 1,
	/// Spawns one monster and requests clones of the same class without calling decideBoss.
	BossClones        = 2,
	/// Asks decideBoss for a modifier policy and uses the clone count from TestSpawnRequest.
	HeraldBossGroup   = 3,
};

/// Describes a test encounter to spawn near the player. The plugin fills it before calling runTestSpawn.
/// @origin d2rloader
/// @since 0.2.0
struct TestSpawnRequest {
	/// The size in bytes. Set it to TestSpawnRequestSize.
	uint32_t   structSize;
	/// The kind of test encounter to spawn.
	TestAction action;
	/// A valid MonStats.txt row for the two group actions. HeraldReplacement selects its monster through decideHerald.
	int32_t    monsterIndex;
	/// The number of clones to attempt after the first monster. Supply 1 to 32 for a group action.
	/// HeraldReplacement ignores this count and requests one monster.
	uint32_t   count;
	/// The act number for decideHerald. Zero uses the act of the player's area, starting at 1. Group actions ignore it.
	uint32_t   act;
	uint32_t   reserved[3];
};

/// Holds the result of a test encounter. The plugin sets structSize before calling runTestSpawn.
/// D2RLoader writes this structure on Success. It can also write it on SpawnFailed when no monster spawns.
/// @origin d2rloader
/// @since 0.2.0
struct TestSpawnResult {
	/// The size in bytes. Set it to TestSpawnResultSize. D2RLoader writes that size back with the result.
	uint32_t structSize;
	/// The number requested: one for HeraldReplacement, or the first monster plus the requested clones.
	uint32_t requestedCount;
	/// The number that spawned, excluding Herald minions. This can be less than requestedCount.
	uint32_t spawnedCount;
	/// The game's active Herald tier when the test starts.
	int32_t  heraldTier;
	/// The game's level ID for the player's area.
	int32_t  levelId;
	/// The MonStats.txt row from the request. For HeraldReplacement, D2RLoader updates it before the spawn attempt.
	int32_t  monsterIndex;
	/// The Herald's native monster data flags, if available. Group actions leave this field zero.
	uint16_t monsterDataFlags;
	/// The count of nonzero entries in the Herald's unique modifier slots, if available.
	/// Group actions leave this field zero.
	uint8_t  uniqueModifierCount;
	/// TestSpawnHealthBoostCapped marks a reduced Herald health bonus. Group actions leave this field zero.
	uint8_t  flags;
	/// One bit for each nonzero unique modifier ID below 32 on the Herald, if available.
	/// Group actions leave this field zero.
	uint32_t uniqueModifierMask;
};

inline constexpr uint32_t HeraldRequestSize        = static_cast<uint32_t>(sizeof(HeraldRequest));
inline constexpr uint32_t HeraldDecisionSize       = static_cast<uint32_t>(sizeof(HeraldDecision));
inline constexpr uint32_t BossRequestSize          = static_cast<uint32_t>(sizeof(BossRequest));
inline constexpr uint32_t BossDecisionSize         = static_cast<uint32_t>(sizeof(BossDecision));
inline constexpr uint32_t ProviderRegistrationSize = static_cast<uint32_t>(sizeof(ProviderRegistration));
inline constexpr uint32_t AuraRequestSize          = static_cast<uint32_t>(sizeof(AuraRequest));
inline constexpr uint32_t AuraDecisionSize         = static_cast<uint32_t>(sizeof(AuraDecision));
inline constexpr uint32_t TestSpawnRequestSize     = static_cast<uint32_t>(sizeof(TestSpawnRequest));
inline constexpr uint32_t TestSpawnResultSize      = static_cast<uint32_t>(sizeof(TestSpawnResult));

using RegisterProviderFn   = Result(__cdecl*)(const PluginContext* context, const ProviderRegistration* registration, ProviderHandle* handle) noexcept;
using UnregisterProviderFn = Result(__cdecl*)(const PluginContext* context, ProviderHandle handle) noexcept;
using RunTestSpawnFn       = Result(__cdecl*)(const PluginContext* context, D2R::Game::Client* client, const TestSpawnRequest* request, TestSpawnResult* result) noexcept;

}

struct EncounterService {
	static constexpr ServiceId Id         = ServiceId::Encounter;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                         serviceSize;
	uint32_t                         serviceVersion;

	/// Registers callbacks that decide how the game host handles Heralds, boss groups, and auras.
	/// Only one provider can be registered at a time, even for the same plugin.
	///
	/// Register while your plugin loads so D2RLoader can activate the callbacks when loading ends.
	/// A call from an already active plugin can register a provider, but its callbacks stay inactive.
	///
	/// The host calls decideHerald when it creates a Herald. The callback chooses whether to replace the Herald
	/// and can set the replacement's minions, loot source, health, and extra modifiers.
	/// The host calls decideBoss when it processes a natural monster spawn in a Terror Zone with an active Herald tier.
	/// The callback chooses clones and can apply Herald tier bonuses and extra modifiers to the group.
	/// Both callbacks can mark the monsters they affect as prime evils for the D2RLoader threat rule.
	/// The host also calls these callbacks on the game thread for the matching test spawns.
	/// The host calls decideAura when it assigns auras to a unique monster with Aura Enchanted.
	/// The callback can keep or change the aura choices from the game or the modifier policy.
	/// Use only the request to make the choice because the host can ask again for the same monster.
	/// @param context The plugin context.
	/// @param registration The callbacks and their user data. Set structSize to ProviderRegistrationSize.
	/// decideHerald and decideBoss are required. decideAura can be null and needs plugin ABI 5 or newer.
	/// @param handle Receives the provider handle. It must be writable.
	/// @retval Success D2RLoader registered the provider and wrote its handle.
	/// @retval Busy A provider is already registered.
	/// @retval InvalidArgument context, registration, handle, decideHerald, or decideBoss is null,
	/// or registration->structSize is smaller than ProviderRegistrationSize.
	/// @retval OwnerInactive D2RLoader could not obtain access to a plugin that is loading or active.
	/// @retval Unavailable D2RLoader could not store the registration, for example if allocation failed.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when writing the handle.
	/// @side server
	/// @thread any
	/// @when load
	/// @since 0.4.0
	Encounters::RegisterProviderFn   registerProvider;

	/// Removes the encounter provider that the plugin registered.
	///
	/// A callback can still run after this call returns if D2RLoader already selected it.
	/// @param context The plugin context.
	/// @param handle The handle from registerProvider.
	/// @retval Success D2RLoader removed the provider.
	/// @retval NotFound No registered provider has this handle.
	/// @retval OwnerMismatch The registered provider with this handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader could not access the provider registration.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Encounters::UnregisterProviderFn unregisterProvider;

	/// Spawns a test encounter near the player in a Terror Zone with an active Herald tier.
	///
	/// HeraldReplacement asks decideHerald for a replacement. An act of zero uses the act of the player's area.
	/// BossClones spawns a group without calling decideBoss. HeraldBossGroup asks decideBoss for a modifier policy.
	/// For both group actions, count is the number of clones to attempt after the first monster spawns.
	/// The count from the request takes precedence over the clone count from the provider.
	/// @param context The plugin context.
	/// @param client The host's client for the player. It must not be null.
	/// @param request The action and its settings. Set structSize to TestSpawnRequestSize. Group actions need a
	/// valid MonStats.txt row in monsterIndex and a count from 1 to 32 clones.
	/// @param result Receives the spawn counts and encounter details. Set structSize to TestSpawnResultSize.
	/// @retval Success At least one monster spawned. spawnedCount can be less than requestedCount.
	/// @retval NotInGame The client has no game, no player with a movement path, or no room context.
	/// @retval NotTerrorZone The player's area is not an active Terror Zone.
	/// @retval NoHeraldTier The game has no active Herald tier.
	/// @retval SpawnFailed No monster spawned, or an exception stopped setup of a boss group.
	/// @retval InvalidArgument A pointer argument is null, a structSize is too small, the action is unknown,
	/// the group settings are invalid, or HeraldBossGroup did not get a valid provider decision and modifier policy.
	/// @retval Busy The call did not come from the game thread with a current game.
	/// @retval OwnerInactive D2RLoader could not obtain access to a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when writing the result.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.4.0
	Encounters::RunTestSpawnFn       runTestSpawn;
};

inline constexpr uint32_t EncounterServiceSize         = static_cast<uint32_t>(sizeof(EncounterService));
inline constexpr uint32_t EncounterServiceRequiredSize = static_cast<uint32_t>(offsetof(EncounterService, runTestSpawn) + sizeof(Encounters::RunTestSpawnFn));

inline auto HasEncounterServiceField(const EncounterService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceSize >= fieldEndOffset;
}

static_assert(sizeof(Encounters::Result) == sizeof(uint32_t));
static_assert(sizeof(Encounters::HeraldRequest) == 32);
static_assert(sizeof(Encounters::ModifierPolicy) == 32);
static_assert(sizeof(Encounters::HeraldDecision) == 72);
static_assert(sizeof(Encounters::BossRequest) == 32);
static_assert(sizeof(Encounters::BossDecision) == 64);
static_assert(sizeof(Encounters::ProviderRegistration) == 48);
static_assert(offsetof(Encounters::ProviderRegistration, decideAura) == 32);
static_assert(sizeof(Encounters::Aura) == 8);
static_assert(sizeof(Encounters::AuraRequest) == 64);
static_assert(offsetof(Encounters::AuraRequest, nativeAuras) == 40);
static_assert(sizeof(Encounters::AuraDecision) == 24);
static_assert(std::is_standard_layout_v<Encounters::AuraRequest> && std::is_trivially_copyable_v<Encounters::AuraRequest>);
static_assert(std::is_standard_layout_v<Encounters::AuraDecision> && std::is_trivially_copyable_v<Encounters::AuraDecision>);
static_assert(sizeof(Encounters::TestSpawnRequest) == 32);
static_assert(sizeof(Encounters::TestSpawnResult) == 32);
static_assert(offsetof(Encounters::HeraldDecision, treasureClassMonsterIndex) == 28);
static_assert(offsetof(Encounters::HeraldDecision, bossHealthBoostPercent) == 32);
static_assert(offsetof(Encounters::TestSpawnResult, monsterDataFlags) == 24);
static_assert(offsetof(Encounters::TestSpawnResult, uniqueModifierMask) == 28);
static_assert(sizeof(EncounterService) == 32);
static_assert(std::is_standard_layout_v<Encounters::ProviderRegistration>);
static_assert(std::is_trivially_copyable_v<Encounters::ProviderRegistration>);

}
