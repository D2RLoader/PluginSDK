#include <D2RLPlugin/api.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

static constexpr D2RL::PluginInfo ServerCommandsPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "server-commands-sample",
	.name        = "Server Commands Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Logs path corrections and counts sounds in the server commands that a client receives.",
	.flags       = D2RL::PluginFlags::Shared,
};

static const D2RL::NetworkService*                network;
static D2RL::Network::ServerCommandObserverHandle observer   = D2RL::Network::InvalidServerCommandObserverHandle;
static uint32_t                                   soundCount = 0;

// The game thread of the client calls this after the client has handled one server
// command. Keep it short. Do not wait for anything here.
static void __cdecl OnServerCommand(const D2RL::PluginContext* context, const D2RL::Network::ServerCommandEvent* event, void*) noexcept {
	if (context == nullptr || !D2RL::Network::HasServerCommandEventField(event, D2RL::Network::ServerCommandEventRequiredSize)) {
		return;
	}

	using D2RL::Network::ServerCommandFlags;
	char text[160] {};

	if (event->opcode == D2RL::ServerCommands::CorrectPathOpcode) {
		// D2RLoader refused a path with more than 50 points. A plugin can use this to find a bad host.
		if (D2RL::Network::HasServerCommandFlag(event->flags, ServerCommandFlags::Dropped)) {
			context->LogWarn("D2RLoader dropped a path correction. The host sent more than 50 points.");
			return;
		}

		// A layout is valid only for a command of its exact size. Copy the bytes
		// instead of casting the pointer, because they are not aligned.
		if (event->size != D2RL::ServerCommands::CorrectPathCommandSize) {
			return;
		}

		D2RL::ServerCommands::CorrectPathCommand command {};
		std::memcpy(&command, event->bytes, sizeof(command));
		std::snprintf(text, sizeof(text), "The host corrected the path: %u points, starting at tile %u,%u.", command.pointCount, command.start.x, command.start.y);
		context->LogInfo(text);
		return;
	}

	if (event->opcode == D2RL::ServerCommands::PlaySoundOpcode && event->size == D2RL::ServerCommands::PlaySoundCommandSize) {
		// Sounds are frequent, so the sample writes one line for every 100 of them.
		++soundCount;
		if (soundCount % 100 == 0) {
			std::snprintf(text, sizeof(text), "The client received %u sound commands.", soundCount);
			context->LogInfo(text);
		}
	}
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &ServerCommandsPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr || context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the server command observer functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnobserveServerCommandsFieldEnd)) {
		context->LogWarn("This D2RLoader cannot observe server commands.");
		return false;
	}

	using namespace D2RL::ServerCommands;
	const D2RL::Network::ServerCommandObserverRegistration registration {
		.structSize = D2RL::Network::ServerCommandObserverRegistrationSize,
		.opcodes    = MakeOpcodeMask(CorrectPathOpcode, PlaySoundOpcode),
		.callback   = OnServerCommand,
	};
	return network->observeServerCommands(context, &registration, &observer) == D2RL::Network::Result::Success;
}

// D2RLoader removes the observers of a plugin when the plugin unloads.
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
