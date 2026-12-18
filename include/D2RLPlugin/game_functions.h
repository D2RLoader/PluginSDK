#pragma once

#include <D2RLPlugin/data_tables.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

namespace GameFunctions {

/// Identifies a registered function of the plugin load that owns it. Zero is invalid.
/// @origin d2rloader
/// @since 0.6.0
using FunctionHandle = uint64_t;

/// Identifies a row binding of the plugin load that owns it. Zero is invalid.
/// @origin d2rloader
/// @since 0.6.0
using RowBindingHandle = uint64_t;

/// Identifies one stock monster AI wrapper of the plugin load that owns it. Zero is invalid.
/// @origin d2rloader
/// @since 0.6.0
using MonsterAiWrapHandle = uint64_t;

inline constexpr MonsterAiWrapHandle InvalidMonsterAiWrapHandle = 0;
inline constexpr uint32_t            StockMonsterAiCount        = 155;
inline constexpr uint32_t            MaxMonsterAiLayers         = 16;

inline constexpr FunctionHandle   InvalidFunctionHandle   = 0;
inline constexpr RowBindingHandle InvalidRowBindingHandle = 0;
inline constexpr uint32_t         NoRow                   = UINT32_MAX;

struct Invocation;

/// Identifies the current call of a registered function. Only D2RLoader supplies a valid token.
///
/// Pass the token unmodified, with the same context, on the thread of that callback. Do not keep it or use it
/// outside the callback that received it. If a nested callback runs, only its token is current until it returns.
/// Never dereference a token.
/// @origin d2rloader
/// @since 0.6.0
using InvocationToken = const Invocation*;

/// Carries all 32 bits of a function result. The meaning depends on the function kind.
///
/// The named constants describe stock behavior. An unnamed value can still be returned by a stock function.
/// @origin d2rloader
/// @since 0.6.0
using CallResult = uint32_t;

/// Reports the outcome of a GameFunctionService call, separate from the result of a row function.
/// @origin d2rloader
/// @since 0.6.0
enum class Result : uint32_t {
	/// D2RLoader completed the operation.
	Success          = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument  = 1,
	/// The operation does not support this function kind or input.
	Unsupported      = 2,
	/// The handle does not identify a current entry, or there is no callable function for the requested slot.
	NotFound         = 3,
	/// D2RLoader could not obtain a plugin owner lease that permits the operation.
	OwnerInactive    = 4,
	/// The handle or current invocation belongs to another plugin load.
	OwnerMismatch    = 5,
	/// D2RLoader caught a fault while accessing memory or running a callback.
	CallbackFault    = 6,
	/// The name is already in use for the selected kind.
	AlreadyExists    = 7,
	/// Another binding already holds the selected cell.
	AlreadyBound     = 8,
	/// There are not enough function slots to reserve for this registration or binding.
	LimitReached     = 9,
	/// The calling thread cannot perform this operation.
	WrongThread      = 10,
	/// The operation requires the host scope.
	NotAuthoritative = 11,
	/// The token is stale, belongs to another thread, or is not the current invocation.
	OutsideCallback  = 12,
	/// The plugin is already active for a load-only call, a binding removal would cause a circular wait,
	/// a pending change blocks a write, or D2RLoader cannot prepare a replayed effect. A monster AI wrapper can also
	/// be running during removal or have already continued the current call.
	Busy             = 13,
};

/// Selects the kind of row function to register or enumerate. The kind determines the callback and its result.
/// @origin d2rloader
/// @since 0.6.0
enum class FunctionKind : uint32_t {
	/// Host skill start, selected by Skills srvstfunc.
	HostSkillStart   = 1,
	/// Host skill do, selected by Skills srvdofunc or the ItemEffect override.
	HostSkillDo      = 2,
	/// Client skill start, selected by Skills cltstfunc.
	ClientSkillStart = 3,
	/// Client skill do, selected by Skills cltdofunc or the ItemCltEffect override.
	ClientSkillDo    = 4,
	/// Host missile update, selected by Missiles pSrvDoFunc.
	HostMissileDo    = 5,
	/// Host missile hit, selected by Missiles pSrvHitFunc.
	HostMissileHit   = 6,
	/// Client missile update, selected by Missiles pCltDoFunc.
	ClientMissileDo  = 7,
	/// Client missile hit, selected by Missiles pCltHitFunc.
	ClientMissileHit = 8,
	/// Host object initialization, selected by Objects InitFn.
	ObjectInit       = 9,
	/// Host object operation, selected by Objects OperateFn.
	ObjectOperate    = 10,
	/// Host item effect, selected by ItemStatCost itemeventfunc1 or itemeventfunc2.
	/// The previous function gives the game's behavior for the event, including an effect that a skill replaces.
	ItemEffect       = 11,
	/// Host monster think, selected by MonStats AI.
	MonsterAi        = 12,
	/// Client skill description line, selected by one of the 18 SkillDesc line columns.
	SkillDescription = 13,
};

/// Selects the column of a row binding. The function kind determines which values apply.
/// @origin d2rloader
/// @since 0.6.0
enum class RowCell : uint32_t {
	/// Use the only bindable cell of a single-cell kind.
	Default        = 0,
	/// Skills srvstfunc for HostSkillStart.
	SrvStFunc      = 0,
	/// Skills srvdofunc for HostSkillDo. It does not bind the ItemEffect override.
	SrvDoFunc      = 0,
	/// Skills cltstfunc for ClientSkillStart.
	CltStFunc      = 0,
	/// Skills cltdofunc for ClientSkillDo. It does not bind the ItemCltEffect override.
	CltDoFunc      = 0,
	/// Missiles pSrvDoFunc for HostMissileDo.
	PSrvDoFunc     = 0,
	/// Missiles pSrvHitFunc for HostMissileHit.
	PSrvHitFunc    = 0,
	/// Missiles pCltDoFunc for ClientMissileDo.
	PCltDoFunc     = 0,
	/// Missiles pCltHitFunc for ClientMissileHit.
	PCltHitFunc    = 0,
	/// Objects InitFn for ObjectInit.
	InitFn         = 0,
	/// Objects OperateFn for ObjectOperate.
	OperateFn      = 0,
	/// MonStats AI for MonsterAi.
	Ai             = 0,
	/// ItemStatCost itemeventfunc1 for ItemEffect.
	ItemEventFunc1 = 1,
	/// ItemStatCost itemeventfunc2 for ItemEffect.
	ItemEventFunc2 = 2,
	/// SkillDesc descline1.
	DescLine1      = 1,
	/// SkillDesc descline2.
	DescLine2      = 2,
	/// SkillDesc descline3.
	DescLine3      = 3,
	/// SkillDesc descline4.
	DescLine4      = 4,
	/// SkillDesc descline5.
	DescLine5      = 5,
	/// SkillDesc descline6.
	DescLine6      = 6,
	/// SkillDesc dsc2line1.
	Dsc2Line1      = 7,
	/// SkillDesc dsc2line2.
	Dsc2Line2      = 8,
	/// SkillDesc dsc2line3.
	Dsc2Line3      = 9,
	/// SkillDesc dsc2line4.
	Dsc2Line4      = 10,
	/// SkillDesc dsc2line5.
	Dsc2Line5      = 11,
	/// SkillDesc dsc3line1.
	Dsc3Line1      = 12,
	/// SkillDesc dsc3line2.
	Dsc3Line2      = 13,
	/// SkillDesc dsc3line3.
	Dsc3Line3      = 14,
	/// SkillDesc dsc3line4.
	Dsc3Line4      = 15,
	/// SkillDesc dsc3line5.
	Dsc3Line5      = 16,
	/// SkillDesc dsc3line6.
	Dsc3Line6      = 17,
	/// SkillDesc dsc3line7.
	Dsc3Line7      = 18,
};

/// Reports how a row binding resolved in one bank. D2RLoader sets it at each table revision.
/// @origin d2rloader
/// @since 0.6.0
enum class RowBindingState : uint32_t {
	/// The first table revision has not loaded.
	Pending     = 0,
	/// The binding selects the function in this bank.
	Active      = 1,
	/// The key or row number did not resolve in this bank.
	RowNotFound = 2,
	/// The row resolved, but an earlier binding holds this cell in this bank.
	CellTaken   = 3,
};

/// Selects the automatic target search for a registered monster AI. The plugin chooses it at registration.
/// @origin game
/// @since 0.6.0
enum class MonsterAiTargetSearch : uint32_t {
	/// Do not search. The regular think starts without a selected target.
	None  = 0,
	/// Use the stock search and allow think to run even when it finds no target.
	Stock = 2,
};

/// Selects the movement request for aiMoveTo. The plugin supplies it with the destination.
/// @origin d2rloader
/// @since 0.6.0
enum class AiMoveMode : uint32_t {
	/// Request stock approach movement. It is not a test for arrival.
	Approach = 0,
};

inline constexpr CallResult SkillStartStop                  = 0;
inline constexpr CallResult SkillStartContinue              = 1;
inline constexpr CallResult HostSkillDoNoEffect             = 0;
inline constexpr CallResult HostSkillDoEffect               = 1;
inline constexpr CallResult HostMissileDoContinue           = 0;
inline constexpr CallResult HostMissileDoRemove             = 2;
inline constexpr CallResult HostMissileHitEndCollision      = 0x1;
inline constexpr CallResult HostMissileHitApplyParentImpact = 0x2;
inline constexpr CallResult HostMissileHitStopContinuation  = 0x4;
inline constexpr CallResult ClientMissileHitSuppressEffects = 0;
inline constexpr CallResult ClientMissileHitDefaultEffects  = 1;
inline constexpr CallResult ObjectNotOperated               = 0;
inline constexpr CallResult ObjectOperated                  = 1;

/// Describes a skill start or do call. D2RLoader fills it for the selected skill function.
///
/// The host start and do decisions run before the selected function. If a decision stops the native path, the
/// callback does not run for that cast step.
///
/// Check structSize against SkillCallNativeFieldEnd before using the native pointers. They describe this call at
/// entry, not a new handle lookup. They do not keep objects alive. Never store or transfer them. Use them before
/// callPreviousFunction or other reentry. They expire on removal, invalidation or callback return.
/// @origin d2rloader
/// @since 0.6.0
struct SkillCall {
	/// The size of this record in bytes.
	uint32_t        structSize;
	/// The skill start or do kind on the host or client.
	FunctionKind    kind;
	/// The token for this invocation.
	InvocationToken call;
	/// The unit that casts the skill.
	UnitHandle      caster;
	/// The unit target, or InvalidUnitHandle for a point target.
	UnitHandle      targetUnit;
	/// The target x coordinate in subtiles for a point target.
	int32_t         targetX;
	/// The target y coordinate in subtiles for a point target.
	int32_t         targetY;
	/// The Skills.txt row of the skill.
	uint32_t        skillId;
	/// The skill level for this call.
	int32_t         level;
	/// The cast ID on the host. Do not read this field on the client.
	uint64_t        castId;
	/// The item that supplies the cast on the host, or InvalidUnitHandle for a non-item cast. Do not read it on the client.
	UnitHandle      ownerItem;
	/// The host game, or null on the client.
	Native::Game*   nativeGame;
	/// The physical caster at entry, or null if absent.
	Native::Unit*   nativeCaster;
	/// The physical skill target at entry, or null for a point or missing target.
	Native::Unit*   nativeTarget;
};

/// Describes a missile update or hit. D2RLoader fills it for the selected missile function.
///
/// Check structSize against MissileCallNativeFieldEnd before using the native pointers. They describe this call at
/// entry, even before the game lists a client missile. They do not keep objects alive. Never store or transfer them.
/// Use them before callPreviousFunction or other reentry. They expire on removal, invalidation or callback return.
/// @origin d2rloader
/// @since 0.6.0
struct MissileCall {
	/// The size of this record in bytes.
	uint32_t        structSize;
	/// The missile do or hit kind on the host or client.
	FunctionKind    kind;
	/// The token for this invocation.
	InvocationToken call;
	/// The missile that updates or hits.
	UnitHandle      missile;
	/// The missile owner, or InvalidUnitHandle if it has no owner.
	UnitHandle      owner;
	/// The Skills.txt row of the skill that created the missile.
	uint32_t        skillId;
	/// The skill level that the missile uses.
	int32_t         level;
	/// For a hit, the unit at the collision, or InvalidUnitHandle for a hit without a unit. Do not read it for a do call.
	UnitHandle      targetUnit;
	/// The host ToHit decision ID, which can identify a miss. Later stages of that hit keep the same ID.
	/// Compare with D2RL::Combat::NoHitId. This value means there was no roll for this collision, the call was outside
	/// a collision, or the plugin requested a stock or previous function call.
	/// A different plugin that hooks the collision call itself can also make hitId D2RL::Combat::NoHitId.
	/// Do not read this field for another kind.
	uint64_t        hitId;
	/// The host game, or null on the client.
	Native::Game*   nativeGame;
	/// The physical missile argument, even when a handle lookup cannot identify it.
	Native::Unit*   nativeMissile;
	/// The owner that the game resolved at entry, or null if absent.
	Native::Unit*   nativeOwner;
	/// The physical hit target, or null for an update or a hit without a unit.
	Native::Unit*   nativeTarget;
};

/// Describes object initialization. D2RLoader fills it for the selected InitFn function.
/// @origin d2rloader
/// @since 0.6.0
struct ObjectInitCall {
	/// The size of this record in bytes.
	uint32_t        structSize;
	/// The level where the object is initialized, as a Levels.txt ID.
	uint32_t        levelId;
	/// The token for this invocation.
	InvocationToken call;
	/// The object being initialized.
	UnitHandle      object;
	/// The object's x coordinate in subtiles.
	int32_t         x;
	/// The object's y coordinate in subtiles.
	int32_t         y;
};

/// Describes an object operation. D2RLoader fills it for the selected OperateFn function.
/// @origin d2rloader
/// @since 0.6.0
struct ObjectOperateCall {
	/// The size of this record in bytes.
	uint32_t        structSize;
	uint32_t        reserved;
	/// The token for this invocation.
	InvocationToken call;
	/// The object being operated.
	UnitHandle      object;
	/// The unit operating the object.
	UnitHandle      actor;
};

/// Describes an item stat effect. D2RLoader fills it when the selected item effect function runs.
/// @origin d2rloader
/// @since 0.6.0
struct ItemEffectCall {
	/// The size of this record in bytes.
	uint32_t        structSize;
	/// The game's event ID from Events.txt.
	uint32_t        eventId;
	/// The token for this invocation.
	InvocationToken call;
	/// The unit that owns the stat.
	UnitHandle      owner;
	/// The other unit in the event, or InvalidUnitHandle when there is none.
	UnitHandle      otherUnit;
	/// The game's stat ID from ItemStatCost.
	uint32_t        statId;
	/// The current effective value of the stat for this event, not the contributing item's own value.
	int32_t         value;
	/// The ID of the existing hit record that matches the event. Compare with D2RL::Combat::NoHitId for install,
	/// level-up, or an event with no matching record.
	uint64_t        hitId;
};

/// Describes a monster think call. D2RLoader fills it for the selected monster AI function.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterAiCall {
	/// The size of this record in bytes.
	uint32_t        structSize;
	uint32_t        reserved;
	/// The token for this invocation.
	InvocationToken call;
	/// The monster that thinks.
	UnitHandle      monster;
	/// The selected target, or InvalidUnitHandle when there is none.
	UnitHandle      targetUnit;
	/// The eight MonStats AI parameters for the current difficulty, in column order.
	int32_t         parameters[8];
};

