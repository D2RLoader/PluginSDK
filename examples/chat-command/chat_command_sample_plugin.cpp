#include <D2RLPlugin/api.h>

static constexpr D2RL::PluginInfo ChatCommandPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "chat-command-sample",
	.name        = "Chat Command Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Replies to /mymod in local chat.",
	.flags       = D2RL::PluginFlags::Client,
};

static const D2RL::ChatCommandService* chat;

static void __cdecl MyMod(const D2RL::PluginContext* context, const char* arguments, void*) noexcept {
	if (*arguments == '\0') {
		chat->reply(context, "Type /mymod status to send text to this sample.");
		return;
	}

	const auto result = chat->reply(context, arguments);
	if (result == D2RL::ChatCommands::Result::InvalidArgument) {
		chat->reply(context, "The sample could not display that text.");
	}
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &ChatCommandPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr) return false;
	if (context->QueryService(&chat) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasChatCommandServiceField(chat, D2RL::ChatCommandServiceRequiredSize)) return false;

	return chat->registerCommand(context, "mymod", MyMod, nullptr) == D2RL::ChatCommands::Result::Success;
}

D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
