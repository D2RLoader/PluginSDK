#include <D2RLPlugin/api.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

static constexpr D2RL::PluginInfo ClientCommandWrapperPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "client-command-wrapper-sample",
	.name        = "Client Command Wrapper Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Logs gold drops and refuses large stat changes on the host.",
	.flags       = D2RL::PluginFlags::Shared,
};

// A player may spend at most this many stat points with one command.
static constexpr uint32_t MaxPointsAtOnce = 5;

static const D2RL::NetworkService*               network;
static D2RL::Network::ClientCommandWrapperHandle goldWrapper = D2RL::Network::InvalidClientCommandWrapperHandle;
static D2RL::Network::ClientCommandWrapperHandle statWrapper = D2RL::Network::InvalidClientCommandWrapperHandle;

// Lets the layers below handle the command, and keeps their result unchanged.
static auto AllowCommand(const D2RL::Network::ClientCommandRequest* request) noexcept -> D2RL::Network::ClientCommandOutcome {
	(void)request->callNext(request);
	return D2RL::Network::ClientCommandOutcome::PassThrough;
}

// Wrapper 1: log and allow. The host game thread calls this before the host
// handles a gold drop. Keep it short. Do not wait for anything here.
static auto __cdecl OnDropGold(const D2RL::PluginContext* context, const D2RL::Network::ClientCommandRequest* request, void*) noexcept -> D2RL::Network::ClientCommandOutcome {
	// Run the layers below first, so the log line can show the result.
	const int64_t result = request->callNext(request);

	// A layout is valid only for a command of its exact size. Copy the bytes
	// instead of casting the pointer, because they are not aligned.
	if (request->size == D2RL::ClientCommands::DropGoldCommandSize) {
		D2RL::ClientCommands::DropGoldCommand command {};
		std::memcpy(&command, request->bytes, sizeof(command));

		char text[160] {};
		std::snprintf(text, sizeof(text), "Client %u drops %u of %u gold (host result %lld).", request->clientId, command.amount, command.claimedGold, static_cast<long long>(result));
		context->LogInfo(text);
	}
	return D2RL::Network::ClientCommandOutcome::PassThrough;
}

// Wrapper 2: a veto. The host handles a stat change command only when it asks for
// MaxPointsAtOnce points or fewer. A command that asks for more stops here. The
// layers below this wrapper, and the host handler, never see it.
static auto __cdecl OnStatChange(const D2RL::PluginContext* context, const D2RL::Network::ClientCommandRequest* request, void*) noexcept -> D2RL::Network::ClientCommandOutcome {
	if (request->size != D2RL::ClientCommands::StatChangeCommandSize) {
		return AllowCommand(request);
	}

	D2RL::ClientCommands::StatChangeCommand command {};
	std::memcpy(&command, request->bytes, sizeof(command));

	// countMinusOne 4 asks for 5 points. countMinusOne 5 asks for 6 points.
	const uint32_t points = static_cast<uint32_t>(command.countMinusOne) + 1;
	if (points > MaxPointsAtOnce) {
		char text[160] {};
		std::snprintf(text, sizeof(text), "Refused a stat change of %u points from client %u.", points, request->clientId);
		context->LogWarn(text);

		// Do not call callNext. The command stops here. The host result is 1.
		return D2RL::Network::ClientCommandOutcome::Rejected;
	}
	return AllowCommand(request);
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &ClientCommandWrapperPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr || context->QueryService(&network) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	// An older D2RLoader has a smaller table without the wrapper functions.
	if (!D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnwrapClientCommandFieldEnd)) {
		context->LogWarn("This D2RLoader cannot wrap client commands.");
		return false;
	}

	// One plugin may have one wrapper for each opcode.
	const D2RL::Network::ClientCommandWrapperRegistration goldRegistration {
		.structSize = D2RL::Network::ClientCommandWrapperRegistrationSize,
		.opcode     = D2RL::ClientCommands::DropGoldOpcode,
		.callback   = OnDropGold,
		.userData   = nullptr,
	};
	if (network->wrapClientCommand(context, &goldRegistration, &goldWrapper) != D2RL::Network::Result::Success) {
		return false;
	}

	const D2RL::Network::ClientCommandWrapperRegistration statRegistration {
		.structSize = D2RL::Network::ClientCommandWrapperRegistrationSize,
		.opcode     = D2RL::ClientCommands::StatChangeOpcode,
		.callback   = OnStatChange,
		.userData   = nullptr,
	};
	return network->wrapClientCommand(context, &statRegistration, &statWrapper) == D2RL::Network::Result::Success;
}

// D2RLoader removes the wrappers of a plugin when the plugin unloads. To remove
// one earlier, call network->unwrapClientCommand(context, handle).
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
