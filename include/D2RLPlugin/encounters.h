#pragma once

#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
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

/// Identifies one typed listener. EncounterService and WorldService share listener handles, but not provider handles.
/// @origin d2rloader
/// @since 0.6.0
using ListenerHandle = uint64_t;

inline constexpr ProviderHandle InvalidProviderHandle               = 0;
inline constexpr ListenerHandle InvalidListenerHandle               = 0;
inline constexpr uint32_t       MaxListenersPerPluginPerKind        = 8;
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
	/// No matching registration, unit or room exists.
	NotFound        = 3,
	/// A provider occupies the slot, the test spawn call is not on the game thread with a current game,
	/// or a pending operation reserves a resource that this Encounter or World call needs.
	Busy            = 4,
	/// D2RLoader could not obtain access to the plugin in a phase that permits the operation.
	OwnerInactive   = 5,
	/// The registration belongs to a different plugin or to an earlier load of the plugin.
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
	/// The plugin reached its limit for this kind of listener.
	/// @since 0.6.0
	LimitReached    = 13,
	/// The monster already has this modifier.
	/// @since 0.6.0
	AlreadyExists   = 14,
	/// The call came from neither the host game thread nor the UI thread.
	/// @since 0.6.0
	WrongThread     = 15,
	/// The action needs the host copy, but the call came from client scope.
	/// @since 0.6.0
	NotAuthoritative = 16,
	/// The unit handle belongs to a game session that ended.
	/// @since 0.6.0
	StaleHandle      = 17,
	/// The game started the action and did not complete it.
	/// @since 0.6.0
	ActionFailed     = 18,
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
	uint32_t      structSize;
	/// AuraRequestBound means the Bind Demon replacement rule applies. AuraRequestHerald marks a Herald.
	/// AuraRequestHasPolicy means the initial aura choices came from a ModifierPolicy.
	uint32_t      flags;
	/// The game's unit ID for this monster.
	uint32_t      unitId;
	/// The monster's class ID, which identifies its MonStats.txt row.
	uint32_t      classId;
	/// The monster's level stat, with a minimum of 1.
	int32_t       monsterLevel;
	/// The seed for the initial aura choice. The native rule uses the name seed.
	/// The policy roll uses the exclusive OR of unitId and the game's initial seed.
	uint32_t      seed;
	/// A borrowed pointer to the host's D2R::Game::Game. It is valid only during the callback.
	Native::Game* game;
	/// A borrowed pointer to the monster's D2R::Game::Unit. It is valid only during the callback.
	Native::Unit* unit;
	/// The initial choices from the retail rule or the modifier policy. Slot 0 is the primary aura.
	/// Slot 1 can hold a secondary aura for a Herald or when a modifier policy is present.
	Aura          nativeAuras[2];
	uint32_t      reserved[2];
	/// The SuperUniques.txt row, or Units::InvalidUnitId when the monster is not a super unique.
	/// Read this field only when structSize is at least AuraRequestSuperUniqueIdFieldEnd.
	/// @since 0.6.0
	uint32_t      superUniqueId;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t      reserved2;
};

/// Holds the current aura choices. Before the first callback, they match the choices in the request.
///
/// Change the choices and return Success to use them. An invalid choice restores the original auras.
/// A defined result other than Success keeps the previous choices. The pointer is valid only during the callback.
/// @origin d2rloader
/// @since 0.4.0
struct AuraDecision {
	/// The size in bytes. D2RLoader sets it to AuraDecisionSize. Keep it at least this large to change the choices.
	uint32_t structSize;
	uint32_t reserved;
	/// The primary and secondary choices, in that order. D2RLoader checks both entries together.
	/// A plugin can supply a secondary aura even for a monster that is not a Herald and has no modifier policy.
	Aura     auras[2];
};

