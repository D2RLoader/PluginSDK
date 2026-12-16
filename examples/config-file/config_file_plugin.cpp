#include <D2RLPlugin/api.h>
#include <cstdio>
#include <string>

namespace Config = D2RL::Config;

static constexpr char EnabledKey[] = "config-file-sample.enabled";
static constexpr char MessageKey[] = "config-file-sample.message";

static constexpr D2RL::PluginInfo ConfigFilePluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "config-file-sample",
	.name        = "Config File Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Shows two typed TOML settings on load, on change and on request.",
	.flags       = D2RL::PluginFlags::Shared,
};

static auto ReadMessage(const D2RL::PluginContext* context, Config::ReadValueFn read, std::string& text) -> Config::Result {
	// A null buffer asks for the byte count, including the final null.
	Config::Value message { .structSize = Config::ValueSize };
	const auto    probe = read(context, MessageKey, Config::ValueType::Text, &message);
	if (probe != Config::Result::BufferTooSmall && probe != Config::Result::Success) return probe;
	if (message.textSize == 0) return Config::Result::Unavailable;

	text.resize(message.textSize);
	message.text = text.data();
	return read(context, MessageKey, Config::ValueType::Text, &message);
}

static auto ReportError(const D2RL::PluginContext* context, bool console, const char* key, Config::Result result) noexcept -> bool {
	char line[160] {};
	if (result == Config::Result::TypeMismatch)
		std::snprintf(line, sizeof(line), "%s: TypeMismatch. Use a boolean for enabled and a quoted string for message.", key);
	else
		std::snprintf(line, sizeof(line), "Could not read %s (Config result %u).", key, static_cast<unsigned>(result));
	context->LogWarn(line);
	if (console) context->WriteConsoleError(line);
	return false;
}

static auto ConfigReader(const D2RL::PluginApi* api) noexcept -> Config::ReadValueFn {
	if (!D2RL::HasPluginApiField(api, D2RL::PluginApiReadConfigValueFieldEnd)) return nullptr;
	return api->readConfigValue;
}

static auto ShowSettings(const D2RL::PluginContext* context, const char* source, bool console = false) noexcept -> bool try {
	const auto read = ConfigReader(context->GetApi());
	if (read == nullptr) return false;
	Config::Value enabled { .structSize = Config::ValueSize };
	const auto    result = read(context, EnabledKey, Config::ValueType::Bool, &enabled);
	if (result != Config::Result::Success) return ReportError(context, console, EnabledKey, result);

	std::string message;
	const auto  text = ReadMessage(context, read, message);
	if (text != Config::Result::Success) return ReportError(context, console, MessageKey, text);

	std::string line  = source;
	line             += enabled.boolean != 0 ? ": enabled=true, message=" : ": enabled=false, message=";
	line             += message.c_str();
	context->LogInfo(line.c_str());
	if (console) context->WriteConsoleMessage(line.c_str());
	return true;
} catch (...) {
	context->LogWarn("Could not allocate space to show the settings.");
	return false;
}

static auto __cdecl ConfigCommand(D2R::Game::Client* /*client*/, const D2RL::ConsoleCommandContext* command, void* /*userData*/) noexcept -> D2RL::ConsoleCommandResult {
	using D2RL::ConsoleCommandResult;
	if (command == nullptr || command->contextSize < D2RL::ConsoleCommandContextSize) return ConsoleCommandResult::Failed;
	if (!D2RL::HasContext(command->plugin)) return ConsoleCommandResult::Failed;
	return ShowSettings(command->plugin, "Command", true) ? ConsoleCommandResult::Handled : ConsoleCommandResult::Failed;
}

static void __cdecl OnConfigChanged(const D2RL::PluginContext* context, const Config::ConfigChangedEvent* event, void* /*userData*/) noexcept {
	if (!D2RL::HasContext(context)) return;
	if (event == nullptr || event->structSize < Config::ConfigChangedEventSize) return;
	// The notice describes the source, not which key changed. Read again without writing back.
	switch (event->cause) {
		case Config::ConfigChangedCause::External: ShowSettings(context, "External"); break;
		case Config::ConfigChangedCause::Write:    ShowSettings(context, "Write"); break;
	}
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &ConfigFilePluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	const auto* api = D2RL::GetApi(context);
	if (ConfigReader(api) == nullptr) {
		D2RL::LogWarn(context, "The config sample needs typed config reads.");
		return false;
	}

	if (!D2RL::HasPluginApiField(api, D2RL::PluginApiRegisterConfigChangedListenerFieldEnd)) return false;
	if (api->registerConfigChangedListener == nullptr) return false;
	if (!context->RegisterConsoleCommand("config-file-sample", ConfigCommand, "Show enabled and message from the plugin config.")) return false;

	const Config::ConfigChangedListener listener { .structSize = Config::ConfigChangedListenerSize, .callback = OnConfigChanged };
	Config::ListenerHandle              handle = Config::InvalidHandle;
	const auto                          result = api->registerConfigChangedListener(context, &listener, &handle);
	if (result != Config::Result::Success || handle == Config::InvalidHandle) return false;

	// Stay registered if the user needs to correct a setting.
	ShowSettings(context, "Initial");
	return true;
}

// D2RLoader removes the listener on unload. The callbacks use no plugin-owned state.
D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
