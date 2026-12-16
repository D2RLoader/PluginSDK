#pragma once

#include "encounters.h"
#include "handles.h"
#include "services.h"
#include "units.h"

#include <cstddef>
#include <cstdint>

namespace D2RL {

struct PluginContext;

namespace World {

/// Reports the result of a WorldService call or decision.
/// @origin d2rloader
/// @since 0.6.0
using Result = Encounters::Result;
/// Identifies one typed listener. WorldService and EncounterService share listener handles, but not provider handles.
/// @origin d2rloader
/// @since 0.6.0
using ListenerHandle = Encounters::ListenerHandle;

/// A point in world subtiles.
/// @origin d2rloader
/// @since 0.6.0
struct Point {
	/// The horizontal coordinate.
	int32_t x;
	/// The vertical coordinate.
	int32_t y;
};

/// Identifies an active room by its level and origin in the current game copy.
/// @origin d2rloader
/// @since 0.6.0
struct RoomId {
	/// The loaded level ID.
	uint32_t levelId;
	/// The origin in world subtiles.
	Point origin;
};

/// A copy of the current room's identity and half-open bounds.
/// @origin d2rloader
/// @since 0.6.0
struct RoomInfo {
	/// The size in bytes. Set it to RoomInfoSize before getUnitRoom.
	uint32_t structSize;
	/// The room's identity while it is active.
	RoomId id;
	/// The width in subtiles.
	uint32_t width;
	/// The height in subtiles.
	uint32_t height;
	/// True if the game treats the level as a town.
	bool town;
	uint8_t reserved[3];
};

/// Visits one room from the native neighbor list.
/// @param context The plugin context.
/// @param room The copied room information. It is valid during the callback.
/// @param userData The pointer supplied to the visit.
/// @retval Continue Visits the next room if one remains.
/// @retval Stop Ends the visit successfully.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using RoomCallback = Units::Visit(__cdecl*)(const PluginContext* context, const RoomInfo* room, void* userData) noexcept;

inline constexpr uint32_t RoomInfoSize = sizeof(RoomInfo);

using GetUnitRoomFn = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, RoomInfo* room) noexcept;
using ForEachNearbyRoomFn = Result(__cdecl*)(const PluginContext* context, const RoomId* room, RoomCallback callback, void* userData, uint32_t* count) noexcept;
using ForEachUnitInRoomFn = Result(__cdecl*)(const PluginContext* context, const RoomId* room, uint32_t typeMask, Units::UnitCallback callback, void* userData, uint32_t* count) noexcept;
using FindFreeTileFn = Result(__cdecl*)(const PluginContext* context, uint32_t levelId, const Point* point, uint32_t size, Point* result) noexcept;
using MovePlayerToLevelFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t levelId, const Point* point) noexcept;
using RevealLevelMapFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t levelId) noexcept;

/// Requests a pair of linked portals with stock placement.
/// @origin d2rloader
/// @since 0.6.0
struct PortalRequest {
	/// The size in bytes. Set it to PortalRequestSize.
	uint32_t structSize;
	/// The level of the first portal. That level must have an active room at source.
	uint32_t sourceLevel;
	/// The starting point of the placement search.
	Point source;
	/// The destination level, in the same act.
	uint32_t destinationLevel;
	uint32_t reserved;
	/// The host player who owns a town portal, or InvalidUnitHandle for an unowned pair.
	UnitHandle owner;
};

/// Holds the linked portals after a successful call.
/// @origin d2rloader
/// @since 0.6.0
struct PortalResult {
	/// The size in bytes. Set it to PortalResultSize.
	uint32_t structSize;
	uint32_t reserved;
	/// The portal near the supplied point.
	UnitHandle source;
	/// The portal at the stock destination.
	UnitHandle destination;
};

inline constexpr uint32_t PortalRequestSize = sizeof(PortalRequest);
inline constexpr uint32_t PortalResultSize = sizeof(PortalResult);
using OpenPortalFn = Result(__cdecl*)(const PluginContext* context, const PortalRequest* request, PortalResult* result) noexcept;
using IsWaypointActiveFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t levelId, bool* active) noexcept;
using ActivateWaypointFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t levelId) noexcept;

/// Reports that the host finished generating a level layout.
/// @origin d2rloader
/// @since 0.6.0
struct LevelGeneratedEvent {
	/// The size in bytes. D2RLoader sets it to LevelGeneratedEventSize.
	uint32_t structSize;
	/// The level whose layout exists. Its rooms need not be active yet.
	uint32_t levelId;
};

/// Receives a copy of a newly generated layout's identity.
/// @param context The plugin context.
/// @param event The generated level. The pointer is valid during the callback.
/// @param userData The pointer supplied at registration.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using LevelGeneratedCallback = void(__cdecl*)(const PluginContext* context, const LevelGeneratedEvent* event, void* userData) noexcept;

/// Registers a callback after the host generates a level layout.
/// @origin d2rloader
/// @since 0.6.0
struct LevelGeneratedListenerRegistration {
	/// The size in bytes. Set it to LevelGeneratedListenerRegistrationSize.
	uint32_t structSize;
	/// Set to zero.
	uint32_t flags;
	/// Higher priorities run first.
	int32_t priority;
	uint32_t reserved;
	/// The notice callback.
	LevelGeneratedCallback callback;
	/// The pointer supplied to the callback.
	void* userData;
};