/// Chooses whether to replace a Herald when the host processes a queued Herald spawn.
/// The host also calls it for HeraldReplacement tests.
///
/// Return a defined result other than Success to keep the accepted decision. If the final decision has no replacement,
/// a natural spawn uses the original choice and a forced replacement test fails.
/// @param context The context of the plugin that registered the callback.
/// @param request The spawn details. This pointer is valid only during the callback.
/// @param decision The accepted replacement settings to copy or change. This pointer is valid only during the callback.
/// @param userData The pointer from the registration. It may be null.
/// @retval Success D2RLoader checks the decision and attempts to spawn any valid replacement it selects.
/// @retval InvalidArgument D2RLoader skips replacement validation.
/// @retval Unsupported D2RLoader skips replacement validation.
/// @retval NotFound D2RLoader skips replacement validation.
/// @retval Busy D2RLoader skips replacement validation.
/// @retval OwnerInactive D2RLoader skips replacement validation.
/// @retval OwnerMismatch D2RLoader skips replacement validation.
/// @retval CallbackFault D2RLoader ignores the changes to the current decision.
/// @retval Unavailable D2RLoader skips replacement validation.
/// @retval NotInGame D2RLoader skips replacement validation.
/// @retval NotTerrorZone D2RLoader skips replacement validation.
/// @retval NoHeraldTier D2RLoader skips replacement validation.
/// @retval SpawnFailed D2RLoader skips replacement validation.
/// @retval LimitReached D2RLoader ignores changes to the decision.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.2.0
using DecideHeraldFn = Result(__cdecl*)(const PluginContext* context, const HeraldRequest* request, HeraldDecision* decision, void* userData) noexcept;
/// Chooses changes for a natural monster spawn in an active Terror Zone with a positive Herald tier.
/// The host also calls it for HeraldBossGroup tests.
///
/// A defined result other than Success keeps the accepted decision.
/// @param context The context of the plugin that registered the callback.
/// @param request The monster and area details. This pointer is valid only during the callback.
/// @param decision The accepted group settings to copy or change. This pointer is valid only during the callback.
/// @param userData The pointer from the registration. It may be null.
/// @retval Success D2RLoader checks the decision and uses it if valid.
/// @retval InvalidArgument D2RLoader ignores the decision.
/// @retval Unsupported D2RLoader ignores the decision.
/// @retval NotFound D2RLoader ignores the decision.
/// @retval Busy D2RLoader ignores the decision.
/// @retval OwnerInactive D2RLoader ignores the decision.
/// @retval OwnerMismatch D2RLoader ignores the decision.
/// @retval CallbackFault D2RLoader ignores the changes to the current decision.
/// @retval Unavailable D2RLoader ignores the decision.
/// @retval NotInGame D2RLoader ignores the decision.
/// @retval NotTerrorZone D2RLoader ignores the decision.
/// @retval NoHeraldTier D2RLoader ignores the decision.
/// @retval SpawnFailed D2RLoader ignores the decision.
/// @retval LimitReached D2RLoader ignores the decision.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.2.0
using DecideBossFn   = Result(__cdecl*)(const PluginContext* context, const BossRequest* request, BossDecision* decision, void* userData) noexcept;
/// Chooses auras when the host applies Aura Enchanted. Use only the request to choose auras for a repeatable result.
/// @param context The context of the plugin that registered the callback.
/// @param request The monster and its initial aura choices. This pointer is valid only during the callback.
/// @param decision The accepted choices that the plugin can change. This pointer is valid only during the callback.
/// @param userData The pointer from the registration. It may be null.
/// @retval Success D2RLoader uses both entries if the decision is valid. Otherwise it restores the original auras.
/// @retval InvalidArgument D2RLoader keeps the previous choices.
/// @retval Unsupported D2RLoader keeps the previous choices.
/// @retval NotFound D2RLoader keeps the previous choices.
/// @retval Busy D2RLoader keeps the previous choices.
/// @retval OwnerInactive D2RLoader keeps the previous choices.
/// @retval OwnerMismatch D2RLoader keeps the previous choices.
/// @retval CallbackFault D2RLoader keeps the previous choices.
/// @retval Unavailable D2RLoader keeps the previous choices.
/// @retval NotInGame D2RLoader keeps the previous choices.
/// @retval NotTerrorZone D2RLoader keeps the previous choices.
/// @retval NoHeraldTier D2RLoader keeps the previous choices.
/// @retval SpawnFailed D2RLoader keeps the previous choices.
/// @retval LimitReached D2RLoader keeps the previous choices.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using DecideAuraFn   = Result(__cdecl*)(const PluginContext* context, const AuraRequest* request, AuraDecision* decision, void* userData) noexcept;

/// Describes a listener that chooses Herald replacements. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct HeraldListenerRegistration {
	/// The size in bytes. Set it to HeraldListenerRegistrationSize.
	uint32_t       structSize;
	/// Listener flags. Set this field to zero.
	uint32_t       flags;
	/// Higher values run before lower values.
	int32_t        priority;
	uint32_t       reserved;
	/// The required callback that receives the current decision.
	DecideHeraldFn callback;
	/// A private pointer that D2RLoader passes to the callback. It may be null.
	void*          userData;
};

/// Describes a listener that chooses boss group changes. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct BossListenerRegistration {
	/// The size in bytes. Set it to BossListenerRegistrationSize.
	uint32_t     structSize;
	/// Listener flags. Set this field to zero.
	uint32_t     flags;
	/// Higher values run before lower values.
	int32_t      priority;
	uint32_t     reserved;
	/// The required callback that receives the current decision.
	DecideBossFn callback;
	/// A private pointer that D2RLoader passes to the callback. It may be null.
	void*        userData;
};

/// Describes a listener that chooses the auras of a monster. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterAuraListenerRegistration {
	/// The size in bytes. Set it to MonsterAuraListenerRegistrationSize.
	uint32_t     structSize;
	/// Listener flags. Set this field to zero.
	uint32_t     flags;
	/// Higher values run before lower values.
	int32_t      priority;
	uint32_t     reserved;
	/// The required callback that receives the current decision.
	DecideAuraFn callback;
	/// A private pointer that D2RLoader passes to the callback. It may be null.
	void*        userData;
};

/// Reports the first time the host queues a monster for a player. D2RLoader fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterSentEvent {
	/// The event size in bytes.
	uint32_t     structSize;
	uint32_t     reserved;
	/// The host monster in the current game.
	UnitHandle   monster;
	/// The receiving player. This handle belongs to this plugin and is valid during the callback.
	PlayerHandle player;
};

/// Receives a MonsterSent notice on the host game thread, including for the host's local client.
/// @param context The plugin context.
/// @param event The notice. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side server
/// @thread game
/// @since 0.6.0
/// @origin d2rloader
using MonsterSentCallback = void(__cdecl*)(const PluginContext* context, const MonsterSentEvent* event, void* userData) noexcept;

/// Describes a listener for the first send of a monster to a player. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterSentListenerRegistration {
	/// The size in bytes. Set it to MonsterSentListenerRegistrationSize.
	uint32_t            structSize;
	/// Listener flags. Set this field to zero.
	uint32_t            flags;
	/// Higher values run before lower values.
	int32_t             priority;
	uint32_t            reserved;
	/// The required callback.
	MonsterSentCallback callback;
	/// A private pointer that D2RLoader passes to the callback. It may be null.
	void*               userData;
};

/// Selects how a native monster target check treats one candidate.
/// @origin d2rloader
/// @since 0.6.0
enum class MonsterTargetAction : uint32_t {
	/// Keeps the native result for this candidate.
	Native = 0,
	/// Rejects this candidate so the native search can continue.
	Reject = 1,
};

/// Identifies the monster and the candidate in a native target check.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterTargetRequest {
	/// The request size in bytes.
	uint32_t   structSize;
	uint32_t   reserved;
	/// The monster that evaluates a target.
	UnitHandle monster;
	/// The candidate that the native check evaluates.
	UnitHandle candidate;
};

/// Edits the result of the candidate check.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterTargetDecision {
	/// The decision size in bytes. Leave it unchanged.
	uint32_t            structSize;
	/// Keep the native result or reject this candidate.
	MonsterTargetAction action;
};