inline constexpr uint32_t SkillDescriptionTextCapacity = 1'024;

/// Describes one skill description line. D2RLoader fills the inputs and supplies the text buffer.
/// @origin d2rloader
/// @since 0.6.0
struct SkillDescriptionCall {
	/// The size of this record in bytes.
	uint32_t        structSize;
	/// The Skills.txt row of the skill.
	uint32_t        skillId;
	/// The token for this invocation.
	InvocationToken call;
	/// The unit for which the line is formatted, or InvalidUnitHandle if no unit is available.
	UnitHandle      unit;
	/// The skill level that this line describes, which can be the next level.
	int32_t         level;
	/// The result of the first line calculation.
	int32_t         valueA;
	/// The result of the second line calculation.
	int32_t         valueB;
	/// The game's first localization ID for the line.
	uint16_t        textKeyA;
	/// The game's second localization ID for the line.
	uint16_t        textKeyB;
	/// The line buffer. Write null-terminated UTF-8. Do not replace the pointer.
	char*           text;
	/// The text buffer size, SkillDescriptionTextCapacity bytes including the terminator. Do not change it.
	uint32_t        textCapacity;
	/// The game font color for this line. The callback can change it.
	uint8_t         color;
	uint8_t         reserved[3];
};

/// Runs a plugin skill start or do function.
/// @param context The context of the plugin that registered the function.
/// @param call The skill inputs. This pointer is valid only during the callback.
/// @param userData The pointer from registration.
/// @return The stock result for the kind. For a start call that tests the result, SkillStartStop (0) stops it and
/// nonzero continues it. For host skill do that tests the result, HostSkillDoNoEffect (0) reports no effect from this
/// function and nonzero reports an effect. Some callers ignore the result.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.6.0
using SkillFunctionCallback = CallResult(__cdecl*)(const PluginContext* context, const SkillCall* call, void* userData) noexcept;

