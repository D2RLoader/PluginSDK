#pragma once

#include <D2RLPlugin/context.h>
#include <cstring>
#include <report_check.h>

// Keep this file with the frozen probe sources of the releases that include it.
static constexpr char ProbeImageSignature[] = "MZ";

static constexpr D2RL::PluginInfo ProbeInfo {
	.infoSize = D2RL::PluginInfoSize,
#ifdef D2RL_PLUGIN_API_VERSION
	.apiVersion = D2RL_PLUGIN_API_VERSION,
#else
	.abiVersion = D2RL_PLUGIN_ABI_VERSION,
#endif
	.id      = ProbeId,
	.name    = ProbeId,
	.version = "1.0.0",
	.author  = "D2RLoader",
#ifdef D2RL_PROBE_NO_SERVICES
	.flags = D2RL::PluginFlags::None,
#else
	.flags = D2RL::PluginFlags::Shared,
#endif
};

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &ProbeInfo;
}

static auto CheckConfig(const D2RL::PluginContext* context) noexcept -> bool {
	constexpr char Default[] = "probe = false\n";
	constexpr char Updated[] = "probe = true\n";
	if (!context->EnsureConfig(Default)) return false;
	if (!context->WriteConfig(Updated)) return false;
	char     buffer[64] {};
	uint32_t required = 0;
	if (!context->ReadConfig(buffer, sizeof(buffer), &required)) return false;
	return required == sizeof(Updated) && std::memcmp(buffer, Updated, sizeof(Updated)) == 0;
}

static auto IgnoreConsoleCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext*, void*) noexcept -> D2RL::ConsoleCommandResult {
	return D2RL::ConsoleCommandResult::Handled;
}

static auto CheckContext(const D2RL::PluginContext* context) noexcept -> bool {
	if (D2RL::GetApi(context) == nullptr) {
		ReportCheck("PluginContext", false, "Context or API table is missing or too small");
		return false;
	}

#ifdef D2RL_PLUGIN_API_VERSION
	const bool admittedAbi = context->apiVersion == D2RL_PLUGIN_API_VERSION;
#else
	const bool admittedAbi = context->abiVersion == D2RL_PLUGIN_ABI_VERSION;
#endif
	const bool identity = context->pluginId != nullptr && std::strcmp(context->pluginId, ProbeId) == 0;
	ReportCheck("PluginContext", admittedAbi && identity, "Context does not identify the admitted probe and its ABI");
	const bool config = CheckConfig(context);
	ReportCheck("PluginConfig", config, "Could not create, write, and read the probe config");
	const bool image = context->CheckExpectedBytes(0, ProbeImageSignature, sizeof(ProbeImageSignature) - 1);
	ReportCheck("PluginImage", image, "Could not read the game image signature");
	char command[sizeof(ProbeId)] {};
	for (size_t i = 0; i < sizeof(ProbeId); ++i) command[i] = ProbeId[i] == '.' ? '_' : ProbeId[i];
	const bool console = context->RegisterConsoleCommand(command, IgnoreConsoleCommand);
	ReportCheck("PluginConsole", console, "Could not register the probe console command");
	context->LogInfo("SDK server probe loaded.");
	context->WriteConsoleMessage("SDK server probe loaded.");
	return true;
}