/// Receives a candidate at a supported host monster target check. This can run many times per frame.
/// @param context The plugin context.
/// @param request The monster and candidate. The pointer is valid only during the call.
/// @param decision The current decision. Return Success to apply any edit to it.
/// @param userData The pointer supplied at registration.
/// @retval Success Use the decision, if valid.
/// @side server
/// @thread game
/// @since 0.6.0
/// @origin d2rloader
using MonsterTargetCallback = Result(__cdecl*)(const PluginContext* context, const MonsterTargetRequest* request, MonsterTargetDecision* decision, void* userData) noexcept;

/// Describes a listener for monster target checks. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterTargetListenerRegistration {
	/// The size in bytes. Set it to MonsterTargetListenerRegistrationSize.
	uint32_t              structSize;
	/// Listener flags. Set this field to zero.
	uint32_t              flags;
	/// Higher values run before lower values.
	int32_t               priority;
	uint32_t              reserved;
	/// The required callback.
	MonsterTargetCallback callback;
	/// A private pointer that D2RLoader passes to the callback. It may be null.
	void*                 userData;
};

/// Describes which host route creates a monster.
/// @origin d2rloader
/// @since 0.6.0
enum class MonsterSpawnSource : uint32_t {
	/// The game's level population process.
	LevelPopulation = 0,
	/// A named superunique from a map preset.
	SuperUnique = 1,
	/// A member created for another monster's pack.
	PackMinion = 2,
	/// A pet or monster created by a skill.
	Skill = 3,
	/// A monster created by an object.
	Object = 4,
	/// A monster created by an encounter.
	Encounter = 5,
	/// A plugin's explicit spawn or summon.
	Plugin = 6,
	/// A monster reconstructed from an inactive room record.
	Restored = 7,
};

/// Selects whether the host runs the native spawn.
/// @origin d2rloader
/// @since 0.6.0
enum class MonsterSpawnAction : uint32_t {
	/// Runs the stock spawn with its selected identity.
	Native = 0,
	/// Refuses a supported logical spawn.
	Skip = 1,
};

/// Bits in MonsterSpawnRequest::flags.
/// @since 0.6.0
inline constexpr uint32_t MonsterSpawnCanSkip = 1U << 0;
inline constexpr uint32_t MonsterSpawnCanChangeIdentity = 1U << 1;
inline constexpr uint32_t MonsterSpawnHasPosition = 1U << 2;

/// The host's input to a logical spawn. The game can still move the unit during placement.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterSpawnRequest {
	/// The request size in bytes.
	uint32_t structSize;
	/// The flags that describe which edits and coordinates this route supports.
	uint32_t flags;
	/// The route that requests the spawn.
	MonsterSpawnSource source;
	/// The loaded MonStats class ID.
	uint32_t classId;
	/// The loaded SuperUniques row ID, or Units::InvalidUnitId.
	uint32_t superUniqueId;
	/// The level ID of the requested room.
	int32_t levelId;
	/// The horizontal subtile when MonsterSpawnHasPosition is set. Otherwise zero.
	int32_t x;
	/// The vertical subtile when MonsterSpawnHasPosition is set. Otherwise zero.
	int32_t y;
	/// The requested owner, or InvalidUnitHandle if this route supplies no owner.
	UnitHandle owner;
};

/// The current spawn decision. Later listeners receive the last accepted decision.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterSpawnDecision {
	/// The decision size in bytes. Leave it unchanged.
	uint32_t structSize;
	/// Native or Skip, if this route permits Skip.
	MonsterSpawnAction action;
	/// The selected class, or the class of the selected superunique row.
	uint32_t classId;
	/// The selected superunique row, or Units::InvalidUnitId for a class-only spawn.
	uint32_t superUniqueId;
};

/// Selects the stock rank setup for an explicit monster spawn.
/// @origin d2rloader
/// @since 0.6.0
enum class SpawnRank : uint32_t {
	/// Uses the ordinary creation route without a rank promotion.
	Normal = 0,
	/// Applies the stock champion rank and standard champion modifier.
	Champion = 1,
	/// Applies the stock unique rank without rolling random modifiers.
	Unique = 2,
};

/// Describes a monster that the plugin asks the host to create.
/// @origin d2rloader
/// @since 0.6.0
struct SpawnMonsterRequest {
	/// The size in bytes. Set it to SpawnMonsterRequestSize.
	uint32_t structSize;
	/// The stock rank setup to use.
	SpawnRank rank;
	/// The loaded MonStats.txt class ID. Set it to Units::InvalidUnitId to select a superunique by row.
	uint32_t classId;
	/// The loaded SuperUniques.txt row, or Units::InvalidUnitId to select a monster by class.
	/// Only the stock Bishibosh and Coldcrow rows are supported. Use Unique rank and level zero.
	uint32_t superUniqueId;
	/// The ID of the game area. The point must be in an active room in this area.
	uint32_t levelId;
	/// The requested final monster level, or zero for stock level selection.
	uint32_t level;
	/// The point's horizontal subtile coordinate.
	int32_t x;
	/// The point's vertical subtile coordinate.
	int32_t y;
	/// The player or monster that owns this monster, or InvalidUnitHandle for stock ownership.
	UnitHandle owner;
	/// The number of entries to read from modifiers, from zero to nine.
	uint8_t modifierCount;
	/// MonUMod.txt IDs from SupportedModifierMask to apply in this order.
	uint8_t modifiers[9];
	/// Set to 1 for a normal corpse or zero for a living monster.
	uint8_t corpse;
	uint8_t reserved[5];
};