/// Runs a plugin missile do or hit function. Host hit runs before the game's damage for this collision.
///
/// For host missile hit, HostMissileHitEndCollision (1) requests the ordinary collision ending path if the caller
/// allows it. HostMissileHitApplyParentImpact (2) permits the parent impact on a unit target.
/// HostMissileHitStopContinuation (4) skips the ordinary continuation. These flags do not by themselves remove the
/// missile or apply damage.
/// @param context The context of the plugin that registered the function.
/// @param call The missile inputs. This pointer is valid only during the callback.
/// @param userData The pointer from registration.
/// @return The stock result for the kind. HostMissileDoRemove (2) requests removal. Other host do values continue the
/// update. The game ignores the client do result. ClientMissileHitSuppressEffects (0) skips the default hit effects.
/// A nonzero client hit result permits them. A host hit result carries the native flags.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.6.0
using MissileFunctionCallback = CallResult(__cdecl*)(const PluginContext* context, const MissileCall* call, void* userData) noexcept;

/// Runs a plugin object initializer.
/// @param context The context of the plugin that registered the function.
/// @param call The initialization inputs. This pointer is valid only during the callback.
/// @param userData The pointer from registration.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using ObjectInitCallback = void(__cdecl*)(const PluginContext* context, const ObjectInitCall* call, void* userData) noexcept;

/// Runs a plugin object operation after the object operation decisions let the native path continue.
/// @param context The context of the plugin that registered the function.
/// @param call The operation inputs. This pointer is valid only during the callback.
/// @param userData The pointer from registration.
/// @return ObjectNotOperated (0) if the operation failed, or a nonzero result if it succeeded.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using ObjectOperateCallback = CallResult(__cdecl*)(const PluginContext* context, const ObjectOperateCall* call, void* userData) noexcept;

/// Runs a plugin item stat effect for the configured event.
/// @param context The context of the plugin that registered the function.
/// @param call The effect inputs. This pointer is valid only during the callback.
/// @param userData The pointer from registration.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using ItemEffectCallback = void(__cdecl*)(const PluginContext* context, const ItemEffectCall* call, void* userData) noexcept;

/// Runs a plugin monster AI think. The callback can request actions for its monster with the AI functions.
/// Accept a call with no target, because stock target search can call think after it finds no target.
/// @param context The context of the plugin that registered the function.
/// @param call The think inputs. This pointer is valid only during the callback.
/// @param userData The pointer from registration.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using MonsterAiCallback = void(__cdecl*)(const PluginContext* context, const MonsterAiCall* call, void* userData) noexcept;

/// Wraps a regular stock think function. Call callPreviousFunction once to continue, or return without it to handle the tick.
///
/// The game has already prepared the tick. Use the AI actions before continuing. After continuation, the monster may
/// no longer exist and the actions reject this token. A fault before continuation runs the next layer. A fault after
/// continuation does not repeat it. D2RLoader removes a registration on its third fault.
/// @param context The context of the plugin that registered the wrapper.
/// @param record The regular AI record whose cached think runs, not a MonStats row number or a special state.
/// @param call The prepared tick. It is valid only during this callback. The target can be absent.
/// @param userData The pointer supplied at registration.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using MonsterAiWrapper = void(__cdecl*)(const PluginContext* context, uint32_t record, const MonsterAiCall* call, void* userData) noexcept;

/// Selects the regular stock AI records for one wrapper. The plugin fills this structure for wrapMonsterAi.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterAiWrapRegistration {
	/// Set to MonsterAiWrapRegistrationSize in bytes.
	uint32_t         structSize;
	/// Higher priorities run first. Equal priorities run in registration order.
	int32_t          priority;
	/// Distinct record numbers from zero through StockMonsterAiCount minus one. Null selects all records with count zero.
	/// D2RLoader copies the selection during registration.
	const uint32_t*  records;
	/// Number of records in the array. Zero selects all regular records, including the empty think at zero.
	uint32_t         count;
	uint32_t         reserved;
	/// The function that handles the tick or continues the chain. It cannot be null.
	MonsterAiWrapper callback;
	/// Optional plugin data. Keep it valid until removal succeeds or the plugin unloads.
	void*            userData;
};

inline constexpr uint32_t MonsterAiWrapRegistrationSize = static_cast<uint32_t>(sizeof(MonsterAiWrapRegistration));
using WrapMonsterAiFn                                   = Result(__cdecl*)(const PluginContext* context, const MonsterAiWrapRegistration* registration, MonsterAiWrapHandle* handle) noexcept;
using UnwrapMonsterAiFn                                 = Result(__cdecl*)(const PluginContext* context, MonsterAiWrapHandle handle) noexcept;

/// Writes text for one skill description line.
/// @param context The context of the plugin that registered the function.
/// @param call The line inputs and output. Change only the text in the buffer and the color field.
/// The record and buffer are valid only during the callback.
/// @param userData The pointer from registration.
/// @return True to use the supplied line text, or false to omit the line.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using SkillDescriptionCallback = bool(__cdecl*)(const PluginContext* context, SkillDescriptionCall* call, void* userData) noexcept;

/// Describes a skill function registration. The plugin fills it before calling registerSkillFunction.
/// @origin d2rloader
/// @since 0.6.0
struct SkillFunctionRegistration {
	/// Set to SkillFunctionRegistrationSize in bytes.
	uint32_t              structSize;
	/// Set to zero.
	uint32_t              flags;
	/// One of the four skill start or do kinds.
	FunctionKind          kind;
	uint32_t              reserved;
	/// The null-terminated short name, without the plugin ID or colon.
	const char*           name;
	/// The function to call. It cannot be null.
	SkillFunctionCallback callback;
	/// The pointer to pass to the callback. It can be null.
	void*                 userData;
};

/// Describes a missile function registration. The plugin fills it before calling registerMissileFunction.
/// @origin d2rloader
/// @since 0.6.0
struct MissileFunctionRegistration {
	/// Set to MissileFunctionRegistrationSize in bytes.
	uint32_t                structSize;
	/// Set to zero.
	uint32_t                flags;
	/// One of the four missile do or hit kinds.
	FunctionKind            kind;
	uint32_t                reserved;
	/// The null-terminated short name, without the plugin ID or colon.
	const char*             name;
	/// The function to call. It cannot be null.
	MissileFunctionCallback callback;
	/// The pointer to pass to the callback. It can be null.
	void*                   userData;
};