inline constexpr uint32_t LevelGeneratedEventSize = sizeof(LevelGeneratedEvent);
inline constexpr uint32_t LevelGeneratedListenerRegistrationSize = sizeof(LevelGeneratedListenerRegistration);
using RegisterLevelGeneratedListenerFn = Result(__cdecl*)(const PluginContext* context, const LevelGeneratedListenerRegistration* registration, ListenerHandle* handle) noexcept;

/// Tells a listener which route is about to move a player to a level.
/// @origin d2rloader
/// @since 0.6.0
enum class LevelEntrySource : uint32_t {
	/// A level exit such as a stair or door.
	Exit = 0,
	/// A linked portal.
	Portal = 1,
	/// A player town portal.
	TownPortal = 2,
	/// A waypoint travel request.
	Waypoint = 3,
	/// A WorldService action.
	Plugin = 4,
};

/// The pending level change, copied for the listener.
/// @origin d2rloader
/// @since 0.6.0
struct LevelEntryEvent {
	/// The size in bytes. D2RLoader sets it to LevelEntryEventSize.
	uint32_t structSize;
	/// The route that attempts the level change.
	LevelEntrySource source;
	/// The host player's unit handle.
	UnitHandle player;
	/// The current level of the player.
	uint32_t fromLevel;
	/// The selected destination level.
	uint32_t toLevel;
};

/// Selects whether the host permits the move to the new level.
/// @origin d2rloader
/// @since 0.6.0
enum class LevelEntryAction : uint32_t {
	/// Continues on the native path.
	Native = 0,
	/// Stops the move.
	Deny = 1,
};

/// Holds the choice for a level change before the host commits it.
/// @origin d2rloader
/// @since 0.6.0
struct LevelEntryDecision {
	/// The size in bytes. D2RLoader sets it to LevelEntryDecisionSize.
	uint32_t structSize;
	/// The current choice for this move.
	LevelEntryAction action;
};

inline constexpr uint32_t LevelEntryDecisionSize = sizeof(LevelEntryDecision);

/// Gives a plugin the pending move before the player changes levels.
/// @param context The plugin context.
/// @param event The pending level change. It is valid during the callback.
/// @param decision The current decision, which the plugin may change.
/// @param userData The pointer supplied at registration.
/// @retval Success D2RLoader reads the deny choice.
/// @return Other defined results keep the previous choice.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using LevelEntryCallback = Result(__cdecl*)(const PluginContext* context, const LevelEntryEvent* event, LevelEntryDecision* decision, void* userData) noexcept;

/// Registers a callback before the host moves a player to another level.
/// @origin d2rloader
/// @since 0.6.0
struct LevelEntryListenerRegistration {
	/// The size in bytes. Set it to LevelEntryListenerRegistrationSize.
	uint32_t structSize;
	/// Set to zero.
	uint32_t flags;
	/// Higher priorities run first.
	int32_t priority;
	uint32_t reserved;
	/// The decision callback.
	LevelEntryCallback callback;
	/// The pointer supplied to the callback.
	void* userData;
};

inline constexpr uint32_t LevelEntryEventSize = sizeof(LevelEntryEvent);
inline constexpr uint32_t LevelEntryListenerRegistrationSize = sizeof(LevelEntryListenerRegistration);
using RegisterLevelEntryListenerFn = Result(__cdecl*)(const PluginContext* context, const LevelEntryListenerRegistration* registration, ListenerHandle* handle) noexcept;
using UnregisterWorldListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

/// Gives the current state and table functions of a live object.
/// @origin d2rloader
/// @since 0.6.0
struct ObjectInfo {
	/// The size in bytes. Set it to ObjectInfoSize.
	uint32_t structSize;
	/// The Objects.txt class ID.
	uint32_t classId;
	/// The stock object animation mode.
	uint32_t mode;
	/// The row's init function number.
	uint32_t initFunction;
	/// The row's operate function number.
	uint32_t operateFunction;
	/// The loaded Shrines.txt row, or Units::InvalidUnitId if there is no shrine type.
	uint32_t shrineType;
	/// True when the object is not in its initial mode.
	bool used;
	/// True when the unit and its current mode are selectable.
	bool selectable;
	uint8_t reserved[2];
};

/// Selects what the host does with a pending operation.
/// @origin d2rloader
/// @since 0.6.0
enum class OperationDecision : uint32_t {
	/// Runs the original game operation.
	Native = 0,
	/// Refuses the operation.
	Deny = 1,
	/// Reports that the plugin completed the operation and skips the stock worker.
	Handled = 2,
};

/// Holds the current operation decision.
/// @origin d2rloader
/// @since 0.6.0
struct OperationEdit {
	/// The size in bytes. D2RLoader sets it to OperationEditSize.
	uint32_t structSize;
	/// The choice for the pending operation.
	OperationDecision action;
};

inline constexpr uint32_t OperationEditSize = sizeof(OperationEdit);

/// Identifies the object and player just before the stock operate function.
/// @origin d2rloader
/// @since 0.6.0
struct ObjectOperateEvent {
	/// The size in bytes. D2RLoader sets it to ObjectOperateEventSize.
	uint32_t structSize;
	/// The loaded Objects.txt function number.
	uint32_t operateFunction;
	/// The object that the player operates.
	UnitHandle object;
	/// The player who operates the object.
	UnitHandle player;
};