/// Requests a registered pet using the common stock summon setup.
/// @origin d2rloader
/// @since 0.6.0
struct SummonPetRequest {
	/// The size in bytes. Set it to SummonPetRequestSize.
	uint32_t structSize;
	/// Use SummonPetIgnoreLimits to allow this summon above the stock limit. Otherwise set to zero.
	uint32_t flags;
	/// The unit handle of the living host player who owns the pet.
	UnitHandle owner;
	/// The Skills.txt row that supplies the monster, mode, maximum count and passive effects.
	uint32_t skillId;
	/// The effective skill level to use for the common stock summon setup.
	uint32_t skillLevel;
	/// The PetType.txt row. It must match the skill's pet type.
	uint32_t petType;
	uint32_t reserved;
};

inline constexpr uint32_t SummonPetIgnoreLimits = 1U;

/// Receives the host's request before the supported native allocation.
/// @param context The plugin context.
/// @param request The stock request. The pointer is valid only during the call.
/// @param decision The current decision. The pointer is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @retval Success Use the decision if its edits are valid for this route.
/// @side server
/// @thread game
/// @since 0.6.0
/// @origin d2rloader
using MonsterSpawnCallback = Result(__cdecl*)(const PluginContext* context, const MonsterSpawnRequest* request, MonsterSpawnDecision* decision, void* userData) noexcept;

/// Describes a listener for spawn decisions. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterSpawnListenerRegistration {
	/// The size in bytes. Set it to MonsterSpawnListenerRegistrationSize.
	uint32_t structSize;
	/// Set this field to zero.
	uint32_t flags;
	/// Higher values run before lower values.
	int32_t priority;
	uint32_t reserved;
	/// The required callback.
	MonsterSpawnCallback callback;
	/// A private pointer that D2RLoader passes to the callback. It may be null.
	void* userData;
};

/// Describes a new host monster after its creation and setup.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterSpawnedEvent {
	/// The event size in bytes.
	uint32_t structSize;
	/// The route that made or reconstructed the monster.
	MonsterSpawnSource source;
	/// The new monster. The game may reuse an ID when it reconstructs a monster.
	UnitHandle monster;
	/// The owner supplied by the spawn route, or InvalidUnitHandle.
	UnitHandle owner;
	/// The monster's actual class.
	uint32_t classId;
	/// The actual superunique row, or Units::InvalidUnitId for no row.
	uint32_t superUniqueId;
	/// The level where the monster entered the game.
	int32_t levelId;
	/// The monster's horizontal subtile coordinate.
	int32_t x;
	/// The monster's vertical subtile coordinate.
	int32_t y;
	uint32_t reserved;
};

/// Receives a monster after the supported route finishes its native setup.
/// @param context The plugin context.
/// @param event The monster and its spawn route. The pointer is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side server
/// @thread game
/// @since 0.6.0
/// @origin d2rloader
using MonsterSpawnedCallback = void(__cdecl*)(const PluginContext* context, const MonsterSpawnedEvent* event, void* userData) noexcept;

/// Describes a listener for completed spawns. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterSpawnedListenerRegistration {
	/// The size in bytes. Set it to MonsterSpawnedListenerRegistrationSize.
	uint32_t structSize;
	/// Set this field to zero.
	uint32_t flags;
	/// Higher values run before lower values.
	int32_t priority;
	uint32_t reserved;
	/// The required callback.
	MonsterSpawnedCallback callback;
	/// A private pointer that D2RLoader passes to the callback. It may be null.
	void* userData;
};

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
inline constexpr uint32_t AuraRequestRequiredSize  = 64;
inline constexpr uint32_t AuraRequestSuperUniqueIdFieldEnd = static_cast<uint32_t>(offsetof(AuraRequest, superUniqueId) + sizeof(uint32_t));
inline constexpr uint32_t AuraDecisionSize         = static_cast<uint32_t>(sizeof(AuraDecision));
inline constexpr uint32_t TestSpawnRequestSize     = static_cast<uint32_t>(sizeof(TestSpawnRequest));
inline constexpr uint32_t TestSpawnResultSize      = static_cast<uint32_t>(sizeof(TestSpawnResult));
inline constexpr uint32_t HeraldListenerRegistrationSize = static_cast<uint32_t>(sizeof(HeraldListenerRegistration));
inline constexpr uint32_t BossListenerRegistrationSize = static_cast<uint32_t>(sizeof(BossListenerRegistration));
inline constexpr uint32_t MonsterAuraListenerRegistrationSize = static_cast<uint32_t>(sizeof(MonsterAuraListenerRegistration));
inline constexpr uint32_t MonsterSentEventSize = static_cast<uint32_t>(sizeof(MonsterSentEvent));
inline constexpr uint32_t MonsterSentListenerRegistrationSize = static_cast<uint32_t>(sizeof(MonsterSentListenerRegistration));
inline constexpr uint32_t MonsterTargetRequestSize = static_cast<uint32_t>(sizeof(MonsterTargetRequest));
inline constexpr uint32_t MonsterTargetDecisionSize = static_cast<uint32_t>(sizeof(MonsterTargetDecision));
inline constexpr uint32_t MonsterTargetListenerRegistrationSize = static_cast<uint32_t>(sizeof(MonsterTargetListenerRegistration));
inline constexpr uint32_t MonsterSpawnRequestSize = static_cast<uint32_t>(sizeof(MonsterSpawnRequest));
inline constexpr uint32_t MonsterSpawnDecisionSize = static_cast<uint32_t>(sizeof(MonsterSpawnDecision));
inline constexpr uint32_t SpawnMonsterRequestSize = static_cast<uint32_t>(sizeof(SpawnMonsterRequest));
inline constexpr uint32_t SummonPetRequestSize = static_cast<uint32_t>(sizeof(SummonPetRequest));
inline constexpr uint32_t MonsterSpawnListenerRegistrationSize = static_cast<uint32_t>(sizeof(MonsterSpawnListenerRegistration));
inline constexpr uint32_t MonsterSpawnedEventSize = static_cast<uint32_t>(sizeof(MonsterSpawnedEvent));
inline constexpr uint32_t MonsterSpawnedListenerRegistrationSize = static_cast<uint32_t>(sizeof(MonsterSpawnedListenerRegistration));

