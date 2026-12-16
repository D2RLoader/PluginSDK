#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Lifecycle {

/// Identifies a listener that D2RLoader registered for the plugin. Use it with the matching unregister function.
/// InvalidHandle does not identify a listener.
/// @origin d2rloader
/// @since 0.2.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

/// Reports the outcome of registering or removing a lifecycle listener.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader registered the listener and wrote its handle, or removed the listener.
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// The listener requests an unsupported event kind or has nonzero flags or reserved fields.
	Unsupported     = 2,
	/// An internal exception prevented the operation.
	Unavailable     = 3,
	/// An operation conflict. The listener functions do not currently return this value.
	Conflict        = 4,
	/// No registration of the requested listener type matches the handle.
	NotFound        = 5,
	/// Registration is too late. Register the listener during D2RLoaderLoadPlugin.
	Busy            = 6,
	/// D2RLoader could not obtain access to the plugin for this operation.
	OwnerInactive   = 7,
	/// The listener belongs to a different plugin.
	OwnerMismatch   = 8,
	/// A handle that is no longer valid. The listener functions do not currently return this value.
	StaleHandle     = 9,
	/// A structured exception occurred during the call, for example while reading a listener or writing its handle.
	CallbackFault   = 10,
};

/// Selects one of the local gameplay events that D2RLoader observes on the client.
/// @origin d2rloader
/// @since 0.2.0
enum class GameplayEventKind : uint32_t {
	/// D2RLoader observed a new client game session. The event does not include a player ID.
	GameJoined         = 1,
	/// The previous client game session ended. The event describes the session that ended.
	GameLeft           = 2,
	/// D2RLoader found the local player unit. D2RLoader reports the initial act after this event.
	LocalPlayerReady   = 3,
	/// Reports the initial act or a change in the local player's act.
	ActChanged         = 4,
	/// Reports the first known area or a change in the local player's area. The first event waits until the area is known.
	LevelChanged       = 5,
	/// The local player changed from Death or Dead to another animation mode.
	PlayerResurrected  = 6,
	/// The local player's character level changed. The first known character level does not send an event.
	PlayerLevelChanged = 7,
	/// A quest's PrimaryGoalDone flag changed from zero to one.
	/// D2RLoader records existing completions when the local player becomes ready or the quest data first becomes available.
	QuestCompleted     = 8,
	/// Reports the initial town status or a change in town status. It follows the LevelChanged that caused it.
	/// Later area changes with the same town status do not send this event.
	/// @since 0.4.0
	TownChanged        = 9,
};

/// Identifies the kind of unit in a unit identity. The unit values match D2R's native unit types.
/// @origin game
/// @since 0.3.0
enum class UnitType : uint32_t {
	/// A player character unit.
	Player  = 0,
	/// A monster unit.
	Monster = 1,
	/// A game object unit.
	Object  = 2,
	/// A missile unit, for example a projectile that directly caused a death.
	Missile = 3,
	/// An item unit.
	Item    = 4,
	/// A map tile unit.
	Tile    = 5,
	/// D2R's deleted unit type.
	Deleted = 6,
	/// D2RLoader uses this value when no unit identity is available, for example when a death has no direct killer.
	Invalid = 0xFFFFFFFFU,
};

inline constexpr uint32_t InvalidUnitId = 0xFFFFFFFFU;

/// Holds a copy of a unit's identity. D2RLoader fills it from the game unit without exposing a pointer to that unit.
/// @origin d2rloader
/// @since 0.3.0
struct UnitIdentity {
	/// The native unit type, or UnitType::Invalid if no unit is available.
	UnitType type;
	/// The native unit ID, or InvalidUnitId if no unit is available.
	uint32_t id;
	/// The native class ID for this unit type, or InvalidUnitId if no unit is available.
	uint32_t classId;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t reserved;
};

/// Reports a completed data-table load. D2RLoader fills this structure for the listener.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.2.0
struct DataTablesLoadedEvent {
	/// The size in bytes. D2RLoader sets it to DataTablesLoadedEventSize.
	uint32_t structSize;
	/// Load event flags. D2RLoader sets this field to zero.
	uint32_t flags;
	/// The load revision. It starts at 1 and increases after each completed data-table load.
	uint64_t revision;
};

/// Receives notice that D2RLoader finished loading and processing the data tables.
///
/// D2RLoader calls the listener inline on the thread that loads the tables, also during startup.
/// @param context The context of the plugin that registered the data-table listener.
/// @param event The completed load and its revision. The event pointer is valid only during the call.
/// @param userData The pointer supplied in DataTablesLoadedListener. It may be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.2.0
using DataTablesLoadedCallback = void(__cdecl*)(const PluginContext* context, const DataTablesLoadedEvent* event, void* userData) noexcept;

/// Describes a listener for completed data-table loads. The plugin fills it and registers it during D2RLoaderLoadPlugin.
///
/// D2RLoader calls listeners in registration order on the thread that loads the tables. It calls them inline after it
/// loads stock and plugin tables and finishes processing those tables. Keep each callback short.
/// A plugin can register more than one listener. D2RLoader removes them all when the plugin unloads.
/// @origin d2rloader
/// @since 0.2.0
struct DataTablesLoadedListener {
	/// The size in bytes. Set it to DataTablesLoadedListenerSize. It must be at least DataTablesLoadedListenerRequiredSize.
	uint32_t                 structSize;
	/// Listener flags. Set this field to zero for a data-table notification.
	uint32_t                 flags;
	/// The function to call after a completed data-table load. It cannot be null.
	DataTablesLoadedCallback callback;
	/// The plugin pointer to pass to the data-table callback. It may be null.
	void*                    userData;
};

/// Holds one local gameplay notification. D2RLoader fills this structure for the listener.
///
/// The event pointer is valid only until the listener returns. See kind for the meaning of its values.
/// @origin d2rloader
/// @since 0.2.0
struct GameplayEvent {
	/// The size in bytes. D2RLoader sets it to GameplayEventSize.
	uint32_t          structSize;
	/// Gameplay event flags. D2RLoader sets this field to zero.
	uint32_t          flags;
	/// The kind of event that occurred. It also determines which fields have a value for that event.
	GameplayEventKind kind;
	/// The native local player unit ID. GameLeft gives the last observed player ID, if available.
	/// GameJoined, or GameLeft without an available player ID, uses InvalidUnitId.
	uint32_t          playerId;
	/// Identifies the session described by the event. GameLeft carries the generation of the old session.
	/// A new generation makes player and item handles from the old session invalid.
	uint64_t          sessionGeneration;
	/// The prior zero-based act number, area level ID, character level, or town status, according to kind.
	/// The first ActChanged, LevelChanged, and TownChanged for the player use -1. Other kinds that do not use it give zero.
	int32_t           previousValue;
	/// The new zero-based act number for ActChanged, native area level ID for LevelChanged, or level for PlayerLevelChanged.
	/// TownChanged uses 1 for a town and 0 outside. Stock town level IDs are 1, 40, 75, 103, and 109.
	/// D2RLoader also recognizes registered towns. Kinds that do not use this field give zero.
	int32_t           currentValue;
	/// For QuestCompleted, the quest difficulty: 0 for Normal, 1 for Nightmare, or 2 for Hell. Other kinds give zero.
	uint32_t          difficulty;
	/// The zero-based quest state row for QuestCompleted. Other kinds give zero.
	uint32_t          questRecordId;
};