/// Describes an object function registration. The plugin fills it before calling registerObjectFunction.
/// @origin d2rloader
/// @since 0.6.0
struct ObjectFunctionRegistration {
	/// Set to ObjectFunctionRegistrationSize in bytes.
	uint32_t     structSize;
	/// Set to zero.
	uint32_t     flags;
	/// ObjectInit or ObjectOperate. Set only the corresponding callback.
	FunctionKind kind;
	uint32_t     reserved;
	/// The null-terminated short name, without the plugin ID or colon.
	const char*  name;

	union {
		/// The function for ObjectInit. It cannot be null for this kind.
		ObjectInitCallback    initCallback;
		/// The function for ObjectOperate. It cannot be null for this kind.
		ObjectOperateCallback operateCallback;
	};

	/// The pointer to pass to the selected callback. It can be null.
	void* userData;
};

/// Describes an item effect registration. The plugin fills it before calling registerItemEffectFunction.
/// @origin d2rloader
/// @since 0.6.0
struct ItemEffectFunctionRegistration {
	/// Set to ItemEffectFunctionRegistrationSize in bytes.
	uint32_t           structSize;
	/// Set to zero.
	uint32_t           flags;
	/// Set to ItemEffect.
	FunctionKind       kind;
	uint32_t           reserved;
	/// The null-terminated short name, without the plugin ID or colon.
	const char*        name;
	/// The function to call. It cannot be null.
	ItemEffectCallback callback;
	/// The pointer to pass to the callback. It can be null.
	void*              userData;
};

/// Describes a monster AI registration. The plugin fills it before calling registerMonsterAiFunction.
/// @origin d2rloader
/// @since 0.6.0
struct MonsterAiFunctionRegistration {
	/// Set to MonsterAiFunctionRegistrationSize in bytes.
	uint32_t              structSize;
	/// Set to zero.
	uint32_t              flags;
	/// Set to MonsterAi.
	FunctionKind          kind;
	/// The automatic target search to use, or None to disable the search.
	MonsterAiTargetSearch targetSearch;
	/// The null-terminated ASCII short name, without the plugin ID or colon. The full name must fit in 47 text bytes.
	const char*           name;
	/// The function to call. It cannot be null.
	MonsterAiCallback     callback;
	/// The pointer to pass to the callback. It can be null.
	void*                 userData;
};

/// Describes a skill description registration. The plugin fills it before calling registerSkillDescriptionFunction.
/// @origin d2rloader
/// @since 0.6.0
struct SkillDescriptionFunctionRegistration {
	/// Set to SkillDescriptionFunctionRegistrationSize in bytes.
	uint32_t                 structSize;
	/// Set to zero.
	uint32_t                 flags;
	/// Set to SkillDescription.
	FunctionKind             kind;
	uint32_t                 reserved;
	/// The null-terminated short name, without the plugin ID or colon.
	const char*              name;
	/// The function to call. It cannot be null.
	SkillDescriptionCallback callback;
	/// The pointer to pass to the callback. It can be null.
	void*                    userData;
};

/// Selects a registered function and one row cell to bind. The plugin fills this request.
/// @origin d2rloader
/// @since 0.6.0
struct BindFunctionRequest {
	/// Set to BindFunctionRequestSize in bytes.
	uint32_t       structSize;
	/// Set to zero.
	uint32_t       flags;
	/// The function registered by this plugin. Its kind selects the table and the permitted cell values.
	FunctionHandle function;
	/// The preferred selector. This is the row key, as a null-terminated string, or null to use rowId.
	/// For Objects use Class, not Name. A decimal string is still a name.
	const char*    rowName;
	/// The zero-based row position, or NoRow. Use a number for tables without row keys in memory.
	/// It selects the same position at each load even if a mod update moves the rows.
	uint32_t       rowId;
	/// The column to bind, as selected by the kind and this value.
	RowCell        cell;
};

/// Reports a binding in one bank. The plugin sets structSize, and D2RLoader fills the result.
/// @origin d2rloader
/// @since 0.6.0
struct RowBindingInfo {
	/// Set to RowBindingInfoSize in bytes. D2RLoader writes the size it filled.
	uint32_t        structSize;
	/// The state of this binding in the selected bank.
	RowBindingState state;
	/// The resolved zero-based row number, or NoRow when unresolved.
	uint32_t        rowId;
};

/// Describes one registered function. D2RLoader fills it for forEachFunction.
/// @origin d2rloader
/// @since 0.6.0
struct FunctionInfo {
	/// The size of this record in bytes.
	uint32_t    structSize;
	/// The count of distinct physical rows that use the function. Multiple cells in one row count once.
	/// Classic and LoD share rows, so each of those rows counts once. RotW rows count separately.
	uint32_t    rowCount;
	/// The null-terminated name, with the plugin ID, a colon, and the short name.
	const char* fullName;
	/// The null-terminated ID of the plugin that registered the function.
	const char* pluginId;
};

/// Receives one entry from forEachFunction.
/// @param context The context of the plugin that called forEachFunction.
/// @param info The entry. The record and its strings are valid only during this call.
/// @param userData The pointer the plugin supplied to forEachFunction.
/// @retval Continue Visit the next function, if any.
/// @retval Stop End the list. forEachFunction returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using FunctionVisitor = Units::Visit(__cdecl*)(const PluginContext* context, const FunctionInfo* info, void* userData) noexcept;

using RegisterSkillFunctionFn            = Result(__cdecl*)(const PluginContext* context, const SkillFunctionRegistration* registration, FunctionHandle* function) noexcept;
using RegisterMissileFunctionFn          = Result(__cdecl*)(const PluginContext* context, const MissileFunctionRegistration* registration, FunctionHandle* function) noexcept;
using RegisterObjectFunctionFn           = Result(__cdecl*)(const PluginContext* context, const ObjectFunctionRegistration* registration, FunctionHandle* function) noexcept;
using RegisterItemEffectFunctionFn       = Result(__cdecl*)(const PluginContext* context, const ItemEffectFunctionRegistration* registration, FunctionHandle* function) noexcept;
using RegisterMonsterAiFunctionFn        = Result(__cdecl*)(const PluginContext* context, const MonsterAiFunctionRegistration* registration, FunctionHandle* function) noexcept;
using RegisterSkillDescriptionFunctionFn = Result(__cdecl*)(const PluginContext* context, const SkillDescriptionFunctionRegistration* registration, FunctionHandle* function) noexcept;
using EvaluateMissileCalcFn              = Result(__cdecl*)(const PluginContext* context, UnitHandle missile, uint32_t calc, int32_t* value) noexcept;
using BindFunctionToRowFn                = Result(__cdecl*)(const PluginContext* context, const BindFunctionRequest* request, RowBindingHandle* binding) noexcept;
using CallPreviousFunctionFn             = Result(__cdecl*)(const PluginContext* context, InvocationToken call, CallResult* result) noexcept;
using CallStockFunctionFn                = Result(__cdecl*)(const PluginContext* context, InvocationToken call, uint32_t number, CallResult* result) noexcept;
using ForEachFunctionFn                  = Result(__cdecl*)(const PluginContext* context, FunctionKind kind, FunctionVisitor callback, void* userData, uint32_t* count) noexcept;
using AiAttackFn                         = Result(__cdecl*)(const PluginContext* context, InvocationToken call, UnitHandle target, uint32_t attackNumber) noexcept;
using AiUseSkillFn                       = Result(__cdecl*)(const PluginContext* context, InvocationToken call, uint32_t skillId, UnitHandle target, int32_t targetX, int32_t targetY) noexcept;
using AiMoveToFn                         = Result(__cdecl*)(const PluginContext* context, InvocationToken call, UnitHandle target, int32_t targetX, int32_t targetY, AiMoveMode mode) noexcept;
using AiFleeFn                           = Result(__cdecl*)(const PluginContext* context, InvocationToken call, int32_t fromX, int32_t fromY, uint32_t distance) noexcept;
using AiIdleFn                           = Result(__cdecl*)(const PluginContext* context, InvocationToken call, uint32_t frames) noexcept;
using UnbindFunctionFromRowFn            = Result(__cdecl*)(const PluginContext* context, RowBindingHandle binding) noexcept;
using GetRowBindingInfoFn                = Result(__cdecl*)(const PluginContext* context, RowBindingHandle binding, DataTables::Bank bank, RowBindingInfo* info) noexcept;