using RegisterProviderFn   = Result(__cdecl*)(const PluginContext* context, const ProviderRegistration* registration, ProviderHandle* handle) noexcept;
using UnregisterProviderFn = Result(__cdecl*)(const PluginContext* context, ProviderHandle handle) noexcept;
using RunTestSpawnFn       = Result(__cdecl*)(const PluginContext* context, D2R::Game::Client* client, const TestSpawnRequest* request, TestSpawnResult* result) noexcept;
using RegisterHeraldListenerFn = Result(__cdecl*)(const PluginContext* context, const HeraldListenerRegistration* registration, ListenerHandle* handle) noexcept;
using RegisterBossListenerFn = Result(__cdecl*)(const PluginContext* context, const BossListenerRegistration* registration, ListenerHandle* handle) noexcept;
using RegisterMonsterAuraListenerFn = Result(__cdecl*)(const PluginContext* context, const MonsterAuraListenerRegistration* registration, ListenerHandle* handle) noexcept;
using RegisterMonsterSentListenerFn = Result(__cdecl*)(const PluginContext* context, const MonsterSentListenerRegistration* registration, ListenerHandle* handle) noexcept;
using RegisterMonsterTargetListenerFn = Result(__cdecl*)(const PluginContext* context, const MonsterTargetListenerRegistration* registration, ListenerHandle* handle) noexcept;
using RegisterMonsterSpawnListenerFn = Result(__cdecl*)(const PluginContext* context, const MonsterSpawnListenerRegistration* registration, ListenerHandle* handle) noexcept;
using RegisterMonsterSpawnedListenerFn = Result(__cdecl*)(const PluginContext* context, const MonsterSpawnedListenerRegistration* registration, ListenerHandle* handle) noexcept;
using SpawnMonsterFn = Result(__cdecl*)(const PluginContext* context, const SpawnMonsterRequest* request, UnitHandle* monster) noexcept;
using SummonPetFn = Result(__cdecl*)(const PluginContext* context, const SummonPetRequest* request, UnitHandle* pet) noexcept;
using AddMonsterModifierFn = Result(__cdecl*)(const PluginContext* context, UnitHandle monster, uint32_t modifier) noexcept;
using UnregisterListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

using SetPrimeEvilFn = Result(__cdecl*)(const PluginContext* context, UnitHandle monster, bool marked) noexcept;

}

struct EncounterService {
	static constexpr ServiceId Id         = ServiceId::Encounter;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers callbacks that decide how the game host handles Heralds, boss groups, and auras.
	/// Only one provider can be registered at a time, even for the same plugin.
	///
	/// D2RLoader activates the callbacks when the plugin finishes loading, or immediately if the plugin is active.
	/// Each provider callback runs as a listener of its kind at priority zero.
	/// A defined result other than Success, including CallbackFault, discards only this callback's edits.
	/// A plugin fault, an unknown result or an invalid edit with Success restores the original game decision for the
	/// next listener. D2RLoader logs each fault and removes the provider after three faults across its callbacks.
	///
	/// The host calls decideHerald when it creates a Herald. The callback chooses whether to replace the Herald
	/// and can set the replacement's minions, loot source, health, and extra modifiers.
	/// The host calls decideBoss when it processes a natural monster spawn in a Terror Zone with an active Herald tier.
	/// The callback chooses clones and can apply Herald tier bonuses and extra modifiers to the group.
	/// Both callbacks can mark the monsters they affect as prime evils for the D2RLoader threat rule.
	/// The host also calls them for the matching test spawns.
	///
	/// The host calls decideAura when it assigns auras to a unique monster with Aura Enchanted. The callback can keep
	/// or change the aura choices from the game or the modifier policy. Use only the request to make the choice,
	/// because the host can ask again for the same monster.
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
	/// @when any
	/// @since 0.4.0
	Encounters::RegisterProviderFn registerProvider;

	/// Removes the encounter provider that the plugin registered.
	///
	/// This call waits for running callbacks on other threads. A callback can remove its own provider.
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
	/// @retval Busy The call did not come from the game thread with a current game, or the selected Herald or
	/// group needs the game's reserved random seed. A decision callback may already have run. D2RLoader did not
	/// start the spawn or write result.
	/// @retval OwnerInactive D2RLoader could not obtain access to a plugin that is loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when writing the result.
	/// @side server
	/// @thread game
	/// @when any
	/// @since 0.4.0
	Encounters::RunTestSpawnFn runTestSpawn;

	/// Registers a decision before the host creates a Herald, including a Herald requested by runTestSpawn.
	///
	/// The listeners run by descending priority, then by plugin load and registration order. Each sees the accepted
	/// decision so far. A defined result other than Success discards only this listener's edits. A plugin fault,
	/// an unknown result or an invalid edit with Success restores the original Herald decision for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and user data. Set structSize to HeraldListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener. It must be writable.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached The plugin already has MaxListenersPerPluginPerKind Herald listeners.
	/// @retval InvalidArgument An argument or callback is null, the structure is too small, or flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading the registration or writing the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::RegisterHeraldListenerFn registerHeraldListener;

	/// Registers a decision before the host adds boss bonuses or clones, including a boss group requested by runTestSpawn.
	///
	/// The listeners run by descending priority, then by plugin load and registration order. Each sees the accepted
	/// decision so far. A defined result other than Success discards only this listener's edits. A plugin fault,
	/// an unknown result or an invalid edit with Success restores the original boss decision for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and user data. Set structSize to BossListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener. It must be writable.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached The plugin already has MaxListenersPerPluginPerKind boss listeners.
	/// @retval InvalidArgument An argument or callback is null, the structure is too small, or flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading the registration or writing the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::RegisterBossListenerFn registerBossListener;