/// Receives a gameplay event of the kind the plugin registered. D2RLoader calls listeners in registration order.
/// @param context The context of the plugin that registered the gameplay listener.
/// @param event The gameplay event. It is valid only during the call.
/// @param userData The pointer supplied in GameplayEventListener. It may be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.2.0
using GameplayEventCallback = void(__cdecl*)(const PluginContext* context, const GameplayEvent* event, void* userData) noexcept;

/// Describes one gameplay listener. Register one structure per event kind during D2RLoaderLoadPlugin.
/// D2RLoader removes the listeners when the plugin unloads.
/// @origin d2rloader
/// @since 0.2.0
struct GameplayEventListener {
	/// The size in bytes. Set it to GameplayEventListenerSize. It must be at least GameplayEventListenerRequiredSize.
	uint32_t              structSize;
	/// Gameplay listener flags. Registration rejects nonzero values.
	uint32_t              flags;
	/// The event kind to receive. Registration returns Unsupported for a kind that the running D2RLoader does not know.
	GameplayEventKind     kind;
	/// Reserved for future use. Registration requires zero.
	uint32_t              reserved;
	/// The function to call for the selected gameplay event. It cannot be null.
	GameplayEventCallback callback;
	/// The plugin pointer to pass with each matching gameplay event. It may be null.
	void*                 userData;
};

/// Holds a snapshot of the monster death. D2RLoader fills it before processing the drop and delivers it after the drop.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.3.0
struct MonsterDeathEvent {
	/// The size in bytes. D2RLoader sets it to MonsterDeathEventSize.
	uint32_t     structSize;
	/// Death event flags. D2RLoader sets this field to zero.
	uint32_t     flags;
	/// The native ID of the game in which the monster died.
	uint32_t     gameId;
	/// The native difficulty of that game: 0 for Normal, 1 for Nightmare, or 2 for Hell.
	uint32_t     difficulty;
	/// The native area level ID of the monster, or -1 if no level is available.
	int32_t      levelId;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t     reserved;
	/// The identity of the dead monster. Its type is always UnitType::Monster.
	UnitIdentity monster;
	/// The identity of D2R's direct killer. It can be a player, monster, missile, or another unit type.
	/// If no killer is available, its type is UnitType::Invalid and its unit and class IDs are InvalidUnitId.
	UnitIdentity killer;
};

/// Observes a monster death after D2R processes the normal drop.
///
/// D2RLoader calls the listener inline. Use it only to observe the death, and return quickly.
/// @param context The context of the plugin that registered the monster-death listener.
/// @param event The death event. It is valid only during the call.
/// @param userData The pointer supplied in MonsterDeathListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.3.0
using MonsterDeathCallback = void(__cdecl*)(const PluginContext* context, const MonsterDeathEvent* event, void* userData) noexcept;

/// Describes a monster-death listener. The plugin fills it and registers it during D2RLoaderLoadPlugin.
/// D2RLoader removes the listener when the plugin unloads.
/// @origin d2rloader
/// @since 0.3.0
struct MonsterDeathListener {
	/// The size in bytes. Set it to MonsterDeathListenerSize. It must be at least MonsterDeathListenerRequiredSize.
	uint32_t             structSize;
	/// Monster-death listener flags. Set this field to zero before registration.
	uint32_t             flags;
	/// The function to call after D2R processes a monster's normal drop. It cannot be null.
	MonsterDeathCallback callback;
	/// The plugin pointer to pass with each monster-death event. It may be null.
	void*                userData;
};

/// Reports the creation of a new character. D2RLoader fills this structure for the listener.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.4.0
struct CharacterCreatedEvent {
	/// The size in bytes. D2RLoader sets it to CharacterCreatedEventSize.
	uint32_t     structSize;
	/// Character creation event flags. D2RLoader sets this field to zero.
	uint32_t     flags;
	/// The new character's handle for the receiving plugin. Use it with ItemService during the callback.
	PlayerHandle player;
	/// The native unit ID of the new character.
	uint32_t     playerId;
	/// The new character's zero-based PlayerClass row.
	uint32_t     classId;
	/// The new character's level. D2RLoader reports at least 1.
	uint32_t     level;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t     reserved;
};

/// Receives a new character during server setup. D2RLoader does not send this event for a loaded character.
///
/// D2RLoader calls the listener inline after D2R gives the charstats.txt start items and before the first save.
/// ItemService changes and InventoryService quantity and durability changes reach the client when the character joins,
/// together with the charstats.txt start items. The character has no room yet. Creating an item with a Ground
/// destination returns Unavailable.
/// @param context The context of the plugin that registered the character-created listener.
/// @param event The new character and its player handle for this plugin. The event pointer is valid only during the call.
/// @param userData The pointer supplied in CharacterCreatedListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using CharacterCreatedCallback = void(__cdecl*)(const PluginContext* context, const CharacterCreatedEvent* event, void* userData) noexcept;

/// Describes a listener for new characters. The plugin fills it and registers it during D2RLoaderLoadPlugin.
/// D2RLoader removes the listener when the plugin unloads.
/// @origin d2rloader
/// @since 0.4.0
struct CharacterCreatedListener {
	/// The size in bytes. Set it to CharacterCreatedListenerSize. It must be at least CharacterCreatedListenerRequiredSize.
	uint32_t                 structSize;
	/// Character-created listener flags. Use zero for registration.
	uint32_t                 flags;
	/// The function to call during new character setup. It cannot be null.
	CharacterCreatedCallback callback;
	/// The plugin pointer to pass to the new character callback. It may be null.
	void*                    userData;
};

/// Names a notice about the host game, a player in that game, or client startup.
/// @origin d2rloader
/// @since 0.6.0
enum class HostEventKind : uint32_t {
	/// A new host game is ready, and no player is in it yet.
	HostGameStarted    = 1,
	/// The host game ends. Its units are still valid.
	HostGameEnding     = 2,
	/// The game applied the stats, the skills, and the items of the character to the player unit. The saved pets are not
	/// made yet, and the player is not in the world. This notice runs one time for each player in a game, before
	/// PlayerJoined. A new character also gets it: the event has the flag HostPlayerNewCharacter, and the start stats,
	/// the start skills, and the start items of the class are applied. A character with a save from before version 1.09
	/// of the original game (save version 0x5B or lower) gets no PlayerLoaded notice. Its PlayerJoined and PlayerLeaving
	/// notices come.
	PlayerLoaded       = 3,
	/// The player is in the world, with the equipment bonuses and the saved pets. This notice runs one time for each
	/// player in a game, at the first spawn. It does not run again when the player changes act.
	PlayerJoined       = 4,
	/// A player leaves the game. The game did not remove the player unit yet. When the game saves the player (a normal
	/// exit or the end of the host), the notice runs before the save. A lost connection does not save the player.
	PlayerLeaving      = 5,
	/// The client opened the title screen for the first time or prepared a direct launch into a game.
	/// A dedicated server (-server) does not send this notice.
	StartupComplete    = 6,
	/// The host finished the stock restart of a dead player in town.
	/// @since 0.6.0
	PlayerResurrected  = 7,
	/// D2RLoader finished loading plugins in this process, before client or dedicated server initialization.
	/// @since 0.6.0
	PluginLoadComplete = 8,
};

