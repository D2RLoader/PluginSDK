#include <D2RLPlugin/api.h>
#include <cstdio>
#include <cstring>

using D2RL::ConsoleCommandResult;
using D2RL::SharedEvents::UiMessageAction;
using D2RL::Widgets::WidgetHandle;
using WidgetResult = D2RL::Widgets::Result;

static constexpr char PluginId[]      = "dropdown-sample";
static constexpr char PanelId[]       = "SamplePanel";
static constexpr char PanelName[]     = "dropdown-sample/SamplePanel";
static constexpr char ChangeCommand[] = "SelectionChanged";

static constexpr D2RL::PluginInfo DropdownPluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = PluginId,
	.name        = "Dropdown Sample Plugin",
	.version     = "0.1.0",
	.author      = "D2RLoader",
	.description = "Shows how to use a native dropdown in a plugin panel.",
	.flags       = D2RL::PluginFlags::Client,
};

static constexpr char PanelLayout[] = R"json({
	"type": "Panel",
	"name": "dropdown-sample/SamplePanel",
	"fields": {
		"anchor": {
			"x": 0.5,
			"y": 0.5
		},
		"priority": 8500,
		"defaultWidget": "Quality"
	},
	"children": [
		{
			"type": "ImageWidget",
			"name": "Frame",
			"fields": {
				"rect": {
					"x": -622,
					"y": -226
				},
				"filename": "Panel\\Modals\\Modal_No_Title_BG"
			}
		},
		{
			"type": "TextBoxWidget",
			"name": "Heading",
			"fields": {
				"rect": {
					"x": -540,
					"y": -202,
					"width": 1080,
					"height": 55
				},
				"text": "Choose an item quality",
				"style": "$StyleSettingsTitle"
			}
		},
		{
			"type": "TextBoxWidget",
			"name": "Selection",
			"fields": {
				"rect": {
					"x": -540,
					"y": -145,
					"width": 1080,
					"height": 48
				},
				"text": "Selected index",
				"style": "$StyleModalDialogDescription"
			}
		},
		{
			"type": "DropdownListWidget",
			"name": "Quality",
			"fields": {
				"rect": {
					"x": -229,
					"y": -90,
					"width": 610,
					"height": 105,
					"scale": 0.75
				},
				"background": {
					"rect": {
						"width": 610,
						"height": 105
					},
					"filename": "PANEL/DropdownButton_Large_Center",
					"leftCap/filename": "PANEL/DropdownButton_Large_Left",
					"rightCap/filename": "PANEL/DropdownButton_Large_Right"
				},
				"pressedFrame": 1,
				"disabledFrame": 2,
				"hoveredFrame": 3,
				"states": [
					"All qualities",
					"Magic",
					"Rare"
				],
				"text/rect": {
					"scale": 1
				},
				"text/anchor": {
					"x": 0,
					"y": 0
				},
				"textMargin": {
					"left": 24,
					"right": 88
				},
				"text/style": {
					"fontFace": "Exocet",
					"fontColor": "$FontColorLightGold",
					"pointSize": 32,
					"spacing": "$MinimumSpacing",
					"alignment": {
						"h": "center",
						"v": "center"
					},
					"options": {
						"lineWrap": false
					}
				},
				"text/truncateWithEllipsis": true,
				"textColor": "$FontColorLightGold"
			}
		}
	]
})json";

struct DropdownWidgets {
	WidgetHandle dropdown = D2RL::Widgets::InvalidHandle;
	WidgetHandle label    = D2RL::Widgets::InvalidHandle;
};

static const D2RL::PanelService*        Panels;
static const D2RL::WidgetService*       Widgets;
static D2RL::Panels::RegistrationHandle Panel = D2RL::Panels::InvalidHandle;
static DropdownWidgets                  Controls;
static uint32_t                         SelectedIndex = 1; // Magic on the first open.

static auto ShowSelection(const D2RL::PluginContext* context, WidgetHandle label) noexcept -> WidgetResult {
	char text[32] {};
	std::snprintf(text, sizeof(text), "Selected index: %u", SelectedIndex);
	return Widgets->setText(context, label, text);
}

static auto OnSelectionChanged(const D2RL::PluginContext* context, const D2RL::SharedEvents::UiMessageEvent* event, void*) noexcept -> UiMessageAction {
	if (std::strcmp(event->target, PluginId) != 0 || std::strcmp(event->command, ChangeCommand) != 0) {
		return UiMessageAction::Continue;
	}

	// The dropdown sends a binary index, so event->text is null.
	uint32_t index = 0;
	if (Widgets->getDropdownSelection(context, Controls.dropdown, &index) != WidgetResult::Success) {
		context->LogWarn("The dropdown sample could not read the selected index.");
		return UiMessageAction::Consume;
	}

	SelectedIndex = index;
	if (ShowSelection(context, Controls.label) != WidgetResult::Success) {
		context->LogWarn("The dropdown sample could not update the selected index label.");
	}
	return UiMessageAction::Consume;
}