	/// Registers a decision before the host assigns auras to a monster with Aura Enchanted.
	///
	/// The listeners run by descending priority, then by plugin load and registration order. Each sees the accepted
	/// decision so far. A defined result other than Success discards only this listener's edits. A plugin fault,
	/// an unknown result or an invalid edit with Success restores the original auras for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and user data. Set structSize to MonsterAuraListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener. It must be writable.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached The plugin already has MaxListenersPerPluginPerKind monster aura listeners.
	/// @retval InvalidArgument An argument or callback is null, the structure is too small, or flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading the registration or writing the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::RegisterMonsterAuraListenerFn registerMonsterAuraListener;

	/// Removes a typed listener and waits for its running callbacks on other threads.
	/// A callback can remove its own listener.
	/// @param context The plugin context.
	/// @param handle An EncounterService or WorldService listener handle. A provider handle does not identify a listener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval InvalidArgument context is null or handle is InvalidListenerHandle.
	/// @retval NotFound The handle does not identify a registered listener.
	/// @retval OwnerMismatch The listener belongs to another plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader could not complete the removal or wait for callbacks.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::UnregisterListenerFn unregisterListener;

	/// Registers a notice for the first time the host queues a monster's 0xAC packet for a player.
	///
	/// To send a value with the monster, call PluginDataService::setData with Scope::Unit,
	/// the event's monster handle, and SendToClients. Each value can have at most 1 KiB.
	/// PluginData does not let the plugin select one recipient.
	///
	/// The notice runs after the native queue call and does not confirm that the client received the packet.
	/// It includes the local client and runs before the outer spawn sender queues existing unit PluginData.
	/// A monster that returns to range does not trigger another notice. A host removal other than range loss
	/// ends that copy's history. A new monster lifetime or player connection starts new history.
	/// D2RLoader records the first send even when no listener is registered.
	/// A plugin fault does not undo the send. D2RLoader removes this listener on its third fault.
	///
	/// For a private channel, the host learns a remote PeerHandle in HostMessageCallback after that peer
	/// sends its first message. The host has no connect notice or peer list for the channel. NetworkService::sendToClient
	/// needs the channel and the peer handle. The event's PlayerHandle is valid only during the callback.
	/// On the client, apply the private message after both the data and the matching UnitAppeared notice arrive.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and user data. Set structSize to MonsterSentListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener. It must be writable.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached The plugin already has MaxListenersPerPluginPerKind monster sent listeners.
	/// @retval InvalidArgument An argument or callback is null, the structure is too small, or flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading the registration or writing the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::RegisterMonsterSentListenerFn registerMonsterSentListener;

	/// Registers a decision listener for supported host monster target checks.
	///
	/// The listener runs after native hostility checks in the standard hostile scans and selected boss and skill AI scans.
	/// It also runs at the two boss score routines before the caller compares candidate scores. Reject removes the candidate
	/// from that check. It does not require the monster to select a replacement. The same candidate can be checked again.
	/// A stored target, a separate AI callback, or a scripted choice can bypass these checks. Keep callback work short.
	///
	/// A defined result other than Success discards only this listener's edits. A plugin fault, an unknown result or
	/// an invalid edit with Success restores the original target decision for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and user data. Set structSize to MonsterTargetListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener. It must be writable.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached The plugin already has MaxListenersPerPluginPerKind target listeners.
	/// @retval InvalidArgument An argument or callback is null, the structure is too small, or flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading the registration or writing the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::RegisterMonsterTargetListenerFn registerMonsterTargetListener;

	/// Registers a decision before a supported host monster spawn. The request flags tell which edits the route accepts.
	///
	/// Ordinary and random unique population select a class before the decision and find a tile afterward.
	/// The missile hit that chooses a monster from the room's level table also allows class changes and Skip.
	/// The named Valkyrie, Hydra and Bone Prison summons and supported pack members allow Skip only.
	/// For a map preset, Skip and identity changes require the stock Bishibosh or Coldcrow row, class and hcIdx,
	/// with no map AI or class-333 alternate. A row change selects the new row's class. If you also change the
	/// class, it must match that row. The next listener receives the accepted row and class together.
	/// Other map presets with a superunique ID can report a decision without allowing edits.
	/// Skip prevents the native allocation but does not undo earlier RNG or caller work.
	/// A defined result other than Success discards only this listener's edits. A plugin fault, an unknown result or
	/// an invalid edit with Success restores the original spawn decision for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and user data. Set structSize to MonsterSpawnListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener. It must be writable.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached The plugin already has MaxListenersPerPluginPerKind spawn listeners.
	/// @retval InvalidArgument An argument or callback is null, the structure is too small, or flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading the registration or writing the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::RegisterMonsterSpawnListenerFn registerMonsterSpawnListener;

	/// Registers a notice after a supported host spawn completes and before the game builds its first monster creation packet.
	///
	/// That packet carries the current life ratio, the applicable unique modifiers, and inline SEND_OTHER stats from
	/// a native state-zero stat list. The SDK cannot write that list. The packet does not replicate arbitrary root stats.
	/// A Restored notice follows reconstruction from an inactive room record. A plugin can reapply changes that the
	/// native record did not keep. The game can reuse the native ID. A retained unit that reattaches does not give this notice.
	/// A supported unique pack publishes the leader first, then its surviving members in creation order after they
	/// receive inherited modifiers. A member removed or replaced before its turn does not give a notice.
	/// D2RLoader removes a listener after its third caught fault.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and user data. Set structSize to MonsterSpawnedListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener. It must be writable.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval LimitReached The plugin already has MaxListenersPerPluginPerKind spawned listeners.
	/// @retval InvalidArgument An argument or callback is null, the structure is too small, or flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading the registration or writing the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Encounters::RegisterMonsterSpawnedListenerFn registerMonsterSpawnedListener;