/// Gives the bit of kind in the events field of a host game or host player listener.
/// @param kind The notice.
/// @return The bit of the notice.
/// @origin d2rloader
/// @since 0.6.0
constexpr auto HostEventBit(HostEventKind kind) noexcept -> uint32_t {
	return 1U << static_cast<uint32_t>(kind);
}

/// Reports the start or the end of a host game. D2RLoader fills it for the listener.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.6.0
struct HostGameEvent {
	/// The size in bytes. D2RLoader sets it to HostGameEventSize.
	uint32_t      structSize;
	/// Host game event flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// HostGameStarted or HostGameEnding.
	HostEventKind kind;
	/// Reserved. D2RLoader sets this field to zero.
	uint32_t      reserved;
	/// The identity of the game. It is the generation of SessionInfo. Two games have different values.
	uint64_t      generation;
	/// The difficulty of the game: 0 Normal, 1 Nightmare, 2 Hell.
	uint32_t      difficulty;
	/// The flags of the game, as the flags of SessionInfo.
	uint32_t      sessionFlags;
};

/// Receives the start or the end of a host game.
///
/// D2RLoader calls the listener on the host game thread. HostGameStarted runs after the game is ready and before the
/// first player enters. HostGameEnding runs before the game is destroyed, while its units are valid.
/// @param context The context of the plugin that registered the listener.
/// @param event The notice. The event pointer is valid only during the call.
/// @param userData The pointer supplied in HostGameListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using HostGameCallback = void(__cdecl*)(const PluginContext* context, const HostGameEvent* event, void* userData) noexcept;

/// Describes a listener for the start and the end of a host game. The plugin fills it and gives it to
/// registerHostGameListener.
/// @origin d2rloader
/// @since 0.6.0
struct HostGameListener {
	/// The size in bytes. Set it to HostGameListenerSize.
	uint32_t         structSize;
	/// Listener flags. Set this field to zero.
	uint32_t         flags;
	/// The callback order. Higher values run first. Equal values run in plugin load order, then in registration order.
	int32_t          priority;
	/// Reserved. Set this field to zero.
	uint32_t         reserved;
	/// The notices to receive: HostEventBit(HostEventKind::HostGameStarted) and HostEventBit(HostEventKind::HostGameEnding).
	uint32_t         events;
	/// Reserved. Set this field to zero.
	uint32_t         reserved2;
	/// The function to call. It cannot be null.
	HostGameCallback callback;
	/// The pointer that D2RLoader gives to callback unchanged. It may be null.
	void*            userData;
};

// HostPlayerEvent::flags
/// The character is new and has no save yet.
/// @since 0.6.0
inline constexpr uint32_t HostPlayerNewCharacter = 1U << 0;
/// The player is the local player of the host.
/// @since 0.6.0
inline constexpr uint32_t HostPlayerLocal        = 1U << 1;

/// Reports a stage of a player in the host game. D2RLoader fills it for the listener.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.6.0
struct HostPlayerEvent {
	/// The size in bytes. D2RLoader sets it to HostPlayerEventSize.
	uint32_t      structSize;
	/// HostPlayerNewCharacter and HostPlayerLocal.
	uint32_t      flags;
	/// PlayerLoaded, PlayerJoined, PlayerResurrected, or PlayerLeaving.
	HostEventKind kind;
	/// The ID of the client of the player in the host game.
	uint32_t      clientId;
	/// The identity of the game, as the generation of SessionInfo.
	uint64_t      generation;
	/// The player handle of the receiving plugin. Use it with the host functions of the SDK during the callback.
	PlayerHandle  player;
	/// The UnitHandle of the player unit, for UnitService. Zero when D2RLoader could not make it.
	uint64_t      unit;
};

/// Receives a stage of a player in the host game. These are notices: a listener cannot stop the join.
///
/// D2RLoader calls the listener on the host game thread in host scope. When sent, PlayerLoaded comes before PlayerJoined.
/// Between PlayerJoined and PlayerLeaving, the host can send PlayerResurrected each time the player restarts in town.
/// HostEventKind describes the state of the player at each notice.
/// @param context The context of the plugin that registered the listener.
/// @param event The notice. The event pointer is valid only during the call.
/// @param userData The pointer supplied in HostPlayerListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using HostPlayerCallback = void(__cdecl*)(const PluginContext* context, const HostPlayerEvent* event, void* userData) noexcept;

/// Describes a listener for the players of the host game. The plugin fills it for registerHostPlayerListener or
/// registerPlayerResurrectedListener.
/// @origin d2rloader
/// @since 0.6.0
struct HostPlayerListener {
	/// The size in bytes. Set it to HostPlayerListenerSize.
	uint32_t           structSize;
	/// Listener flags. Set this field to zero.
	uint32_t           flags;
	/// The callback order. Higher values run first. Equal values run in plugin load order, then in registration order.
	int32_t            priority;
	/// Reserved. Set this field to zero.
	uint32_t           reserved;
	/// Combine the HostEventBit values of PlayerLoaded, PlayerJoined, PlayerResurrected, and PlayerLeaving.
	/// For registerPlayerResurrectedListener, use only HostEventBit(HostEventKind::PlayerResurrected).
	uint32_t           events;
	/// Reserved. Set this field to zero.
	uint32_t           reserved2;
	/// The function to call. It cannot be null.
	HostPlayerCallback callback;
	/// The pointer that D2RLoader gives to callback unchanged. It may be null.
	void*              userData;
};

/// Reports the end of client startup. D2RLoader fills it for the listener.
/// The event pointer is valid only until the listener returns.
/// @origin d2rloader
/// @since 0.6.0
struct StartupEvent {
	/// The size in bytes. D2RLoader sets it to StartupEventSize.
	uint32_t      structSize;
	/// Start-up event flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// StartupComplete.
	HostEventKind kind;
	/// Reserved. D2RLoader sets this field to zero.
	uint32_t      reserved;
};

/// Receives StartupComplete once for each listener.
///
/// The client marks startup complete when the title screen first opens or when it prepares a direct launch into a game.
/// D2RLoader calls the listener on the next client update, also for a listener that registers after startup.
/// A dedicated server (-server) does not send this notice.
/// @param context The context of the plugin that registered the listener.
/// @param event The notice. The event pointer is valid only during the call.
/// @param userData The pointer supplied in StartupListener. It may be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using StartupCallback = void(__cdecl*)(const PluginContext* context, const StartupEvent* event, void* userData) noexcept;

/// Describes a listener for the end of client startup. The plugin fills it and gives it to registerStartupListener.
/// @origin d2rloader
/// @since 0.6.0
struct StartupListener {
	/// The size in bytes. Set it to StartupListenerSize.
	uint32_t        structSize;
	/// Listener flags. Set this field to zero.
	uint32_t        flags;
	/// The callback order. Higher values run first. Equal values run in plugin load order, then in registration order.
	int32_t         priority;
	/// Reserved. Set this field to zero.
	uint32_t        reserved;
	/// The function to call. It cannot be null.
	StartupCallback callback;
	/// The pointer that D2RLoader gives to callback unchanged. It may be null.
	void*           userData;
};

