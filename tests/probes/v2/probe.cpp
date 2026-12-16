static constexpr char ProbeId[] = "d2rl.probe.v2";
#define D2RL_PROBE_NO_SERVICES
#include "../probe_context.h"

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	CheckContext(context);
	ReportEnd();
	return true;
}