/// Gives a plugin the pending object operation.
/// @param context The plugin context.
/// @param event The operation. The pointer is valid during the callback.
/// @param decision The current decision. The plugin may change it.
/// @param userData The pointer supplied at registration.
/// @retval Success D2RLoader checks the selected action.
/// @return Other defined results leave the decision unchanged.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using ObjectOperateCallback = Result(__cdecl*)(const PluginContext* context, const ObjectOperateEvent* event, OperationEdit* decision, void* userData) noexcept;

/// Registers an object operation listener.
/// @origin d2rloader
/// @since 0.6.0
struct ObjectOperateListenerRegistration {
	/// The size in bytes. Set it to ObjectOperateListenerRegistrationSize.
	uint32_t structSize;
	/// Set to zero.
	uint32_t flags;
	/// Higher priorities run first.
	int32_t priority;
	uint32_t reserved;
	/// The decision callback.
	ObjectOperateCallback callback;
	/// The pointer supplied to the callback.
	void* userData;
};

inline constexpr uint32_t ObjectInfoSize = sizeof(ObjectInfo);
inline constexpr uint32_t ObjectOperateEventSize = sizeof(ObjectOperateEvent);
inline constexpr uint32_t ObjectOperateListenerRegistrationSize = sizeof(ObjectOperateListenerRegistration);
inline constexpr uint32_t OperateObjectSkipCloseRange = 1;

using GetObjectInfoFn = Result(__cdecl*)(const PluginContext* context, UnitHandle object, ObjectInfo* info) noexcept;
using CanOperateObjectFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, UnitHandle object, bool* allowed) noexcept;
using OperateObjectFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, UnitHandle object, uint32_t flags) noexcept;
using RegisterObjectOperateListenerFn = Result(__cdecl*)(const PluginContext* context, const ObjectOperateListenerRegistration* registration, ListenerHandle* handle) noexcept;
using ApplyShrineEffectFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t shrineType, UnitHandle sourceObject) noexcept;
using GetQuestFlagFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t questState, uint32_t bit, bool* flag) noexcept;
using SetQuestFlagFn = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t questState, uint32_t bit, bool flag) noexcept;

/// Identifies a stock service that a player requests from an NPC.
/// @origin d2rloader
/// @since 0.6.0
enum class NpcServiceKind : uint32_t {
	/// Hires a mercenary from a validated roster entry.
	Hire = 0,
	/// Resets the player's assigned points.
	Respec = 1,
	/// Identifies the eligible items of the player.
	Identify = 2,
	/// Applies the NPC's stock healing service.
	Heal = 3,
};

/// Describes the pending NPC service.
/// @origin d2rloader
/// @since 0.6.0
struct NpcServiceEvent {
	/// The size in bytes. D2RLoader sets it to NpcServiceEventSize.
	uint32_t structSize;
	/// The requested service.
	NpcServiceKind kind;
	/// The host player.
	UnitHandle player;
	/// The NPC, or InvalidUnitHandle when the game does not use an NPC.
	UnitHandle npc;
	/// The validated hire offer ID, or Units::InvalidUnitId for another service.
	uint32_t hireId;
	/// The validated hire cost, or zero for another service.
	uint32_t cost;
	/// The supported decisions. NpcServiceCanHandle permits Handled.
	uint32_t flags;
	uint32_t reserved;
};

inline constexpr uint32_t NpcServiceCanHandle = 1;

/// Gives a plugin the pending NPC service before it runs.
/// @param context The plugin context.
/// @param event The pending service. The pointer is valid during the callback.
/// @param decision The current decision, which the plugin may change.
/// @param userData The pointer supplied at registration.
/// @retval Success D2RLoader checks the selected action.
/// @return Other defined results leave the decision unchanged.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using NpcServiceCallback = Result(__cdecl*)(const PluginContext* context, const NpcServiceEvent* event, OperationEdit* decision, void* userData) noexcept;

/// Registers an NPC service decision callback.
/// @origin d2rloader
/// @since 0.6.0
struct NpcServiceListenerRegistration {
	/// The size in bytes. Set it to NpcServiceListenerRegistrationSize.
	uint32_t structSize;
	/// Set to zero.
	uint32_t flags;
	/// Higher priorities run first.
	int32_t priority;
	uint32_t reserved;
	/// The decision callback.
	NpcServiceCallback callback;
	/// The pointer passed to the callback.
	void* userData;
};

inline constexpr uint32_t NpcServiceEventSize = sizeof(NpcServiceEvent);
inline constexpr uint32_t NpcServiceListenerRegistrationSize = sizeof(NpcServiceListenerRegistration);
using RegisterNpcServiceListenerFn = Result(__cdecl*)(const PluginContext* context, const NpcServiceListenerRegistration* registration, ListenerHandle* handle) noexcept;

/// Identifies the native action that requested a treasure class roll.
/// @origin d2rloader
/// @since 0.6.0
enum class TreasureSource : uint32_t {
	/// A monster's regular drop.
	Monster = 0,
	/// A roll from a chest or another supported container.
	Chest = 1,
	/// The Find Item skill's roll on a corpse.
	FindItem = 2,
	/// A quest-specific treasure class or object roll.
	Quest = 3,
	/// A call to rollTreasureClass.
	Plugin = 4,
};

