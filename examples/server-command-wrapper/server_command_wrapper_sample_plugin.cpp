#include <D2RLPlugin/api.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

static constexpr D2RL::PluginInfo ServerCommandWrapperPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "server-command-wrapper-sample",
	.name        = "Server Command Wrapper Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Logs path corrections and mutes one sound on a game client.",
	.flags       = D2RL::PluginFlags::Shared,
};

// The sound that this plugin mutes. A sound is a safe command to stop: it changes no
// state of the game. Do not copy this for a command that changes items, units, or levels.
static constexpr uint16_t MutedSoundId = 27;

static const D2RL::NetworkService*               network;
static D2RL::Network::ServerCommandWrapperHandle pathWrapper  = D2RL::Network::InvalidServerCommandWrapperHandle;
static D2RL::Network::ServerCommandWrapperHandle soundWrapper = D2RL::Network::InvalidServerCommandWrapperHandle;

// Lets the layers below handle the command.
static auto AllowCommand(const D2RL::Network::ServerCommandRequest* request) noexcept -> D2RL::Network::ServerCommandOutcome {
	(void)request->callNext(request);
	return D2RL::Network::ServerCommandOutcome::PassThrough;
}

// Wrapper 1: log and allow. The game thread of the client calls this before the client
// handles a path correction from the host. Keep it short. Do not wait for anything here.
static auto __cdecl OnCorrectPath(const D2RL::PluginContext* context, const D2RL::Network::ServerCommandRequest* request, void*) noexcept -> D2RL::Network::ServerCommandOutcome {
	// A layout is valid only for a command of its exact size. Copy the bytes instead of
	// casting the pointer, because they are not aligned.
	if (request->size == D2RL::ServerCommands::CorrectPathCommandSize) {
		D2RL::ServerCommands::CorrectPathCommand command {};
		std::memcpy(&command, request->bytes, sizeof(command));

		// D2RLoader checks the count after the wrappers. Check it here before you read
		// the points. This plugin reads no point.
		char text[160] {};
		if (command.pointCount > D2RL::ServerCommands::MaxCorrectPathPoints) {
			std::snprintf(text, sizeof(text), "The host sent a path correction with %u points. D2RLoader drops it.", command.pointCount);
			context->LogWarn(text);
		} else {
			std::snprintf(text, sizeof(text), "The host corrected the path: %u points, starting at tile %u,%u.", command.pointCount, command.start.x, command.start.y);
			context->LogInfo(text);
		}
	}
	return AllowCommand(request);
}

// Wrapper 2: a veto. The client plays the sound of a command unless it is the muted
// sound. A sound that this plugin mutes stops here. The layers below this wrapper, and
// the handler of the client, never see it. Read the warning in network.h before you stop
// any other command: the client and the host no longer agree after a stopped command.
static auto __cdecl OnPlaySound(const D2RL::PluginContext* /*context*/, const D2RL::Network::ServerCommandRequest* request, void*) noexcept -> D2RL::Network::ServerCommandOutcome {
	if (request->size != D2RL::ServerCommands::PlaySoundCommandSize) {
		return AllowCommand(request);
	}

	D2RL::ServerCommands::PlaySoundCommand command {};
	std::memcpy(&command, request->bytes, sizeof(command));
	if (command.soundId == MutedSoundId) {
		// Do not call callNext. The command stops here.
		return D2RL::Network::ServerCommandOutcome::Rejected;
	}
	return AllowCommand(request);
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &ServerCommandWrapperPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr || context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the wrapper functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnwrapServerCommandFieldEnd)) {
		context->LogWarn("This D2RLoader cannot wrap server commands.");
		return false;
	}

	// One plugin may have one wrapper for each opcode.
	const D2RL::Network::ServerCommandWrapperRegistration pathRegistration {
		.structSize = D2RL::Network::ServerCommandWrapperRegistrationSize,
		.opcode     = D2RL::ServerCommands::CorrectPathOpcode,
		.callback   = OnCorrectPath,
		.userData   = nullptr,
	};
	if (network->wrapServerCommand(context, &pathRegistration, &pathWrapper) != D2RL::Network::Result::Success) {
		return false;
	}

	const D2RL::Network::ServerCommandWrapperRegistration soundRegistration {
		.structSize = D2RL::Network::ServerCommandWrapperRegistrationSize,
		.opcode     = D2RL::ServerCommands::PlaySoundOpcode,
		.callback   = OnPlaySound,
		.userData   = nullptr,
	};
	return network->wrapServerCommand(context, &soundRegistration, &soundWrapper) == D2RL::Network::Result::Success;
}

// D2RLoader removes the wrappers of a plugin when the plugin unloads. To remove one
// earlier, call network->unwrapServerCommand(context, handle).
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