static auto ConfigureDropdown(const D2RL::PluginContext* context) noexcept -> WidgetResult {
	WidgetHandle    panelWidget = D2RL::Widgets::InvalidHandle;
	DropdownWidgets controls;
	auto            result = Widgets->findPanel(context, PanelName, &panelWidget);
	if (result != WidgetResult::Success) return result;
	result = Widgets->findWidget(context, panelWidget, "Quality", &controls.dropdown);
	if (result != WidgetResult::Success) return result;
	result = Widgets->findWidget(context, panelWidget, "Selection", &controls.label);
	if (result != WidgetResult::Success) return result;

	// Apply the initial or last user selection. The setter does not send a message.
	result = Widgets->setDropdownSelection(context, controls.dropdown, SelectedIndex);
	if (result != WidgetResult::Success) return result;
	result = ShowSelection(context, controls.label);
	if (result != WidgetResult::Success) return result;

	// Bind after every open because D2R may create a new widget.
	result = Widgets->setWidgetEventMessage(context, controls.dropdown, D2RL::Widgets::EventKind::DropdownChanged, PluginId, ChangeCommand);
	if (result == WidgetResult::Success) Controls = controls;
	return result;
}

static auto TogglePanelCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> ConsoleCommandResult {
	if (command == nullptr || command->plugin == nullptr) return ConsoleCommandResult::Failed;

	const auto*             context = command->plugin;
	D2RL::Panels::PanelInfo info { .structSize = D2RL::Panels::PanelInfoSize };
	if (Panels->getPanelInfo(context, Panel, &info) != D2RL::Panels::Result::Success) return ConsoleCommandResult::Failed;
	if (info.presentationState == D2RL::Panels::PresentationState::Open) {
		return Panels->closePanel(context, Panel) == D2RL::Panels::Result::Success ? ConsoleCommandResult::Handled : ConsoleCommandResult::Failed;
	}

	if (Panels->openPanel(context, Panel) != D2RL::Panels::Result::Success) return ConsoleCommandResult::Failed;
	if (ConfigureDropdown(context) != WidgetResult::Success) {
		Panels->closePanel(context, Panel);
		context->LogWarn("The dropdown sample could not configure Quality and Selection in SamplePanel.");
		return ConsoleCommandResult::Failed;
	}
	return ConsoleCommandResult::Handled;
}

static auto QueryWidgetService(const D2RL::PluginContext* context) noexcept -> bool {
	if (context->QueryService(&Widgets) != D2RL::ServiceQueryResult::Success) return false;

	// The last field we use is setWidgetEventMessage. Its field end covers
	// the selection calls and setText, even if the runtime has a shorter table.
	if (!D2RL::HasWidgetServiceField(Widgets, D2RL::WidgetServiceSetWidgetEventMessageFieldEnd)) return false;
	if (Widgets->getDropdownSelection == nullptr || Widgets->setDropdownSelection == nullptr) return false;
	return Widgets->setWidgetEventMessage != nullptr && Widgets->setText != nullptr;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &DropdownPluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr) return false;
	if (!QueryWidgetService(context)) {
		context->LogWarn("The dropdown sample needs WidgetService version 1 with selection and change binding.");
		return false;
	}

	const D2RL::ResourceService*    resources = nullptr;
	const D2RL::SharedEventService* events    = nullptr;
	if (context->QueryService(&resources) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasResourceServiceField(resources, D2RL::ResourceServiceRequiredSize)) return false;
	if (context->QueryService(&Panels) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasPanelServiceField(Panels, D2RL::PanelServiceClosePanelFieldEnd)) return false;
	if (context->QueryService(&events) != D2RL::ServiceQueryResult::Success) return false;
	if (!D2RL::HasSharedEventServiceField(events, D2RL::SharedEventServiceRequiredSize)) return false;

	const D2RL::Resources::ResourceRegistration resource {
		.structSize = D2RL::Resources::ResourceRegistrationSize,
		.path       = "data/global/ui/layouts/dropdown-sample/SamplePanelhd.json",
		.bytes      = PanelLayout,
		.byteCount  = sizeof(PanelLayout) - 1,
	};
	D2RL::Resources::RegistrationHandle resourceHandle = D2RL::Resources::InvalidHandle;
	if (resources->registerResource(context, &resource, &resourceHandle) != D2RL::Resources::Result::Success) return false;

	const D2RL::Panels::PanelRegistration registration {
		.structSize = D2RL::Panels::PanelRegistrationSize,
		.flags      = D2RL::Panels::PanelFlags::CloseOnEscape,
		.localId    = PanelId,
	};
	if (Panels->registerPanel(context, &registration, &Panel) != D2RL::Panels::Result::Success) return false;

	const D2RL::SharedEvents::UiMessageListener listener {
		.structSize = D2RL::SharedEvents::UiMessageListenerSize,
		.callback   = OnSelectionChanged,
	};
	D2RL::SharedEvents::ListenerHandle listenerHandle = D2RL::SharedEvents::InvalidHandle;
	if (events->registerUiMessageListener(context, &listener, &listenerHandle) != D2RL::SharedEvents::Result::Success) return false;
	return context->RegisterConsoleCommand(PluginId, TogglePanelCommand, "Open or close the dropdown sample panel.");
}

D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {}