/// Describes a resolved treasure class before the game rolls for items.
/// @origin d2rloader
/// @since 0.6.0
struct TreasureRollEvent {
	/// The size in bytes. D2RLoader sets it to TreasureRollEventSize.
	uint32_t structSize;
	/// The type of action that requested the roll.
	TreasureSource source;
	/// The source unit, or InvalidUnitHandle for a roll at a point.
	UnitHandle unit;
	/// The credited player, or InvalidUnitHandle if none is known.
	UnitHandle player;
	/// The resolved treasure class row in the current game.
	uint32_t treasureClass;
	/// The native item creation level for this roll.
	uint32_t itemLevel;
	/// The native signed Picks value. Zero means one attempt.
	int32_t picks;
	/// The largest number of items that the current roll can produce.
	uint32_t itemLimit;
};

/// Selects whether the game runs the treasure roll.
/// @origin d2rloader
/// @since 0.6.0
enum class TreasureRollAction : uint32_t {
	/// Runs the roll with the selected class, Picks and limit.
	Native = 0,
	/// Returns an empty result for this roll.
	Skip = 1,
};

/// Holds the current decision. The callback may edit it before returning Success.
/// @origin d2rloader
/// @since 0.6.0
struct TreasureRollDecision {
	/// The size in bytes. D2RLoader sets it to TreasureRollDecisionSize.
	uint32_t structSize;
	/// Runs or skips this roll.
	TreasureRollAction action;
	/// The selected loaded treasure class row.
	uint32_t treasureClass;
	/// The signed Picks value. Keep the supplied value or set -99 through 99, even for Skip. Zero means one attempt.
	int32_t picks;
	/// The item limit. Use 1 through 6 for a buffered roll, or 1 through 99 otherwise.
	uint32_t itemLimit;
};

/// Gives a plugin the treasure roll and its current decision. Both pointers expire on return.
/// @param context The plugin context.
/// @param event The source, credited player, and native roll inputs.
/// @param decision The current choices, which the callback may edit.
/// @param userData The pointer supplied at registration.
/// @side server
/// @thread game
/// @retval Success D2RLoader checks and applies the edits.
/// @return Other defined results keep the earlier decision.
/// @origin d2rloader
/// @since 0.6.0
using TreasureRollCallback = Result(__cdecl*)(const PluginContext* context, const TreasureRollEvent* event, TreasureRollDecision* decision, void* userData) noexcept;

/// Registers a callback that can edit a treasure roll.
/// @origin d2rloader
/// @since 0.6.0
struct TreasureRollListenerRegistration {
	/// The size in bytes. Set it to TreasureRollListenerRegistrationSize.
	uint32_t             structSize;
	/// Set to zero.
	uint32_t             flags;
	/// Higher priorities run first.
	int32_t              priority;
	uint32_t             reserved;
	/// The callback to run before a supported roll.
	TreasureRollCallback callback;
	/// The pointer that D2RLoader passes to the callback.
	void*                userData;
};

/// Requests one treasure class roll at a source unit or at a point.
/// @origin d2rloader
/// @since 0.6.0
struct TreasureRollRequest {
	/// The size in bytes. Set it to TreasureRollRequestSize.
	uint32_t structSize;
	/// The loaded treasure class row. It must be positive.
	uint32_t treasureClass;
	/// The host player who receives credit for the roll.
	UnitHandle player;
	/// A monster or object in an active room. Use InvalidUnitHandle for a roll at a point.
	UnitHandle source;
	/// The area of the point. Set it to zero for a unit source.
	uint32_t levelId;
	/// The horizontal subtile coordinate of the point.
	int32_t x;
	/// The vertical subtile coordinate of the point.
	int32_t y;
	/// Use 1 through 127, or zero for the native source or area level.
	uint32_t itemLevel;
};

inline constexpr uint32_t TreasureRollEventSize = sizeof(TreasureRollEvent);
inline constexpr uint32_t TreasureRollDecisionSize = sizeof(TreasureRollDecision);
inline constexpr uint32_t TreasureRollListenerRegistrationSize = sizeof(TreasureRollListenerRegistration);
inline constexpr uint32_t TreasureRollRequestSize = sizeof(TreasureRollRequest);

using RegisterTreasureRollListenerFn = Result(__cdecl*)(const PluginContext* context, const TreasureRollListenerRegistration* registration, ListenerHandle* handle) noexcept;
using UnregisterTreasureRollListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RollTreasureClassFn = Result(__cdecl*)(const PluginContext* context, const TreasureRollRequest* request, uint32_t* count) noexcept;

}

struct WorldService {
	static constexpr ServiceId Id = ServiceId::World;
	static constexpr uint32_t AbiVersion = 1;
	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers a decision before the host rolls a loaded treasure class.
	/// A later listener sees the accepted decision of each earlier listener.
	///
	/// A defined result other than Success discards only this listener's edits. A plugin fault, an unknown result or
	/// an invalid edit with Success restores the original roll inputs for the next listener. The game does not roll again.
	/// Each such fault counts once. D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback and priority. Set structSize to TreasureRollListenerRegistrationSize.
	/// @param handle Receives the listener handle. It must be writable.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument An argument is null or the registration is invalid.
	/// @retval LimitReached The plugin has eight treasure roll listeners.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @retval CallbackFault D2RLoader could not read the registration or write the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	World::RegisterTreasureRollListenerFn registerTreasureRollListener;