	/// Adds one unique modifier without changing the monster's rank or its area's count of unique monsters.
	/// An ordinary monster gets the setup for a non-unique monster. The game does not apply its random selection rules.
	///
	/// If the host has never sent the monster to a client, its first copy has the modifier. Otherwise, a client that has
	/// the monster receives its full modifier list in an upcoming game update. Normally this is one of the next two room
	/// updates. The list waits if the game still has a promotion to send. For other unique monsters, the client sets up
	/// the name and light again with the same result.
	/// Once sent to a client, a champion or a monster with a special name from a modifier gives Unsupported.
	/// Add its modifiers in the spawned notice or in the spawn request.
	/// @param context The plugin context.
	/// @param monster The host monster's unit handle.
	/// @param modifier The positive MonUMod.txt row ID. Use an ID in SupportedModifierMask.
	/// @retval Success The monster has the new modifier.
	/// @retval InvalidArgument The handle is invalid, or the modifier ID does not exist.
	/// @retval AlreadyExists The monster already has the modifier.
	/// @retval LimitReached All nine modifier slots are in use.
	/// @retval Unsupported The ID is outside SupportedModifierMask, native setup is unavailable for this unit,
	/// or the host has already sent a champion or a monster with a special name from a modifier to a client.
	/// @retval NotFound The unit no longer exists in the host game.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game or D2RLoader could not store the pending update.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault when resolving the unit handle.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Encounters::AddMonsterModifierFn addMonsterModifier;

	/// Creates a monster in an active room at the requested subtile.
	///
	/// The level is the level the monster shows. Its strength is that of a stock monster of the same rank and level.
	/// Use zero for the stock level. The last loaded MonLvl.txt row sets the largest base level. A mod can add rows.
	/// The final limit includes the stock level bonuses. The item level of the equipment stops at 99 when saved.
	/// The host refuses an explicit level before creation in these cases:
	/// Classic Nightmare or Hell.
	/// A monster whose properties can change its level, or whose property group table has more than 4096 rows.
	/// A normal monster in a Terror Zone.
	/// A supported superunique uses its stock level and setup. Spawning it here leaves the map's spawn record unchanged.
	/// @param context The plugin context.
	/// @param request The position and monster settings. Set structSize to SpawnMonsterRequestSize.
	/// @param monster Receives the created monster's unit handle. It must be writable.
	/// @retval Success The host created the monster and wrote its handle.
	/// @retval InvalidArgument The request, class, level, modifier list, or owner type is invalid.
	/// @retval Unsupported The requested combination has no supported stock setup.
	/// @retval AlreadyExists A requested modifier is already present.
	/// @retval LimitReached The monster has no room for another requested modifier.
	/// @retval NotFound The owner or active room is missing, or a callback removed the new monster.
	/// @retval StaleHandle The owner handle belongs to a game session that ended.
	/// @retval SpawnFailed A listener skipped the spawn or the game could not place the monster.
	/// @retval Busy After the spawn decision and room check, the selected monster needs the game's reserved random
	/// seed. The host wrote InvalidUnitHandle to monster and did not attempt placement.
	/// @retval Unavailable There is no host game or the native tables are unavailable.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault while handling the request.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Encounters::SpawnMonsterFn spawnMonster;

	/// Summons and registers a pet near its owner with the skill's common stock setup and passive effects.
	///
	/// Use CombatService::castSkill for the full behavior of the skill.
	/// The pet gets a native owner record only if the skill's stock server function stores one.
	/// A pet summoned above the limit counts toward later stock limits and can be removed by them.
	/// @param context The plugin context.
	/// @param request The owner and skill settings. Set structSize to SummonPetRequestSize.
	/// @param pet Receives the created pet's unit handle. It must be writable.
	/// @retval Success The host created and registered the pet.
	/// @retval InvalidArgument The request, owner, skill, effective level, or pet type is invalid.
	/// @retval Unsupported The pet type has special stock registration or the skill has no common summon setup.
	/// @retval LimitReached The type or its shared pool cannot count another pet.
	/// @retval NotFound The owner or its active room is missing, or a callback removed the pet.
	/// @retval StaleHandle The owner handle belongs to a game session that ended.
	/// @retval SpawnFailed A listener skipped the summon, or the game could not create and register the pet.
	/// @retval Busy The summon passed the decision and capacity checks, the owner's tile has a room, and another
	/// operation reserved the game's random seed needed to create the pet. The host wrote InvalidUnitHandle to pet.
	/// @retval Unavailable There is no host game or the native tables are unavailable.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault while handling the request.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Encounters::SummonPetFn summonPet;

	/// Sets or clears this plugin's Prime Evil mark on one live monster.
	///
	/// The mark enables Prime Evil threat when a player or the player's missile damages the monster.
	/// It does not change the monster's native class, native tables or which monsters native skills can target.
	/// Clearing the mark leaves native Prime Evils, other plugins' marks and the threat-only marks from boss and
	/// Herald decisions intact. It does not erase existing threat. The mark ends when the monster is destroyed,
	/// the game ends or the plugin unloads.
	/// @param context The plugin context. It cannot be null.
	/// @param monster A UnitHandle for a live monster in the host game.
	/// @param marked True to set this plugin's mark or false to clear it.
	/// @retval Success This plugin's mark has the requested value, including when no change was needed.
	/// @retval InvalidArgument context is null or monster is not a valid unit handle.
	/// @retval Unsupported The unit is not a monster.
	/// @retval NotFound The host cannot find a live monster for this handle.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval Unavailable The host game, its monster regions or the mark registry is unavailable.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault while checking the monster.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Encounters::SetPrimeEvilFn setPrimeEvil;
};

