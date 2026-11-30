#include <D2RLPlugin/api.h>

static constexpr D2RL::PluginInfo CombatPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "combat-sample",
	.name        = "Combat Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Limits Crushing Blow on players and makes Open Wounds stack.",
	.flags       = D2RL::PluginFlags::Client | D2RL::PluginFlags::Server,
};

static constexpr uint32_t OpenWoundsState = 62;

// Crushing Blow on a player removes at most 50 life. Life uses 8.8 fixed point.
static void __cdecl LimitCrushingBlow(const D2RL::PluginContext*, D2RL::Combat::CrushingBlowEvent* event, void*) noexcept {
	if (event->target.type != D2RL::Lifecycle::UnitType::Player) return;

	constexpr int32_t Limit = 50 * 256;
	if (event->damage > Limit) event->damage = Limit;
}

// A new Open Wounds hit adds its drain to the existing drain, up to three hits.
static void __cdecl StackOpenWounds(const D2RL::PluginContext*, D2RL::Combat::TimedStateEvent* event, void*) noexcept {
	if (event->hasExisting == 0) return;

	const int32_t limit = event->value * 3;
	const int32_t total = event->existingValue + event->value;
	event->value        = total > limit ? limit : total;
	event->action       = D2RL::Combat::StateAction::UpdateExisting;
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
	return combat->registerTimedStateListener(context, &wounds, &handle) == D2RL::Combat::Result::Success;
}

// D2RLoader removes both listeners when the plugin unloads.
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