	/// Removes a treasure roll listener and waits for its callbacks on other threads to finish.
	///
	/// This call and unregisterListener accept the same typed listener handles from WorldService and EncounterService.
	/// They do not remove a provider. A callback can remove its own listener.
	/// @param context The plugin context.
	/// @param handle The listener handle, normally from registerTreasureRollListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval InvalidArgument The context is null or the handle is zero.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval NotFound The handle does not identify a registered listener.
	/// @retval Unavailable D2RLoader could not complete the removal or wait for callbacks.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	World::UnregisterTreasureRollListenerFn unregisterTreasureRollListener;

	/// Rolls one loaded treasure class and places its items with stock placement.
	/// Items from this roll have ItemSource::Plugin in the item generation event and the Created notice.
	/// This call does not promise a particular random seed.
	/// @param context The plugin context.
	/// @param request The player, class and source. Set structSize to TreasureRollRequestSize.
	/// @param count Receives the number of items created, which can be zero. It must be writable.
	/// @retval Success The roll completed, including when a listener skipped it.
	/// @retval Busy After any listener decisions, the selected class could drop an item but another operation
	/// reserved the game's random seed, next item ID or its table bucket. No pick ran and count is zero.
	/// @retval InvalidArgument An argument or request field is invalid.
	/// @retval NotFound A unit or active room does not exist.
	/// @retval StaleHandle A unit handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game, the native tables are unavailable, or D2RLoader could not
	/// prepare the item creation check.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::RollTreasureClassFn rollTreasureClass;

	/// Copies the active room of a unit in the calling game copy.
	/// @param context The plugin context.
	/// @param unit The unit handle.
	/// @param room Receives room information. Set structSize to RoomInfoSize.
	/// @retval Success D2RLoader wrote the room information.
	/// @retval NotFound The unit or its active room is missing.
	/// @retval InvalidArgument The handle or output is invalid.
	/// @retval StaleHandle The unit handle belongs to a game session that ended.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault reading the unit or writing the result.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	World::GetUnitRoomFn getUnitRoom;

	/// Visits the active room and its native neighbors in order. Each room is visited once.
	/// @param context The plugin context.
	/// @param room The active room's identity.
	/// @param callback The visitor to call for each room.
	/// @param userData The pointer to pass to the visitor.
	/// @param count Receives the number of visits. It must be writable.
	/// @retval Success The visit completed or the visitor stopped it.
	/// @retval InvalidArgument An input is null or the room identity is invalid.
	/// @retval NotFound The active room is missing.
	/// @retval Unavailable D2RLoader could not copy the room list.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault A visitor faulted or returned an unknown value, or D2RLoader could not read or write a value.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	World::ForEachNearbyRoomFn forEachNearbyRoom;

	/// Visits units that are still in the specified active room.
	/// @param context The plugin context.
	/// @param room The active room's identity.
	/// @param typeMask Bits for unit types. Zero selects all types.
	/// @param callback The visitor to call for each unit.
	/// @param userData The pointer to pass to the visitor.
	/// @param count Receives the number of visits. It must be writable.
	/// @retval Success The visit completed or the visitor stopped it.
	/// @retval InvalidArgument An input is null or the room identity or type mask is invalid.
	/// @retval NotFound The active room is missing.
	/// @retval Unavailable D2RLoader could not copy the unit list.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault A visitor faulted or returned an unknown value, or D2RLoader could not read or write a value.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	World::ForEachUnitInRoomFn forEachUnitInRoom;

	/// Finds free ground near a point with the stock ground drop search.
	/// @param context The plugin context.
	/// @param levelId The area of the starting point. It must have an active room at that point.
	/// @param point The starting point in subtiles.
	/// @param size The footprint size, from one to three.
	/// @param result Receives the point the game selected. It must be writable.
	/// @retval Success D2RLoader wrote the selected point.
	/// @retval InvalidArgument An argument is null or the size or level ID is invalid.
	/// @retval NotFound The room or a free point is missing.
	/// @retval Unavailable There is no host game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::FindFreeTileFn findFreeTile;

	/// Moves a host player to an active point or a stock arrival place.
	///
	/// A point needs a clear, active room in the same act. A missing room or a blocked point gives NotFound.
	/// With no point, the destination must be the town in the act's ActInfo row or a level with a waypoint.
	/// This also works across acts. The waypoint need not be active. Registering a town does not add a stock arrival.
	/// Classic games cannot enter Act V.
	/// A point in another act gives Unsupported. Travel to that act first, then move to the point within the act.
	/// This call does not test whether the character has reached the act. The plugin must make that check if needed.
	/// If the arrival area is fully blocked, stock travel can fail after changing client state, Classic pets, and skill state.
	/// @param context The plugin context.
	/// @param player The host player's unit handle.
	/// @param levelId The destination level.
	/// @param point The exact point in subtiles, or null to use the stock arrival place.
	/// @retval Success The player arrived.
	/// @retval Busy The route passed the entry checks, but a pending change reserves this player's path target.
	/// The move did not start. An entry listener may already have run.
	/// @retval ActionFailed Stock travel did not complete. The game can have made the changes described above.
	/// @retval Unsupported The requested route is unavailable, or a listener denied entry before the move.
	/// @retval NotFound The player, a required room, or a clear point is missing.
	/// @retval InvalidArgument An argument, level, or player state is invalid.
	/// @retval StaleHandle The unit handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::MovePlayerToLevelFn movePlayerToLevel;