inline constexpr uint32_t EncounterServiceSize         = static_cast<uint32_t>(sizeof(EncounterService));
inline constexpr uint32_t EncounterServiceRequiredSize = static_cast<uint32_t>(offsetof(EncounterService, runTestSpawn) + sizeof(Encounters::RunTestSpawnFn));
inline constexpr uint32_t EncounterServiceRegisterHeraldListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, registerHeraldListener) + sizeof(Encounters::RegisterHeraldListenerFn));
inline constexpr uint32_t EncounterServiceRegisterBossListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, registerBossListener) + sizeof(Encounters::RegisterBossListenerFn));
inline constexpr uint32_t EncounterServiceRegisterMonsterAuraListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, registerMonsterAuraListener) + sizeof(Encounters::RegisterMonsterAuraListenerFn));
inline constexpr uint32_t EncounterServiceUnregisterListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, unregisterListener) + sizeof(Encounters::UnregisterListenerFn));
inline constexpr uint32_t EncounterServiceRegisterMonsterSentListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, registerMonsterSentListener) + sizeof(Encounters::RegisterMonsterSentListenerFn));
inline constexpr uint32_t EncounterServiceRegisterMonsterTargetListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, registerMonsterTargetListener) + sizeof(Encounters::RegisterMonsterTargetListenerFn));
inline constexpr uint32_t EncounterServiceRegisterMonsterSpawnListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, registerMonsterSpawnListener) + sizeof(Encounters::RegisterMonsterSpawnListenerFn));
inline constexpr uint32_t EncounterServiceRegisterMonsterSpawnedListenerFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, registerMonsterSpawnedListener) + sizeof(Encounters::RegisterMonsterSpawnedListenerFn));
inline constexpr uint32_t EncounterServiceAddMonsterModifierFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, addMonsterModifier) + sizeof(Encounters::AddMonsterModifierFn));
inline constexpr uint32_t EncounterServiceSpawnMonsterFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, spawnMonster) + sizeof(Encounters::SpawnMonsterFn));
inline constexpr uint32_t EncounterServiceSummonPetFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, summonPet) + sizeof(Encounters::SummonPetFn));

inline constexpr uint32_t EncounterServiceSetPrimeEvilFieldEnd = static_cast<uint32_t>(offsetof(EncounterService, setPrimeEvil) + sizeof(Encounters::SetPrimeEvilFn));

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
static_assert(sizeof(Encounters::AuraRequest) == 72);
static_assert(offsetof(Encounters::AuraRequest, nativeAuras) == 40);
static_assert(offsetof(Encounters::AuraRequest, superUniqueId) == Encounters::AuraRequestRequiredSize);
static_assert(Encounters::AuraRequestSuperUniqueIdFieldEnd == 68);
static_assert(offsetof(Encounters::AuraRequest, reserved2) == 68);
static_assert(sizeof(Encounters::HeraldListenerRegistration) == 32);
static_assert(sizeof(Encounters::BossListenerRegistration) == 32);
static_assert(sizeof(Encounters::MonsterAuraListenerRegistration) == 32);
static_assert(offsetof(EncounterService, registerHeraldListener) == 32);
static_assert(offsetof(EncounterService, registerBossListener) == 40);
static_assert(offsetof(EncounterService, registerMonsterAuraListener) == 48);
static_assert(offsetof(EncounterService, unregisterListener) == 56);
static_assert(offsetof(EncounterService, registerMonsterSentListener) == 64);
static_assert(sizeof(Encounters::MonsterSentEvent) == 24);
static_assert(offsetof(Encounters::MonsterSentEvent, player) == 16);
static_assert(sizeof(Encounters::MonsterSentListenerRegistration) == 32);
static_assert(offsetof(EncounterService, registerMonsterTargetListener) == 72);
static_assert(sizeof(Encounters::MonsterTargetRequest) == 24);
static_assert(offsetof(Encounters::MonsterTargetRequest, candidate) == 16);
static_assert(sizeof(Encounters::MonsterTargetDecision) == 8);
static_assert(sizeof(Encounters::MonsterTargetListenerRegistration) == 32);
static_assert(offsetof(EncounterService, registerMonsterSpawnListener) == 80);
static_assert(offsetof(EncounterService, registerMonsterSpawnedListener) == 88);
static_assert(offsetof(EncounterService, addMonsterModifier) == 96);
static_assert(offsetof(EncounterService, spawnMonster) == 104);
static_assert(offsetof(EncounterService, summonPet) == 112);
static_assert(offsetof(EncounterService, setPrimeEvil) == 120);
static_assert(EncounterServiceSetPrimeEvilFieldEnd == 128);
static_assert(sizeof(Encounters::SummonPetRequest) == 32);
static_assert(offsetof(Encounters::SummonPetRequest, owner) == 8);
static_assert(sizeof(Encounters::SpawnMonsterRequest) == 56);
static_assert(offsetof(Encounters::SpawnMonsterRequest, owner) == 32);
static_assert(offsetof(Encounters::SpawnMonsterRequest, modifiers) == 41);
static_assert(sizeof(Encounters::MonsterSpawnRequest) == 40);
static_assert(sizeof(Encounters::MonsterSpawnDecision) == 16);
static_assert(sizeof(Encounters::MonsterSpawnListenerRegistration) == 32);
static_assert(sizeof(Encounters::MonsterSpawnedEvent) == 48);
static_assert(sizeof(Encounters::MonsterSpawnedListenerRegistration) == 32);
static_assert(sizeof(Encounters::AuraDecision) == 24);
static_assert(std::is_standard_layout_v<Encounters::AuraRequest> && std::is_trivially_copyable_v<Encounters::AuraRequest>);
static_assert(std::is_standard_layout_v<Encounters::AuraDecision> && std::is_trivially_copyable_v<Encounters::AuraDecision>);
static_assert(sizeof(Encounters::TestSpawnRequest) == 32);
static_assert(sizeof(Encounters::TestSpawnResult) == 32);
static_assert(offsetof(Encounters::HeraldDecision, treasureClassMonsterIndex) == 28);
static_assert(offsetof(Encounters::HeraldDecision, bossHealthBoostPercent) == 32);
static_assert(offsetof(Encounters::TestSpawnResult, monsterDataFlags) == 24);
static_assert(offsetof(Encounters::TestSpawnResult, uniqueModifierMask) == 28);
static_assert(sizeof(EncounterService) == 128);
static_assert(std::is_standard_layout_v<Encounters::ProviderRegistration>);
static_assert(std::is_trivially_copyable_v<Encounters::ProviderRegistration>);

}
