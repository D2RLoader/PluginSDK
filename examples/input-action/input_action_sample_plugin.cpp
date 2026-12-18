#include <D2RLPlugin/api.h>

static constexpr D2RL::PluginInfo InputActionPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "input-action-sample",
	.name        = "Input Action Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Registers one bindable action in the Controls menu.",
	.flags       = D2RL::PluginFlags::Client,
};

static auto RegisterLabels(const D2RL::PluginContext* context) noexcept -> bool {
	using namespace D2RL::Resources;
	const D2RL::ResourceService* resources = nullptr;
	if (context->QueryService(&resources) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasResourceServiceField(resources, D2RL::ResourceServiceRequiredSize)) return false;
	if (!resources->registerResource) return false;

	static constexpr char      Labels[] = R"([
		{
			"Key": "LogSampleAction",
			"enUS": "Log sample action",
			"deDE": "Beispielaktion protokollieren"
		},
		{
			"Key": "PluginExamples",
			"enUS": "Plugin examples",
			"deDE": "Plugin-Beispiele"
		}
	])";
	const ResourceRegistration labels {
		.structSize = ResourceRegistrationSize,
		.path       = "data/local/lng/strings/d2rloader/input-action-sample/strings.json",
		.bytes      = Labels,
		.byteCount  = sizeof(Labels) - 1,
	};
	RegistrationHandle handle = InvalidHandle;
	return resources->registerResource(context, &labels, &handle) == Result::Success && handle != InvalidHandle;
}

static auto __cdecl OnAction(const D2RL::PluginContext* context, const D2RL::Input::ActionEvent* event, void*) noexcept -> D2RL::Input::ActionResult {
	if (context == nullptr || !D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize) || event->kind != D2RL::Input::ActionEventKind::Pressed) {
		return D2RL::Input::ActionResult::Ignored;
	}
	context->LogInfo("The Plugin SDK sample action was pressed.");
	return D2RL::Input::ActionResult::Handled;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &InputActionPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	const D2RL::InputService* input = nullptr;
	if (context == nullptr) {
		return false;
	}

	if (context->QueryService(&input) != D2RL::ServiceQueryResult::Success) {
		return false;
	}

	if (!D2RL::HasInputServiceField(input, D2RL::InputServiceRequiredSize)) {
		return false;
	}
	if (!input->registerAction) return false;
	if (!RegisterLabels(context)) return false;

	if (D2RL::HasInputServiceField(input, D2RL::InputServiceSetCubeTransmuteRepeatFieldEnd) && input->setCubeTransmuteRepeat != nullptr) {
		const D2RL::Input::CubeTransmuteRepeat repeat {
			.structSize = D2RL::Input::CubeTransmuteRepeatSize,
			.delayMs    = 600,
			.intervalMs = 250,
		};
		if (input->setCubeTransmuteRepeat(context, &repeat) != D2RL::Input::Result::Success) return false;
	}

	const D2RL::Input::ActionRegistration registration {
		.structSize       = D2RL::Input::ActionRegistrationSize,
		.logicalId        = "sample-action",
		.displayName      = "Plugin SDK Sample Action",
		.category         = "D2RLoader Plugin SDK",
		.defaultPrimary   = { .key = D2RL::Input::Key::F8 },
		.defaultSecondary = { .key = D2RL::Input::Key::None },
		.callback         = OnAction,
		.displayNameKey   = "@LogSampleAction",
		.categoryKey      = "@PluginExamples",
	};
	D2RL::Input::ActionHandle action = D2RL::Input::InvalidHandle;
	return input->registerAction(context, &registration, &action) == D2RL::Input::Result::Success && action != D2RL::Input::InvalidHandle;
}

D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