	/// Requests a level reveal on one player's automap. A host can select its own player or a remote player.
	///
	/// On the game thread, the host submits a request only for the selected player's client. That client must support
	/// the request. Every room of the level must be active on the host and list that client. This also applies when
	/// the game and UI threads are the same. Success does not confirm delivery or a change to the client's map.
	///
	/// On the UI thread outside a host game call, use the local player. Both this call and a request from the host
	/// require the selected player to be local when the client applies the reveal. The level must be in that player's
	/// current act with every room active. The client checks all rooms before it changes the map. It discards a host
	/// request if these checks fail. A refusal changes no room. The call does not load rooms or reveal later rooms.
	/// @param context The plugin context.
	/// @param player The selected player's unit handle.
	/// @param levelId A level in the player's current act, from 1 to 65535.
	/// @retval Success The host submitted the request to the game queue, or the local call ran the reveal for each room.
	/// @retval Unsupported The level is unavailable, the client lacks support, or a client call selected a remote player.
	/// @retval NotFound The unit is missing or the host has no active client for this player.
	/// @retval InvalidArgument The context is null, the handle is invalid, the unit is not a player, or the ID is invalid.
	/// @retval StaleHandle The unit handle belongs to a game session that ended.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval ActionFailed The host could not complete the queue call. Delivery is unknown.
	/// @retval CallbackFault D2RLoader caught a fault. A fault during a local reveal can leave some rooms visible.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	World::RevealLevelMapFn revealLevelMap;

	/// Registers a decision before a supported exit, portal, waypoint, or plugin move changes the player's level.
	/// Native travel may have loaded the arrival room before the decision.
	///
	/// A defined result other than Success discards only this listener's edits. A plugin fault, an unknown result or
	/// an invalid edit with Success restores the original entry decision for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback and priority. Set structSize to LevelEntryListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument An input or registration is invalid.
	/// @retval LimitReached The plugin already has eight level entry listeners.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @retval CallbackFault D2RLoader caught a fault reading or writing a value.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	World::RegisterLevelEntryListenerFn registerLevelEntryListener;

	/// Removes a typed listener and waits for its callbacks on other threads to finish.
	/// A callback can remove its own listener.
	/// @param context The plugin context.
	/// @param handle A WorldService or EncounterService listener handle. A provider handle does not identify a listener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval InvalidArgument The context is null or the handle is zero.
	/// @retval NotFound The listener is no longer registered.
	/// @retval OwnerMismatch The listener belongs to another plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval Unavailable D2RLoader could not complete the removal or wait for callbacks.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	World::UnregisterWorldListenerFn unregisterListener;

	/// Reads the current state and table functions of an object in the calling game copy.
	/// @param context The plugin context.
	/// @param object The object handle.
	/// @param info Receives the information. Set structSize to ObjectInfoSize.
	/// @retval Success D2RLoader wrote the object information.
	/// @retval InvalidArgument An argument is invalid or the unit is not an object.
	/// @retval NotFound The object or its row is missing.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	World::GetObjectInfoFn getObjectInfo;

	/// Checks the stock room, state and range gates for a player's object operation.
	/// It does not run the object's operate function or its listeners.
	/// @param context The plugin context.
	/// @param player The host player.
	/// @param object The object to check.
	/// @param allowed Receives whether the gates allow the operation.
	/// @retval Success D2RLoader wrote the answer.
	/// @retval InvalidArgument An argument or unit type is invalid.
	/// @retval NotFound A unit is missing.
	/// @retval StaleHandle A handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::CanOperateObjectFn canOperateObject;

	/// Runs a host player's object operation through the native worker.
	/// The optional flag skips the close-range gate. Native room, state and collision checks still apply.
	/// @param context The plugin context.
	/// @param player The host player.
	/// @param object The object to operate.
	/// @param flags Zero or OperateObjectSkipCloseRange.
	/// @retval Success The operation completed or a plugin handled it.
	/// @retval Busy A stock handler selected directly or by automatic fallback could create a unit or drop an item,
	/// but another operation reserved the game's random seed or the item ID or table bucket needed for a drop.
	/// A separate replay refused inside a plugin callback does not by itself give this result.
	/// @retval ActionFailed The native worker refused the operation or did not complete it. Its stock effects can remain.
	/// @retval Unsupported The room, state, or range gates refused the operation before it started.
	/// @retval InvalidArgument An argument, unit type, or flag is invalid.
	/// @retval NotFound A unit is missing.
	/// @retval StaleHandle A handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game or D2RLoader could not prepare the creation check.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::OperateObjectFn operateObject;

	/// Registers a decision before the host runs a player's object operation.
	/// Native runs the selected stock or GameFunctionService function. Deny and Handled skip either function.
	/// Handled returns success to the caller without running the stock function.
	///
	/// A defined result other than Success discards only this listener's edits. A plugin fault, an unknown result or
	/// an invalid edit with Success restores the original operation decision for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback and priority. Set structSize to ObjectOperateListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument An input or registration is invalid.
	/// @retval LimitReached The plugin already has eight object operation listeners.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @retval CallbackFault D2RLoader caught a fault reading or writing a value.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	World::RegisterObjectOperateListenerFn registerObjectOperateListener;

