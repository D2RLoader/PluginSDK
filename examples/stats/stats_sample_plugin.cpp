#include <D2RLPlugin/api.h>
#include <cstdint>

static constexpr D2RL::PluginInfo StatsPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "stats-sample",
	.name        = "Stats Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Locks the maximum life of each player at 1.",
	.flags       = D2RL::PluginFlags::Client | D2RL::PluginFlags::Server,
};

// Stat 7 is the maximum life. Life uses 8.8 fixed point, so 1 life is 256.
static constexpr uint32_t MaxLifeStat = 7;
static constexpr int32_t  OneLife     = 256;

// Items, skills, and vitality cannot raise the maximum life. The game limits
// the current life to the new maximum.
static void __cdecl LockMaxLife(const D2RL::PluginContext*, D2RL::Stats::StatRuleEvent* event, void*) noexcept {
	event->value = OneLife;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &StatsPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr) return false;

	const D2RL::StatService* stats = nullptr;
	if (context->QueryService(&stats) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasStatServiceField(stats, D2RL::StatServiceRequiredSize)) return false;

	const D2RL::Stats::StatRule rule {
		.structSize = D2RL::Stats::StatRuleSize,
		.statId     = MaxLifeStat,
		.unitMask   = D2RL::Stats::RulePlayers,
		.callback   = LockMaxLife,
	};
	D2RL::Stats::RuleHandle handle = D2RL::Stats::InvalidHandle;
	return stats->registerStatRule(context, &rule, &handle) == D2RL::Stats::Result::Success;
}

// D2RLoader removes the rule when the plugin unloads.
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