inline constexpr uint32_t HostGameEventSize      = static_cast<uint32_t>(sizeof(HostGameEvent));
inline constexpr uint32_t HostGameListenerSize   = static_cast<uint32_t>(sizeof(HostGameListener));
inline constexpr uint32_t HostPlayerEventSize    = static_cast<uint32_t>(sizeof(HostPlayerEvent));
inline constexpr uint32_t HostPlayerListenerSize = static_cast<uint32_t>(sizeof(HostPlayerListener));
inline constexpr uint32_t StartupEventSize       = static_cast<uint32_t>(sizeof(StartupEvent));
inline constexpr uint32_t StartupListenerSize    = static_cast<uint32_t>(sizeof(StartupListener));

/// Reports the end of plugin loading. D2RLoader sends this notice before the game or server starts.
/// @origin d2rloader
/// @since 0.6.0
struct PluginLoadCompleteEvent {
	/// Size in bytes. D2RLoader sets it to PluginLoadCompleteEventSize.
	uint32_t      structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// PluginLoadComplete.
	HostEventKind kind;
	/// Reserved. D2RLoader sets this field to zero.
	uint32_t      reserved;
};

/// Receives the notice once on the thread that loaded the plugins. Use PluginCommunicationService.forEachPluginLoadResult
/// to read the final results here or later. This notice does not mean that a game or the UI is ready.
/// @param context The context of the plugin that registered the listener.
/// @param event The notice. The pointer is valid only during this call.
/// @param userData The pointer from PluginLoadCompleteListener. It can be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using PluginLoadCompleteCallback = void(__cdecl*)(const PluginContext* context, const PluginLoadCompleteEvent* event, void* userData) noexcept;

/// Describes a listener that the plugin supplies to registerPluginLoadCompleteListener.
/// @origin d2rloader
/// @since 0.6.0
struct PluginLoadCompleteListener {
	/// Size in bytes. Set it to PluginLoadCompleteListenerSize.
	uint32_t                   structSize;
	/// Listener flags. Set this field to zero.
	uint32_t                   flags;
	/// Higher values run first. Equal values run in plugin load order, then registration order.
	int32_t                    priority;
	/// Reserved. Set this field to zero.
	uint32_t                   reserved;
	/// The function to call. It cannot be null.
	PluginLoadCompleteCallback callback;
	/// D2RLoader passes this pointer to callback unchanged. It can be null.
	void*                      userData;
};

inline constexpr uint32_t PluginLoadCompleteEventSize    = static_cast<uint32_t>(sizeof(PluginLoadCompleteEvent));
inline constexpr uint32_t PluginLoadCompleteListenerSize = static_cast<uint32_t>(sizeof(PluginLoadCompleteListener));

/// Describes why the client removed its copy of a unit.
/// @origin d2rloader
/// @since 0.6.0
enum class UnitRemovalReason : uint32_t {
	/// The client removed the unit locally, or the host does not report removal reasons.
	Unknown    = 0,
	/// The host marked the removal as a loss of range. The unit can return with the same handle.
	OutOfRange = 1,
	/// A host that reports reasons sent an unmarked removal. The unit can still exist on the host.
	Gone       = 2,
};

/// Reports a unit that the client made from host data. D2RLoader fills this notice.
/// @origin d2rloader
/// @since 0.6.0
struct UnitAppearedEvent {
	/// The size in bytes. D2RLoader sets it to UnitAppearedEventSize.
	uint32_t   structSize;
	uint32_t   reserved;
	/// The handle of the new client copy. It resolves during the callback.
	UnitHandle unit;
};

/// Reports a unit that the client is about to unlink. D2RLoader fills this notice.
/// @origin d2rloader
/// @since 0.6.0
struct UnitRemovedEvent {
	/// The size in bytes. D2RLoader sets it to UnitRemovedEventSize.
	uint32_t          structSize;
	/// The reason for this removal. An unmarked range removal is Gone on a host that reports reasons.
	UnitRemovalReason reason;
	/// The handle of the client copy. It still resolves during the callback.
	UnitHandle        unit;
};

/// Receives a notice after the client applies a unit's creation data. Later state messages can still arrive separately.
/// @param context The context of the plugin that registered the listener.
/// @param event The notice. The pointer is valid only during the call.
/// @param userData The pointer supplied in UnitAppearedListener. It may be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using UnitAppearedCallback = void(__cdecl*)(const PluginContext* context, const UnitAppearedEvent* event, void* userData) noexcept;

/// Receives a notice before a client copy is unlinked. The listener cannot stop removal.
/// @param context The context of the plugin that registered the listener.
/// @param event The notice. The pointer is valid only during the call.
/// @param userData The pointer supplied in UnitRemovedListener. It may be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using UnitRemovedCallback = void(__cdecl*)(const PluginContext* context, const UnitRemovedEvent* event, void* userData) noexcept;

/// Describes a listener for client unit creation. The plugin fills it for registerUnitAppearedListener.
/// @origin d2rloader
/// @since 0.6.0
struct UnitAppearedListener {
	/// The size in bytes. Set it to UnitAppearedListenerSize.
	uint32_t             structSize;
	/// Listener flags. Set this field to zero.
	uint32_t             flags;
	/// Higher values run first. Ties use plugin load order, then registration order.
	int32_t              priority;
	/// Set this field to zero.
	uint32_t             reserved;
	/// The function to call. It cannot be null.
	UnitAppearedCallback callback;
	/// The pointer D2RLoader gives to the callback. It may be null.
	void*                userData;
};

/// Describes a listener for client unit removal. The plugin fills it for registerUnitRemovedListener.
/// @origin d2rloader
/// @since 0.6.0
struct UnitRemovedListener {
	/// The size in bytes. Set it to UnitRemovedListenerSize.
	uint32_t            structSize;
	/// Listener flags. Set this field to zero.
	uint32_t            flags;
	/// Higher values run first. Ties use plugin load order, then registration order.
	int32_t             priority;
	/// Set this field to zero.
	uint32_t            reserved;
	/// The function to call. It cannot be null.
	UnitRemovedCallback callback;
	/// The pointer D2RLoader gives to the callback. It may be null.
	void*               userData;
};

/// Identifies the stock drop of a monster death.
/// @origin d2rloader
/// @since 0.6.0
enum class MonsterDropSource : uint32_t {
	/// The ordinary death drop.
	Normal   = 0,
	/// The extra drop of the last Colossal monster.
	Colossal = 1,
};

/// Selects whether the stock death drop runs.
/// @origin d2rloader
/// @since 0.6.0
enum class MonsterDropAction : uint32_t {
	/// Run the native drop.
	Native = 0,
	/// Skip this drop. The death notice and other death effects still run.
	Skip   = 1,
};

/// Holds the context and editable action for a monster death drop. D2RLoader fills the event.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterDropEvent {
	/// The size in bytes. D2RLoader sets it to MonsterDropEventSize.
	uint32_t          structSize;
	/// The kind of death drop. A listener cannot change it.
	MonsterDropSource source;
	/// The action for this drop. It starts at Native. Use only Native or Skip.
	MonsterDropAction action;
	uint32_t          reserved;
	/// The monster that died.
	UnitHandle        monster;
	/// The unit that killed the monster, or InvalidUnitHandle when unknown.
	UnitHandle        killer;
	/// The player the game credits with the drop, or InvalidUnitHandle if there is no player.
	UnitHandle        creditedPlayer;
	/// The same hit ID as the CombatService killed notice. Combat::NoHitId when no tracked hit caused the death.
	uint64_t          hitId;
};