	/// Applies the stock effect of a loaded shrine row to a living player.
	///
	/// The source keeps its mode and recharge state. Exploding and Poison effects advance its seed even if placement fails.
	/// Effects 6 through 15, 19, 21, and 22 need a same-game object. Other effects accept an invalid source handle.
	/// @param context The plugin context.
	/// @param player The recipient's host unit handle.
	/// @param shrineType The loaded Shrines.txt row, as returned by getObjectInfo.
	/// @param sourceObject A same-game object or InvalidUnitHandle when the effect needs no object.
	/// @retval Success The stock handler ran. Placement inside the handler can still fail.
	/// @retval Busy The effect could create a unit or drop an item, but another operation reserved the game's
	/// random seed or the item ID or table bucket needed for a drop. The shrine handler did not run.
	/// @retval InvalidArgument An input, row, handler, source, or recipient is invalid.
	/// @retval NotFound A requested unit does not exist.
	/// @retval StaleHandle A handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game or D2RLoader could not prepare the creation check.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::ApplyShrineEffectFn applyShrineEffect;

	/// Reads a game quest-record bit. On the client only the local player's record is available.
	/// @param context The plugin context.
	/// @param player The player handle.
	/// @param questState The record index, from 0 to 47.
	/// @param bit The bit number, from 0 to 15.
	/// @param flag Receives the current bit.
	/// @retval Success D2RLoader wrote the bit value.
	/// @retval InvalidArgument An argument or record index is invalid.
	/// @retval NotFound The player or quest record is missing.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval Unsupported The client does not hold that player's record.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	World::GetQuestFlagFn getQuestFlag;

	/// Writes a bit in the player's quest record and sends the stock update to the client.
	/// This does not grant a reward or run a quest controller.
	/// @param context The plugin context.
	/// @param player The host player handle.
	/// @param questState The record index, from 0 to 47.
	/// @param bit The bit number, from 0 to 15.
	/// @param flag The new bit value.
	/// @retval Success The host wrote the bit and sent the update.
	/// @retval Busy Another operation has reserved this bit in the player's quest record. A reservation on a
	/// different bit of the same quest does not block the write.
	/// @retval InvalidArgument An argument or record index is invalid.
	/// @retval NotFound The player, client or record is missing.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::SetQuestFlagFn setQuestFlag;

	/// Registers a decision before the host runs a supported NPC service.
	///
	/// Handled is valid only when the event has NpcServiceCanHandle.
	/// Respec and heal set this flag. A later release can set the flag for more services.
	/// Handled respec skips the stock reset and does not spend a quest respec. The command returns success, with no gold cost.
	/// Handled heal skips the stock restoration and its updates or sound. The stock quest dialog and record were already sent.
	///
	/// A defined result other than Success discards only this listener's edits. A plugin fault, an unknown result or
	/// an invalid edit with Success restores the original NPC service decision for the next listener.
	/// D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback and priority. Set structSize to NpcServiceListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument An input or registration is invalid.
	/// @retval LimitReached The plugin already has eight NPC service listeners.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @retval CallbackFault D2RLoader caught a fault reading or writing a value.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	World::RegisterNpcServiceListenerFn registerNpcServiceListener;

	/// Creates a pair of linked portals in one act. The second portal uses stock arrival placement.
	/// @param context The plugin context.
	/// @param request The source and destination. Set structSize to PortalRequestSize.
	/// @param result Receives the two handles. Set structSize to PortalResultSize.
	/// @retval Success The host created both portals.
	/// @retval Busy The source placement checks passed, but another operation has reserved this game's random
	/// seed for creation. The host did not start creating the portals.
	/// @retval ActionFailed The game could not place the source portal, finish creating the pair or find the
	/// second portal. The game may have activated the destination room.
	/// @retval Unsupported The target is in another act or the owner cannot use the requested route.
	/// @retval InvalidArgument An argument or level ID is invalid.
	/// @retval NotFound The source room or owner is missing.
	/// @retval StaleHandle The owner handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::OpenPortalFn openPortal;

	/// Reads whether the player has the waypoint of a level in the current difficulty.
	/// @param context The plugin context.
	/// @param player The host player's unit handle.
	/// @param levelId A level that has a waypoint.
	/// @param active Receives the waypoint state.
	/// @retval Success D2RLoader wrote the waypoint state.
	/// @retval InvalidArgument An argument, player type, or level is invalid.
	/// @retval NotFound The player or waypoint data is missing.
	/// @retval StaleHandle The player handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::IsWaypointActiveFn isWaypointActive;

	/// Activates the player's waypoint in the current difficulty without opening the waypoint panel.
	/// @param context The plugin context.
	/// @param player The host player's unit handle.
	/// @param levelId A level that has a waypoint.
	/// @retval Success The waypoint is active.
	/// @retval InvalidArgument An argument, player type, or level is invalid.
	/// @retval NotFound The player or waypoint data is missing.
	/// @retval StaleHandle The player handle belongs to a game session that ended.
	/// @retval Unavailable There is no host game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval NotAuthoritative The call came from client scope.
	/// @retval WrongThread The call came from neither the game thread nor the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	World::ActivateWaypointFn activateWaypoint;

	/// Registers a host notice after a level layout is generated, before all of its rooms need to be active.
	/// A level that the game generates again can produce another notice.
	///
	/// A plugin fault does not undo generation. D2RLoader removes this listener on its third fault.
	/// @param context The plugin context.
	/// @param registration The callback and priority. Set structSize to LevelGeneratedListenerRegistrationSize.
	/// @param handle Receives the handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument An input or registration is invalid.
	/// @retval LimitReached The plugin already has eight level generation listeners.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @retval CallbackFault D2RLoader caught a fault reading or writing a value.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	World::RegisterLevelGeneratedListenerFn registerLevelGeneratedListener;
};

