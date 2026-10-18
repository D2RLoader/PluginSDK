#include <D2RLPlugin/api.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

static constexpr D2RL::PluginInfo ClientCommandsPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "client-commands-sample",
	.name        = "Client Commands Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Logs gold drops and refused client commands on the host.",
	.flags       = D2RL::PluginFlags::Shared,
};

static const D2RL::NetworkService*                network;
static D2RL::Network::ClientCommandObserverHandle observer = D2RL::Network::InvalidClientCommandObserverHandle;

// The host game thread calls this after the host has handled one client command.
// Keep it short. Do not wait for anything here.
static void __cdecl OnClientCommand(const D2RL::PluginContext* context, const D2RL::Network::ClientCommandEvent* event, void*) noexcept {
	if (context == nullptr || !D2RL::Network::HasClientCommandEventField(event, D2RL::Network::ClientCommandEventRequiredSize)) {
		return;
	}

	using D2RL::Network::ClientCommandFlags;
	char text[160] {};

	// D2RLoader refused this command. A plugin can use this to find abuse.
	if (D2RL::Network::HasClientCommandFlag(event->flags, ClientCommandFlags::Dropped)) {
		std::snprintf(text, sizeof(text), "Dropped client command 0x%02X from client %u (%u bytes).", event->opcode, event->clientId, event->size);
		context->LogWarn(text);
		return;
	}

	// A layout is valid only for a command of its exact size. Copy the bytes
	// instead of casting the pointer, because they are not aligned.
	if (event->opcode == D2RL::ClientCommands::DropGoldOpcode && event->size == D2RL::ClientCommands::DropGoldCommandSize) {
		D2RL::ClientCommands::DropGoldCommand command {};
		std::memcpy(&command, event->bytes, sizeof(command));
		std::snprintf(text, sizeof(text), "Client %u dropped %u of %u gold (host result %lld).", event->clientId, command.amount, command.claimedGold, static_cast<long long>(event->result));
		context->LogInfo(text);
	}
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &ClientCommandsPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr || context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the observer functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnobserveClientCommandsFieldEnd)) {
		context->LogWarn("This D2RLoader cannot observe client commands.");
		return false;
	}

	using namespace D2RL::ClientCommands;
	const D2RL::Network::ClientCommandObserverRegistration registration {
		.structSize = D2RL::Network::ClientCommandObserverRegistrationSize,
		.opcodes    = MakeOpcodeMask(StatChangeOpcode, DropGoldOpcode, DebugDataRequestOpcode),
		.callback   = OnClientCommand,
	};
	return network->observeClientCommands(context, &registration, &observer) == D2RL::Network::Result::Success;
}

// D2RLoader removes the observers of a plugin when the plugin unloads.
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