/// Decides whether one stock monster death drop runs. Change only action.
/// @param context The context of the plugin that registered the listener.
/// @param event The decision. The pointer is valid only during the call.
/// @param userData The pointer supplied in MonsterDropListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using MonsterDropCallback = void(__cdecl*)(const PluginContext* context, MonsterDropEvent* event, void* userData) noexcept;

/// Describes a listener for monster death drops. The plugin fills it for registerMonsterDropListener.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterDropListener {
	/// The size in bytes. Set it to MonsterDropListenerSize.
	uint32_t            structSize;
	/// Listener flags. Set this field to zero.
	uint32_t            flags;
	/// Higher values run first. Ties use plugin load order, then registration order.
	int32_t             priority;
	/// Set this field to zero.
	uint32_t            reserved;
	/// The function to call. It cannot be null.
	MonsterDropCallback callback;
	/// The pointer D2RLoader gives to the callback. It may be null.
	void*               userData;
};

inline constexpr uint32_t UnitAppearedEventSize    = static_cast<uint32_t>(sizeof(UnitAppearedEvent));
inline constexpr uint32_t UnitAppearedListenerSize = static_cast<uint32_t>(sizeof(UnitAppearedListener));
inline constexpr uint32_t UnitRemovedEventSize     = static_cast<uint32_t>(sizeof(UnitRemovedEvent));
inline constexpr uint32_t UnitRemovedListenerSize  = static_cast<uint32_t>(sizeof(UnitRemovedListener));
inline constexpr uint32_t MonsterDropEventSize     = static_cast<uint32_t>(sizeof(MonsterDropEvent));
inline constexpr uint32_t MonsterDropListenerSize  = static_cast<uint32_t>(sizeof(MonsterDropListener));

inline constexpr uint32_t DataTablesLoadedEventSize            = static_cast<uint32_t>(sizeof(DataTablesLoadedEvent));
inline constexpr uint32_t DataTablesLoadedEventRequiredSize    = static_cast<uint32_t>(offsetof(DataTablesLoadedEvent, revision) + sizeof(uint64_t));
inline constexpr uint32_t DataTablesLoadedListenerSize         = static_cast<uint32_t>(sizeof(DataTablesLoadedListener));
inline constexpr uint32_t DataTablesLoadedListenerRequiredSize = static_cast<uint32_t>(offsetof(DataTablesLoadedListener, userData) + sizeof(void*));
inline constexpr uint32_t GameplayEventSize                    = static_cast<uint32_t>(sizeof(GameplayEvent));
inline constexpr uint32_t GameplayEventRequiredSize            = GameplayEventSize;
inline constexpr uint32_t GameplayEventListenerSize            = static_cast<uint32_t>(sizeof(GameplayEventListener));
inline constexpr uint32_t GameplayEventListenerRequiredSize    = GameplayEventListenerSize;
inline constexpr uint32_t MonsterDeathEventSize                = static_cast<uint32_t>(sizeof(MonsterDeathEvent));
inline constexpr uint32_t MonsterDeathEventRequiredSize        = MonsterDeathEventSize;
inline constexpr uint32_t MonsterDeathListenerSize             = static_cast<uint32_t>(sizeof(MonsterDeathListener));
inline constexpr uint32_t MonsterDeathListenerRequiredSize     = MonsterDeathListenerSize;
inline constexpr uint32_t CharacterCreatedEventSize            = static_cast<uint32_t>(sizeof(CharacterCreatedEvent));
inline constexpr uint32_t CharacterCreatedEventRequiredSize    = CharacterCreatedEventSize;
inline constexpr uint32_t CharacterCreatedListenerSize         = static_cast<uint32_t>(sizeof(CharacterCreatedListener));
inline constexpr uint32_t CharacterCreatedListenerRequiredSize = CharacterCreatedListenerSize;

