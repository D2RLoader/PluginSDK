#pragma once

#include <cstdint>

namespace D2RL {

struct PluginContext;

/// Identifies the service table that a plugin requests from D2RLoader.
///
/// These numeric IDs are permanent parts of the ABI. D2RLoader can supply a table only if it implements that version.
/// @origin d2rloader
/// @since 0.2.0
enum class ServiceId : uint32_t {
	/// Selects LifecycleService for lifecycle event listeners.
	Lifecycle           = 1,
	/// Selects ResourceService for registering files from memory.
	Resource            = 2,
	/// Selects CustomTableService for registering plugin data tables.
	CustomTable         = 3,
	/// Selects PanelService for registering and controlling UI panels.
	Panel               = 4,
	/// Selects InventoryService for inventory and player page operations.
	Inventory           = 5,
	/// Selects NetworkService for game networking operations.
	Network             = 6,
	/// Selects InputService for input actions and key listeners.
	Input               = 7,
	/// Selects DataTableService for inspecting game data tables.
	DataTable           = 8,
	/// Selects SharedEventService for registering shared event listeners.
	SharedEvent         = 9,
	/// Selects DiagnosticsService for inspecting the running image and its modifications.
	Diagnostics         = 10,
	/// Selects GameRuleService for querying limits and registering town rules.
	GameRule            = 11,
	/// Selects WidgetService for finding and controlling UI widgets.
	Widget              = 12,
	/// Selects ThreadService for checking threads and scheduling work.
	Thread              = 13,
	/// Selects LocalizationService for looking up localized text.
	Localization        = 14,
	/// Selects ItemService for item queries and operations.
	Item                = 15,
	/// Selects HttpService for sending and canceling HTTP requests.
	Http                = 16,
	/// Selects ItemInteractionService for extending item interactions.
	ItemInteraction     = 17,
	/// Selects EncounterService for extending game encounters.
	Encounter           = 18,
	/// Selects MutationService for staging and applying patches and hooks in a transaction.
	/// @since 0.3.0
	Mutation            = 19,
	/// Selects OverlayService for drawing overlays.
	/// @since 0.3.0
	Overlay             = 20,
	/// Selects PluginCommunicationService for exchanging interfaces and messages between plugins.
	/// @since 0.3.0
	PluginCommunication = 21,
	/// Selects ChatCommandService for registering commands entered in chat.
	/// @since 0.4.0
	ChatCommand         = 22,
	/// Selects CombatService for registering combat listeners.
	/// @since 0.4.0
	Combat              = 23,
	/// Selects StatService for reading and changing unit stats.
	/// @since 0.4.0
	Stat                = 24,
	/// Selects UnitService for unit handles and reads of units, players, and the game session.
	/// @since 0.6.0
	Unit                = 25,
	/// Selects SkillService for skill levels, selected skills, and skill calculations of a unit.
	/// @since 0.6.0
	Skill               = 26,
	/// Selects PluginDataService for plugin values of the shared, character, game, and unit scopes.
	/// @since 0.6.0
	PluginData          = 27,
	/// Selects WorldService for treasure rolls and world actions.
	/// @since 0.6.0
	World               = 28,
	/// Selects SoundService for playing and listening to game sounds.
	/// @since 0.6.0
	Sound               = 29,
	/// Selects GameFunctionService for registering and binding named row functions.
	/// @since 0.6.0
	GameFunction        = 30,
	/// Selects GraphicsService for device notices and Direct3D 12 drawing.
	/// @since 0.6.0
	Graphics            = 31,
};

/// Reports the outcome of a service query. D2RLoader returns one of these values.
/// @origin d2rloader
/// @since 0.2.0
enum class ServiceQueryResult : uint32_t {
	/// D2RLoader supplied the requested service table.
	Success            = 0,
	/// The context or output pointer is null, or D2RLoader caught a fault while processing the query.
	InvalidArgument    = 1,
	/// This D2RLoader build does not recognize the service ID.
	UnknownService     = 2,
	/// The service ID is known, but the requested version does not match the implemented version.
	UnsupportedVersion = 3,
	/// D2RLoader could not obtain a table for the recognized service and version.
	Unavailable        = 4,
	/// D2RLoader could not obtain access for the plugin that made the query.
	OwnerInactive      = 5,
};

using QueryServiceFn = ServiceQueryResult(__cdecl*)(const PluginContext* context, ServiceId serviceId, uint32_t serviceVersion, const void** service) noexcept;

static_assert(sizeof(ServiceId) == sizeof(uint32_t));
static_assert(sizeof(ServiceQueryResult) == sizeof(uint32_t));

}
