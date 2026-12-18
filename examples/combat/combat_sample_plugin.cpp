#include <D2RLPlugin/api.h>
#include <cstdint>
#include <unordered_map>

static constexpr D2RL::PluginInfo CombatPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "combat-sample",
	.name        = "Combat Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Limits Crushing Blow on players, makes Open Wounds stack, and gives item skill procs a cooldown.",
	.flags       = D2RL::PluginFlags::Client | D2RL::PluginFlags::Server,
};

static constexpr uint32_t OpenWoundsState = 62;
static constexpr uint32_t ProcCooldown    = 25;

// The frame of the last proc cast, for each caster and skill. A real plugin
// also clears this map when a game ends.
static std::unordered_map<uint64_t, uint32_t> lastCasts;

// Register a timed state listener with ListenerSelectCurse. Call this after checking
// the target's StatListInfo rows. Older hosts return Unsupported for this flag.
// Supply the limit from the caster's stats and the listId to retire at that limit.
// Leave this sample policy unregistered: the mod chooses the stat and the curse rows.
[[maybe_unused]] static void LimitCurses(D2RL::Combat::TimedStateEvent* event, uint32_t limit, uint64_t recast, uint64_t retire) noexcept {
	using namespace D2RL::Combat;
	if (!HasTimedStateEventField(event, TimedStateEventReplaceCurseListFieldEnd)) return;
	if (event->isCurse == 0 || event->action != StateAction::Native) return;
	if (event->hasExisting != 0) return;
	if (recast != 0) {
		event->action           = StateAction::ReplaceExisting;
		event->replaceCurseList = recast;
	} else if (event->sameKindCount < limit) {
		event->action = StateAction::AddSeparate;
	} else if (limit != 0 && retire != 0) {
		event->action           = StateAction::ReplaceExisting;
		event->replaceCurseList = retire;
	} else {
		event->action = StateAction::Reject;
	}
}

// Optional DamageBuildListener for a mod that wants one poison tick now and at most one second of burn.
// Setting poisonFrames to zero alone does not remove stacked poison.
[[maybe_unused]] static void __cdecl ShortenAilments(const D2RL::PluginContext*, D2RL::Combat::DamageBuildEvent* event, void*) noexcept {
	if (!event || event->structSize < D2RL::Combat::DamageBuildEventAilmentsFieldEnd) return;
	constexpr auto poison = static_cast<uint32_t>(D2RL::Combat::DamageType::Poison);
	if (event->damage[poison] > 0) event->instantPoison = 1;
	if (event->burnFrames > 25) event->burnFrames = 25;
}

// Crushing Blow on a player removes at most 50 life. Life uses 8.8 fixed point.
static void __cdecl LimitCrushingBlow(const D2RL::PluginContext*, D2RL::Combat::CrushingBlowEvent* event, void*) noexcept {
	if (event->target.type != D2RL::Lifecycle::UnitType::Player) return;

	constexpr int32_t Limit = 50 * 256;
	if (event->damage > Limit) event->damage = Limit;
}

// Open Wounds from a player, or from a player's summon or its missiles, stacks
// up to three hits. The state keeps the hit count in its level. An older
// D2RLoader without the level fields keeps the retail rule.
static void __cdecl StackOpenWounds(const D2RL::PluginContext*, D2RL::Combat::TimedStateEvent* event, void*) noexcept {
	if (!D2RL::Combat::HasTimedStateEventField(event, D2RL::Combat::TimedStateEventRootOwnerFieldEnd)) return;
	if (event->sourceRootOwner.type != D2RL::Lifecycle::UnitType::Player) return;

	constexpr int32_t MaxHits = 3;
	if (event->hasExisting == 0) {
		event->level = 1;
		return;
	}

	const int32_t hits = event->existingLevel;
	if (hits >= MaxHits) {
		event->value = event->existingValue;
		event->level = hits;
	} else {
		event->value = event->existingValue + event->value;
		event->level = hits + 1;
	}
	event->action = D2RL::Combat::StateAction::UpdateExisting;
}

static void RecordCast(uint64_t key, uint32_t frame) noexcept {
	try {
		lastCasts[key] = frame;
	} catch (...) {
		return;
	}
}

// An item skill proc casts at most once per second for each caster and skill.
// The cooldown starts only when the cast happened.
static void __cdecl LimitProcs(const D2RL::PluginContext*, D2RL::Combat::ProcCastEvent* event, void*) noexcept {
	const uint64_t key = (static_cast<uint64_t>(event->caster.id) << 32U) | event->skillId;
	if (event->result == D2RL::Combat::ProcResult::Cast) {
		RecordCast(key, event->gameFrame);
		return;
	}

	if (event->result != D2RL::Combat::ProcResult::Pending) return;

	const auto found = lastCasts.find(key);
	if (found == lastCasts.end()) return;

	if (event->gameFrame - found->second < ProcCooldown) event->action = D2RL::Combat::ProcAction::Cancel;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &CombatPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr) return false;

	const D2RL::CombatService* combat = nullptr;
	if (context->QueryService(&combat) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasCombatServiceField(combat, D2RL::CombatServiceRequiredSize)) return false;

	const D2RL::Combat::CrushingBlowListener crushing {
		.structSize = D2RL::Combat::CrushingBlowListenerSize,
		.callback   = LimitCrushingBlow,
	};
	D2RL::Combat::ListenerHandle handle = D2RL::Combat::InvalidHandle;
	if (combat->registerCrushingBlowListener(context, &crushing, &handle) != D2RL::Combat::Result::Success) return false;

	const D2RL::Combat::TimedStateListener wounds {
		.structSize = D2RL::Combat::TimedStateListenerSize,
		.stateId    = OpenWoundsState,
		.callback   = StackOpenWounds,
	};
	if (combat->registerTimedStateListener(context, &wounds, &handle) != D2RL::Combat::Result::Success) return false;

	const D2RL::Combat::ProcCastListener procs {
		.structSize = D2RL::Combat::ProcCastListenerSize,
		.callback   = LimitProcs,
	};
	return combat->registerProcCastListener(context, &procs, &handle) == D2RL::Combat::Result::Success;
}

// D2RLoader removes the listeners when the plugin unloads.
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