inline constexpr uint32_t SkillCallSize             = static_cast<uint32_t>(sizeof(SkillCall));
inline constexpr uint32_t MissileCallSize           = static_cast<uint32_t>(sizeof(MissileCall));
inline constexpr uint32_t SkillCallNativeFieldEnd   = offsetof(SkillCall, nativeTarget) + sizeof(Native::Unit*);
inline constexpr uint32_t MissileCallNativeFieldEnd = offsetof(MissileCall, nativeTarget) + sizeof(Native::Unit*);
static_assert(offsetof(SkillCall, nativeGame) == 64 && SkillCallNativeFieldEnd == 88 && SkillCallSize == 88);
static_assert(offsetof(MissileCall, nativeGame) == 56 && MissileCallNativeFieldEnd == 88 && MissileCallSize == 88);
inline constexpr uint32_t ObjectInitCallSize                       = static_cast<uint32_t>(sizeof(ObjectInitCall));
inline constexpr uint32_t ObjectOperateCallSize                    = static_cast<uint32_t>(sizeof(ObjectOperateCall));
inline constexpr uint32_t ItemEffectCallSize                       = static_cast<uint32_t>(sizeof(ItemEffectCall));
inline constexpr uint32_t MonsterAiCallSize                        = static_cast<uint32_t>(sizeof(MonsterAiCall));
inline constexpr uint32_t SkillDescriptionCallSize                 = static_cast<uint32_t>(sizeof(SkillDescriptionCall));
inline constexpr uint32_t SkillFunctionRegistrationSize            = static_cast<uint32_t>(sizeof(SkillFunctionRegistration));
inline constexpr uint32_t MissileFunctionRegistrationSize          = static_cast<uint32_t>(sizeof(MissileFunctionRegistration));
inline constexpr uint32_t ObjectFunctionRegistrationSize           = static_cast<uint32_t>(sizeof(ObjectFunctionRegistration));
inline constexpr uint32_t ItemEffectFunctionRegistrationSize       = static_cast<uint32_t>(sizeof(ItemEffectFunctionRegistration));
inline constexpr uint32_t MonsterAiFunctionRegistrationSize        = static_cast<uint32_t>(sizeof(MonsterAiFunctionRegistration));
inline constexpr uint32_t SkillDescriptionFunctionRegistrationSize = static_cast<uint32_t>(sizeof(SkillDescriptionFunctionRegistration));
inline constexpr uint32_t BindFunctionRequestSize                  = static_cast<uint32_t>(sizeof(BindFunctionRequest));
inline constexpr uint32_t RowBindingInfoSize                       = static_cast<uint32_t>(sizeof(RowBindingInfo));
inline constexpr uint32_t FunctionInfoSize                         = static_cast<uint32_t>(sizeof(FunctionInfo));

static_assert(offsetof(BindFunctionRequest, structSize) == 0);
static_assert(offsetof(BindFunctionRequest, flags) == 4);
static_assert(offsetof(BindFunctionRequest, function) == 8);
static_assert(offsetof(BindFunctionRequest, rowName) == 16);
static_assert(offsetof(BindFunctionRequest, rowId) == 24);
static_assert(offsetof(BindFunctionRequest, cell) == 28);
static_assert(sizeof(BindFunctionRequest) == 32);
static_assert(offsetof(RowBindingInfo, structSize) == 0);
static_assert(offsetof(RowBindingInfo, state) == 4);
static_assert(offsetof(RowBindingInfo, rowId) == 8);
static_assert(sizeof(RowBindingInfo) == 12);

}

struct GameFunctionService {
	static constexpr ServiceId Id         = ServiceId::GameFunction;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers a named skill start or do function. A mod can select it by its full name, for example plugin:skill.
	///
	/// D2RLoader joins the plugin ID and short name with one colon. Neither component permits a colon. Plugin IDs use
	/// lowercase ASCII letters, digits, periods, underscores, and hyphens. Short names use the same characters but allow
	/// uppercase ASCII letters. Non-AI short names are 1 to 63 bytes, excluding the terminator, and are case-sensitive.
	///
	/// Register on the thread that runs the plugin load. Registration reserves one slot for this run. The game calls
	/// the function later in the native context of its kind.
	///
	/// D2RLoader copies the name and activates the function when the plugin load succeeds. It retires the function at
	/// plugin unload or after its third callback fault and does not reuse its number in this run. The same limits apply
	/// as for unbindFunctionFromRow, including the caller's work before dispatch.
	/// @param context The plugin context.
	/// @param registration The registration settings and callback.
	/// @param function Receives the handle of the function.
	/// @retval Success D2RLoader registered the function.
	/// @retval InvalidArgument The registration or output fails validation.
	/// @retval AlreadyExists The name is already in use for this kind.
	/// @retval LimitReached No slot is available for this function kind.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The plugin is loading on a different thread.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::RegisterSkillFunctionFn registerSkillFunction;

	/// Registers a named missile do or hit function. A mod can select it by its full name.
	///
	/// See registerSkillFunction for name and lifetime rules. Register on the thread that runs the plugin load.
	/// Host missile do has 32,713 custom slots before bindings use any. Custom numbers run from 55 to 32,767.
	/// Numbers 53 and 54 are reserved and do not select callable stock functions.
	/// @param context The plugin context.
	/// @param registration The registration settings and callback.
	/// @param function Receives the handle of the function.
	/// @retval Success D2RLoader registered the function.
	/// @retval InvalidArgument The registration or output fails validation.
	/// @retval AlreadyExists The name is already in use for this kind.
	/// @retval LimitReached No slot is available for this function kind.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The plugin is loading on a different thread.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::RegisterMissileFunctionFn registerMissileFunction;

	/// Registers a named object initializer or operation. A mod can select it by its full name.
	///
	/// See registerSkillFunction for name and lifetime rules. Register on the thread that runs the plugin load.
	/// @param context The plugin context.
	/// @param registration The registration settings and callback.
	/// @param function Receives the handle of the function.
	/// @retval Success D2RLoader registered the function.
	/// @retval InvalidArgument The registration or output fails validation.
	/// @retval AlreadyExists The name is already in use for this kind.
	/// @retval LimitReached No slot is available for this function kind.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The plugin is loading on a different thread.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::RegisterObjectFunctionFn registerObjectFunction;

	/// Registers a named item effect. An ItemStatCost row can select it by its full name.
	///
	/// See registerSkillFunction for name and lifetime rules. Register on the thread that runs the plugin load.
	/// @param context The plugin context.
	/// @param registration The registration settings and callback.
	/// @param function Receives the handle of the function.
	/// @retval Success D2RLoader registered the function.
	/// @retval InvalidArgument The registration or output fails validation.
	/// @retval AlreadyExists The name is already in use for this kind.
	/// @retval LimitReached No slot is available for this function kind.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The plugin is loading on a different thread.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::RegisterItemEffectFunctionFn registerItemEffectFunction;

	/// Registers a named monster think function. A MonStats row can select it by its full name.
	///
	/// See registerSkillFunction for name characters and lifetime rules. Register on the thread that runs the plugin load.
	/// AI full names are case-sensitive. The game's link fields fit 47 text bytes, including the plugin ID and colon but
	/// excluding the terminator. The game linker ignores case, so two names that differ only in case cannot coexist.
	/// Monster think runs only on the host. If a name is unresolved, the monster uses regular AI record zero, the game's no-op think.
	/// @param context The plugin context.
	/// @param registration The registration settings and callback.
	/// @param function Receives the handle of the function.
	/// @retval Success D2RLoader registered the function.
	/// @retval InvalidArgument The registration or output fails validation, or the full name exceeds 47 text bytes.
	/// @retval AlreadyExists An AI name is already in use, with the same or different case.
	/// @retval LimitReached No slot is available for this function kind.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The plugin is loading on a different thread.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::RegisterMonsterAiFunctionFn registerMonsterAiFunction;