inline auto HasDataTablesLoadedEventField(const DataTablesLoadedEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasDataTablesLoadedListenerField(const DataTablesLoadedListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

inline auto HasGameplayEventField(const GameplayEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasGameplayEventListenerField(const GameplayEventListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

inline auto HasMonsterDeathEventField(const MonsterDeathEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasMonsterDeathListenerField(const MonsterDeathListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

inline auto HasCharacterCreatedEventField(const CharacterCreatedEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasCharacterCreatedListenerField(const CharacterCreatedListener* listener, uint32_t fieldEndOffset) noexcept -> bool {
	return listener != nullptr && listener->structSize >= fieldEndOffset;
}

using RegisterDataTablesLoadedListenerFn   = Result(__cdecl*)(const PluginContext* context, const DataTablesLoadedListener* listener, ListenerHandle* handle) noexcept;
using UnregisterDataTablesLoadedListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterGameplayEventListenerFn      = Result(__cdecl*)(const PluginContext* context, const GameplayEventListener* listener, ListenerHandle* handle) noexcept;
using UnregisterGameplayEventListenerFn    = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterMonsterDeathListenerFn       = Result(__cdecl*)(const PluginContext* context, const MonsterDeathListener* listener, ListenerHandle* handle) noexcept;
using UnregisterMonsterDeathListenerFn     = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterCharacterCreatedListenerFn   = Result(__cdecl*)(const PluginContext* context, const CharacterCreatedListener* listener, ListenerHandle* handle) noexcept;
using UnregisterCharacterCreatedListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterHostGameListenerFn           = Result(__cdecl*)(const PluginContext* context, const HostGameListener* listener, ListenerHandle* handle) noexcept;
using RegisterHostPlayerListenerFn         = Result(__cdecl*)(const PluginContext* context, const HostPlayerListener* listener, ListenerHandle* handle) noexcept;
using UnregisterListenerFn                 = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterStartupListenerFn            = Result(__cdecl*)(const PluginContext* context, const StartupListener* listener, ListenerHandle* handle) noexcept;
using RegisterUnitAppearedListenerFn       = Result(__cdecl*)(const PluginContext* context, const UnitAppearedListener* listener, ListenerHandle* handle) noexcept;
using RegisterUnitRemovedListenerFn        = Result(__cdecl*)(const PluginContext* context, const UnitRemovedListener* listener, ListenerHandle* handle) noexcept;
using RegisterMonsterDropListenerFn        = Result(__cdecl*)(const PluginContext* context, const MonsterDropListener* listener, ListenerHandle* handle) noexcept;
using RegisterPluginLoadCompleteListenerFn = Result(__cdecl*)(const PluginContext* context, const PluginLoadCompleteListener* listener, ListenerHandle* handle) noexcept;

static_assert(sizeof(HostEventKind) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<HostGameEvent> && std::is_trivially_copyable_v<HostGameEvent>);
static_assert(std::is_standard_layout_v<HostGameListener> && std::is_trivially_copyable_v<HostGameListener>);
static_assert(std::is_standard_layout_v<HostPlayerEvent> && std::is_trivially_copyable_v<HostPlayerEvent>);
static_assert(std::is_standard_layout_v<HostPlayerListener> && std::is_trivially_copyable_v<HostPlayerListener>);
static_assert(std::is_standard_layout_v<StartupEvent> && std::is_trivially_copyable_v<StartupEvent>);
static_assert(std::is_standard_layout_v<StartupListener> && std::is_trivially_copyable_v<StartupListener>);
static_assert(offsetof(HostGameEvent, kind) == 8);
static_assert(offsetof(HostGameEvent, generation) == 16);
static_assert(offsetof(HostGameEvent, difficulty) == 24);
static_assert(offsetof(HostGameEvent, sessionFlags) == 28);
static_assert(sizeof(HostGameEvent) == 32);
static_assert(offsetof(HostGameListener, priority) == 8);
static_assert(offsetof(HostGameListener, events) == 16);
static_assert(offsetof(HostGameListener, callback) == 24);
static_assert(offsetof(HostGameListener, userData) == 32);
static_assert(sizeof(HostGameListener) == 40);
static_assert(offsetof(HostPlayerEvent, kind) == 8);
static_assert(offsetof(HostPlayerEvent, clientId) == 12);
static_assert(offsetof(HostPlayerEvent, generation) == 16);
static_assert(offsetof(HostPlayerEvent, player) == 24);
static_assert(offsetof(HostPlayerEvent, unit) == 32);
static_assert(sizeof(HostPlayerEvent) == 40);
static_assert(offsetof(HostPlayerListener, events) == 16);
static_assert(offsetof(HostPlayerListener, callback) == 24);
static_assert(sizeof(HostPlayerListener) == 40);
static_assert(offsetof(StartupEvent, kind) == 8);
static_assert(sizeof(StartupEvent) == 16);
static_assert(offsetof(StartupListener, priority) == 8);
static_assert(offsetof(StartupListener, callback) == 16);
static_assert(offsetof(StartupListener, userData) == 24);
static_assert(sizeof(StartupListener) == 32);
static_assert(std::is_standard_layout_v<PluginLoadCompleteEvent> && std::is_trivially_copyable_v<PluginLoadCompleteEvent>);
static_assert(offsetof(PluginLoadCompleteEvent, structSize) == 0);
static_assert(offsetof(PluginLoadCompleteEvent, flags) == 4);
static_assert(offsetof(PluginLoadCompleteEvent, kind) == 8);
static_assert(offsetof(PluginLoadCompleteEvent, reserved) == 12);
static_assert(PluginLoadCompleteEventSize == 16);
static_assert(std::is_standard_layout_v<PluginLoadCompleteListener> && std::is_trivially_copyable_v<PluginLoadCompleteListener>);
static_assert(offsetof(PluginLoadCompleteListener, structSize) == 0);
static_assert(offsetof(PluginLoadCompleteListener, flags) == 4);
static_assert(offsetof(PluginLoadCompleteListener, priority) == 8);
static_assert(offsetof(PluginLoadCompleteListener, reserved) == 12);
static_assert(offsetof(PluginLoadCompleteListener, callback) == 16);
static_assert(offsetof(PluginLoadCompleteListener, userData) == 24);
static_assert(PluginLoadCompleteListenerSize == 32);

static_assert(sizeof(ListenerHandle) == sizeof(uint64_t));
static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(GameplayEventKind) == sizeof(uint32_t));
static_assert(sizeof(UnitType) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<DataTablesLoadedEvent>);
static_assert(std::is_trivially_copyable_v<DataTablesLoadedEvent>);
static_assert(std::is_standard_layout_v<DataTablesLoadedListener>);
static_assert(std::is_trivially_copyable_v<DataTablesLoadedListener>);
static_assert(std::is_standard_layout_v<GameplayEvent> && std::is_trivially_copyable_v<GameplayEvent>);
static_assert(std::is_standard_layout_v<GameplayEventListener> && std::is_trivially_copyable_v<GameplayEventListener>);
static_assert(std::is_standard_layout_v<UnitIdentity> && std::is_trivially_copyable_v<UnitIdentity>);
static_assert(std::is_standard_layout_v<MonsterDeathEvent> && std::is_trivially_copyable_v<MonsterDeathEvent>);
static_assert(std::is_standard_layout_v<MonsterDeathListener> && std::is_trivially_copyable_v<MonsterDeathListener>);
static_assert(offsetof(DataTablesLoadedEvent, structSize) == 0);
static_assert(offsetof(DataTablesLoadedEvent, flags) == 4);
static_assert(offsetof(DataTablesLoadedEvent, revision) == 8);
static_assert(DataTablesLoadedEventRequiredSize == 16);
static_assert(sizeof(DataTablesLoadedEvent) == 16);
static_assert(offsetof(DataTablesLoadedListener, structSize) == 0);
static_assert(offsetof(DataTablesLoadedListener, flags) == 4);
static_assert(offsetof(DataTablesLoadedListener, callback) == 8);
static_assert(offsetof(DataTablesLoadedListener, userData) == 16);
static_assert(DataTablesLoadedListenerRequiredSize == 24);
static_assert(sizeof(DataTablesLoadedListener) == 24);
static_assert(sizeof(GameplayEvent) == 40);
static_assert(sizeof(GameplayEventListener) == 32);
static_assert(sizeof(UnitIdentity) == 16);
static_assert(offsetof(MonsterDeathEvent, monster) == 24);
static_assert(offsetof(MonsterDeathEvent, killer) == 40);
static_assert(sizeof(MonsterDeathEvent) == 56);
static_assert(sizeof(MonsterDeathListener) == 24);
static_assert(std::is_standard_layout_v<CharacterCreatedEvent> && std::is_trivially_copyable_v<CharacterCreatedEvent>);
static_assert(std::is_standard_layout_v<CharacterCreatedListener> && std::is_trivially_copyable_v<CharacterCreatedListener>);
static_assert(offsetof(CharacterCreatedEvent, player) == 8);
static_assert(offsetof(CharacterCreatedEvent, playerId) == 16);
static_assert(offsetof(CharacterCreatedEvent, classId) == 20);
static_assert(offsetof(CharacterCreatedEvent, level) == 24);
static_assert(sizeof(CharacterCreatedEvent) == 32);
static_assert(sizeof(CharacterCreatedListener) == 24);

}

// The character-created functions are optional. Check them with
// HasLifecycleServiceField(service, LifecycleServiceCharacterCreatedFieldEnd).
struct LifecycleService {
	static constexpr ServiceId Id         = ServiceId::Lifecycle;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                        serviceSize;
	uint32_t                                        serviceVersion;
	/// Registers a listener for each completed data-table load, including reloads.
	///
	/// D2RLoader calls listeners in registration order on the thread that loads the tables, after it loads stock and
	/// plugin tables and finishes its processing. Keep the callback short, and check the state of each custom table
	/// that you own. You can register more than one listener. D2RLoader removes the listeners when the plugin unloads.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval Busy The plugin is already active.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// DataTablesLoadedListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side shared
	/// @thread any
	/// @when load
	/// @since 0.2.0
	Lifecycle::RegisterDataTablesLoadedListenerFn   registerDataTablesLoadedListener;
	/// Removes a data-table load listener owned by the calling plugin.
	///
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerDataTablesLoadedListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered data-table load listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Lifecycle::UnregisterDataTablesLoadedListenerFn unregisterDataTablesLoadedListener;
	/// Registers a listener for one kind of local gameplay event.
	///
	/// Events cover joining and leaving a game, local player readiness, changes to act, area, town status, and character
	/// level, quest completion, and resurrection. GameplayEventKind and GameplayEvent describe each event and its values.
	///
	/// D2RLoader calls listeners in registration order. Register a listener for each kind that you need.
	/// D2RLoader removes the listeners when the plugin unloads.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description, including the event kind. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero, or kind is not supported.
	/// @retval Busy The plugin is already active.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// GameplayEventListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side client
	/// @thread any
	/// @when load
	/// @since 0.2.0
	Lifecycle::RegisterGameplayEventListenerFn      registerGameplayEventListener;
	/// Removes a gameplay listener owned by the calling plugin.
	///
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerGameplayEventListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered gameplay listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Lifecycle::UnregisterGameplayEventListenerFn    unregisterGameplayEventListener;
	/// Registers a listener for monster deaths after D2R processes the normal drop.
	///
	/// Use the callback only to observe the death, and return quickly. The event has copies of the game ID, level ID,
	/// monster identity, and direct killer identity. D2RLoader removes the listener when the plugin unloads.
	/// A fault logs the plugin name. The third fault removes the listener.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval Busy The plugin is already active.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// MonsterDeathListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side server
	/// @thread any
	/// @when load
	/// @since 0.3.0
	Lifecycle::RegisterMonsterDeathListenerFn       registerMonsterDeathListener;
	/// Removes a monster-death listener owned by the calling plugin.
	///
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerMonsterDeathListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered monster-death listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Lifecycle::UnregisterMonsterDeathListenerFn     unregisterMonsterDeathListener;
	/// Registers a listener for the creation of a new character. Loading an existing character does not send this event.
	///
	/// D2RLoader calls the listener after D2R gives the character its charstats.txt start items and before the first
	/// save. Use the player handle of the event with ItemService during the callback to give more start items.
	/// Item changes, including quantity and durability changes from InventoryService, reach the client when the
	/// character joins. The character has no room yet, so an item with a Ground destination returns Unavailable.
	/// D2RLoader removes the listener when the plugin unloads.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval Busy The plugin is already active.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize in bytes is below
	/// CharacterCreatedListenerRequiredSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side server
	/// @thread any
	/// @when load
	/// @since 0.4.0
	Lifecycle::RegisterCharacterCreatedListenerFn   registerCharacterCreatedListener;
	/// Removes a character-created listener owned by the calling plugin.
	///
	/// The call waits for running callbacks to finish. A callback can remove its own listener without waiting.
	/// @param context The non-null plugin context.
	/// @param handle The handle returned by registerCharacterCreatedListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a registered character-created listener.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Lifecycle::UnregisterCharacterCreatedListenerFn unregisterCharacterCreatedListener;
	/// Registers a listener for the start and the end of a host game.
	///
	/// HostGameStarted runs on the host game thread after the game is ready and before the first player enters.
	/// HostGameEnding runs before the game is destroyed, while its units are valid. Make the state of a game in the first
	/// notice and remove it in the second. HostGameEvent::generation identifies the game.
	///
	/// The registration succeeds on each side. On a joined TCP/IP client the listener never runs. A registration at load
	/// starts when the plugin becomes active. D2RLoader removes the listener when the plugin unloads. A fault in the
	/// listener writes a log line, and D2RLoader removes the listener after its third fault.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero, or events is zero or has a bit of another notice.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize is below HostGameListenerSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterHostGameListenerFn           registerHostGameListener;
	/// Registers a listener for the players of the host game.
	///
	/// Select one or more notices: PlayerLoaded, PlayerJoined, PlayerResurrected, and PlayerLeaving. HostEventKind describes
	/// each notice. D2RLoader calls the listener on the host game thread in host scope, for the local player and for each
	/// TCP/IP player. The player handle and the unit handle of the event work during the callback. The notices cannot
	/// stop the join. The CharacterCreated notice of registerCharacterCreatedListener does not change.
	///
	/// The registration succeeds on each side. On a joined TCP/IP client the listener never runs. A registration at load
	/// starts when the plugin becomes active. D2RLoader removes the listener when the plugin unloads. A fault in the
	/// listener writes a log line, and D2RLoader removes the listener after its third fault.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero, or events is zero or contains a bit outside the four
	/// host player notices.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize is below HostPlayerListenerSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterHostPlayerListenerFn         registerHostPlayerListener;
	/// Removes a listener registered in this part of LifecycleService by the calling plugin.
	///
	/// The call waits for a running call of the listener on another thread. A listener can remove itself without waiting.
	/// A plugin can also remove a listener when its phase is Faulted or Closing.
	/// @param context The non-null plugin context.
	/// @param handle A handle from a lifecycle registration that uses this removal function.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound The handle does not name a listener that uses this removal function.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not get access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an internal exception during removal.
	/// @retval CallbackFault A structured exception occurred during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::UnregisterListenerFn                 unregisterListener;
	/// Registers a listener for StartupComplete on the client.
	///
	/// The listener runs once on the next client update after the title screen first opens or the client prepares a
	/// direct launch into a game. A late listener runs on the next client update after registration. D2RLoader removes
	/// the listener after the notice or when the plugin unloads. It logs a fault in the listener.
	///
	/// A dedicated server (-server) does not send StartupComplete. Plugin discovery ends with a separate notice.
	/// Neither notice means that a server is running. For the start of a host game, use registerHostGameListener.
	/// @param context The non-null plugin context.
	/// @param listener A non-null pointer to the listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize is below StartupListenerSize.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterStartupListenerFn            registerStartupListener;
	/// Registers a notice that runs on the client thread after it applies a unit's creation message.
	///
	/// The first monster message includes the life ratio, modifiers, and inline stats that the game sends.
	/// Later state messages still arrive separately. A fault logs the plugin name and the third fault removes the listener.
	/// Remove the listener with unregisterListener.
	/// @param context The non-null plugin context.
	/// @param listener The non-null listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize is below UnitAppearedListenerSize.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterUnitAppearedListenerFn       registerUnitAppearedListener;
	/// Registers a notice that runs on the client thread before it unlinks its copy of a unit.
	///
	/// UnitRemovalReason explains how to interpret the reason. A fault logs the plugin name and the third fault removes
	/// the listener. Remove the listener with unregisterListener.
	/// @param context The non-null plugin context.
	/// @param listener The non-null listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize is below UnitRemovedListenerSize.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterUnitRemovedListenerFn        registerUnitRemovedListener;
	/// Registers a decision on the host game thread before a monster death drop.
	///
	/// The Normal decision runs before MonsterDeathEvent. The Colossal decision runs after that notice. Skip stops
	/// the corresponding drop, including a quest roll of that death. The notice and independent death effects still run.
	/// A plugin exception or an action other than Native or Skip counts as one fault for this registration. D2RLoader
	/// logs the plugin name and restores Native even if an earlier listener chose Skip. Later listeners can still change
	/// the action. The third fault removes this registration, including any combination of these two kinds of fault.
	/// Remove it with unregisterListener.
	/// @param context The non-null plugin context.
	/// @param listener The non-null listener description. userData may be null.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize is below MonsterDropListenerSize.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterMonsterDropListenerFn        registerMonsterDropListener;

	/// Registers a notice after a dead player restarts in town and the game restores both hand skills.
	///
	/// This is the same notice as PlayerResurrected in registerHostPlayerListener. To receive other host player notices
	/// with the same registration, use registerHostPlayerListener. D2RLoader logs a fault in the listener and removes the
	/// listener after its third fault.
	/// @param context The non-null plugin context.
	/// @param listener A HostPlayerListener with events set to HostEventBit(HostEventKind::PlayerResurrected).
	/// @param handle A non-null pointer that receives the handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval InvalidArgument A pointer argument or callback is null, structSize is below HostPlayerListenerSize, or
	/// events does not contain exactly the PlayerResurrected bit.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval Unavailable An internal exception prevented registration.
	/// @retval CallbackFault A fault occurred during the call, for example when D2RLoader read listener or wrote handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterHostPlayerListenerFn         registerPlayerResurrectedListener;
	/// Registers a one-time notice when D2RLoader finishes the plugin load pass on a client or dedicated server.
	///
	/// Register in D2RLoaderLoadPlugin or while active before the notice. A listener starts when its plugin becomes
	/// active. Use unregisterListener to cancel it. D2RLoader skips inactive owners. It logs the first listener fault
	/// per plugin and continues. It removes each listener after delivery or on unload. There is no replay.
	/// For a late query, use PluginCommunicationService.forEachPluginLoadResult.
	/// @param context The non-null plugin context.
	/// @param listener The non-null listener description. D2RLoader copies it.
	/// @param handle A non-null pointer that receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote the handle.
	/// @retval Busy The notice has already started or finished.
	/// @retval InvalidArgument A pointer argument or callback is null, or structSize is below PluginLoadCompleteListenerSize.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval CallbackFault D2RLoader could not read listener or write handle.
	/// @retval Unavailable An internal exception prevented registration.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Lifecycle::RegisterPluginLoadCompleteListenerFn registerPluginLoadCompleteListener;
};

inline constexpr uint32_t LifecycleServiceSize         = static_cast<uint32_t>(sizeof(LifecycleService));
inline constexpr uint32_t LifecycleServiceRequiredSize = static_cast<uint32_t>(offsetof(LifecycleService, unregisterMonsterDeathListener) + sizeof(Lifecycle::UnregisterMonsterDeathListenerFn));
inline constexpr uint32_t LifecycleServiceCharacterCreatedFieldEnd
    = static_cast<uint32_t>(offsetof(LifecycleService, unregisterCharacterCreatedListener) + sizeof(Lifecycle::UnregisterCharacterCreatedListenerFn));
inline constexpr uint32_t LifecycleServiceRegisterHostGameListenerFieldEnd
    = static_cast<uint32_t>(offsetof(LifecycleService, registerHostGameListener) + sizeof(Lifecycle::RegisterHostGameListenerFn));
inline constexpr uint32_t LifecycleServiceRegisterHostPlayerListenerFieldEnd
    = static_cast<uint32_t>(offsetof(LifecycleService, registerHostPlayerListener) + sizeof(Lifecycle::RegisterHostPlayerListenerFn));
inline constexpr uint32_t LifecycleServiceUnregisterListenerFieldEnd      = static_cast<uint32_t>(offsetof(LifecycleService, unregisterListener) + sizeof(Lifecycle::UnregisterListenerFn));
inline constexpr uint32_t LifecycleServiceRegisterStartupListenerFieldEnd = static_cast<uint32_t>(offsetof(LifecycleService, registerStartupListener) + sizeof(Lifecycle::RegisterStartupListenerFn));
inline constexpr uint32_t LifecycleServiceRegisterUnitAppearedListenerFieldEnd
    = static_cast<uint32_t>(offsetof(LifecycleService, registerUnitAppearedListener) + sizeof(Lifecycle::RegisterUnitAppearedListenerFn));
inline constexpr uint32_t LifecycleServiceRegisterUnitRemovedListenerFieldEnd
    = static_cast<uint32_t>(offsetof(LifecycleService, registerUnitRemovedListener) + sizeof(Lifecycle::RegisterUnitRemovedListenerFn));
inline constexpr uint32_t LifecycleServiceRegisterMonsterDropListenerFieldEnd
    = static_cast<uint32_t>(offsetof(LifecycleService, registerMonsterDropListener) + sizeof(Lifecycle::RegisterMonsterDropListenerFn));

inline auto HasLifecycleServiceField(const LifecycleService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == LifecycleService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<LifecycleService>);
static_assert(std::is_trivially_copyable_v<LifecycleService>);
static_assert(offsetof(LifecycleService, serviceSize) == 0);
static_assert(offsetof(LifecycleService, serviceVersion) == 4);
static_assert(offsetof(LifecycleService, registerDataTablesLoadedListener) == 8);
static_assert(offsetof(LifecycleService, unregisterDataTablesLoadedListener) == 16);
static_assert(offsetof(LifecycleService, registerGameplayEventListener) == 24);
static_assert(offsetof(LifecycleService, unregisterGameplayEventListener) == 32);
static_assert(offsetof(LifecycleService, registerMonsterDeathListener) == 40);
static_assert(offsetof(LifecycleService, unregisterMonsterDeathListener) == 48);
static_assert(offsetof(LifecycleService, registerCharacterCreatedListener) == 56);
static_assert(offsetof(LifecycleService, unregisterCharacterCreatedListener) == 64);
static_assert(LifecycleServiceRequiredSize == 56);
static_assert(LifecycleServiceCharacterCreatedFieldEnd == 72);
static_assert(offsetof(LifecycleService, registerHostGameListener) == 72);
static_assert(offsetof(LifecycleService, registerHostPlayerListener) == 80);
static_assert(offsetof(LifecycleService, unregisterListener) == 88);
static_assert(offsetof(LifecycleService, registerStartupListener) == 96);
static_assert(LifecycleServiceRegisterHostGameListenerFieldEnd == 80);
static_assert(LifecycleServiceRegisterHostPlayerListenerFieldEnd == 88);
static_assert(LifecycleServiceUnregisterListenerFieldEnd == 96);
static_assert(LifecycleServiceRegisterStartupListenerFieldEnd == 104);
static_assert(offsetof(LifecycleService, registerUnitAppearedListener) == 104);
static_assert(offsetof(LifecycleService, registerUnitRemovedListener) == 112);
static_assert(offsetof(LifecycleService, registerMonsterDropListener) == 120);
static_assert(LifecycleServiceRegisterUnitAppearedListenerFieldEnd == 112);
static_assert(LifecycleServiceRegisterUnitRemovedListenerFieldEnd == 120);
static_assert(LifecycleServiceRegisterMonsterDropListenerFieldEnd == 128);
inline constexpr uint32_t LifecycleServiceRegisterPlayerResurrectedListenerFieldEnd = offsetof(LifecycleService, registerPlayerResurrectedListener) + sizeof(Lifecycle::RegisterHostPlayerListenerFn);
inline constexpr uint32_t LifecycleServiceRegisterPluginLoadCompleteListenerFieldEnd
    = offsetof(LifecycleService, registerPluginLoadCompleteListener) + sizeof(Lifecycle::RegisterPluginLoadCompleteListenerFn);
static_assert(offsetof(LifecycleService, registerPluginLoadCompleteListener) == 136);
static_assert(LifecycleServiceRegisterPluginLoadCompleteListenerFieldEnd == 144);
static_assert(sizeof(LifecycleService) == 144);

}