inline constexpr uint32_t WorldServiceSize = sizeof(WorldService);
inline constexpr uint32_t WorldServiceRegisterTreasureRollListenerFieldEnd = offsetof(WorldService, registerTreasureRollListener) + sizeof(World::RegisterTreasureRollListenerFn);
inline constexpr uint32_t WorldServiceUnregisterTreasureRollListenerFieldEnd = offsetof(WorldService, unregisterTreasureRollListener) + sizeof(World::UnregisterTreasureRollListenerFn);
inline constexpr uint32_t WorldServiceRollTreasureClassFieldEnd = offsetof(WorldService, rollTreasureClass) + sizeof(World::RollTreasureClassFn);
inline constexpr uint32_t WorldServiceGetUnitRoomFieldEnd = offsetof(WorldService, getUnitRoom) + sizeof(World::GetUnitRoomFn);
inline constexpr uint32_t WorldServiceForEachNearbyRoomFieldEnd = offsetof(WorldService, forEachNearbyRoom) + sizeof(World::ForEachNearbyRoomFn);
inline constexpr uint32_t WorldServiceForEachUnitInRoomFieldEnd = offsetof(WorldService, forEachUnitInRoom) + sizeof(World::ForEachUnitInRoomFn);
inline constexpr uint32_t WorldServiceFindFreeTileFieldEnd = offsetof(WorldService, findFreeTile) + sizeof(World::FindFreeTileFn);
inline constexpr uint32_t WorldServiceMovePlayerToLevelFieldEnd = offsetof(WorldService, movePlayerToLevel) + sizeof(World::MovePlayerToLevelFn);
inline constexpr uint32_t WorldServiceRevealLevelMapFieldEnd = offsetof(WorldService, revealLevelMap) + sizeof(World::RevealLevelMapFn);
inline constexpr uint32_t WorldServiceRegisterLevelEntryListenerFieldEnd = offsetof(WorldService, registerLevelEntryListener) + sizeof(World::RegisterLevelEntryListenerFn);
inline constexpr uint32_t WorldServiceUnregisterListenerFieldEnd = offsetof(WorldService, unregisterListener) + sizeof(World::UnregisterWorldListenerFn);
inline constexpr uint32_t WorldServiceGetObjectInfoFieldEnd = offsetof(WorldService, getObjectInfo) + sizeof(World::GetObjectInfoFn);
inline constexpr uint32_t WorldServiceCanOperateObjectFieldEnd = offsetof(WorldService, canOperateObject) + sizeof(World::CanOperateObjectFn);
inline constexpr uint32_t WorldServiceOperateObjectFieldEnd = offsetof(WorldService, operateObject) + sizeof(World::OperateObjectFn);
inline constexpr uint32_t WorldServiceRegisterObjectOperateListenerFieldEnd = offsetof(WorldService, registerObjectOperateListener) + sizeof(World::RegisterObjectOperateListenerFn);
inline constexpr uint32_t WorldServiceApplyShrineEffectFieldEnd = offsetof(WorldService, applyShrineEffect) + sizeof(World::ApplyShrineEffectFn);
inline constexpr uint32_t WorldServiceGetQuestFlagFieldEnd = offsetof(WorldService, getQuestFlag) + sizeof(World::GetQuestFlagFn);
inline constexpr uint32_t WorldServiceSetQuestFlagFieldEnd = offsetof(WorldService, setQuestFlag) + sizeof(World::SetQuestFlagFn);
inline constexpr uint32_t WorldServiceRegisterNpcServiceListenerFieldEnd = offsetof(WorldService, registerNpcServiceListener) + sizeof(World::RegisterNpcServiceListenerFn);
inline constexpr uint32_t WorldServiceOpenPortalFieldEnd = offsetof(WorldService, openPortal) + sizeof(World::OpenPortalFn);
inline constexpr uint32_t WorldServiceIsWaypointActiveFieldEnd = offsetof(WorldService, isWaypointActive) + sizeof(World::IsWaypointActiveFn);
inline constexpr uint32_t WorldServiceActivateWaypointFieldEnd = offsetof(WorldService, activateWaypoint) + sizeof(World::ActivateWaypointFn);
inline constexpr uint32_t WorldServiceRegisterLevelGeneratedListenerFieldEnd = offsetof(WorldService, registerLevelGeneratedListener) + sizeof(World::RegisterLevelGeneratedListenerFn);
inline constexpr uint32_t WorldServiceRequiredSize = WorldServiceRollTreasureClassFieldEnd;

inline auto HasWorldServiceField(const WorldService* service, uint32_t fieldEnd) noexcept -> bool {
	return service != nullptr && service->serviceSize >= fieldEnd;
}

static_assert(sizeof(World::TreasureRollEvent) == 40);
static_assert(sizeof(World::TreasureRollDecision) == 20);
static_assert(sizeof(World::TreasureRollListenerRegistration) == 32);
static_assert(offsetof(World::TreasureRollListenerRegistration, flags) == 4);
static_assert(offsetof(World::TreasureRollListenerRegistration, priority) == 8);
static_assert(sizeof(World::TreasureRollRequest) == 40);
static_assert(offsetof(WorldService, registerTreasureRollListener) == 8);
static_assert(offsetof(WorldService, unregisterTreasureRollListener) == 16);
static_assert(offsetof(WorldService, rollTreasureClass) == 24);
static_assert(sizeof(World::RoomInfo) == 28);
static_assert(sizeof(WorldService) == 192);

}