	/// Registers a named skill description function. A SkillDesc line column can select it by its full name.
	///
	/// See registerSkillFunction for name and lifetime rules. Register on the thread that runs the plugin load.
	/// @param context The plugin context.
	/// @param registration The registration settings and callback.
	/// @param function Receives the handle of the function.
	/// @retval Success D2RLoader registered the function.
	/// @retval InvalidArgument The registration or output fails validation.
	/// @retval AlreadyExists The name is already in use for this kind.
	/// @retval LimitReached No slot is available for this function kind.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The plugin is loading on a different thread.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::RegisterSkillDescriptionFunctionFn registerSkillDescriptionFunction;

	/// Evaluates a compiled Missiles calculation with the missile, its owner, and its skill and level.
	///
	/// The calculation must be an offset stored in a calculation field of the missile's current Missiles row.
	/// An offset of zero can be valid. This call does not require an invocation token.
	/// @param context The plugin context.
	/// @param missile The missile for which to evaluate the calculation.
	/// @param calc The compiled calculation value from the Missiles row.
	/// @param value Receives the signed result of the calculation.
	/// @retval Success D2RLoader wrote the calculation result.
	/// @retval InvalidArgument A required argument fails validation, the unit is not a missile, or the offset is invalid.
	/// @retval NotFound The session, missile, or current missile table data is unavailable.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval OwnerInactive The plugin is not active or D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault The lookup, native evaluation, or write to plugin memory faulted.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	GameFunctions::EvaluateMissileCalcFn evaluateMissileCalc;

	/// Binds a registered function to one row cell. D2RLoader applies bindings during table load.
	///
	/// A binding edits only the in-process row. A mod ships table text to use named function cells. For a BIN-only
	/// table, a plugin can bind an existing row. Each bank resolves bindings again at startup and on supported reload.
	/// The earliest binding for a cell takes effect if different selectors resolve to it. Inspect each bank with
	/// getRowBindingInfo. A binding becomes active at table load. Table loads cannot run during a game, so a binding
	/// cannot change which function the row selects during a game.
	///
	/// Bind on the thread that runs the plugin load, then decide when to act inside the callback. For example, a bound
	/// host skill do callback can handle casts by monsters and call callPreviousFunction for other casters. On success,
	/// return the previous function's result unchanged.
	///
	/// A successful bind reserves one stable slot per physical bank for this run. Startup and supported reload reuse
	/// those slots without allocating new ones.
	///
	/// Single-cell kinds take selector zero. For skill do it selects srvdofunc or cltdofunc. An item cast that selects
	/// an override still uses ItemEffect or ItemCltEffect. Binding the ordinary cell does not bind either override.
	/// Item effects and skill description lines take the selector of their column. A bound skill description function
	/// replaces the line and cannot run its stock text.
	/// A bound monster AI replaces the monster's stock AI in its regular state. Use wrapMonsterAi to keep the stock
	/// preparation and continue into stock AI instead. Special states stay separate. If the plugin unloads
	/// or the function is retired after faults, the monster does nothing in its regular state until the next table load
	/// unless there is a previous plugin function that can still run.
	/// @param context The plugin context.
	/// @param request The function and row selector to bind.
	/// @param binding Receives the handle of the binding.
	/// @retval Success D2RLoader recorded the binding. A row does not have to resolve at this call.
	/// @retval AlreadyBound A binding has this key and cell, or the selectors are already known to resolve to the same cell.
	/// @retval InvalidArgument The request is invalid, including an invalid cell or no name and no row number.
	/// @retval NotFound No registered function has the specified nonzero handle.
	/// @retval OwnerMismatch The function belongs to another plugin load.
	/// @retval LimitReached D2RLoader cannot reserve one slot for each physical bank.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The plugin is loading on a different thread.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::BindFunctionToRowFn bindFunctionToRow;

	/// Calls the previous function of a bound cell or continues a regular stock monster AI wrapper.
	///
	/// This runs the previous callback only. It does not repeat game work that happened before dispatch.
	/// A bound AI replacement can call a previous plugin function only. Inside a stock AI wrapper the next wrapper
	/// or the original think runs with the prepared tick. Only the first continuation runs.
	/// @param context The context of the running callback.
	/// @param call The current invocation token from a bound function or stock AI wrapper.
	/// @param result Required for functions that return a value. For object init, item effect and monster AI,
	/// it may be null. D2RLoader clears a supplied result before replay. On Success it writes the low 32 bits
	/// of the return value, or zero for a function without a return value.
	/// @retval Success The previous function ran. Zero is a valid result. During item preparation you get the
	/// result immediately, but the game applies the effect only if the item change commits.
	/// @retval Busy The wrapper already continued, a pending item change blocked a write, or preparation failed. A supplied
	/// result stays zero. Failed preparation stops the item change even if you ignore Busy. A missing function
	/// or invalid argument alone does not. A blocked independent replay fails only that call, not the pending
	/// item change or an enclosing operateObject request.
	/// @retval Unsupported For SkillDescription, the game formats lines in one function without a callable stock line.
	/// D2RLoader does not change the line buffer. For a bound MonsterAi replacement, the previous function is stock.
	/// D2RLoader runs nothing and writes zero to a supplied result.
	/// @retval NotFound There is no previous function that is still available.
	/// @retval InvalidArgument A required argument fails validation.
	/// @retval OutsideCallback The token is stale, belongs to another thread, or is not current.
	/// @retval OwnerMismatch The current token belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	GameFunctions::CallPreviousFunctionFn callPreviousFunction;

	/// Calls a numbered stock function of the current kind with the current native arguments.
	///
	/// A stock call does not include an effect that a skill substitutes for the stock handler during an event.
	/// A monster AI wrapper can continue with callPreviousFunction. It cannot select an arbitrary stock AI record.
	/// @param context The context of the running callback.
	/// @param call The current invocation token.
	/// @param number The stock function number. Do not pass a plugin function number. For host missile do the stock
	/// range ends at 52. The reserved numbers 53 and 54 are outside that range.
	/// @param result Required for functions that return a value. For object init, item effect and monster AI,
	/// it may be null. D2RLoader clears a supplied result before replay. On Success it writes the low 32 bits
	/// of the return value, or zero for a function without a return value.
	/// @retval Success The stock function ran. Zero is a valid result. During item preparation you get the
	/// result immediately, but the game applies the effect only if the item change commits.
	/// @retval Busy A pending item change blocked a write, or D2RLoader could not prepare the effect. A supplied
	/// result stays zero. Failed preparation stops the item change even if you ignore Busy. An empty slot or
	/// invalid number alone does not. A blocked independent replay fails only that call, not the pending item
	/// change or an enclosing operateObject request.
	/// @retval Unsupported For SkillDescription, the game formats lines in one function without a callable stock line.
	/// D2RLoader does not change the line buffer. For any in-range MonsterAi number, D2RLoader runs nothing and
	/// writes zero to a supplied result.
	/// @retval NotFound The stock slot is empty.
	/// @retval InvalidArgument The stock number is out of range, or another required argument fails validation.
	/// @retval OutsideCallback The token is stale, belongs to another thread, or is not current.
	/// @retval OwnerMismatch The current token belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	GameFunctions::CallStockFunctionFn callStockFunction;

	/// Visits the registered functions of one kind. It reports their full names, plugins, and counts of rows that use them.
	/// @param context The plugin context.
	/// @param kind The function kind to list.
	/// @param callback The function to call for each entry.
	/// @param userData The pointer to pass to the callback. It may be null.
	/// @param count Receives the number of entries delivered. It cannot be null.
	/// @retval Success The visit ended or the callback stopped it.
	/// @retval InvalidArgument A required argument fails validation.
	/// @retval LimitReached D2RLoader could not allocate the function list for this visit.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault Plugin memory or the visitor faulted, or the visitor returned an unknown value.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	GameFunctions::ForEachFunctionFn forEachFunction;

	/// Requests an attack for the monster in the current AI callback. This does not apply damage directly.
	/// @param context The context of the running callback.
	/// @param call The current monster AI invocation token.
	/// @param target The unit to attack.
	/// @param attackNumber The monster's first or second attack.
	/// @retval Success D2RLoader processed the request.
	/// @retval Busy A pending change reserves this monster's path target. The attack was not requested.
	/// @retval InvalidArgument A required argument fails validation.
	/// @retval OutsideCallback The token is stale, belongs to another thread, or is not current.
	/// @retval OwnerMismatch The current token belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @side server
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	GameFunctions::AiAttackFn aiAttack;

	/// Requests a skill the monster has. The game uses the monster's skill entry and level.
	/// @param context The context of the running callback.
	/// @param call The current monster AI invocation token.
	/// @param skillId The Skills.txt row to use.
	/// @param target The target unit, or InvalidUnitHandle to use targetX and targetY.
	/// @param targetX The target x coordinate in subtiles for a point target.
	/// @param targetY The target y coordinate in subtiles for a point target.
	/// @retval Success D2RLoader processed the request.
	/// @retval Busy A pending change reserves this monster's path target. The skill was not requested.
	/// @retval InvalidArgument A required argument fails validation.
	/// @retval OutsideCallback The token is stale, belongs to another thread, or is not current.
	/// @retval OwnerMismatch The current token belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @side server
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	GameFunctions::AiUseSkillFn aiUseSkill;

	/// Requests movement toward a unit or point. This does not tell whether the monster reaches the destination.
	/// @param context The context of the running callback.
	/// @param call The current monster AI invocation token.
	/// @param target The destination unit, or InvalidUnitHandle to use targetX and targetY.
	/// @param targetX The destination x coordinate in subtiles for a point destination.
	/// @param targetY The destination y coordinate in subtiles for a point destination.
	/// @param mode The movement request. Use Approach.
	/// @retval Success D2RLoader processed the request.
	/// @retval Busy A pending change reserves this monster's path target. The move was not requested.
	/// @retval InvalidArgument A required argument fails validation.
	/// @retval OutsideCallback The token is stale, belongs to another thread, or is not current.
	/// @retval OwnerMismatch The current token belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @side server
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	GameFunctions::AiMoveToFn aiMoveTo;

	/// Requests movement away from a point.
	/// @param context The context of the running callback.
	/// @param call The current monster AI invocation token.
	/// @param fromX The x coordinate of the point to flee from, in subtiles.
	/// @param fromY The y coordinate of the point to flee from, in subtiles.
	/// @param distance The requested distance in subtiles on each axis.
	/// @retval Success D2RLoader processed the request.
	/// @retval Busy A pending change reserves this monster's path target. The move was not requested.
	/// @retval InvalidArgument A required argument fails validation.
	/// @retval OutsideCallback The token is stale, belongs to another thread, or is not current.
	/// @retval OwnerMismatch The current token belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @side server
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	GameFunctions::AiFleeFn aiFlee;

	/// Requests a delay before the monster thinks again.
	/// @param context The context of the running callback.
	/// @param call The current monster AI invocation token.
	/// @param frames The delay in game frames.
	/// @retval Success D2RLoader processed the request.
	/// @retval Busy The monster is not in neutral mode and a pending change reserves its path target.
	/// @retval InvalidArgument A required argument fails validation.
	/// @retval OutsideCallback The token is stale, belongs to another thread, or is not current.
	/// @retval OwnerMismatch The current token belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @side server
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	GameFunctions::AiIdleFn aiIdle;

	/// Retires a row binding without editing the live row. It does not unregister the named function.
	///
	/// An accepted removal stops new calls through this binding immediately. It waits for calls through this binding
	/// on other threads. Calls on this thread can finish after removal returns, including a callback that removes its
	/// own binding. Keep the callback data valid while the function is registered and until all its calls finish.
	///
	/// You can call this function during cleanup. D2RLoader normally retires the bindings before it calls the plugin's
	/// unload routine. A missing handle does not tell you whether a call is still running.
	///
	/// After retirement, an existing adapter, including one the game retained, calls the previous function with the
	/// current arguments if callable. Otherwise it supplies the native empty result as far as that site allows.
	/// A skill description adapter gives no line until the next table load.
	///
	/// After removal, unload, or fault retirement, the adapter cannot undo work that happens before the call. This includes
	/// skill presence, cost, and movement checks, host missile link checks and removal, object operation prechecks, item
	/// effect subscriptions and identity checks, and monster AI target selection and initialization.
	///
	/// At startup and on supported reload, D2RLoader restores the authored selector or applies the earliest live binding
	/// waiting for the cell. An unresolved or retired name selects zero. A waiting binding stays CellTaken until that load.
	/// A retired monster AI binding with a stock previous think does nothing in the regular state until that load.
	/// @param context The plugin context that owns the binding.
	/// @param binding The handle from bindFunctionToRow.
	/// @retval Success D2RLoader retired the binding.
	/// @retval Busy This removal would make callbacks wait for each other through row binding removals. This call leaves
	/// the binding unchanged. Keep the handle and callback data. Retry after the callback returns.
	/// @retval NotFound No current binding has this nonzero handle, including a binding already retired at unload.
	/// @retval OwnerMismatch The binding belongs to another plugin load.
	/// @retval InvalidArgument The context is null or the binding handle is zero.
	/// @retval OwnerInactive D2RLoader could not obtain a cleanup lease, for example after the plugin unload finished.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	GameFunctions::UnbindFunctionFromRowFn unbindFunctionFromRow;

	/// Reads the resolution state of one row binding in one bank.
	///
	/// Classic reports the LoD result because both share row storage. The state can change at each supported reload.
	/// Use LifecycleService::registerDataTablesLoadedListener to learn when the new revision is ready.
	/// @param context The plugin context that owns the binding.
	/// @param binding The handle from bindFunctionToRow.
	/// @param bank The data table bank to query.
	/// @param info The output record. Set its structSize before the call.
	/// @retval Success D2RLoader wrote the binding state, even if the row is unresolved or the cell is taken.
	/// @retval NotFound The handle does not identify a current binding.
	/// @retval OwnerMismatch The binding belongs to another plugin load.
	/// @retval InvalidArgument The bank or another argument is invalid, or the output record is too small.
	/// @retval OwnerInactive D2RLoader could not obtain a permitted owner lease.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	GameFunctions::GetRowBindingInfoFn getRowBindingInfo;

	/// Adds a wrapper to the regular stock AI records selected by the plugin. Register on the plugin load thread.
	///
	/// The wrapper runs after the game selects a target and prepares the tick. It does not wrap special states,
	/// alternate transition functions or plugin AI replacements. Each record supports MaxMonsterAiLayers wrappers
	/// across all plugins. A failed registration adds no layers. A registration starts when the plugin becomes active.
	/// @param context The plugin context.
	/// @param registration The selection, priority, callback and optional plugin data. Set reserved to zero.
	/// @param handle Receives the registration handle. It must be writable.
	/// @retval Success D2RLoader registered the wrapper.
	/// @retval InvalidArgument A required pointer is null, the size or reserved field is invalid, or the selection is invalid.
	/// @retval Busy The plugin is already active.
	/// @retval WrongThread The call came from a different thread during load.
	/// @retval OwnerInactive D2RLoader could not obtain a loading owner.
	/// @retval LimitReached A selected record is full or D2RLoader could not reserve the registration.
	/// @retval CallbackFault D2RLoader could not read the registration or selection, or could not write the handle.
	/// @side server
	/// @thread owner
	/// @when load
	/// @since 0.6.0
	GameFunctions::WrapMonsterAiFn wrapMonsterAi;

	/// Removes a stock AI wrapper from all its records, including for existing monsters.
	/// @param context The plugin context.
	/// @param handle The handle from wrapMonsterAi.
	/// @retval Success No call to the wrapper remains or can start.
	/// @retval Busy A call is running. The wrapper stays registered. Try again after the call.
	/// @retval InvalidArgument The context is null or the handle is zero.
	/// @retval NotFound No registration has this handle.
	/// @retval OwnerMismatch A different plugin load owns the wrapper.
	/// @retval OwnerInactive D2RLoader could not obtain access for removal.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	GameFunctions::UnwrapMonsterAiFn unwrapMonsterAi;
};

inline constexpr uint32_t GameFunctionServiceRegisterSkillFunctionFieldEnd
    = static_cast<uint32_t>(offsetof(GameFunctionService, registerSkillFunction) + sizeof(GameFunctions::RegisterSkillFunctionFn));
inline constexpr uint32_t GameFunctionServiceRegisterMissileFunctionFieldEnd
    = static_cast<uint32_t>(offsetof(GameFunctionService, registerMissileFunction) + sizeof(GameFunctions::RegisterMissileFunctionFn));
inline constexpr uint32_t GameFunctionServiceRegisterObjectFunctionFieldEnd
    = static_cast<uint32_t>(offsetof(GameFunctionService, registerObjectFunction) + sizeof(GameFunctions::RegisterObjectFunctionFn));
inline constexpr uint32_t GameFunctionServiceRegisterItemEffectFunctionFieldEnd
    = static_cast<uint32_t>(offsetof(GameFunctionService, registerItemEffectFunction) + sizeof(GameFunctions::RegisterItemEffectFunctionFn));
inline constexpr uint32_t GameFunctionServiceRegisterMonsterAiFunctionFieldEnd
    = static_cast<uint32_t>(offsetof(GameFunctionService, registerMonsterAiFunction) + sizeof(GameFunctions::RegisterMonsterAiFunctionFn));
inline constexpr uint32_t GameFunctionServiceRegisterSkillDescriptionFunctionFieldEnd
    = static_cast<uint32_t>(offsetof(GameFunctionService, registerSkillDescriptionFunction) + sizeof(GameFunctions::RegisterSkillDescriptionFunctionFn));
inline constexpr uint32_t GameFunctionServiceEvaluateMissileCalcFieldEnd  = static_cast<uint32_t>(offsetof(GameFunctionService, evaluateMissileCalc) + sizeof(GameFunctions::EvaluateMissileCalcFn));
inline constexpr uint32_t GameFunctionServiceBindFunctionToRowFieldEnd    = static_cast<uint32_t>(offsetof(GameFunctionService, bindFunctionToRow) + sizeof(GameFunctions::BindFunctionToRowFn));
inline constexpr uint32_t GameFunctionServiceCallPreviousFunctionFieldEnd = static_cast<uint32_t>(offsetof(GameFunctionService, callPreviousFunction) + sizeof(GameFunctions::CallPreviousFunctionFn));
inline constexpr uint32_t GameFunctionServiceCallStockFunctionFieldEnd    = static_cast<uint32_t>(offsetof(GameFunctionService, callStockFunction) + sizeof(GameFunctions::CallStockFunctionFn));
inline constexpr uint32_t GameFunctionServiceForEachFunctionFieldEnd      = static_cast<uint32_t>(offsetof(GameFunctionService, forEachFunction) + sizeof(GameFunctions::ForEachFunctionFn));
inline constexpr uint32_t GameFunctionServiceAiAttackFieldEnd             = static_cast<uint32_t>(offsetof(GameFunctionService, aiAttack) + sizeof(GameFunctions::AiAttackFn));
inline constexpr uint32_t GameFunctionServiceAiUseSkillFieldEnd           = static_cast<uint32_t>(offsetof(GameFunctionService, aiUseSkill) + sizeof(GameFunctions::AiUseSkillFn));
inline constexpr uint32_t GameFunctionServiceAiMoveToFieldEnd             = static_cast<uint32_t>(offsetof(GameFunctionService, aiMoveTo) + sizeof(GameFunctions::AiMoveToFn));
inline constexpr uint32_t GameFunctionServiceAiFleeFieldEnd               = static_cast<uint32_t>(offsetof(GameFunctionService, aiFlee) + sizeof(GameFunctions::AiFleeFn));
inline constexpr uint32_t GameFunctionServiceAiIdleFieldEnd               = static_cast<uint32_t>(offsetof(GameFunctionService, aiIdle) + sizeof(GameFunctions::AiIdleFn));
inline constexpr uint32_t GameFunctionServiceUnbindFunctionFromRowFieldEnd
    = static_cast<uint32_t>(offsetof(GameFunctionService, unbindFunctionFromRow) + sizeof(GameFunctions::UnbindFunctionFromRowFn));
inline constexpr uint32_t GameFunctionServiceGetRowBindingInfoFieldEnd = static_cast<uint32_t>(offsetof(GameFunctionService, getRowBindingInfo) + sizeof(GameFunctions::GetRowBindingInfoFn));
inline constexpr uint32_t GameFunctionServiceWrapMonsterAiFieldEnd     = static_cast<uint32_t>(offsetof(GameFunctionService, wrapMonsterAi) + sizeof(GameFunctions::WrapMonsterAiFn));
inline constexpr uint32_t GameFunctionServiceUnwrapMonsterAiFieldEnd   = static_cast<uint32_t>(offsetof(GameFunctionService, unwrapMonsterAi) + sizeof(GameFunctions::UnwrapMonsterAiFn));
inline constexpr uint32_t GameFunctionServiceSize                      = static_cast<uint32_t>(sizeof(GameFunctionService));
inline constexpr uint32_t GameFunctionServiceRequiredSize              = GameFunctionServiceGetRowBindingInfoFieldEnd;

inline auto HasGameFunctionServiceField(const GameFunctionService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == GameFunctionService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<GameFunctionService>);
static_assert(std::is_trivially_copyable_v<GameFunctionService>);
static_assert(offsetof(GameFunctionService, serviceSize) == 0);
static_assert(offsetof(GameFunctionService, serviceVersion) == 4);
static_assert(offsetof(GameFunctionService, registerSkillFunction) == 8);
static_assert(offsetof(GameFunctionService, registerMissileFunction) == 16);
static_assert(offsetof(GameFunctionService, registerObjectFunction) == 24);
static_assert(offsetof(GameFunctionService, registerItemEffectFunction) == 32);
static_assert(offsetof(GameFunctionService, registerMonsterAiFunction) == 40);
static_assert(offsetof(GameFunctionService, registerSkillDescriptionFunction) == 48);
static_assert(offsetof(GameFunctionService, evaluateMissileCalc) == 56);
static_assert(offsetof(GameFunctionService, bindFunctionToRow) == 64);
static_assert(offsetof(GameFunctionService, callPreviousFunction) == 72);
static_assert(offsetof(GameFunctionService, callStockFunction) == 80);
static_assert(offsetof(GameFunctionService, forEachFunction) == 88);
static_assert(offsetof(GameFunctionService, aiAttack) == 96);
static_assert(offsetof(GameFunctionService, aiUseSkill) == 104);
static_assert(offsetof(GameFunctionService, aiMoveTo) == 112);
static_assert(offsetof(GameFunctionService, aiFlee) == 120);
static_assert(offsetof(GameFunctionService, aiIdle) == 128);
static_assert(offsetof(GameFunctionService, unbindFunctionFromRow) == 136);
static_assert(offsetof(GameFunctionService, getRowBindingInfo) == 144);
static_assert(offsetof(GameFunctionService, wrapMonsterAi) == 152);
static_assert(offsetof(GameFunctionService, unwrapMonsterAi) == 160);
static_assert(sizeof(GameFunctionService) == 168);

}
