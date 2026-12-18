#pragma once

#include <D2RLPlugin/lifecycle_events.h>
#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/skills.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Combat {

/// Identifies a listener that D2RLoader registered. Use it to unregister the listener from its owner plugin.
/// InvalidHandle does not identify a listener.
/// @origin d2rloader
/// @since 0.4.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

/// Reports the outcome of registering or unregistering a combat listener.
/// @origin d2rloader
/// @since 0.4.0
enum class Result : uint32_t {
	/// D2RLoader registered or removed the listener.
	Success          = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument  = 1,
	/// A registration has nonzero flags or a nonzero reserved field.
	Unsupported      = 2,
	/// D2RLoader could not complete the operation because of an internal error.
	Unavailable      = 3,
	/// The handle does not identify a registered listener.
	NotFound         = 4,
	/// D2RLoader could not obtain access for the plugin in its current phase.
	OwnerInactive    = 5,
	/// The handle belongs to a different plugin.
	OwnerMismatch    = 6,
	/// D2RLoader caught a fault during the call, for example while reading input or writing a result.
	CallbackFault    = 7,
	/// The call came from a thread that the function does not accept. Nothing changed.
	/// @since 0.6.0
	WrongThread      = 8,
	/// The process does not run the game logic of this game, for example a multiplayer client. Nothing changed.
	/// @since 0.6.0
	NotAuthoritative = 9,
	/// A unit handle belongs to a game that ended. Nothing changed.
	/// @since 0.6.0
	StaleHandle      = 10,
	/// The requested change could not start. A listener may already have run. Wait for the enclosing operation
	/// to finish, then check the current state before trying again.
	/// @since 0.6.0
	Busy             = 11,
	/// The object that the call would create exists already. Nothing changed. The same call fails until the existing
	/// object ends.
	/// @since 0.6.0
	AlreadyExists    = 12,
	/// The arguments are correct, but a game rule or listener refused the action. Nothing changed.
	/// A later call with the same game state gives the same result.
	/// @since 0.6.0
	Refused          = 13,
};

/// Identifies the path that started a Crushing Blow or timed state effect.
/// @origin d2rloader
/// @since 0.4.0
enum class Origin : uint32_t {
	/// A direct call from game code, for example from a skill or a curse.
	Native           = 0,
	/// The Crushing Blow effect of an item stat.
	ItemCrushingBlow = 1,
	/// Crushing Blow from the Mirrored Blades skill rule.
	MirroredBlades   = 2,
	/// The timed state from an item's Open Wounds stat.
	ItemOpenWounds   = 3,
	/// The timed state from an item's slow effect.
	ItemSlow         = 4,
	/// Fire damage over time from an attack, skill, or item.
	Burn             = 5,
	/// Poison damage over time from an attack, skill, or item.
	Poison           = 6,
	/// A plugin call, for example applyTimedState.
	/// @since 0.6.0
	Plugin           = 7,
	/// A hit that can chill the target, including a freeze that becomes chill.
	/// @since 0.6.0
	Chill            = 8,
	/// A hit that can freeze the target.
	/// @since 0.6.0
	Freeze           = 9,
};

/// Describes a Crushing Blow before it removes life. D2RLoader fills the event, and the listener can change damage.
///
/// Life values use the game's 8.8 fixed-point format. A value of 256 is one hit point.
/// If the effect is not cancelled, D2RLoader writes the remaining life, marks a kill when damage result data is available,
/// and shows the Crushing Blow overlay when damage is positive.
/// @origin d2rloader
/// @since 0.4.0
struct CrushingBlowEvent {
	/// The size of the event in bytes. D2RLoader sets it to CrushingBlowEventSize.
	uint32_t                structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t                flags;
	/// The path that triggered Crushing Blow.
	Origin                  origin;
	/// One if the ranged rule applies, zero otherwise.
	uint32_t                ranged;
	/// The identity of the source of the hit. Its type is Invalid if there is no source.
	Lifecycle::UnitIdentity attacker;
	/// The identity of the unit that loses life.
	Lifecycle::UnitIdentity target;
	/// The native Game object for this hit. It is valid only during the callback.
	Native::Game*           game;
	/// The native Unit object for the attacker, or null if there is no source. It is valid only during the callback.
	Native::Unit*           attackerUnit;
	/// The native Unit object for the target. It is valid only during the callback.
	Native::Unit*           targetUnit;
	/// The positive divisor for the target's life, after target type, boss, player count, and ranged adjustments.
	int32_t                 divisor;
	/// The target's life before this effect, in 8.8 fixed point.
	int32_t                 life;
	/// The target's physical resistance in percent, capped at 100. Only positive resistance reduces the damage.
	int32_t                 resistance;
	/// The life that the game rule would remove after physical resistance, in 8.8 fixed point.
	int32_t                 nativeDamage;
	/// The life to remove, in 8.8 fixed point. D2RLoader starts with nativeDamage. The listener can change it.
	/// A negative value counts as zero. Changing nonzero damage to zero stops later listeners.
	/// Zero after all calls cancels an effect that would have done damage.
	int32_t                 damage;
	/// Reserved for future use. D2RLoader sets it to zero.
	uint32_t                reserved;
};

/// Selects how D2RLoader applies a timed state. The listener can change this action.
/// An unlisted action restores the game's decision and counts as a listener fault.
/// @origin d2rloader
/// @since 0.4.0
enum class StateAction : uint32_t {
	/// Apply the game rule. For an ordinary state from the same skill, the same level refreshes the duration
	/// and writes a changed value. A lower level is rejected. Otherwise, replace the state.
	/// For burn or poison, refresh only if the damage is at least the existing damage.
	Native          = 0,
	/// Do not apply the state. Do not call any later listeners.
	Reject          = 1,
	/// Keep the existing state, if any, and update its value and duration. Without one, apply the state as with Native.
	/// For an ordinary state, zero duration keeps the existing expiry.
	/// Keep the existing level unless the listener changes it.
	/// For burn or poison, this action allows lower damage, but both damage and duration must be positive.
	UpdateExisting  = 2,
	/// Remove the existing state, if any, and create a new one.
	/// Use replaceList for another list of the same state, or replaceCurseList for an exact curse on the target.
	ReplaceExisting = 3,
	/// Create a new list and keep each existing list of the state. For a curse, the unit then has more than one curse.
	/// Each list ends at its own time.
	/// @since 0.6.0
	AddSeparate     = 4,
};

/// Describes a timed state before the game applies it. D2RLoader fills the event after curse resistance and immunity
/// checks, but before it decides what to do with an existing state.
///
/// For Chill and Freeze, the listener can only change duration or set action to Reject.
/// For other states, the listener can change value, duration and action. It can also change level for ordinary states.
/// For burn and poison, a value or duration of zero or less prevents the application, as Reject does.
/// With stacking poison, the existing state matches the source, skill ID, level, and contributor ID.
///
/// Before you read the fields from difficulty through sourceRootOwnerUnit, call HasTimedStateEventField with
/// TimedStateEventRootOwnerFieldEnd. A D2RLoader that sends a smaller event also ignores changes to level.
/// Register with ListenerSelectCurse and check TimedStateEventReplaceCurseListFieldEnd before choosing a curse.
/// Compare sameKindCount with your limit from the caster's stats. For a new curse, use AddSeparate below the limit.
/// At the limit, use ReplaceExisting with the listId you chose from StatService::forEachStatList on the target.
/// Check for a recast first. The first curse the game found need not be the only one on the target.
/// @origin d2rloader
/// @since 0.4.0
struct TimedStateEvent {
	/// The event size in bytes. Use it to check which fields D2RLoader supplied.
	uint32_t                structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t                flags;
	/// The path that started the state application.
	Origin                  origin;
	/// The game's ID for the state to apply. Burn is 115 and poison is 2.
	uint32_t                stateId;
	/// The identity of the unit that caused the state. Its type is Invalid if there is no source.
	Lifecycle::UnitIdentity source;
	/// The identity of the unit that receives the state.
	Lifecycle::UnitIdentity target;
	/// The native Game object for the state application. It is valid only during the callback.
	Native::Game*           game;
	/// The native Unit object for the source, or null if there is no source. It is valid only during the callback.
	Native::Unit*           sourceUnit;
	/// The native Unit object that receives the state. It is valid only during the callback.
	Native::Unit*           targetUnit;
	/// The game's skill ID for the effect. Burn supplies the skill of the hit when known, or zero.
	uint32_t                skillId;
	/// The level to store with the state. A listener can use it to store a count for an ordinary state.
	/// With Native and the same skill, the new level determines whether to refresh, reject, or replace the state.
	/// Burn supplies the known hit level or zero. Poison supplies the level of the hit, which can identify a stack.
	/// D2RLoader ignores edits to level for burn and poison.
	int32_t                 level;
	/// The game's ID for the stat that the state changes, or -1 if there is none. Burn and poison use stat 74.
	int32_t                 statId;
	/// The new value of the stat. For burn and poison, it is positive damage per frame in 8.8 fixed point,
	/// where 256 is one hit point. The listener can change this value.
	int32_t                 value;
	/// The duration in game frames, at 25 frames per second. The listener can change it. Negative edits count as zero.
	/// Zero gives a new ordinary state no expiry and leaves the expiry of a refreshed ordinary state unchanged.
	int32_t                 duration;
	/// One if the target has a matching state, zero otherwise.
	uint32_t                hasExisting;
	/// The matching state's stat value, or zero if there is no matching state or no stat.
	/// For burn and poison, it is the existing damage per frame in 8.8 fixed point.
	int32_t                 existingValue;
	/// The matching state's remaining game frames, or zero if there is no future expiry or no matching state.
	uint32_t                existingFramesLeft;
	/// The rule to use for the state application. D2RLoader starts with Native. The listener can change it.
	StateAction             action;
	/// Reserved for future use. D2RLoader sets it to zero.
	uint32_t                reserved;
	/// The game's difficulty. Zero is Normal, one is Nightmare, and two is Hell.
	/// @since 0.5.0
	uint32_t                difficulty;
	/// The matching state's stored level. Burn and events without a matching state supply zero.
	/// @since 0.5.0
	int32_t                 existingLevel;
	/// The identity of the root owner. D2RLoader first resolves a missile to its shooter if it can find the shooter.
	/// It then follows up to 16 monster owners, including owners of minions, summons, and hirelings.
	/// A player's summon or its missile can resolve to the player. With no owner, this is the source itself.
	/// With no source, the type is Invalid.
	/// @since 0.5.0
	Lifecycle::UnitIdentity sourceRootOwner;
	/// The native Unit object for sourceRootOwner, or null if there is no source. It is valid only during the callback.
	/// @since 0.5.0
	Native::Unit*           sourceRootOwnerUnit;
	/// The number of lists of the same state on the target before this application. For a curse, the number of curses.
	/// @since 0.6.0
	uint32_t                sameKindCount;
	/// Reserved for future use. D2RLoader sets it to zero.
	/// @since 0.6.0
	uint32_t                reserved2;
	/// The listId of the list that ReplaceExisting removes: the list of the state (for a curse, the curse) that the game
	/// found on the target, or zero when it found none. With Native, the game rule decides whether it refreshes or
	/// removes that list. For an ordinary state, the listener can set the listId of another list of the same state on
	/// the target, and ReplaceExisting then removes that list. D2RLoader ignores an edit with an unknown listId.
	/// For burn (state 115) and poison (state 2), the value is the list that the stock path frees, or zero when it frees
	/// none. D2RLoader ignores an edit for burn and poison, because the source, skill, level, and contributor fix their list.
	/// @since 0.6.0
	uint64_t                replaceList;
	/// One if the incoming state is a curse, zero otherwise. D2RLoader ignores edits to this field.
	/// @since 0.6.0
	uint32_t                isCurse;
	uint32_t                reserved3;
	/// With ReplaceExisting, a nonzero listId selects one live curse on the target, even of a different state.
	/// It takes priority over replaceList. Zero keeps the normal replacement rule. Each listener sees the current
	/// choice. A listener with ListenerSelectCurse can change it or clear it. Selecting another action clears it.
	/// D2RLoader checks the final ID after the listeners. A missing list, a different target or a non-curse rejects
	/// the application without replacing a list. Changing the ID without the flag or on a non-curse also rejects it.
	/// Burn and poison ignore this field.
	/// @since 0.6.0
	uint64_t                replaceCurseList;
	/// The hit that caused a burn, or zero if unknown. Check TimedStateEventHitIdFieldEnd before reading it.
	/// @since 0.6.0
	uint64_t                hitId;
};

// The game's effect handler table has the handlers 1 to 40. ItemStatCost.txt
// selects them in itemeventfunc1 and itemeventfunc2, and skills use the same
// table.
inline constexpr uint32_t LastItemEffectHandler = 40;

/// Selects whether an item or skill effect handler runs. The listener can change this action.
/// An unlisted action restores the game's decision and counts as a listener fault.
/// @origin d2rloader
/// @since 0.4.0
enum class ItemEffectAction : uint32_t {
	/// Run the handler as usual.
	Native = 0,
	/// Skip the handler and do not call any later listeners. The skipped handler returns zero.
	Skip   = 1,
};

/// Describes a call to an item or skill effect handler before it runs. D2RLoader fills the event.
/// The listener can change action to skip the handler.
///
/// Mirrored Blades uses its own rule for Crushing Blow in place of handler 16. It still sends this event with handler 16.
/// @origin d2rloader
/// @since 0.4.0
struct ItemEffectEvent {
	/// The size of the event in bytes. D2RLoader sets it to ItemEffectEventSize.
	uint32_t                  structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t                  flags;
	/// The game's effect handler index, from 1 to LastItemEffectHandler.
	uint32_t                  handler;
	/// The game's unit event number, such as the event selected by itemevent1 or itemevent2 for an item stat.
	uint32_t                  eventType;
	/// The identity of the unit that has the effect. Its type is Invalid if the caller supplies no owner.
	Lifecycle::UnitIdentity   owner;
	/// The identity of the other unit in the event. Its type is Invalid if the event has no other unit.
	Lifecycle::UnitIdentity   target;
	/// The native Game pointer supplied to the effect handler. It is valid only during the callback.
	Native::Game*             game;
	/// The native Unit pointer for the owner, or null if no owner is supplied. It is valid only during the callback.
	Native::Unit*             ownerUnit;
	/// The native Unit pointer for the other unit, or null if there is none. It is valid only during the callback.
	Native::Unit*             targetUnit;
	/// The game's damage data for the unit event, if supplied. It can be null and is valid only during the callback.
	const Native::DamageData* damage;
	/// The argument supplied to the handler. For an item stat, bits 32 to 47 hold the stat ID.
	/// Bits 0 to 31 hold the stat layer.
	uint64_t                  argument;
	/// The first signed 32-bit parameter of the handler. Item stat registrations supply zero.
	int32_t                   arg1;
	/// The second signed 32-bit parameter of the handler. Item stat registrations supply zero.
	/// Handler 9 reads the bits of this parameter as the cast ID.
	int32_t                   arg2;
	/// The rule for the handler call. D2RLoader starts with Native. The listener can change it.
	ItemEffectAction          action;
	/// Reserved for future use. D2RLoader sets it to zero.
	uint32_t                  reserved;
};

/// Selects what happens to a pending item skill cast. The listener can change this action while the result is Pending.
/// An unlisted action during Pending restores the game's decision and counts as a listener fault.
/// @origin d2rloader
/// @since 0.4.0
enum class ProcAction : uint32_t {
	/// Let D2RLoader continue to the cast if no later listener cancels it.
	Native = 0,
	/// Do not cast the skill. Do not call any later listeners for Pending. The final result is Cancelled.
	Cancel = 1,
};

/// Reports the stage or outcome of an item skill cast. D2RLoader sets this value.
/// @origin d2rloader
/// @since 0.4.0
enum class ProcResult : uint32_t {
	/// The roll succeeded and the cast is ready to start. This is the only stage where edits take effect.
	Pending   = 0,
	/// The game's cast function reported successful setup, including running the start handlers.
	/// A skill that starts and then has no effect still counts as Cast.
	Cast      = 1,
	/// The game's cast function reported failure.
	Failed    = 2,
	/// A listener stopped the cast before the game attempted it.
	Cancelled = 3,
};

/// Describes an item skill cast after a successful roll. D2RLoader fills the event before the cast and updates it
/// to report the result.
///
/// When result is Pending, the listener can set action to Cancel. The final result is Cast, Failed, or Cancelled.
/// D2RLoader ignores edits to a final result event. It checks the active listeners again for that event,
/// including listeners that did not receive Pending because an earlier listener cancelled the cast.
/// During item preparation, Pending runs immediately. A discarded cast sends no final event.
/// Handler 20 sends no event when ItemTgtDo requires a target but there is none.
/// @origin d2rloader
/// @since 0.4.0
struct ProcCastEvent {
	/// The size of the event in bytes. D2RLoader sets it to ProcCastEventSize.
	uint32_t                structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t                flags;
	/// The game's handler index: 20 for on hit or attack, 21 for when struck, or 30 for on death.
	uint32_t                handler;
	/// The game's ID for the skill. D2RLoader reads it from the item stat layer and accepts IDs up to 32,767.
	uint32_t                skillId;
	/// The identity of the unit with the item stat that triggered the cast.
	Lifecycle::UnitIdentity owner;
	/// The identity of the caster. This is the owner, except that handler 20 uses the target for a skill with ItemTgtDo.
	Lifecycle::UnitIdentity caster;
	/// The identity of the target unit. Its type is Invalid for a cast with no target unit.
	Lifecycle::UnitIdentity target;
	/// The native Game object in which the item effect runs. It is valid only during the callback.
	Native::Game*           game;
	/// The native Unit object that supplies the item stat. It is valid only during the callback.
	Native::Unit*           ownerUnit;
	/// The native Unit object that will cast or attempted to cast the skill. It is valid only during the callback.
	Native::Unit*           casterUnit;
	/// The native Unit pointer for the target. It is null if the cast uses a position instead of a target unit.
	/// It is valid only during the callback.
	Native::Unit*           targetUnit;
	/// The game frame at the start of Pending. The game runs at 25 frames per second.
	uint32_t                gameFrame;
	/// The skill level decoded from the layer of the triggering item stat.
	/// From 0.6.0, the listener can change it while result is Pending. A value below 1 keeps the previous level.
	int32_t                 level;
	/// The game's ID for the item stat that triggered the skill.
	uint32_t                statId;
	/// The layer of the triggering item stat. It encodes both the skill ID and level.
	uint32_t                layer;
	/// The positive chance from the item stat, in percent.
	/// The cast passed a roll from 0 to 99 that was less than this value.
	int32_t                 chance;
	/// The decision for a pending cast. D2RLoader starts with Native and accepts edits only while result is Pending.
	ProcAction              action;
	/// Pending before the cast, or the outcome after the cast or cancellation.
	ProcResult              result;
	/// Reserved for future use. D2RLoader sets it to zero.
	uint32_t                reserved;
	/// The cast group reserved for this proc. It is the same at Pending and at the outcome.
	/// Read it only when structSize covers ProcCastEventCastIdFieldEnd.
	/// @since 0.6.0
	uint64_t                castId;
	/// The hit's cast group when known, or the owner's group at Pending. Zero means unknown.
	/// Read it only when structSize covers ProcCastEventParentCastIdFieldEnd.
	/// @since 0.6.0
	uint64_t                parentCastId;
	/// The ID of the hit that triggered the proc, or zero when unknown.
	/// Read it only when structSize covers ProcCastEventHitIdFieldEnd.
	/// @since 0.6.0
	uint64_t                hitId;
};

// The retail result flags of reflected damage.
inline constexpr uint32_t NativeReflectedResultFlags = 0x4021;

/// Describes damage an item stat returns to the attacker. D2RLoader fills the event before the game applies the damage.
/// The listener can change resultFlags, damage, and duration.
/// @origin d2rloader
/// @since 0.4.0
struct ReflectedDamageEvent {
	/// The size of the event in bytes. D2RLoader sets it to ReflectedDamageEventSize.
	uint32_t                structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t                flags;
	/// The game's handler index: 6 for physical, 10 for lightning, 11 for fire, or 12 for cold.
	uint32_t                handler;
	/// The game's damage result flags. D2RLoader starts with NativeReflectedResultFlags.
	/// A value above 0xFFFF restores the game's decision and counts as a listener fault.
	uint32_t                resultFlags;
	/// The identity of the unit with the item stat that reflects the damage.
	Lifecycle::UnitIdentity owner;
	/// The identity of the original attacker, which receives the reflected damage.
	Lifecycle::UnitIdentity attacker;
	/// The native Game object in which the damage is reflected. It is valid only during the callback.
	Native::Game*           game;
	/// The native Unit object that supplies the reflected damage. It is valid only during the callback.
	Native::Unit*           ownerUnit;
	/// The native Unit object that takes the reflected damage. It is valid only during the callback.
	Native::Unit*           attackerUnit;
	/// The damage to apply in the game's 8.8 fixed-point format, where 256 is one hit point. The listener can edit it.
	/// After all listeners run, zero or a negative value prevents the damage.
	int32_t                 damage;
	/// The cold duration in game frames. Only handler 12 uses it. Other handlers start with zero.
	/// The listener can change it. Negative edits count as zero.
	int32_t                 duration;
};

/// Identifies which part of skill cost handling raised the event. D2RLoader sets this value.
/// @origin d2rloader
/// @since 0.4.0
enum class SkillCostPhase : uint32_t {
	/// The game checks whether the player can pay before the skill starts. D2RLoader ignores changes to action.
	Check   = 0,
	/// The game is about to pay the cost. The listener can take responsibility for paying it.
	Payment = 1,
	/// The client calculates the mana number in a skill tooltip. D2RLoader ignores changes to action.
	/// @since 0.6.0
	Display = 2,
};

/// Selects who pays the cost of a skill. The listener can change this action only in Payment.
/// During Check and Payment, an unlisted action restores the game's decision and counts as a listener fault.
/// @origin d2rloader
/// @since 0.4.0
enum class SkillCostAction : uint32_t {
	/// Let D2RLoader apply the payment rules to the cost and resource selected by the listeners.
	Native  = 0,
	/// The plugin handles payment. D2RLoader does not pay the cost and does not call any later payment listeners.
	Handled = 1,
};

inline constexpr uint32_t SkillCostClient = 1U << 0;

/// Describes the resource cost of a player skill before a check, payment, or display.
///
/// Use the same rule for cost and resourceStat in Check and Payment, so they agree.
/// For affordability, the player needs at least the cost. A life cost without Blood Mana requires more life than the cost.
/// The game uses its Blood Mana payment rule when the state is active and the cost still uses life.
///
/// Some free casts bypass the affordability event. Client events require ListenerIncludeClient.
/// Charge and ammunition events require ListenerIncludeCharges. Display edits affect the mana number,
/// but do not change its label or the mana-per-second number.
/// @origin d2rloader
/// @since 0.4.0
struct SkillCostEvent {
	/// The size of the event in bytes. D2RLoader sets it to SkillCostEventSize.
	uint32_t                structSize;
	/// SkillCostClient when the event comes from the client copy of the game. Otherwise zero.
	uint32_t                flags;
	/// Whether the game checks, pays, or displays the cost.
	SkillCostPhase          phase;
	/// The game's ID for the skill whose cost is being checked or paid.
	uint32_t                skillId;
	/// The identity of the player who would pay for the cast.
	Lifecycle::UnitIdentity caster;
	/// The native Game pointer obtained from the caster. It is valid only during the callback.
	Native::Game*           game;
	/// The native Unit object for the player who would pay. It is valid only during the callback.
	Native::Unit*           casterUnit;
	/// The skill level used to calculate the original cost.
	int32_t                 level;
	/// Editable cost. Life (6) and mana (8) use 8.8 fixed point. Charges (204) use charges, and quantity (70) uses items.
	/// A cost of zero or less deducts nothing.
	int32_t                 cost;
	/// The stat ID. Life or mana can change to either pool. Charge and quantity events keep their original stat.
	uint32_t                resourceStat;
	/// One if the caster has the Blood Mana state, zero otherwise.
	uint32_t                bloodMana;
	/// How to pay the cost. D2RLoader starts with Native and keeps edits only during Payment.
	SkillCostAction         action;
	/// Reserved for future use. D2RLoader sets it to zero.
	uint32_t                reserved;
	/// The item that supplies the charges or the consumed ammunition. Otherwise InvalidUnitHandle.
	/// @since 0.6.0
	UnitHandle              ownerItem;
};

/// Identifies the damage component that D2RLoader selected from the hit. These values are not game element IDs.
/// @origin d2rloader
/// @since 0.4.0
enum class DamageType : uint32_t {
	/// The physical amount, separate from elemental damage.
	Physical  = 0,
	/// The direct fire amount, separate from a burn state.
	Fire      = 1,
	/// The lightning amount of the hit.
	Lightning = 2,
	/// The cold damage amount, not the cold duration.
	Cold      = 3,
	/// The magic damage amount, separate from fire, lightning, and cold.
	Magic     = 4,
	/// The poison amount, separate from duration. DamageBuildEvent can make it immediate.
	Poison    = 5,
};

/// Describes one damage component of a hit. D2RLoader fills the event after the resistance step, including any absorb
/// that the step applies, and before the game adds the components to the total damage.
///
/// Only types with positive damage before resistance send an event. A listener can still see a hit on an immune target.
/// Amounts use the game's 8.8 fixed-point format. A value of 256 is one hit point.
/// @origin d2rloader
/// @since 0.4.0
struct DamageEvent {
	/// The size of the event in bytes. D2RLoader sets it to DamageEventSize.
	uint32_t                structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t                flags;
	/// The damage component that this event describes. Poison can also be immediate damage.
	DamageType              type;
	/// Reserved for future use. D2RLoader sets it to zero.
	uint32_t                reserved;
	/// The identity of the unit that dealt the hit, including the missile for a missile hit.
	/// Its type is Invalid if the game supplies no attacker.
	Lifecycle::UnitIdentity attacker;
	/// The identity of the defender that receives the hit.
	Lifecycle::UnitIdentity target;
	/// The native Game pointer from the resistance calculation. It is valid only during the callback.
	Native::Game*           game;
	/// The native Unit pointer for the source of the hit, or null if the game supplies no attacker.
	/// It is valid only during the callback.
	Native::Unit*           attackerUnit;
	/// The native Unit pointer for the defender. It is valid only during the callback.
	Native::Unit*           targetUnit;
	/// The positive amount of this component before resistance, in 8.8 fixed point.
	int32_t                 baseDamage;
	/// The amount the game will use for this component, in 8.8 fixed point. The listener can change it.
	/// A negative edit counts as zero.
	int32_t                 damage;
	/// The identity of the hit. Each event of one hit has the same nonzero value. Zero when D2RLoader does not know the hit.
	/// Before you read it, call HasDamageEventField with DamageEventHitIdFieldEnd.
	/// @since 0.6.0
	uint64_t                hitId;
};

// HitIdentity::flags
inline constexpr uint32_t HitMelee        = 1U << 0;
inline constexpr uint32_t HitMissile      = 1U << 1;
inline constexpr uint32_t HitCritical     = 1U << 2;
inline constexpr uint32_t HitBlocked      = 1U << 3;
inline constexpr uint32_t HitNoHitEffects = 1U << 4;
inline constexpr uint32_t HitPlugin       = 1U << 5;

/// The hitId value that means "no hit". D2RLoader never gives this value to a hit.
/// @origin d2rloader
/// @since 0.6.0
inline constexpr uint64_t NoHitId = 0;

/// The fields that each event of one hit has. D2RLoader fills them. They are the same in each event of the hit.
///
/// A plugin can use hitId to join the roll, damage build, mitigation, damage, decision, and result events of one hit.
/// @origin d2rloader
/// @since 0.6.0
struct HitIdentity {
	/// The identity of the hit, nonzero and unique in the game process. A melee hit that the game queues keeps its value
	/// until the game applies it.
	uint64_t   hitId;
	/// The identity of the cast that made the hit, or zero when D2RLoader does not know the cast.
	uint64_t   castId;
	/// The unit that hits. For a missile hit, this is the missile.
	UnitHandle attacker;
	/// The unit that gets the credit for the hit: for a missile its shooter, for a pet its owner as the game resolves it.
	/// It is attacker when the hit has no other source.
	UnitHandle source;
	/// The unit that receives the hit.
	UnitHandle target;
	/// The Skills.txt row of the skill of the hit, or zero for a normal attack.
	uint32_t   skillId;
	/// The level of that skill, or zero.
	int32_t    skillLevel;
	/// HitMelee, HitMissile, HitCritical, HitBlocked, HitNoHitEffects, and HitPlugin. Events before the result can
	/// have fewer flags than the result event.
	uint32_t   flags;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t   reserved;
};

/// Selects the roll of a HitRollEvent. D2RLoader sets this value.
/// @origin d2rloader
/// @since 0.6.0
enum class HitRoll : uint32_t {
	/// The chance to hit of the attacker against the defense of the target. Success is a hit.
	ToHit           = 0,
	/// The chance of the target to block with a shield. Success is a block.
	Block           = 1,
	/// The chance of the target to block with a weapon (stat 348). Success is a block.
	WeaponBlock     = 2,
	/// The chance of the target to dodge a melee attack while it stands still (stat 338). Success is a dodge.
	Dodge           = 3,
	/// The chance of the target to avoid a missile while it stands still (stat 339). Success is an avoid.
	Avoid           = 4,
	/// The chance of the target to evade while it moves (stat 340). Success is an evade.
	Evade           = 5,
	/// The critical chance of the weapon mastery of the attacker. Success doubles the physical damage.
	MasteryCritical = 6,
	/// The Critical Strike chance of the attacker (stat 337). Success doubles the physical damage.
	CriticalStrike  = 7,
	/// The Deadly Strike chance of the attacker (stat 141). Success doubles the physical damage.
	DeadlyStrike    = 8,
};

/// Selects the result of a roll. An unlisted action restores the game's decision and counts as a listener fault.
/// @origin d2rloader
/// @since 0.6.0
enum class HitRollAction : uint32_t {
	/// Roll with chance.
	Roll    = 0,
	/// Forces success and stops later listeners. The game still advances its random sequence as for a normal roll.
	Succeed = 1,
	/// Forces failure and stops later listeners. The game still advances its random sequence as for a normal roll.
	Fail    = 2,
};

/// Describes one roll of a hit before the game rolls. The listener can change the chance or force the result.
///
/// The game rolls a number from 0 to 99 and the roll succeeds when the number is less than chance.
///
/// The critical rolls of a missile happen when the game creates the missile. That event belongs to the missile, not to
/// one hit: attacker is the shooter, target is InvalidUnitHandle, flags has HitMissile, and hitId is a nonzero value of
/// its own. Each later impact of the missile is one hit with a new hitId, the same in each event of that impact.
/// @origin d2rloader
/// @since 0.6.0
struct HitRollEvent {
	/// The size of the event in bytes. D2RLoader sets it to HitRollEventSize.
	uint32_t      structSize;
	/// The roll that this event describes.
	HitRoll       roll;
	/// The hit, or for a critical roll at missile creation the missile that the game is about to create.
	HitIdentity   hit;
	/// The chance in percent that the game rule gives, after its own limits (for example 5 to 95 for ToHit).
	int32_t       nativeChance;
	/// The chance in percent to use, from 0 to 100. D2RLoader starts with nativeChance. The listener can change it.
	/// A value outside 0 to 100 restores the game's decision and counts as a listener fault.
	int32_t       chance;
	/// The rule for the roll. D2RLoader starts with Roll. The listener can change it.
	HitRollAction action;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t      reserved;
};

/// Describes the six damage amounts of a hit after the game built them and before resistance.
/// The listener can change each amount, also from zero.
///
/// Amounts use the game's 8.8 fixed-point format. A value of 256 is one hit point. The index is a DamageType value.
/// Check DamageBuildEventAilmentsFieldEnd against structSize before using the fields after damage.
/// Negative edits to burn or a duration count as zero. The game still applies its normal mitigation.
/// @origin d2rloader
/// @since 0.6.0
struct DamageBuildEvent {
	/// The size of the event in bytes. D2RLoader sets it to DamageBuildEventSize.
	uint32_t    structSize;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t    reserved;
	/// The hit.
	HitIdentity hit;
	/// The amounts that the game built, indexed by DamageType.
	int32_t     nativeDamage[6];
	/// The amounts to use, indexed by DamageType. D2RLoader starts with nativeDamage. The listener can change them.
	/// A negative edit counts as zero.
	int32_t     damage[6];
	/// The burn damage per frame before listener edits.
	int32_t     nativeBurn;
	/// The burn duration in frames before listener edits.
	int32_t     nativeBurnFrames;
	/// The poison duration in frames before listener edits.
	int32_t     nativePoisonFrames;
	/// Burn damage per frame. The listener can change it.
	int32_t     burn;
	/// Burn duration in frames. The listener can change it.
	int32_t     burnFrames;
	/// Poison duration in frames. The listener can change it. Zero alone does not remove stacked contributions.
	int32_t     poisonFrames;
	/// Set to one to apply damage[5] once on this hit and discard its timed poison contributions. Zero uses native poison.
	uint32_t    instantPoison;
	uint32_t    reserved2;
};

// MitigationEvent::flags
inline constexpr uint32_t MitigationImmune = 1U << 0;

/// Describes one damage type of a hit before the game applies resistance, flat reduction, and absorb.
/// The listener can change the values that the game uses for this hit.
///
/// The game removes flatReduction first, then resistance percent, then absorbPercent, then absorbFlat. Only physical
/// and magic damage have a flat reduction. Fire, lightning, cold, and magic have absorb.
/// @origin d2rloader
/// @since 0.6.0
struct MitigationEvent {
	/// The size of the event in bytes. D2RLoader sets it to MitigationEventSize.
	uint32_t    structSize;
	/// The damage type of this event.
	DamageType  type;
	/// The hit.
	HitIdentity hit;
	/// The positive amount before mitigation, in 8.8 fixed point.
	int32_t     baseDamage;
	/// The effective resistance in percent, with cap and pierce, from -100 to 100. The listener can change it.
	/// 100 removes all damage of the type. A value outside that range restores the game's decision and counts as a fault.
	int32_t     resistance;
	/// The flat reduction in 8.8 fixed point, zero or more. The listener can change it.
	int32_t     flatReduction;
	/// The absorb in percent, from 0 to 40. The listener can change it within that range.
	int32_t     absorbPercent;
	/// The flat absorb in 8.8 fixed point, zero or more. The listener can change it.
	int32_t     absorbFlat;
	/// MitigationImmune when the game counts the target as immune to the type (resistance 100 or more).
	uint32_t    flags;
	/// Resistance before the game's lower limit. Check MitigationEventMinimumResistanceFieldEnd against structSize.
	int32_t     beforeFloor;
	/// The lower limit, initially -100. With ListenerResistanceFloor, set -1000 through -100.
	/// An explicit change to resistance takes precedence over this limit.
	int32_t     minimumResistance = -100;
};

/// Selects what happens to a hit. An unlisted action restores the game's decision and counts as a listener fault.
/// @origin d2rloader
/// @since 0.6.0
enum class HitAction : uint32_t {
	/// Apply the hit with total.
	Native = 0,
	/// Do not apply the hit: no life loss, no status of this hit (also no poison and no forced death), no thorns damage
	/// back to the attacker, and no hit reaction. Do not call any later listeners. Work that the game did before the hit
	/// decision stays: life steal, mana steal, absorb healing, and the "on hit" item events of the attacker. The hit
	/// still gives one HitResultEvent, with HitResultCancelled.
	Cancel = 1,
};

/// Describes a hit before the game writes the life of the target. The listener can change the total or cancel the hit.
///
/// The commit point is the life write. The hit effects of items and skills (procs, reflection, leech) already ran.
/// A cancel does not undo them. Amounts use the game's 8.8 fixed-point format.
/// @origin d2rloader
/// @since 0.6.0
struct HitEvent {
	/// The size of the event in bytes. D2RLoader sets it to HitEventSize.
	uint32_t    structSize;
	/// The rule for the hit. D2RLoader starts with Native. The listener can change it.
	HitAction   action;
	/// The hit.
	HitIdentity hit;
	/// The life to remove, in 8.8 fixed point. The listener can change it. A negative edit counts as zero.
	int32_t     total;
	/// The amounts after mitigation, indexed by DamageType. Poison can also be immediate damage.
	int32_t     damage[6];
	/// The life of the target before the hit, in 8.8 fixed point.
	int32_t     lifeBefore;
	/// One if the native total removes all life of the target, zero otherwise.
	uint32_t    lethal;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t    reserved;
};

// HitResultEvent::result
inline constexpr uint32_t HitResultDied      = 1U << 0;
inline constexpr uint32_t HitResultCancelled = 1U << 1;

/// Reports the end of a hit after the life write and the hit reaction. D2RLoader fills it. The listener cannot change it.
///
/// Each hit that reaches the hit listeners gives exactly one result, also a hit that a hit listener cancelled. Use
/// hit.hitId to join the result with the other events of the hit. A cancelled hit has HitResultCancelled, total is
/// zero, lifeAfter equals lifeBefore, and HitResultDied is not set. The game wrote no life and showed no hit reaction
/// for it.
/// @origin d2rloader
/// @since 0.6.0
struct HitResultEvent {
	/// The size of the event in bytes. D2RLoader sets it to HitResultEventSize.
	uint32_t    structSize;
	/// HitResultDied when the hit killed the target, HitResultCancelled when a hit listener cancelled it. The two bits
	/// are never set together.
	uint32_t    result;
	/// The hit, with its final flags.
	HitIdentity hit;
	/// The life that the hit removed, in 8.8 fixed point.
	int32_t     total;
	/// The life of the target before the hit, in 8.8 fixed point.
	int32_t     lifeBefore;
	/// The life of the target after the hit, in 8.8 fixed point.
	int32_t     lifeAfter;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t    reserved;
};

/// Selects what happens to a life tick. An unlisted action counts as a listener fault.
/// D2RLoader restores the original action and amount but keeps the first valid choice of kill credit.
/// @origin d2rloader
/// @since 0.6.0
enum class LifeTickAction : uint32_t {
	/// Remove amount.
	Native = 0,
	/// Remove no life in this tick. Do not call any later listeners.
	Skip   = 1,
};

/// Describes a regeneration tick that is about to remove life: poison, burn, open wounds, or a drain.
/// The listener can change the amount or skip the tick.
/// @origin d2rloader
/// @since 0.6.0
struct LifeTickEvent {
	/// The size of the event in bytes. D2RLoader sets it to LifeTickEventSize.
	uint32_t       structSize;
	/// The rule for the tick. D2RLoader starts with Native. The listener can change it.
	LifeTickAction action;
	/// The unit that loses life.
	UnitHandle     unit;
	/// The unit that gets the credit for a kill by this tick, or InvalidUnitHandle when the game gives none.
	UnitHandle     credit;
	/// The listId of the timed list that removes the most life in this tick, or zero.
	uint64_t       listId;
	/// The States.txt row of that list, or NoState when listId is zero.
	uint32_t       stateId;
	/// The life to remove in this tick, in 8.8 fixed point. The listener can change it. A negative edit counts as zero.
	int32_t        amount;
	/// The life of the unit before the tick, in 8.8 fixed point.
	int32_t        life;
	/// One if the native amount removes all life of the unit, zero otherwise. Always zero for a player: the game keeps
	/// a player at one hit point in a tick.
	uint32_t       lethal;
	/// With ListenerSelectLifeTickCredit, select another host player or monster for a lethal monster tick.
	/// The first valid choice wins. Later listeners cannot change it or clear it by writing zero.
	/// The game uses native credit if no listener made a valid choice or the chosen handle is stale at death.
	/// Check LifeTickEventSelectedCreditFieldEnd against structSize before access.
	UnitHandle     selectedCredit = InvalidUnitHandle;
};

/// Selects what happens at a death decision. An unlisted action restores the game's decision and counts as a listener fault.
/// @origin d2rloader
/// @since 0.6.0
enum class DeathAction : uint32_t {
	/// The unit dies.
	Native = 0,
	/// The unit lives with life. Do not call any later listeners.
	Spare  = 1,
};

/// Describes a unit that the host is about to kill, before the death effects and the drop.
/// The listener can spare the unit.
/// @origin d2rloader
/// @since 0.6.0
struct UnitDeathEvent {
	/// The size of the event in bytes. D2RLoader sets it to UnitDeathEventSize.
	uint32_t    structSize;
	/// The rule for the death. D2RLoader starts with Native. The listener can change it.
	DeathAction action;
	/// The unit that dies: a monster, a player, or a pet.
	UnitHandle  unit;
	/// The killer as the game gives it, or InvalidUnitHandle.
	UnitHandle  killer;
	/// The hitId of the hit that kills, or zero for a death without a hit, for example a life tick.
	uint64_t    hitId;
	/// The life of the unit with Spare, in 8.8 fixed point. D2RLoader starts with 256 (one hit point) and uses at
	/// least 256. The listener can change it.
	int32_t     life;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t    reserved;
};

/// When a hit or life change sets the unit's life to zero, D2RLoader sends this notice before the game starts the death.
/// Each death has one notice.
///
/// The first hit or life tick that takes the unit's life to zero in a frame is the cause. Its hitId is the death's ID.
/// A life tick uses NoHitId.
///
/// In rare cases, no death follows in that frame. This can happen if a listener restores life or makes a hit lethal
/// when the hit has no hit reaction.
/// @origin d2rloader
/// @since 0.6.0
struct UnitKilledEvent {
	/// The size of the event in bytes. D2RLoader sets it to UnitKilledEventSize.
	uint32_t   structSize;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t   reserved;
	/// The unit that dies.
	UnitHandle unit;
	/// The killer as the game gives it, or InvalidUnitHandle.
	UnitHandle killer;
	/// The unit that gets the credit: the root owner of the killer, for example the player of a pet or of a missile.
	UnitHandle credit;
	/// The hitId of the hit that kills, or zero for a death without a hit.
	uint64_t   hitId;
};

/// Gives the reason why a timed state list ended. D2RLoader sets this value.
/// @origin d2rloader
/// @since 0.6.0
enum class TimedStateEndReason : uint32_t {
	/// The list reached its expiry frame.
	Expired         = 0,
	/// A new application of the state replaced the list.
	Replaced        = 1,
	/// A plugin ended the list with endTimedState.
	RemovedByPlugin = 2,
	/// The unit died, and the state does not stay after death.
	UnitDied        = 3,
	/// The game removed the list for another reason. Examples: a hit removes a state that States.txt marks with
	/// remhit, or a skill or a potion removes curses or poison.
	Removed         = 4,
};

/// Reports a timed state list that ended. D2RLoader fills it after the game detached the list.
/// @origin d2rloader
/// @since 0.6.0
struct TimedStateEndEvent {
	/// The size of the event in bytes. D2RLoader sets it to TimedStateEndEventSize.
	uint32_t            structSize;
	/// Why the list ended.
	TimedStateEndReason reason;
	/// The unit that had the list.
	UnitHandle          unit;
	/// The unit that applied the list, or InvalidUnitHandle when it is not in the game.
	UnitHandle          source;
	/// The listId of the list. It is the value that StatListInfo gave while the list existed.
	uint64_t            listId;
	/// The States.txt row of the list.
	uint32_t            stateId;
	/// The Skills.txt row of the skill that applied the list, or zero when D2RLoader does not know it.
	uint32_t            skillId;
	/// The level of that skill, or zero.
	int32_t             level;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t            reserved;
};

// ResistanceInfo::flags
inline constexpr uint32_t ResistanceImmune = 1U << 0;

/// The resistance that the game uses for one attacker and one target now. D2RLoader fills it. The plugin sets
/// structSize.
/// @origin d2rloader
/// @since 0.6.0
struct ResistanceInfo {
	/// The size of this structure in bytes. Set it to ResistanceInfoSize.
	uint32_t structSize;
	/// ResistanceImmune when the target is immune to the type for this attacker.
	uint32_t flags;
	/// The effective resistance in percent that the game uses, with immunity break, pierce, the difficulty penalty, the
	/// cap, and the floor of -100.
	int32_t  resistance;
	/// The resistance stat of the target, before immunity break and pierce.
	int32_t  baseResistance;
	/// The cap of the target for the type. Monsters that are not hirelings have no cap: the value is 100.
	int32_t  maximum;
	/// The resistance that the pierce of the attacker removes, zero or more.
	int32_t  pierce;
};

// DamageRequest::flags
/// Skip resistance and use the supplied amounts as final damage. The game uses the melee hit form, as it does
/// after it has applied mitigation to a melee hit. This also selects the melee item events unless ApplyNoHitEffects is set.
inline constexpr uint32_t ApplyNoResistance  = 1U << 0;
/// Apply secondary damage, the form that the game uses for Thorns, Iron Maiden, and damage from an aura pulse.
/// Secondary damage stops these hit and kill effects:
///
/// - Hit item effects such as "chance to cast on striking" and "when struck".
/// - Crushing Blow, damage sharing by a Blood Golem, and Sigil Death.
/// - Kill item effects and Sigil Death Explosion.
/// - Slain Monsters Rest in Peace. Find Item can still get an extra drop from an otherwise eligible corpse.
/// - Damage sharing by Health Link.
/// - Effects that a mod adds through the item events of a hit or a kill.
///
/// The flag leaves the hit's own damage amounts, kill credit, experience, and normal monster drop rules in place.
inline constexpr uint32_t ApplyNoHitEffects  = 1U << 1;
inline constexpr uint32_t ApplyNoHitReaction = 1U << 2;

/// A hit that a plugin asks D2RLoader to deal with applyDamage. The plugin fills it.
/// @origin d2rloader
/// @since 0.6.0
struct DamageRequest {
	/// The size of this structure in bytes. Set it to DamageRequestSize.
	uint32_t   structSize;
	/// ApplyNoResistance, ApplyNoHitEffects, and ApplyNoHitReaction. Zero applies resistance, hit effects, and the hit
	/// reaction.
	uint32_t   flags;
	/// The unit that deals the hit and gets the credit. It cannot be InvalidUnitHandle.
	UnitHandle source;
	/// The unit that receives the hit: a player or a monster.
	UnitHandle target;
	/// The amounts in 8.8 fixed point, indexed by DamageType. Each amount is zero or more. The poison amount is direct damage:
	/// the request has no poison duration, so no poison effect over time starts.
	int32_t    damage[6];
	/// The Skills.txt row to name in the events, or zero.
	uint32_t   skillId;
	/// The skill level to name in the events, or zero.
	int32_t    skillLevel;
};

/// The result of applyDamage. D2RLoader fills it. The plugin sets structSize.
/// @origin d2rloader
/// @since 0.6.0
struct DamageResult {
	/// The size of this structure in bytes. Set it to DamageResultSize.
	uint32_t structSize;
	/// HitResultDied when the hit killed the target, HitResultCancelled when a hit listener cancelled it.
	uint32_t result;
	/// The hitId that the listeners saw.
	uint64_t hitId;
	/// The life that the hit removed, in 8.8 fixed point.
	int32_t  lifeLoss;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t reserved;
};

inline constexpr uint32_t MaxTimedStateStats = 16;

/// One stat of a TimedStateRequest.
/// @origin d2rloader
/// @since 0.6.0
struct TimedStateStat {
	/// The ItemStatCost.txt row, from 0 to 32,767.
	uint32_t statId;
	/// The layer, for example a skill ID for a skill stat. Most stats use layer zero.
	uint32_t layer;
	/// The value that the list adds, in the units of the game.
	int32_t  value;
	/// Reserved. Set it to zero.
	uint32_t reserved;
};

/// A timed state that a plugin puts on a unit with applyTimedState. The plugin fills it.
/// @origin d2rloader
/// @since 0.6.0
struct TimedStateRequest {
	/// The size of this structure in bytes. Set it to TimedStateRequestSize.
	uint32_t       structSize;
	/// Request flags. Set this field to zero.
	uint32_t       flags;
	/// The unit that receives the state: a player or a monster.
	UnitHandle     unit;
	/// The unit that applies the state. InvalidUnitHandle uses unit.
	UnitHandle     source;
	/// The States.txt row, from 1 to 32,767.
	uint32_t       stateId;
	/// The Skills.txt row to store with the list, or zero.
	uint32_t       skillId;
	/// The level to store with the list.
	int32_t        level;
	/// The duration in game frames, at 25 frames per second. Zero gives a list without an end.
	int32_t        duration;
	/// The number of entries of stats that D2RLoader uses, from 0 to MaxTimedStateStats.
	uint32_t       statCount;
	/// Reserved. Set it to zero.
	uint32_t       reserved;
	/// The stats of the list.
	TimedStateStat stats[MaxTimedStateStats];
};

/// The result of applyTimedState. D2RLoader fills it. The plugin sets structSize.
/// @origin d2rloader
/// @since 0.6.0
struct TimedStateResult {
	/// The size of this structure in bytes. Set it to TimedStateResultSize.
	uint32_t    structSize;
	/// The action that the timed state listeners selected. Reject means that the unit has no new list.
	StateAction action;
	/// The listId of the list that the unit has now, or zero after Reject.
	uint64_t    listId;
};

// Listeners run on the game server thread inside the effect, highest priority
// first, then in registration order. Each listener sees the changes of the
// listeners before it. The native pointers are D2R Game and Unit objects that
// stay valid only until the callback returns. Do not free units or start a new
// effect on the same target from the callback. Only the hosting process runs
// these rules; a multiplayer client does not.
/// Receives a Crushing Blow before it removes life. Change event.damage to select the amount of life to remove.
///
/// Do not free units or start a new effect on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The Crushing Blow event. It cannot be null. The event and its native pointers are valid only for this call.
/// @param userData The pointer supplied in CrushingBlowListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using CrushingBlowCallback    = void(__cdecl*)(const PluginContext* context, CrushingBlowEvent* event, void* userData) noexcept;
/// Receives a proposed timed state before D2RLoader applies it. Change its value, duration, or action,
/// or change the level of an ordinary state.
///
/// Do not free units or start a new effect on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The timed state event. It cannot be null. The event and its native pointers are valid only for this call.
/// @param userData The pointer supplied in TimedStateListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using TimedStateCallback      = void(__cdecl*)(const PluginContext* context, TimedStateEvent* event, void* userData) noexcept;
/// Receives an item or skill effect before the handler runs. Set event.action to Skip to stop that handler call.
///
/// Do not free units or start a new effect on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The handler call. It cannot be null. The event and its native pointers are valid only for this call.
/// @param userData The pointer supplied in ItemEffectListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ItemEffectCallback      = void(__cdecl*)(const PluginContext* context, ItemEffectEvent* event, void* userData) noexcept;
/// Receives a pending item skill cast or its final result. Only changes to action and level during Pending affect the cast.
///
/// Do not free units or start a new effect on the unit that took the triggering hit during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The item skill cast event. It cannot be null. It and its native pointers are valid only for this call.
/// @param userData The pointer supplied in ProcCastListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ProcCastCallback        = void(__cdecl*)(const PluginContext* context, ProcCastEvent* event, void* userData) noexcept;
/// Receives reflected damage before it is applied. Change its amount, result flags, or cold duration.
/// A later listener can restore damage that an earlier one set to zero.
///
/// Do not free units or start a new effect on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The reflected damage event. It cannot be null. It and its native pointers are valid only for this call.
/// @param userData The pointer supplied in ReflectedDamageListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using ReflectedDamageCallback = void(__cdecl*)(const PluginContext* context, ReflectedDamageEvent* event, void* userData) noexcept;
/// Receives a player skill cost during Check, Payment, or Display. Change the cost before the game uses it.
///
/// Do not free units or start a new effect on the caster during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The skill cost event. It cannot be null. The event and its native pointers are valid only for this call.
/// @param userData The pointer supplied in SkillCostListener. It can be null.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.4.0
using SkillCostCallback       = void(__cdecl*)(const PluginContext* context, SkillCostEvent* event, void* userData) noexcept;
/// Receives a damage component after resistance. Change event.damage to select the amount that the game uses for this type.
///
/// Do not free units or start a new effect on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The damage component. It cannot be null. The event and its native pointers are valid only for this call.
/// @param userData The pointer supplied in DamageListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.4.0
using DamageCallback          = void(__cdecl*)(const PluginContext* context, DamageEvent* event, void* userData) noexcept;
/// Receives one roll of a hit before the game rolls. Change event.chance, or set event.action to force the result.
///
/// Do not free units or start a new hit on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The roll. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in HitRollListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using HitRollCallback         = void(__cdecl*)(const PluginContext* context, HitRollEvent* event, void* userData) noexcept;
/// Receives the six damage amounts of a hit before resistance. Change event.damage.
///
/// Do not free units or start a new hit on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The damage amounts. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in DamageBuildListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using DamageBuildCallback     = void(__cdecl*)(const PluginContext* context, DamageBuildEvent* event, void* userData) noexcept;
/// Receives one damage type of a hit before resistance and absorb. Change the mitigation values of this hit.
///
/// Do not free units or start a new hit on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The mitigation values. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in MitigationListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using MitigationCallback      = void(__cdecl*)(const PluginContext* context, MitigationEvent* event, void* userData) noexcept;
/// Receives a hit before the game writes the life of the target. Change event.total, or cancel the hit.
///
/// Do not free units or start a new hit on the target during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The hit. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in HitListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using HitCallback             = void(__cdecl*)(const PluginContext* context, HitEvent* event, void* userData) noexcept;
/// Receives the result of a hit after the life write and the hit reaction.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The result. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in HitResultListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using HitResultCallback       = void(__cdecl*)(const PluginContext* context, const HitResultEvent* event, void* userData) noexcept;
/// Receives a regeneration tick that is about to remove life. Change event.amount, or skip the tick.
///
/// Do not free units during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The tick. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in LifeTickListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using LifeTickCallback        = void(__cdecl*)(const PluginContext* context, LifeTickEvent* event, void* userData) noexcept;
/// Receives a unit that the host is about to kill. Set event.action to Spare to keep it alive.
///
/// Do not free units during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The death. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in UnitDeathListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using UnitDeathCallback       = void(__cdecl*)(const PluginContext* context, UnitDeathEvent* event, void* userData) noexcept;
/// Receives a kill when the unit's life reaches zero, before the death effects and the drop. See UnitKilledEvent.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The kill. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in UnitKilledListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using UnitKilledCallback      = void(__cdecl*)(const PluginContext* context, const UnitKilledEvent* event, void* userData) noexcept;
/// Receives a timed state list that ended.
///
/// D2RLoader delivers this notice in the same game tick or the next one, after the call or game code that ended the list.
/// The unit is valid in the callback. If the unit left the game before delivery, D2RLoader sends no notice for its lists.
/// The reason gives the cause of the end.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The ended list. It cannot be null. It is valid only for this call.
/// @param userData The pointer supplied in TimedStateEndListener. It can be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using TimedStateEndCallback   = void(__cdecl*)(const PluginContext* context, const TimedStateEndEvent* event, void* userData) noexcept;

/// Registers a listener for Crushing Blow from any source. The plugin fills it for registerCrushingBlowListener.
/// @origin d2rloader
/// @since 0.4.0
struct CrushingBlowListener {
	/// The size in bytes. Set this field to CrushingBlowListenerSize.
	uint32_t             structSize;
	/// Registration flags. Set this field to zero.
	uint32_t             flags;
	/// The order for Crushing Blow calls. Higher values run first, and ties use registration order.
	int32_t              priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t             reserved;
	/// The function that receives each Crushing Blow event. It cannot be null.
	CrushingBlowCallback callback;
	/// A plugin pointer passed to callback for each Crushing Blow event. It can be null.
	void*                userData;
};

inline constexpr uint32_t AnyState = 0xFFFFFFFFU;

/// Registers a listener for one or all timed states. The plugin fills this structure for registerTimedStateListener.
/// @origin d2rloader
/// @since 0.4.0
struct TimedStateListener {
	/// The size in bytes. Set this field to TimedStateListenerSize.
	uint32_t           structSize;
	/// Combine ListenerSelectCurse for exact curse selection and ListenerIncludeCold for hit chill and freeze, or use zero.
	uint32_t           flags;
	/// The order among listeners that match a timed state. Higher values run first, and ties use registration order.
	int32_t            priority;
	/// The game's ID of the state to receive. Use AnyState to receive every timed state.
	uint32_t           stateId;
	/// The function that receives matching timed states. It cannot be null.
	TimedStateCallback callback;
	/// A plugin pointer passed to callback for each matching state. It can be null.
	void*              userData;
};

inline constexpr uint32_t AnyHandler = 0xFFFFFFFFU;

/// Registers a listener for one or all effect handlers. The plugin fills this structure for registerItemEffectListener.
/// @origin d2rloader
/// @since 0.4.0
struct ItemEffectListener {
	/// The size in bytes. Set this field to ItemEffectListenerSize.
	uint32_t           structSize;
	/// Registration flags. Set this field to zero.
	uint32_t           flags;
	/// The order among listeners that match a handler. Higher values run first, and ties use registration order.
	int32_t            priority;
	/// The game's effect handler index, from 1 to LastItemEffectHandler. Use AnyHandler to receive every handler.
	uint32_t           handler;
	/// The function that receives matching handler calls. It cannot be null.
	ItemEffectCallback callback;
	/// A plugin pointer passed to callback for each matching handler call. It can be null.
	void*              userData;
};

/// Registers a listener for item skill casts. The plugin fills this structure for registerProcCastListener.
/// @origin d2rloader
/// @since 0.4.0
struct ProcCastListener {
	/// The size in bytes. Set this field to ProcCastListenerSize.
	uint32_t         structSize;
	/// Registration flags. Set this field to zero.
	uint32_t         flags;
	/// The order for both pending casts and final results. Higher values run first, and ties use registration order.
	int32_t          priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t         reserved;
	/// The function that receives pending casts and final results. It cannot be null.
	ProcCastCallback callback;
	/// A plugin pointer passed to callback for both stages of the cast. It can be null.
	void*            userData;
};

/// Registers a listener for damage that item stats return to an attacker. The plugin fills this structure
/// for registerReflectedDamageListener.
/// @origin d2rloader
/// @since 0.4.0
struct ReflectedDamageListener {
	/// The size in bytes. Set this field to ReflectedDamageListenerSize.
	uint32_t                structSize;
	/// Registration flags. Set this field to zero.
	uint32_t                flags;
	/// The order for reflected damage calls. Higher values run first, and ties use registration order.
	int32_t                 priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                reserved;
	/// The function that receives damage before it is reflected. It cannot be null.
	ReflectedDamageCallback callback;
	/// A plugin pointer passed to callback when damage is about to be reflected. It can be null.
	void*                   userData;
};

/// Registers a listener for player skill costs. The plugin fills this structure for registerSkillCostListener.
/// @origin d2rloader
/// @since 0.4.0
struct SkillCostListener {
	/// The size in bytes. Set this field to SkillCostListenerSize.
	uint32_t          structSize;
	/// ListenerIncludeClient for client events and ListenerIncludeCharges for charges and ammunition. Zero selects host life and mana costs.
	uint32_t          flags;
	/// The order for cost calls. Higher values run first, and ties use registration order.
	int32_t           priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t          reserved;
	/// The function that receives the selected cost events. It cannot be null.
	SkillCostCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*             userData;
};

/// Registers a listener for individual damage components. The plugin fills this structure for registerDamageListener.
/// @origin d2rloader
/// @since 0.4.0
struct DamageListener {
	/// The size in bytes. Set this field to DamageListenerSize.
	uint32_t       structSize;
	/// Registration flags. Set this field to zero.
	uint32_t       flags;
	/// The order for each damage component. Higher values run first, and ties use registration order.
	int32_t        priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t       reserved;
	/// The function that receives damage components after resistance. It cannot be null.
	DamageCallback callback;
	/// A plugin pointer passed to callback for each damage component. It can be null.
	void*          userData;
};

/// Registers a listener for the rolls of a hit. The plugin fills this structure for registerHitRollListener.
/// @origin d2rloader
/// @since 0.6.0
struct HitRollListener {
	/// The size in bytes. Set this field to HitRollListenerSize.
	uint32_t        structSize;
	/// Registration flags. Set this field to zero.
	uint32_t        flags;
	/// The order for each roll. Higher values run first, and ties use registration order.
	int32_t         priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t        reserved;
	/// The function that receives each roll. It cannot be null.
	HitRollCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*           userData;
};

/// Registers a listener for the damage amounts of a hit. The plugin fills this structure for
/// registerDamageBuildListener.
/// @origin d2rloader
/// @since 0.6.0
struct DamageBuildListener {
	/// The size in bytes. Set this field to DamageBuildListenerSize.
	uint32_t            structSize;
	/// Registration flags. Set this field to zero.
	uint32_t            flags;
	/// The order for each hit. Higher values run first, and ties use registration order.
	int32_t             priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t            reserved;
	/// The function that receives each hit. It cannot be null.
	DamageBuildCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*               userData;
};

/// Registers a listener for the mitigation of each damage type. The plugin fills this structure for
/// registerMitigationListener.
/// @origin d2rloader
/// @since 0.6.0
struct MitigationListener {
	/// The size in bytes. Set this field to MitigationListenerSize.
	uint32_t           structSize;
	/// Set ListenerResistanceFloor to edit minimumResistance, or zero.
	uint32_t           flags;
	/// The order for each damage type. Higher values run first, and ties use registration order.
	int32_t            priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t           reserved;
	/// The function that receives each damage type. It cannot be null.
	MitigationCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*              userData;
};

/// Registers a listener for the hit decision. The plugin fills this structure for registerHitListener.
/// @origin d2rloader
/// @since 0.6.0
struct HitListener {
	/// The size in bytes. Set this field to HitListenerSize.
	uint32_t    structSize;
	/// Registration flags. Set this field to zero.
	uint32_t    flags;
	/// The order for each hit. Higher values run first, and ties use registration order.
	int32_t     priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t    reserved;
	/// The function that receives each hit. It cannot be null.
	HitCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*       userData;
};

/// Registers a listener for the result of each hit. The plugin fills this structure for registerHitResultListener.
/// @origin d2rloader
/// @since 0.6.0
struct HitResultListener {
	/// The size in bytes. Set this field to HitResultListenerSize.
	uint32_t          structSize;
	/// Registration flags. Set this field to zero.
	uint32_t          flags;
	/// The order for each result. Higher values run first, and ties use registration order.
	int32_t           priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t          reserved;
	/// The function that receives each result. It cannot be null.
	HitResultCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*             userData;
};

/// Registers a listener for regeneration ticks that remove life. The plugin fills this structure for
/// registerLifeTickListener.
/// @origin d2rloader
/// @since 0.6.0
struct LifeTickListener {
	/// The size in bytes. Set this field to LifeTickListenerSize.
	uint32_t         structSize;
	/// Set ListenerSelectLifeTickCredit to choose kill credit, or zero.
	uint32_t         flags;
	/// The order for each tick. Higher values run first, and ties use registration order.
	int32_t          priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t         reserved;
	/// The function that receives each tick. It cannot be null.
	LifeTickCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*            userData;
};

/// Registers a listener for the death decision. The plugin fills this structure for registerUnitDeathListener.
/// @origin d2rloader
/// @since 0.6.0
struct UnitDeathListener {
	/// The size in bytes. Set this field to UnitDeathListenerSize.
	uint32_t          structSize;
	/// Registration flags. Set this field to zero.
	uint32_t          flags;
	/// The order for each death. Higher values run first, and ties use registration order.
	int32_t           priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t          reserved;
	/// The function that receives each death. It cannot be null.
	UnitDeathCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*             userData;
};

/// Registers a listener for kills. The plugin fills this structure for registerUnitKilledListener.
/// @origin d2rloader
/// @since 0.6.0
struct UnitKilledListener {
	/// The size in bytes. Set this field to UnitKilledListenerSize.
	uint32_t           structSize;
	/// Registration flags. Set this field to zero.
	uint32_t           flags;
	/// The order for each kill. Higher values run first, and ties use registration order.
	int32_t            priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t           reserved;
	/// The function that receives each kill. It cannot be null.
	UnitKilledCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*              userData;
};

/// Registers a listener for the end of one or all timed states. The plugin fills this structure for
/// registerTimedStateEndListener.
/// @origin d2rloader
/// @since 0.6.0
struct TimedStateEndListener {
	/// The size in bytes. Set this field to TimedStateEndListenerSize.
	uint32_t              structSize;
	/// Registration flags. Set this field to zero.
	uint32_t              flags;
	/// The order among listeners that match a state. Higher values run first, and ties use registration order.
	int32_t               priority;
	/// The game's ID of the state to receive. Use AnyState to receive every state.
	uint32_t              stateId;
	/// The function that receives each ended list. It cannot be null.
	TimedStateEndCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*                 userData;
};

/// Identifies an aura that a plugin started with startAura. InvalidAura does not identify an aura.
/// @origin d2rloader
/// @since 0.6.0
using AuraHandle                        = uint64_t;
inline constexpr AuraHandle InvalidAura = 0;

/// Selects what happens to an aura pulse.
/// @origin d2rloader
/// @since 0.6.0
enum class AuraTickAction : uint32_t {
	/// Run the pulse.
	Native = 0,
	/// Do not cast in this pulse or call later listeners. The aura stays and can pulse again.
	Skip   = 1,
};

/// Tells which path pulses the aura.
/// @origin d2rloader
/// @since 0.6.0
enum class AuraSource : uint32_t {
	/// The aura of the selected skill of a player or a monster (event 8).
	Skill  = 0,
	/// The aura of an equipped item (event 9).
	Item   = 1,
	/// An aura that a plugin started with startAura. D2RLoader schedules its pulses separately from item auras.
	Plugin = 2,
};

/// Describes one aura pulse before the cast. A listener can change only action.
/// @origin d2rloader
/// @since 0.6.0
struct AuraTickEvent {
	/// The size in bytes, AuraTickEventSize.
	uint32_t       structSize;
	/// The decision for this pulse. D2RLoader sets it to Native before the first listener.
	AuraTickAction action;
	/// The unit that pulses the aura.
	UnitHandle     unit;
	/// The Skills.txt row of the aura.
	uint32_t       skillId;
	/// The level that this pulse uses.
	int32_t        level;
	/// The path that pulses the aura.
	AuraSource     source;
	uint32_t       reserved;
	/// The handle of the plugin aura, or InvalidAura for another source.
	AuraHandle     aura;
	/// The game's cast ID for the pulse.
	uint64_t       castId;
};

/// Receives an aura pulse before it casts.
/// @param context The plugin context.
/// @param event The pulse and its decision. The pointer is valid only during this call.
/// @param userData The pointer from AuraTickListener.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using AuraTickCallback = void(__cdecl*)(const PluginContext* context, AuraTickEvent* event, void* userData) noexcept;

/// Registers a listener for aura pulses. The plugin fills this structure for registerAuraTickListener.
/// @origin d2rloader
/// @since 0.6.0
struct AuraTickListener {
	/// The size in bytes. Set this field to AuraTickListenerSize.
	uint32_t         structSize;
	/// Registration flags. Set this field to zero.
	uint32_t         flags;
	/// Higher values run first. Ties use registration order.
	int32_t          priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t         reserved;
	/// The function that receives each pulse. It cannot be null.
	AuraTickCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*            userData;
};

/// Describes the aura to start. The plugin fills this structure for startAura.
/// @origin d2rloader
/// @since 0.6.0
struct AuraStartRequest {
	/// The size in bytes. Set this field to AuraStartRequestSize.
	uint32_t   structSize;
	/// Request flags. Set this field to zero.
	uint32_t   flags;
	/// The player or monster that gets the aura.
	UnitHandle unit;
	/// A Skills.txt row with an aura state.
	uint32_t   skillId;
	/// The level to add for this aura. Use 1 through the skill level limit of the game.
	int32_t    level;
};

using RegisterAuraTickListenerFn = Result(__cdecl*)(const PluginContext* context, const AuraTickListener* listener, ListenerHandle* handle) noexcept;
using StartAuraFn                = Result(__cdecl*)(const PluginContext* context, const AuraStartRequest* request, AuraHandle* aura) noexcept;
using StopAuraFn                 = Result(__cdecl*)(const PluginContext* context, AuraHandle aura) noexcept;

inline constexpr uint32_t SkillEventClient  = 1U << 0; // The event comes from the client copy of the game.
inline constexpr uint32_t SkillEventPlugin  = 1U << 1; // A plugin started the cast, the missile, or the change.
inline constexpr uint32_t SkillEventCanSkip = 1U << 2; // The missile can be skipped.

inline constexpr uint32_t ListenerIncludeClient        = 1U << 0;
inline constexpr uint32_t ListenerIncludeCharges       = 1U << 1; // SkillCostListener only.
inline constexpr uint32_t ListenerSelectCurse          = 1U << 2; // TimedStateListener only.
inline constexpr uint32_t ListenerIncludeCold          = 1U << 3;
inline constexpr uint32_t ListenerSelectLifeTickCredit = 1U << 4;
inline constexpr uint32_t ListenerResistanceFloor      = 1U << 5;

/// Selects how the game checks whether a skill can start.
/// @origin d2rloader
/// @since 0.6.0
enum class SkillUseAction : uint32_t {
	/// Keep the last decision, or the game's decision if no listener changed it.
	Native = 0,
	/// Ignore equipment, skill-restrict states, progressive charges, and the client's required-pet check.
	/// The game still checks cost, startmana, and cooldown. The host still enforces capacity when it adds a pet.
	Allow  = 1,
	/// Refuse this skill. The game's basic attack retry still applies.
	Deny   = 2,
};

/// Selects whether a cast starts.
/// @origin d2rloader
/// @since 0.6.0
enum class SkillStartAction : uint32_t {
	/// Let the game try to start the cast.
	Native = 0,
	/// Refuse the start and report Skipped without a do step.
	Skip   = 1,
};

/// Selects what happens when the cast reaches its effect.
/// @origin d2rloader
/// @since 0.6.0
enum class SkillDoAction : uint32_t {
	/// Run the game's effect.
	Native  = 0,
	/// Skip the game's effect and the do step's payment and cooldown.
	Skip    = 1,
	/// Skip the game's effect but run the successful do step's payment, cooldown, and charge use.
	Handled = 2,
};

/// Identifies the path that started a cast.
/// @origin d2rloader
/// @since 0.6.0
enum class SkillSource : uint32_t {
	/// A learned skill from a player's hand.
	Hand       = 0,
	/// An item stat triggered the cast.
	ItemProc   = 1,
	/// A selected skill granted by an item with charges.
	ItemCharge = 2,
	/// An item cast that did not come from a proc or from a selected charge.
	ItemUse    = 3,
	/// A monster started its own skill.
	Monster    = 4,
	/// A plugin called castSkill.
	Plugin     = 5,
};

/// Reports how a cast ended.
/// @origin d2rloader
/// @since 0.6.0
enum class SkillCastOutcome : uint32_t {
	/// The game reported success for the effect.
	Done        = 0,
	/// The game's setup, start, or effect failed.
	Failed      = 1,
	/// A listener skipped the start or effect.
	Skipped     = 2,
	/// A listener replaced the effect and the successful do tail ran.
	Handled     = 3,
	/// The caster changed or cleared the cast group before the effect.
	Interrupted = 4,
};

/// Describes the game's eligibility check. D2RLoader fills the event before it applies the listener decision.
/// @origin d2rloader
/// @since 0.6.0
struct SkillUseEvent {
	/// The size in bytes, SkillUseEventSize.
	uint32_t       structSize;
	/// SkillEventClient on the client copy of the game.
	uint32_t       flags;
	/// The unit that wants to use the skill.
	UnitHandle     unit;
	/// The Skills.txt row of the skill.
	uint32_t       skillId;
	/// The effective skill level.
	int32_t        level;
	/// The item that grants the skill, or InvalidUnitHandle for a learned skill.
	UnitHandle     ownerItem;
	/// The game's use error before listener edits. Zero means the game allows use.
	uint32_t       nativeError;
	/// The listener decision. D2RLoader starts it at Native and applies the last non-Native edit.
	SkillUseAction action;
};

/// Identifies a cast. D2RLoader copies the same identity into its start, do, and result events.
/// @origin d2rloader
/// @since 0.6.0
struct SkillCastIdentity {
	/// The game's cast group. Zero means unknown.
	uint64_t    castId;
	/// The cast whose listener or effect started this cast. Zero means none is known.
	uint64_t    parentCastId;
	/// The unit that casts the skill.
	UnitHandle  caster;
	/// The item that grants the skill, or InvalidUnitHandle if none is known.
	UnitHandle  ownerItem;
	/// The target unit, or InvalidUnitHandle for a cast at a point.
	UnitHandle  targetUnit;
	/// The target x coordinate, in subtiles.
	int32_t     targetX;
	/// The target y coordinate, in subtiles.
	int32_t     targetY;
	/// The Skills.txt row this cast uses.
	uint32_t    skillId;
	/// The skill level this cast uses.
	int32_t     level;
	/// The path that started this cast.
	SkillSource source;
	uint32_t    reserved;
};

/// Describes a cast before its start. D2RLoader accepts edits only to action.
/// @origin d2rloader
/// @since 0.6.0
struct SkillStartEvent {
	/// The size in bytes, SkillStartEventSize.
	uint32_t          structSize;
	/// SkillEventPlugin for a cast from castSkill.
	uint32_t          flags;
	/// The cast that is about to start.
	SkillCastIdentity cast;
	/// The decision to apply before the native start. D2RLoader starts it at Native.
	SkillStartAction  action;
	uint32_t          reserved;
};

/// Describes a cast before its effect. D2RLoader accepts edits only to action. Aura pulses use AuraTickEvent.
/// @origin d2rloader
/// @since 0.6.0
struct SkillDoEvent {
	/// The size in bytes, SkillDoEventSize.
	uint32_t          structSize;
	/// SkillEventPlugin for a cast from castSkill.
	uint32_t          flags;
	/// The cast about to run its effect.
	SkillCastIdentity cast;
	/// The decision to apply before the native effect. D2RLoader starts it at Native.
	SkillDoAction     action;
	uint32_t          reserved;
};

/// Reports the result of a cast that got a start event. A cast prepared for an item change sends its result
/// only when D2RLoader applies that change.
/// @origin d2rloader
/// @since 0.6.0
struct SkillResultEvent {
	/// The size in bytes, SkillResultEventSize.
	uint32_t          structSize;
	/// SkillEventPlugin for a cast from castSkill.
	uint32_t          flags;
	/// The cast whose result this event reports.
	SkillCastIdentity cast;
	/// The result after start refusal, the do step, or interruption.
	SkillCastOutcome  outcome;
	uint32_t          reserved;
};

/// Receives the use check before the final eligibility decision.
/// @param context The plugin context.
/// @param event The decision. The pointer is valid only during this call.
/// @param userData The pointer from SkillUseListener.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using SkillUseCallback = void(__cdecl*)(const PluginContext* context, SkillUseEvent* event, void* userData) noexcept;

/// Receives a host cast just before its start.
/// @param context The plugin context.
/// @param event The cast and start decision. The pointer is valid only during this call.
/// @param userData The pointer from SkillStartListener.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using SkillStartCallback = void(__cdecl*)(const PluginContext* context, SkillStartEvent* event, void* userData) noexcept;

/// Receives a host cast just before its effect.
/// @param context The plugin context.
/// @param event The cast and effect decision. The pointer is valid only during this call.
/// @param userData The pointer from SkillDoListener.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using SkillDoCallback = void(__cdecl*)(const PluginContext* context, SkillDoEvent* event, void* userData) noexcept;

/// Receives the outcome of a host cast.
/// @param context The plugin context.
/// @param event The result. The pointer is valid only during this call.
/// @param userData The pointer from SkillResultListener.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using SkillResultCallback = void(__cdecl*)(const PluginContext* context, const SkillResultEvent* event, void* userData) noexcept;

/// Describes a skill use listener. Its callback runs on the host game thread or the client UI thread.
/// @origin d2rloader
/// @since 0.6.0
struct SkillUseListener {
	/// The size in bytes. Set it to SkillUseListenerSize.
	uint32_t         structSize;
	/// Registration flags. Set this field to zero.
	uint32_t         flags;
	/// Higher values run first. Ties use registration order.
	int32_t          priority;
	uint32_t         reserved;
	/// The function that receives each check. It cannot be null.
	SkillUseCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*            userData;
};

/// Describes a skill start listener. The plugin fills this structure for registerSkillStartListener.
/// @origin d2rloader
/// @since 0.6.0
struct SkillStartListener {
	/// The size in bytes. Set it to SkillStartListenerSize.
	uint32_t           structSize;
	/// Registration flags. Set this field to zero.
	uint32_t           flags;
	/// Higher values run first. Ties use registration order.
	int32_t            priority;
	uint32_t           reserved;
	/// The function that receives each start. It cannot be null.
	SkillStartCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*              userData;
};

/// Describes a skill do listener. The plugin fills this structure for registerSkillDoListener.
/// @origin d2rloader
/// @since 0.6.0
struct SkillDoListener {
	/// The size in bytes. Set it to SkillDoListenerSize.
	uint32_t        structSize;
	/// Registration flags. Set this field to zero.
	uint32_t        flags;
	/// Higher values run first. Ties use registration order.
	int32_t         priority;
	uint32_t        reserved;
	/// The function that receives each do step. It cannot be null.
	SkillDoCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*           userData;
};

/// Describes a skill result listener. The plugin fills this structure for registerSkillResultListener.
/// @origin d2rloader
/// @since 0.6.0
struct SkillResultListener {
	/// The size in bytes. Set it to SkillResultListenerSize.
	uint32_t            structSize;
	/// Registration flags. Set this field to zero.
	uint32_t            flags;
	/// Higher values run first. Ties use registration order.
	int32_t             priority;
	uint32_t            reserved;
	/// The function that receives each result. It cannot be null.
	SkillResultCallback callback;
	/// A plugin pointer passed to callback. It can be null.
	void*               userData;
};

/// Describes the skill to cast. The plugin fills this structure for castSkill.
/// @origin d2rloader
/// @since 0.6.0
struct CastSkillRequest {
	/// The size in bytes. Set it to CastSkillRequestSize.
	uint32_t   structSize;
	/// Request flags. Set this field to zero.
	uint32_t   flags;
	/// The player or monster that casts the skill.
	UnitHandle caster;
	/// The target unit, or InvalidUnitHandle to use targetX and targetY.
	UnitHandle targetUnit;
	/// The target x coordinate in subtiles when there is no target unit. It cannot be zero.
	int32_t    targetX;
	/// The target y coordinate in subtiles when there is no target unit. It cannot be zero.
	int32_t    targetY;
	/// The Skills.txt row to cast.
	uint32_t   skillId;
	/// The level to cast. Use 1 or more.
	int32_t    level;
};

/// Receives the result of castSkill after the game attempts the cast.
/// @origin d2rloader
/// @since 0.6.0
struct CastSkillResult {
	/// The size in bytes. Set it to CastSkillResultSize before the call.
	uint32_t         structSize;
	/// Done, Failed, Skipped, or Handled.
	SkillCastOutcome outcome;
	/// The game's cast group, or zero when the game did not make a cast.
	uint64_t         castId;
};

using RegisterSkillUseListenerFn    = Result(__cdecl*)(const PluginContext* context, const SkillUseListener* listener, ListenerHandle* handle) noexcept;
using RegisterSkillStartListenerFn  = Result(__cdecl*)(const PluginContext* context, const SkillStartListener* listener, ListenerHandle* handle) noexcept;
using RegisterSkillDoListenerFn     = Result(__cdecl*)(const PluginContext* context, const SkillDoListener* listener, ListenerHandle* handle) noexcept;
using RegisterSkillResultListenerFn = Result(__cdecl*)(const PluginContext* context, const SkillResultListener* listener, ListenerHandle* handle) noexcept;
using CastSkillFn                   = Result(__cdecl*)(const PluginContext* context, const CastSkillRequest* request, CastSkillResult* result) noexcept;

inline constexpr uint32_t GlobalSkillCooldown    = 0xFFFFFFFFU;
inline constexpr int32_t  MaxSkillCooldownFrames = 90'000;

/// Describes a cooldown that the game is about to set. A listener can change its duration.
/// @origin d2rloader
/// @since 0.6.0
struct SkillCooldownEvent {
	/// Size in bytes, SkillCooldownEventSize.
	uint32_t   structSize;
	/// SkillEventClient for the client copy, or zero for the host.
	uint32_t   flags;
	/// The player whose cooldown the game sets.
	UnitHandle unit;
	/// The Skills.txt row or GlobalSkillCooldown for the shared cooldown.
	uint32_t   skillId;
	/// The cast level used to calculate the cooldown.
	int32_t    level;
	/// Editable duration in game frames. D2RLoader limits edits to 0 through MaxSkillCooldownFrames. Zero clears it.
	int32_t    frames;
	uint32_t   reserved;
};

/// Identifies the hand that holds a selected skill.
/// @origin d2rloader
/// @since 0.6.0
enum class SkillHand : uint32_t {
	/// The left mouse button skill.
	Left  = 0,
	/// The right mouse button skill.
	Right = 1,
};

/// Identifies the operation that changed a selected skill.
/// @origin d2rloader
/// @since 0.6.0
enum class ActiveSkillReason : uint32_t {
	/// The player selected a skill.
	Command     = 0,
	/// The player switched weapon sets.
	WeaponSwap  = 1,
	/// An item skill was removed or the game reconciled the hands after an item change.
	ItemRemoved = 2,
	/// The game assigned the skills after the player restarted.
	Restart     = 3,
	/// A plugin called setActiveSkill or changed a learned rank.
	Plugin      = 4,
	/// The client applied a skill selection from the host.
	Host        = 5,
	/// The game assigned the skill outside these operations.
	Other       = 6,
};

/// Reports a changed selection after the game sets the skill on a hand.
/// @origin d2rloader
/// @since 0.6.0
struct ActiveSkillEvent {
	/// Size in bytes, ActiveSkillEventSize.
	uint32_t            structSize;
	/// SkillEventClient on the client and SkillEventPlugin for a plugin action.
	uint32_t            flags;
	/// The unit whose selection changed.
	UnitHandle          unit;
	/// The hand that changed.
	SkillHand           hand;
	/// The operation that changed the hand.
	ActiveSkillReason   reason;
	/// The old selection.
	Skills::ActiveSkill before;
	/// The new selection.
	Skills::ActiveSkill after;
};

/// Receives the duration before the game sets a cooldown. Only edits to frames are kept.
/// @param context The plugin context.
/// @param event The cooldown. It is valid only during this call.
/// @param userData The pointer supplied in SkillCooldownListener.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.6.0
using SkillCooldownCallback = void(__cdecl*)(const PluginContext* context, SkillCooldownEvent* event, void* userData) noexcept;

/// Receives a notice after a change of the skill or its giving item on a hand.
/// @param context The plugin context.
/// @param event The notice. It is valid only during this call.
/// @param userData The pointer supplied in ActiveSkillListener.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.6.0
using ActiveSkillCallback = void(__cdecl*)(const PluginContext* context, const ActiveSkillEvent* event, void* userData) noexcept;

/// Registers a cooldown listener. The plugin fills this structure for registerSkillCooldownListener.
/// @origin d2rloader
/// @since 0.6.0
struct SkillCooldownListener {
	/// The size in bytes. Set it to SkillCooldownListenerSize.
	uint32_t              structSize;
	/// Registration flags. Set this field to zero.
	uint32_t              flags;
	/// Higher values run first. Ties use registration order.
	int32_t               priority;
	uint32_t              reserved;
	/// The function that edits the cooldown. It cannot be null.
	SkillCooldownCallback callback;
	/// The pointer passed to callback. It can be null.
	void*                 userData;
};

/// Registers an active skill listener. The plugin fills this structure for registerActiveSkillListener.
/// @origin d2rloader
/// @since 0.6.0
struct ActiveSkillListener {
	/// The size in bytes. Set it to ActiveSkillListenerSize.
	uint32_t            structSize;
	/// Registration flags. Set this field to zero.
	uint32_t            flags;
	/// Higher values run first. Ties use registration order.
	int32_t             priority;
	uint32_t            reserved;
	/// The function that receives the notice. It cannot be null.
	ActiveSkillCallback callback;
	/// The pointer passed to callback. It can be null.
	void*               userData;
};

/// Selects whether D2RLoader lets the constructor allocate a missile.
/// @origin d2rloader
/// @since 0.6.0
enum class MissileCreateAction : uint32_t {
	/// Keep the native creation path.
	Native = 0,
	/// Stops allocation only if SkillEventCanSkip is set. Otherwise the listener cannot cancel creation.
	///
	/// In 1.4.2, the flag is set for createMissile, the host Frozen Orb burst, and the game's host paths for single,
	/// batch, and linked missiles. On the client it is set for the Frozen Orb do and hit paths.
	/// A later release can set the flag on more routes. The client listener does not receive missiles created from a host message.
	Skip   = 1,
};

/// Describes a missile creation attempt. Only SkillEventCanSkip permits cancellation.
/// @origin d2rloader
/// @since 0.6.0
struct MissileCreateEvent {
	/// The size in bytes. D2RLoader sets it to MissileCreateEventSize.
	uint32_t            structSize;
	/// Skip prevents allocation only if SkillEventCanSkip is set. Continuing does not guarantee creation.
	///
	/// In 1.4.2, the flag is set for createMissile, the host Frozen Orb burst, and the game's host paths for single,
	/// batch, and linked missiles. On the client it is set for the Frozen Orb do and hit paths.
	/// A later release can set the flag on more routes. The client listener does not receive missiles created from a host message.
	/// SkillEventClient marks local client creation. SkillEventPlugin marks a createMissile call.
	uint32_t            flags;
	/// The source unit, or InvalidUnitHandle if it has no handle.
	UnitHandle          owner;
	/// The unit target in the request, or InvalidUnitHandle if none is available.
	UnitHandle          targetUnit;
	/// The Missiles.txt row.
	uint32_t            missileId;
	/// The source skill's Skills.txt row, or zero for a request without a skill.
	uint32_t            skillId;
	/// The requested missile level.
	int32_t             level;
	/// The spawn tile on the x axis.
	int32_t             x;
	/// The spawn tile on the y axis.
	int32_t             y;
	/// The destination tile on the x axis when the missile uses a point.
	int32_t             targetX;
	/// The destination tile on the y axis when the missile uses a point.
	int32_t             targetY;
	/// The creation decision. D2RLoader starts it at Native.
	MissileCreateAction action;
	/// The request's cast group or the owner's cast group. Zero means the group is not known.
	uint64_t            castId;
};

/// Receives a missile creation decision or notice. Only a decision with SkillEventCanSkip accepts Skip.
/// @param context The plugin context.
/// @param event The decision or notice. It is valid only during the call.
/// @param userData The pointer that the plugin gave in the listener.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using MissileCreateCallback = void(__cdecl*)(const PluginContext* context, MissileCreateEvent* event, void* userData) noexcept;

/// Registers a decision for host missile creation and, optionally, creation on the local client.
/// @origin d2rloader
/// @since 0.6.0
struct MissileCreateListener {
	/// The size in bytes. Set it to MissileCreateListenerSize.
	uint32_t              structSize;
	/// ListenerIncludeClient also selects client events. Zero selects host events only.
	uint32_t              flags;
	/// Higher values run first. Ties use registration order.
	int32_t               priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t              reserved;
	/// Runs on the thread that creates the missile. It cannot be null.
	MissileCreateCallback callback;
	/// The pointer passed to callback. It can be null.
	void*                 userData;
};

/// Specifies a missile for createMissile. The plugin fills this request.
/// @origin d2rloader
/// @since 0.6.0
struct MissileRequest {
	/// The size in bytes. Set it to MissileRequestSize.
	uint32_t   structSize;
	/// Request flags. Set this field to zero.
	uint32_t   flags;
	/// The player or monster that owns the missile.
	UnitHandle owner;
	/// The target unit. Use InvalidUnitHandle to fly to targetX and targetY.
	UnitHandle targetUnit;
	/// The Missiles.txt row.
	uint32_t   missileId;
	/// The Skills.txt row from 0 through 32767. Use zero for no source skill.
	uint32_t   skillId;
	/// The missile level from 0 through 255. The game sends the level to the client in one byte.
	int32_t    level;
	/// The spawn tile on the x axis. If both coordinates are zero, use the owner's position.
	int32_t    x;
	/// The spawn tile on the y axis.
	int32_t    y;
	/// The destination tile on the x axis when there is no target unit.
	int32_t    targetX;
	/// The destination tile on the y axis when there is no target unit.
	int32_t    targetY;
};

/// Selects how the host handles one missile collision candidate.
/// @origin d2rloader
/// @since 0.6.0
enum class MissileCollisionAction : uint32_t {
	/// Let the game decide the collision.
	Continue = 0,
	/// Ignore this target for this check. This does not prevent separate cleanup of a temporary child missile.
	Skip     = 1,
};

/// Describes one possible impact before the host applies hit effects. Only action is writable.
/// @origin d2rloader
/// @since 0.6.0
struct MissileCollisionEvent {
	/// D2RLoader sets this to MissileCollisionEventSize.
	uint32_t               structSize;
	/// Reserved. D2RLoader supplies zero.
	uint32_t               flags;
	/// The missile being checked.
	UnitHandle             missile;
	/// The immediate owner, or InvalidUnitHandle when unknown.
	UnitHandle             owner;
	/// The candidate for this check.
	UnitHandle             targetUnit;
	/// The Missiles.txt row of the missile.
	uint32_t               missileId;
	/// Initially Continue. The first Skip stops later listeners.
	MissileCollisionAction action;
};

/// Decides whether the host should ignore this collision candidate.
/// @param context The plugin context.
/// @param event The current check. This pointer is valid only during the call.
/// @param userData The optional pointer from the registration.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using MissileCollisionCallback = void(__cdecl*)(const PluginContext* context, MissileCollisionEvent* event, void* userData) noexcept;

/// Registers a host missile collision decision. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MissileCollisionListener {
	/// Set this to MissileCollisionListenerSize.
	uint32_t                 structSize;
	/// Set this to zero.
	uint32_t                 flags;
	/// Higher values run first. Ties use registration order.
	int32_t                  priority;
	uint32_t                 reserved;
	/// The decision function. It cannot be null.
	MissileCollisionCallback callback;
	/// An optional pointer passed to callback.
	void*                    userData;
};

/// A missile damage range in 8.8 fixed point. Use two zeros to clear a range.
/// @origin d2rloader
/// @since 0.6.0
struct MissileDamageRange {
	/// The lower bound. Use a positive value when maximum is positive.
	int32_t minimum;
	/// The upper bound. It must be at least minimum and nonnegative.
	int32_t maximum;
};

inline constexpr uint32_t MissileOverridePhysical       = 1U << 0;
inline constexpr uint32_t MissileOverrideFire           = 1U << 1;
inline constexpr uint32_t MissileOverrideLightning      = 1U << 2;
inline constexpr uint32_t MissileOverrideCold           = 1U << 3;
inline constexpr uint32_t MissileOverrideMagic          = 1U << 4;
inline constexpr uint32_t MissileOverridePoison         = 1U << 5;
inline constexpr uint32_t MissileOverrideBurn           = 1U << 6;
inline constexpr uint32_t MissileOverrideColdFrames     = 1U << 7;
inline constexpr uint32_t MissileOverridePoisonFrames   = 1U << 8;
inline constexpr uint32_t MissileOverrideBurnFrames     = 1U << 9;
inline constexpr uint32_t MissileOverrideLifetimeFrames = 1U << 10;

/// Selects values to replace when the host creates a missile. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct MissileOverrides {
	/// Set this to MissileOverridesSize.
	uint32_t           structSize;
	/// Combine MissileOverride constants. Bits 0 through 5 select damage by DamageType. Other fields keep native values.
	uint32_t           mask;
	/// Damage by DamageType. Poison uses damage per frame.
	MissileDamageRange damage[6];
	/// Burn damage per frame.
	MissileDamageRange burn;
	/// Cold duration in frames, zero or more.
	int32_t            coldFrames;
	/// Poison duration in frames, zero or more.
	int32_t            poisonFrames;
	/// Burn duration in frames, zero or more.
	int32_t            burnFrames;
	/// Requested host lifetime from 1 through 32767 frames. Activation and client timing can differ.
	int32_t            lifetimeFrames;
};

using RegisterMissileCollisionListenerFn               = Result(__cdecl*)(const PluginContext* context, const MissileCollisionListener* listener, ListenerHandle* handle) noexcept;
using CreateMissileWithOverridesFn                     = Result(__cdecl*)(const PluginContext* context, const MissileRequest* request, const MissileOverrides* overrides, UnitHandle* missile) noexcept;
inline constexpr uint32_t MissileCollisionEventSize    = sizeof(MissileCollisionEvent);
inline constexpr uint32_t MissileCollisionListenerSize = sizeof(MissileCollisionListener);
inline constexpr uint32_t MissileOverridesSize         = sizeof(MissileOverrides);
static_assert(MissileCollisionEventSize == 40 && offsetof(MissileCollisionEvent, action) == 36);
static_assert(MissileCollisionListenerSize == 32 && offsetof(MissileCollisionListener, callback) == 16);
static_assert(sizeof(MissileDamageRange) == 8 && MissileOverridesSize == 80);
static_assert(offsetof(MissileOverrides, damage) == 8 && offsetof(MissileOverrides, burn) == 56);
static_assert(offsetof(MissileOverrides, coldFrames) == 64 && offsetof(MissileOverrides, lifetimeFrames) == 76);

using RegisterMissileCreateListenerFn = Result(__cdecl*)(const PluginContext* context, const MissileCreateListener* listener, ListenerHandle* handle) noexcept;
using CreateMissileFn                 = Result(__cdecl*)(const PluginContext* context, const MissileRequest* request, UnitHandle* missile) noexcept;

inline constexpr uint32_t MissileCreateEventSize    = static_cast<uint32_t>(sizeof(MissileCreateEvent));
inline constexpr uint32_t MissileCreateListenerSize = static_cast<uint32_t>(sizeof(MissileCreateListener));
inline constexpr uint32_t MissileRequestSize        = static_cast<uint32_t>(sizeof(MissileRequest));

static_assert(sizeof(MissileCreateAction) == 4);
static_assert(std::is_standard_layout_v<MissileCreateEvent> && std::is_trivially_copyable_v<MissileCreateEvent>);
static_assert(MissileCreateEventSize == 64);
static_assert(offsetof(MissileCreateEvent, structSize) == 0);
static_assert(offsetof(MissileCreateEvent, flags) == 4);
static_assert(offsetof(MissileCreateEvent, owner) == 8);
static_assert(offsetof(MissileCreateEvent, targetUnit) == 16);
static_assert(offsetof(MissileCreateEvent, missileId) == 24);
static_assert(offsetof(MissileCreateEvent, skillId) == 28);
static_assert(offsetof(MissileCreateEvent, level) == 32);
static_assert(offsetof(MissileCreateEvent, x) == 36);
static_assert(offsetof(MissileCreateEvent, y) == 40);
static_assert(offsetof(MissileCreateEvent, targetX) == 44);
static_assert(offsetof(MissileCreateEvent, targetY) == 48);
static_assert(offsetof(MissileCreateEvent, action) == 52);
static_assert(offsetof(MissileCreateEvent, castId) == 56);
static_assert(std::is_standard_layout_v<MissileCreateListener> && std::is_trivially_copyable_v<MissileCreateListener>);
static_assert(MissileCreateListenerSize == 32);
static_assert(offsetof(MissileCreateListener, structSize) == 0);
static_assert(offsetof(MissileCreateListener, flags) == 4);
static_assert(offsetof(MissileCreateListener, priority) == 8);
static_assert(offsetof(MissileCreateListener, reserved) == 12);
static_assert(offsetof(MissileCreateListener, callback) == 16);
static_assert(offsetof(MissileCreateListener, userData) == 24);
static_assert(std::is_standard_layout_v<MissileRequest> && std::is_trivially_copyable_v<MissileRequest>);
static_assert(MissileRequestSize == 56);
static_assert(offsetof(MissileRequest, structSize) == 0);
static_assert(offsetof(MissileRequest, flags) == 4);
static_assert(offsetof(MissileRequest, owner) == 8);
static_assert(offsetof(MissileRequest, targetUnit) == 16);
static_assert(offsetof(MissileRequest, missileId) == 24);
static_assert(offsetof(MissileRequest, skillId) == 28);
static_assert(offsetof(MissileRequest, level) == 32);
static_assert(offsetof(MissileRequest, x) == 36);
static_assert(offsetof(MissileRequest, y) == 40);
static_assert(offsetof(MissileRequest, targetX) == 44);
static_assert(offsetof(MissileRequest, targetY) == 48);

inline constexpr uint32_t RankUsePoints         = 1U << 0;
inline constexpr uint32_t RankCheckRequirements = 1U << 1;

using GetSkillCooldownFn              = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t skillId, int32_t* frames) noexcept;
using SetSkillCooldownFn              = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t skillId, int32_t frames) noexcept;
using SetActiveSkillFn                = Result(__cdecl*)(const PluginContext* context, UnitHandle player, SkillHand hand, uint32_t skillId, UnitHandle ownerItem) noexcept;
using ChangeSkillRankFn               = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t skillId, int32_t delta, uint32_t flags, int32_t* rank) noexcept;
using RegisterSkillCooldownListenerFn = Result(__cdecl*)(const PluginContext* context, const SkillCooldownListener* listener, ListenerHandle* handle) noexcept;
using RegisterActiveSkillListenerFn   = Result(__cdecl*)(const PluginContext* context, const ActiveSkillListener* listener, ListenerHandle* handle) noexcept;

inline constexpr uint32_t SkillCooldownEventSize    = sizeof(SkillCooldownEvent);
inline constexpr uint32_t SkillCooldownListenerSize = sizeof(SkillCooldownListener);
inline constexpr uint32_t ActiveSkillEventSize      = sizeof(ActiveSkillEvent);
inline constexpr uint32_t ActiveSkillListenerSize   = sizeof(ActiveSkillListener);

static_assert(SkillCooldownEventSize == 32);
static_assert(offsetof(SkillCooldownEvent, structSize) == 0);
static_assert(offsetof(SkillCooldownEvent, flags) == 4);
static_assert(offsetof(SkillCooldownEvent, unit) == 8);
static_assert(offsetof(SkillCooldownEvent, skillId) == 16);
static_assert(offsetof(SkillCooldownEvent, level) == 20);
static_assert(offsetof(SkillCooldownEvent, frames) == 24);
static_assert(offsetof(SkillCooldownEvent, reserved) == 28);
static_assert(SkillCooldownListenerSize == 32);
static_assert(offsetof(SkillCooldownListener, structSize) == 0);
static_assert(offsetof(SkillCooldownListener, flags) == 4);
static_assert(offsetof(SkillCooldownListener, priority) == 8);
static_assert(offsetof(SkillCooldownListener, reserved) == 12);
static_assert(offsetof(SkillCooldownListener, callback) == 16);
static_assert(offsetof(SkillCooldownListener, userData) == 24);
static_assert(ActiveSkillEventSize == 56);
static_assert(offsetof(ActiveSkillEvent, structSize) == 0);
static_assert(offsetof(ActiveSkillEvent, flags) == 4);
static_assert(offsetof(ActiveSkillEvent, unit) == 8);
static_assert(offsetof(ActiveSkillEvent, hand) == 16);
static_assert(offsetof(ActiveSkillEvent, reason) == 20);
static_assert(offsetof(ActiveSkillEvent, before) == 24);
static_assert(offsetof(ActiveSkillEvent, after) == 40);
static_assert(ActiveSkillListenerSize == 32);
static_assert(offsetof(ActiveSkillListener, structSize) == 0);
static_assert(offsetof(ActiveSkillListener, flags) == 4);
static_assert(offsetof(ActiveSkillListener, priority) == 8);
static_assert(offsetof(ActiveSkillListener, reserved) == 12);
static_assert(offsetof(ActiveSkillListener, callback) == 16);
static_assert(offsetof(ActiveSkillListener, userData) == 24);
static_assert(static_cast<uint32_t>(Result::Refused) == 13);

// Set flags and reserved fields to zero. Registrations made during load start
// after load succeeds. D2RLoader removes every listener when its owner plugin
// unloads. A listener may unregister itself from its callback.
using RegisterCrushingBlowListenerFn    = Result(__cdecl*)(const PluginContext* context, const CrushingBlowListener* listener, ListenerHandle* handle) noexcept;
using RegisterTimedStateListenerFn      = Result(__cdecl*)(const PluginContext* context, const TimedStateListener* listener, ListenerHandle* handle) noexcept;
using RegisterItemEffectListenerFn      = Result(__cdecl*)(const PluginContext* context, const ItemEffectListener* listener, ListenerHandle* handle) noexcept;
using RegisterProcCastListenerFn        = Result(__cdecl*)(const PluginContext* context, const ProcCastListener* listener, ListenerHandle* handle) noexcept;
using RegisterReflectedDamageListenerFn = Result(__cdecl*)(const PluginContext* context, const ReflectedDamageListener* listener, ListenerHandle* handle) noexcept;
using RegisterSkillCostListenerFn       = Result(__cdecl*)(const PluginContext* context, const SkillCostListener* listener, ListenerHandle* handle) noexcept;
using RegisterDamageListenerFn          = Result(__cdecl*)(const PluginContext* context, const DamageListener* listener, ListenerHandle* handle) noexcept;
using UnregisterListenerFn              = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterHitRollListenerFn         = Result(__cdecl*)(const PluginContext* context, const HitRollListener* listener, ListenerHandle* handle) noexcept;
using RegisterDamageBuildListenerFn     = Result(__cdecl*)(const PluginContext* context, const DamageBuildListener* listener, ListenerHandle* handle) noexcept;
using RegisterMitigationListenerFn      = Result(__cdecl*)(const PluginContext* context, const MitigationListener* listener, ListenerHandle* handle) noexcept;
using RegisterHitListenerFn             = Result(__cdecl*)(const PluginContext* context, const HitListener* listener, ListenerHandle* handle) noexcept;
using RegisterHitResultListenerFn       = Result(__cdecl*)(const PluginContext* context, const HitResultListener* listener, ListenerHandle* handle) noexcept;
using GetEffectiveResistanceFn          = Result(__cdecl*)(const PluginContext* context, UnitHandle attacker, UnitHandle target, DamageType type, ResistanceInfo* result) noexcept;
using ApplyDamageFn                     = Result(__cdecl*)(const PluginContext* context, const DamageRequest* request, DamageResult* result) noexcept;
using RegisterLifeTickListenerFn        = Result(__cdecl*)(const PluginContext* context, const LifeTickListener* listener, ListenerHandle* handle) noexcept;
using RegisterUnitDeathListenerFn       = Result(__cdecl*)(const PluginContext* context, const UnitDeathListener* listener, ListenerHandle* handle) noexcept;
using RegisterUnitKilledListenerFn      = Result(__cdecl*)(const PluginContext* context, const UnitKilledListener* listener, ListenerHandle* handle) noexcept;
using RegisterTimedStateEndListenerFn   = Result(__cdecl*)(const PluginContext* context, const TimedStateEndListener* listener, ListenerHandle* handle) noexcept;
using ApplyTimedStateFn                 = Result(__cdecl*)(const PluginContext* context, const TimedStateRequest* request, TimedStateResult* result) noexcept;
using EndTimedStateFn                   = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint64_t listId) noexcept;
using SetTimedStateExpiryFn             = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint64_t listId, uint32_t framesLeft) noexcept;
using SetTimedStateStatFn               = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint64_t listId, uint32_t statId, uint32_t layer, int32_t value) noexcept;

inline constexpr uint32_t CrushingBlowEventSize                    = static_cast<uint32_t>(sizeof(CrushingBlowEvent));
inline constexpr uint32_t TimedStateEventSize                      = static_cast<uint32_t>(sizeof(TimedStateEvent));
inline constexpr uint32_t TimedStateEventHitIdFieldEnd             = offsetof(TimedStateEvent, hitId) + sizeof(uint64_t);
inline constexpr uint32_t DamageBuildEventAilmentsFieldEnd         = offsetof(DamageBuildEvent, instantPoison) + sizeof(uint32_t);
inline constexpr uint32_t MitigationEventMinimumResistanceFieldEnd = offsetof(MitigationEvent, minimumResistance) + sizeof(int32_t);
inline constexpr uint32_t LifeTickEventSelectedCreditFieldEnd      = offsetof(LifeTickEvent, selectedCredit) + sizeof(UnitHandle);
inline constexpr uint32_t TimedStateEventRootOwnerFieldEnd         = static_cast<uint32_t>(offsetof(TimedStateEvent, sourceRootOwnerUnit) + sizeof(void*));
inline constexpr uint32_t ItemEffectEventSize                      = static_cast<uint32_t>(sizeof(ItemEffectEvent));
inline constexpr uint32_t ProcCastEventSize                        = static_cast<uint32_t>(sizeof(ProcCastEvent));
inline constexpr uint32_t ProcCastEventCastIdFieldEnd              = static_cast<uint32_t>(offsetof(ProcCastEvent, castId) + sizeof(uint64_t));
inline constexpr uint32_t ProcCastEventParentCastIdFieldEnd        = static_cast<uint32_t>(offsetof(ProcCastEvent, parentCastId) + sizeof(uint64_t));
inline constexpr uint32_t ProcCastEventHitIdFieldEnd               = static_cast<uint32_t>(offsetof(ProcCastEvent, hitId) + sizeof(uint64_t));
inline constexpr uint32_t ReflectedDamageEventSize                 = static_cast<uint32_t>(sizeof(ReflectedDamageEvent));
inline constexpr uint32_t SkillCostEventSize                       = static_cast<uint32_t>(sizeof(SkillCostEvent));
inline constexpr uint32_t SkillCostEventOwnerItemFieldEnd          = static_cast<uint32_t>(offsetof(SkillCostEvent, ownerItem) + sizeof(UnitHandle));
inline constexpr uint32_t DamageEventSize                          = static_cast<uint32_t>(sizeof(DamageEvent));
inline constexpr uint32_t CrushingBlowListenerSize                 = static_cast<uint32_t>(sizeof(CrushingBlowListener));
inline constexpr uint32_t CrushingBlowListenerRequiredSize         = CrushingBlowListenerSize;
inline constexpr uint32_t TimedStateListenerSize                   = static_cast<uint32_t>(sizeof(TimedStateListener));
inline constexpr uint32_t TimedStateListenerRequiredSize           = TimedStateListenerSize;
inline constexpr uint32_t ItemEffectListenerSize                   = static_cast<uint32_t>(sizeof(ItemEffectListener));
inline constexpr uint32_t ItemEffectListenerRequiredSize           = ItemEffectListenerSize;
inline constexpr uint32_t ProcCastListenerSize                     = static_cast<uint32_t>(sizeof(ProcCastListener));
inline constexpr uint32_t ProcCastListenerRequiredSize             = ProcCastListenerSize;
inline constexpr uint32_t ReflectedDamageListenerSize              = static_cast<uint32_t>(sizeof(ReflectedDamageListener));
inline constexpr uint32_t ReflectedDamageListenerRequiredSize      = ReflectedDamageListenerSize;
inline constexpr uint32_t SkillCostListenerSize                    = static_cast<uint32_t>(sizeof(SkillCostListener));
inline constexpr uint32_t SkillCostListenerRequiredSize            = SkillCostListenerSize;
inline constexpr uint32_t DamageListenerSize                       = static_cast<uint32_t>(sizeof(DamageListener));
inline constexpr uint32_t DamageListenerRequiredSize               = DamageListenerSize;
inline constexpr uint32_t TimedStateEventReplaceListFieldEnd       = static_cast<uint32_t>(offsetof(TimedStateEvent, replaceList) + sizeof(uint64_t));
inline constexpr uint32_t TimedStateEventReplaceCurseListFieldEnd  = static_cast<uint32_t>(offsetof(TimedStateEvent, replaceCurseList) + sizeof(uint64_t));
inline constexpr uint32_t DamageEventHitIdFieldEnd                 = static_cast<uint32_t>(offsetof(DamageEvent, hitId) + sizeof(uint64_t));
inline constexpr uint32_t HitRollEventSize                         = static_cast<uint32_t>(sizeof(HitRollEvent));
inline constexpr uint32_t DamageBuildEventSize                     = static_cast<uint32_t>(sizeof(DamageBuildEvent));
inline constexpr uint32_t MitigationEventSize                      = static_cast<uint32_t>(sizeof(MitigationEvent));
inline constexpr uint32_t HitEventSize                             = static_cast<uint32_t>(sizeof(HitEvent));
inline constexpr uint32_t HitResultEventSize                       = static_cast<uint32_t>(sizeof(HitResultEvent));
inline constexpr uint32_t LifeTickEventSize                        = static_cast<uint32_t>(sizeof(LifeTickEvent));
inline constexpr uint32_t UnitDeathEventSize                       = static_cast<uint32_t>(sizeof(UnitDeathEvent));
inline constexpr uint32_t UnitKilledEventSize                      = static_cast<uint32_t>(sizeof(UnitKilledEvent));
inline constexpr uint32_t TimedStateEndEventSize                   = static_cast<uint32_t>(sizeof(TimedStateEndEvent));
inline constexpr uint32_t ResistanceInfoSize                       = static_cast<uint32_t>(sizeof(ResistanceInfo));
inline constexpr uint32_t DamageRequestSize                        = static_cast<uint32_t>(sizeof(DamageRequest));
inline constexpr uint32_t DamageResultSize                         = static_cast<uint32_t>(sizeof(DamageResult));
inline constexpr uint32_t TimedStateRequestSize                    = static_cast<uint32_t>(sizeof(TimedStateRequest));
inline constexpr uint32_t TimedStateResultSize                     = static_cast<uint32_t>(sizeof(TimedStateResult));
inline constexpr uint32_t HitRollListenerSize                      = static_cast<uint32_t>(sizeof(HitRollListener));
inline constexpr uint32_t DamageBuildListenerSize                  = static_cast<uint32_t>(sizeof(DamageBuildListener));
inline constexpr uint32_t MitigationListenerSize                   = static_cast<uint32_t>(sizeof(MitigationListener));
inline constexpr uint32_t HitListenerSize                          = static_cast<uint32_t>(sizeof(HitListener));
inline constexpr uint32_t HitResultListenerSize                    = static_cast<uint32_t>(sizeof(HitResultListener));
inline constexpr uint32_t LifeTickListenerSize                     = static_cast<uint32_t>(sizeof(LifeTickListener));
inline constexpr uint32_t UnitDeathListenerSize                    = static_cast<uint32_t>(sizeof(UnitDeathListener));
inline constexpr uint32_t UnitKilledListenerSize                   = static_cast<uint32_t>(sizeof(UnitKilledListener));
inline constexpr uint32_t TimedStateEndListenerSize                = static_cast<uint32_t>(sizeof(TimedStateEndListener));

inline constexpr uint32_t AuraTickEventSize       = static_cast<uint32_t>(sizeof(AuraTickEvent));
inline constexpr uint32_t AuraTickListenerSize    = static_cast<uint32_t>(sizeof(AuraTickListener));
inline constexpr uint32_t SkillUseEventSize       = static_cast<uint32_t>(sizeof(SkillUseEvent));
inline constexpr uint32_t SkillCastIdentitySize   = static_cast<uint32_t>(sizeof(SkillCastIdentity));
inline constexpr uint32_t SkillStartEventSize     = static_cast<uint32_t>(sizeof(SkillStartEvent));
inline constexpr uint32_t SkillDoEventSize        = static_cast<uint32_t>(sizeof(SkillDoEvent));
inline constexpr uint32_t SkillResultEventSize    = static_cast<uint32_t>(sizeof(SkillResultEvent));
inline constexpr uint32_t SkillUseListenerSize    = static_cast<uint32_t>(sizeof(SkillUseListener));
inline constexpr uint32_t SkillStartListenerSize  = static_cast<uint32_t>(sizeof(SkillStartListener));
inline constexpr uint32_t SkillDoListenerSize     = static_cast<uint32_t>(sizeof(SkillDoListener));
inline constexpr uint32_t SkillResultListenerSize = static_cast<uint32_t>(sizeof(SkillResultListener));
inline constexpr uint32_t CastSkillRequestSize    = static_cast<uint32_t>(sizeof(CastSkillRequest));
inline constexpr uint32_t CastSkillResultSize     = static_cast<uint32_t>(sizeof(CastSkillResult));

static_assert(SkillUseEventSize == 40);
static_assert(offsetof(SkillUseEvent, structSize) == 0);
static_assert(offsetof(SkillUseEvent, flags) == 4);
static_assert(offsetof(SkillUseEvent, unit) == 8);
static_assert(offsetof(SkillUseEvent, skillId) == 16);
static_assert(offsetof(SkillUseEvent, level) == 20);
static_assert(offsetof(SkillUseEvent, ownerItem) == 24);
static_assert(offsetof(SkillUseEvent, nativeError) == 32);
static_assert(offsetof(SkillUseEvent, action) == 36);
static_assert(SkillCastIdentitySize == 64);
static_assert(offsetof(SkillCastIdentity, castId) == 0);
static_assert(offsetof(SkillCastIdentity, parentCastId) == 8);
static_assert(offsetof(SkillCastIdentity, caster) == 16);
static_assert(offsetof(SkillCastIdentity, ownerItem) == 24);
static_assert(offsetof(SkillCastIdentity, targetUnit) == 32);
static_assert(offsetof(SkillCastIdentity, targetX) == 40);
static_assert(offsetof(SkillCastIdentity, targetY) == 44);
static_assert(offsetof(SkillCastIdentity, skillId) == 48);
static_assert(offsetof(SkillCastIdentity, level) == 52);
static_assert(offsetof(SkillCastIdentity, source) == 56);
static_assert(offsetof(SkillCastIdentity, reserved) == 60);
static_assert(SkillStartEventSize == 80);
static_assert(offsetof(SkillStartEvent, structSize) == 0);
static_assert(offsetof(SkillStartEvent, flags) == 4);
static_assert(offsetof(SkillStartEvent, cast) == 8);
static_assert(offsetof(SkillStartEvent, action) == 72);
static_assert(offsetof(SkillStartEvent, reserved) == 76);
static_assert(SkillDoEventSize == 80);
static_assert(offsetof(SkillDoEvent, structSize) == 0);
static_assert(offsetof(SkillDoEvent, flags) == 4);
static_assert(offsetof(SkillDoEvent, cast) == 8);
static_assert(offsetof(SkillDoEvent, action) == 72);
static_assert(offsetof(SkillDoEvent, reserved) == 76);
static_assert(SkillResultEventSize == 80);
static_assert(offsetof(SkillResultEvent, structSize) == 0);
static_assert(offsetof(SkillResultEvent, flags) == 4);
static_assert(offsetof(SkillResultEvent, cast) == 8);
static_assert(offsetof(SkillResultEvent, outcome) == 72);
static_assert(offsetof(SkillResultEvent, reserved) == 76);
static_assert(SkillUseListenerSize == 32);
static_assert(offsetof(SkillUseListener, structSize) == 0);
static_assert(offsetof(SkillUseListener, flags) == 4);
static_assert(offsetof(SkillUseListener, priority) == 8);
static_assert(offsetof(SkillUseListener, reserved) == 12);
static_assert(offsetof(SkillUseListener, callback) == 16);
static_assert(offsetof(SkillUseListener, userData) == 24);
static_assert(SkillStartListenerSize == 32);
static_assert(offsetof(SkillStartListener, structSize) == 0);
static_assert(offsetof(SkillStartListener, flags) == 4);
static_assert(offsetof(SkillStartListener, priority) == 8);
static_assert(offsetof(SkillStartListener, reserved) == 12);
static_assert(offsetof(SkillStartListener, callback) == 16);
static_assert(offsetof(SkillStartListener, userData) == 24);
static_assert(SkillDoListenerSize == 32);
static_assert(offsetof(SkillDoListener, structSize) == 0);
static_assert(offsetof(SkillDoListener, flags) == 4);
static_assert(offsetof(SkillDoListener, priority) == 8);
static_assert(offsetof(SkillDoListener, reserved) == 12);
static_assert(offsetof(SkillDoListener, callback) == 16);
static_assert(offsetof(SkillDoListener, userData) == 24);
static_assert(SkillResultListenerSize == 32);
static_assert(offsetof(SkillResultListener, structSize) == 0);
static_assert(offsetof(SkillResultListener, flags) == 4);
static_assert(offsetof(SkillResultListener, priority) == 8);
static_assert(offsetof(SkillResultListener, reserved) == 12);
static_assert(offsetof(SkillResultListener, callback) == 16);
static_assert(offsetof(SkillResultListener, userData) == 24);
static_assert(CastSkillRequestSize == 40);
static_assert(offsetof(CastSkillRequest, structSize) == 0);
static_assert(offsetof(CastSkillRequest, flags) == 4);
static_assert(offsetof(CastSkillRequest, caster) == 8);
static_assert(offsetof(CastSkillRequest, targetUnit) == 16);
static_assert(offsetof(CastSkillRequest, targetX) == 24);
static_assert(offsetof(CastSkillRequest, targetY) == 28);
static_assert(offsetof(CastSkillRequest, skillId) == 32);
static_assert(offsetof(CastSkillRequest, level) == 36);
static_assert(CastSkillResultSize == 16);
static_assert(offsetof(CastSkillResult, structSize) == 0);
static_assert(offsetof(CastSkillResult, outcome) == 4);
static_assert(offsetof(CastSkillResult, castId) == 8);
inline constexpr uint32_t AuraStartRequestSize = static_cast<uint32_t>(sizeof(AuraStartRequest));

static_assert(AuraTickEventSize == 48);
static_assert(offsetof(AuraTickEvent, structSize) == 0);
static_assert(offsetof(AuraTickEvent, action) == 4);
static_assert(offsetof(AuraTickEvent, unit) == 8);
static_assert(offsetof(AuraTickEvent, skillId) == 16);
static_assert(offsetof(AuraTickEvent, level) == 20);
static_assert(offsetof(AuraTickEvent, source) == 24);
static_assert(offsetof(AuraTickEvent, reserved) == 28);
static_assert(offsetof(AuraTickEvent, aura) == 32);
static_assert(offsetof(AuraTickEvent, castId) == 40);
static_assert(AuraTickListenerSize == 32);
static_assert(offsetof(AuraTickListener, structSize) == 0);
static_assert(offsetof(AuraTickListener, flags) == 4);
static_assert(offsetof(AuraTickListener, priority) == 8);
static_assert(offsetof(AuraTickListener, reserved) == 12);
static_assert(offsetof(AuraTickListener, callback) == 16);
static_assert(offsetof(AuraTickListener, userData) == 24);
static_assert(AuraStartRequestSize == 24);
static_assert(offsetof(AuraStartRequest, structSize) == 0);
static_assert(offsetof(AuraStartRequest, flags) == 4);
static_assert(offsetof(AuraStartRequest, unit) == 8);
static_assert(offsetof(AuraStartRequest, skillId) == 16);
static_assert(offsetof(AuraStartRequest, level) == 20);

inline auto HasTimedStateEventField(const TimedStateEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasDamageEventField(const DamageEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Origin) == sizeof(uint32_t));
static_assert(sizeof(StateAction) == sizeof(uint32_t));
static_assert(sizeof(ItemEffectAction) == sizeof(uint32_t));
static_assert(sizeof(ProcAction) == sizeof(uint32_t));
static_assert(sizeof(ProcResult) == sizeof(uint32_t));
static_assert(sizeof(SkillCostPhase) == sizeof(uint32_t));
static_assert(sizeof(SkillCostAction) == sizeof(uint32_t));
static_assert(sizeof(DamageType) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<CrushingBlowEvent> && std::is_trivially_copyable_v<CrushingBlowEvent>);
static_assert(std::is_standard_layout_v<TimedStateEvent> && std::is_trivially_copyable_v<TimedStateEvent>);
static_assert(std::is_standard_layout_v<ItemEffectEvent> && std::is_trivially_copyable_v<ItemEffectEvent>);
static_assert(std::is_standard_layout_v<ProcCastEvent> && std::is_trivially_copyable_v<ProcCastEvent>);
static_assert(std::is_standard_layout_v<ReflectedDamageEvent> && std::is_trivially_copyable_v<ReflectedDamageEvent>);
static_assert(std::is_standard_layout_v<SkillCostEvent> && std::is_trivially_copyable_v<SkillCostEvent>);
static_assert(std::is_standard_layout_v<DamageEvent> && std::is_trivially_copyable_v<DamageEvent>);
static_assert(std::is_standard_layout_v<CrushingBlowListener> && std::is_trivially_copyable_v<CrushingBlowListener>);
static_assert(std::is_standard_layout_v<TimedStateListener> && std::is_trivially_copyable_v<TimedStateListener>);
static_assert(std::is_standard_layout_v<ItemEffectListener> && std::is_trivially_copyable_v<ItemEffectListener>);
static_assert(std::is_standard_layout_v<ProcCastListener> && std::is_trivially_copyable_v<ProcCastListener>);
static_assert(std::is_standard_layout_v<ReflectedDamageListener> && std::is_trivially_copyable_v<ReflectedDamageListener>);
static_assert(std::is_standard_layout_v<SkillCostListener> && std::is_trivially_copyable_v<SkillCostListener>);
static_assert(std::is_standard_layout_v<DamageListener> && std::is_trivially_copyable_v<DamageListener>);
static_assert(sizeof(CrushingBlowEvent) == 96);
static_assert(offsetof(CrushingBlowEvent, game) == 48);
static_assert(offsetof(CrushingBlowEvent, damage) == 88);
static_assert(offsetof(TimedStateEvent, game) == 48);
static_assert(offsetof(TimedStateEvent, action) == 104);
static_assert(offsetof(TimedStateEvent, difficulty) == 112);
static_assert(offsetof(TimedStateEvent, existingLevel) == 116);
static_assert(offsetof(TimedStateEvent, sourceRootOwner) == 120);
static_assert(offsetof(TimedStateEvent, sourceRootOwnerUnit) == 136);
static_assert(TimedStateEventRootOwnerFieldEnd == 144);
static_assert(sizeof(ItemEffectEvent) == 104);
static_assert(offsetof(ItemEffectEvent, game) == 48);
static_assert(offsetof(ItemEffectEvent, argument) == 80);
static_assert(offsetof(ItemEffectEvent, action) == 96);
static_assert(ProcCastEventSize == 152);
static_assert(offsetof(ProcCastEvent, game) == 64);
static_assert(offsetof(ProcCastEvent, gameFrame) == 96);
static_assert(offsetof(ProcCastEvent, action) == 116);
static_assert(offsetof(ProcCastEvent, result) == 120);
static_assert(offsetof(ProcCastEvent, reserved) == 124);
static_assert(offsetof(ProcCastEvent, castId) == 128);
static_assert(offsetof(ProcCastEvent, parentCastId) == 136);
static_assert(offsetof(ProcCastEvent, hitId) == 144);
static_assert(ProcCastEventCastIdFieldEnd == 136);
static_assert(ProcCastEventParentCastIdFieldEnd == 144);
static_assert(ProcCastEventHitIdFieldEnd == 152);
static_assert(sizeof(ReflectedDamageEvent) == 80);
static_assert(offsetof(ReflectedDamageEvent, resultFlags) == 12);
static_assert(offsetof(ReflectedDamageEvent, game) == 48);
static_assert(offsetof(ReflectedDamageEvent, damage) == 72);
static_assert(offsetof(ReflectedDamageEvent, duration) == 76);
static_assert(sizeof(SkillCostEvent) == 80);
static_assert(offsetof(SkillCostEvent, game) == 32);
static_assert(offsetof(SkillCostEvent, cost) == 52);
static_assert(offsetof(SkillCostEvent, action) == 64);
static_assert(offsetof(SkillCostEvent, reserved) == 68);
static_assert(offsetof(SkillCostEvent, ownerItem) == 72);
static_assert(SkillCostEventOwnerItemFieldEnd == 80);
static_assert(static_cast<uint32_t>(SkillCostPhase::Display) == 2);
static_assert(sizeof(DamageEvent) == 88);
static_assert(offsetof(DamageEvent, type) == 8);
static_assert(offsetof(DamageEvent, game) == 48);
static_assert(offsetof(DamageEvent, baseDamage) == 72);
static_assert(offsetof(DamageEvent, damage) == 76);
static_assert(sizeof(CrushingBlowListener) == 32);
static_assert(sizeof(TimedStateListener) == 32);
static_assert(sizeof(ItemEffectListener) == 32);
static_assert(sizeof(ProcCastListener) == 32);
static_assert(sizeof(ReflectedDamageListener) == 32);
static_assert(sizeof(SkillCostListener) == 32);
static_assert(sizeof(DamageListener) == 32);
static_assert(sizeof(TimedStateEvent) == 184 && TimedStateEventHitIdFieldEnd == 184);
static_assert(offsetof(TimedStateEvent, sameKindCount) == 144);
static_assert(offsetof(TimedStateEvent, replaceList) == 152);
static_assert(TimedStateEventReplaceListFieldEnd == 160);
static_assert(offsetof(TimedStateEvent, isCurse) == 160);
static_assert(offsetof(TimedStateEvent, reserved3) == 164);
static_assert(offsetof(TimedStateEvent, replaceCurseList) == 168);
static_assert(TimedStateEventReplaceCurseListFieldEnd == 176);
static_assert(offsetof(DamageEvent, hitId) == 80);
static_assert(DamageEventHitIdFieldEnd == 88);
static_assert(sizeof(HitRoll) == sizeof(uint32_t));
static_assert(sizeof(HitRollAction) == sizeof(uint32_t));
static_assert(sizeof(HitAction) == sizeof(uint32_t));
static_assert(sizeof(LifeTickAction) == sizeof(uint32_t));
static_assert(sizeof(DeathAction) == sizeof(uint32_t));
static_assert(sizeof(TimedStateEndReason) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<HitIdentity> && std::is_trivially_copyable_v<HitIdentity>);
static_assert(std::is_standard_layout_v<HitRollEvent> && std::is_trivially_copyable_v<HitRollEvent>);
static_assert(std::is_standard_layout_v<DamageBuildEvent> && std::is_trivially_copyable_v<DamageBuildEvent>);
static_assert(std::is_standard_layout_v<MitigationEvent> && std::is_trivially_copyable_v<MitigationEvent>);
static_assert(std::is_standard_layout_v<HitEvent> && std::is_trivially_copyable_v<HitEvent>);
static_assert(std::is_standard_layout_v<HitResultEvent> && std::is_trivially_copyable_v<HitResultEvent>);
static_assert(std::is_standard_layout_v<LifeTickEvent> && std::is_trivially_copyable_v<LifeTickEvent>);
static_assert(std::is_standard_layout_v<UnitDeathEvent> && std::is_trivially_copyable_v<UnitDeathEvent>);
static_assert(std::is_standard_layout_v<UnitKilledEvent> && std::is_trivially_copyable_v<UnitKilledEvent>);
static_assert(std::is_standard_layout_v<TimedStateEndEvent> && std::is_trivially_copyable_v<TimedStateEndEvent>);
static_assert(std::is_standard_layout_v<ResistanceInfo> && std::is_trivially_copyable_v<ResistanceInfo>);
static_assert(std::is_standard_layout_v<DamageRequest> && std::is_trivially_copyable_v<DamageRequest>);
static_assert(std::is_standard_layout_v<DamageResult> && std::is_trivially_copyable_v<DamageResult>);
static_assert(std::is_standard_layout_v<TimedStateRequest> && std::is_trivially_copyable_v<TimedStateRequest>);
static_assert(std::is_standard_layout_v<TimedStateResult> && std::is_trivially_copyable_v<TimedStateResult>);
static_assert(sizeof(HitIdentity) == 56);
static_assert(offsetof(HitIdentity, attacker) == 16);
static_assert(offsetof(HitIdentity, skillId) == 40);
static_assert(offsetof(HitIdentity, flags) == 48);
static_assert(sizeof(HitRollEvent) == 80);
static_assert(offsetof(HitRollEvent, hit) == 8);
static_assert(offsetof(HitRollEvent, nativeChance) == 64);
static_assert(offsetof(HitRollEvent, action) == 72);
static_assert(sizeof(DamageBuildEvent) == 144 && DamageBuildEventAilmentsFieldEnd == 140);
static_assert(offsetof(DamageBuildEvent, nativeBurn) == 112 && offsetof(DamageBuildEvent, burn) == 124);
static_assert(offsetof(DamageBuildEvent, nativeDamage) == 64);
static_assert(offsetof(DamageBuildEvent, damage) == 88);
static_assert(sizeof(MitigationEvent) == 96 && MitigationEventMinimumResistanceFieldEnd == 96);
static_assert(offsetof(MitigationEvent, beforeFloor) == 88);
static_assert(offsetof(MitigationEvent, baseDamage) == 64);
static_assert(offsetof(MitigationEvent, flags) == 84);
static_assert(sizeof(HitEvent) == 104);
static_assert(offsetof(HitEvent, total) == 64);
static_assert(offsetof(HitEvent, lifeBefore) == 92);
static_assert(sizeof(HitResultEvent) == 80);
static_assert(offsetof(HitResultEvent, lifeAfter) == 72);
static_assert(sizeof(LifeTickEvent) == 56 && LifeTickEventSelectedCreditFieldEnd == 56);
static_assert(offsetof(LifeTickEvent, listId) == 24);
static_assert(offsetof(LifeTickEvent, amount) == 36);
static_assert(sizeof(UnitDeathEvent) == 40);
static_assert(offsetof(UnitDeathEvent, hitId) == 24);
static_assert(offsetof(UnitDeathEvent, life) == 32);
static_assert(sizeof(UnitKilledEvent) == 40);
static_assert(offsetof(UnitKilledEvent, hitId) == 32);
static_assert(sizeof(TimedStateEndEvent) == 48);
static_assert(offsetof(TimedStateEndEvent, listId) == 24);
static_assert(offsetof(TimedStateEndEvent, level) == 40);
static_assert(sizeof(ResistanceInfo) == 24);
static_assert(sizeof(DamageRequest) == 56);
static_assert(offsetof(DamageRequest, damage) == 24);
static_assert(sizeof(DamageResult) == 24);
static_assert(sizeof(TimedStateStat) == 16);
static_assert(sizeof(TimedStateRequest) == 304);
static_assert(offsetof(TimedStateRequest, stats) == 48);
static_assert(sizeof(TimedStateResult) == 16);
static_assert(sizeof(HitRollListener) == 32);
static_assert(sizeof(DamageBuildListener) == 32);
static_assert(sizeof(MitigationListener) == 32);
static_assert(sizeof(HitListener) == 32);
static_assert(sizeof(HitResultListener) == 32);
static_assert(sizeof(LifeTickListener) == 32);
static_assert(sizeof(UnitDeathListener) == 32);
static_assert(sizeof(UnitKilledListener) == 32);
static_assert(sizeof(TimedStateEndListener) == 32);
static_assert(offsetof(TimedStateEndListener, stateId) == 12);
static_assert(offsetof(TimedStateEndListener, callback) == 16);

}

// Available in every process that runs game logic, including the headless
// server. Listeners run only where the game logic runs.
struct CombatService {
	static constexpr ServiceId Id         = ServiceId::Combat;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                               serviceSize;
	uint32_t                               serviceVersion;
	/// Registers a listener that can change how much life Crushing Blow removes.
	///
	/// This covers the item stat, Mirrored Blades, and native calls to the shared Crushing Blow function.
	/// Set damage in 8.8 fixed-point units. A value of 256 removes one hit point. Negative damage counts as zero.
	/// Zero cancels the proc. Changing nonzero damage to zero also stops the remaining listeners.
	///
	/// Callbacks run on the game thread of the host, also in single-player and on a headless server.
	/// Higher priority runs first, and equal priority runs in registration order. Each listener sees the accepted changes
	/// of earlier listeners.
	/// Game and unit pointers are valid only during the callback. Do not free units or start a new effect on the same
	/// target from the callback. A registration made during load starts after load succeeds. D2RLoader removes the
	/// listener when the plugin unloads.
	///
	/// If the listener faults, D2RLoader logs the fault and restores the game's damage before the next listener.
	/// D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to CrushingBlowListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterCrushingBlowListenerFn registerCrushingBlowListener;

	/// Registers a listener that can change a timed state after curse resistance and immunity checks.
	/// This includes Open Wounds, Slow, curses, burn, and poison.
	///
	/// Set value, duration, or action. Duration is in game frames. There are 25 frames per second.
	/// Reject stops the state and the remaining listeners. UpdateExisting writes the new value and keeps the expiry when
	/// duration is zero. Without an existing state it works like Native. ReplaceExisting replaces the state.
	/// For ordinary timed states, Native refreshes an existing state from the same skill at the same level and writes a
	/// changed value. It rejects a lower level from the same skill and otherwise replaces the state. A new state with a
	/// duration of zero does not expire.
	///
	/// For Burn (state 115) and Poison (state 2), value is damage per frame in 8.8 fixed-point units.
	/// Zero or less for value or duration applies no state. Native refreshes only when the new damage is at least as high.
	/// UpdateExisting can also write lower damage. Stacking poison matches the source, skill ID, level, and contributor ID.
	///
	/// A listener can also change the level of an ordinary timed state. Burn and poison ignore a changed level.
	/// With ListenerSelectCurse, set TimedStateEvent::replaceCurseList to replace a specific curse on the target.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// ListenerIncludeCold adds Chill and Freeze after eligibility and difficulty scaling. Change only duration or reject
	/// the application. The game keeps a longer existing duration. A rejected application leaves that list alone.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to TimedStateListenerSize. Combine ListenerSelectCurse and
	/// ListenerIncludeCold or set flags to zero. Set stateId to one state or AnyState for all states.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags includes an unknown bit.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterTimedStateListenerFn registerTimedStateListener;

	/// Removes a combat listener that belongs to the calling plugin.
	///
	/// Removal waits for calls to that listener on other threads. A callback can remove itself or a listener that
	/// called it on the same thread. Keep userData valid until those calls return.
	/// Cleanup also accepts a plugin that is faulted or closing.
	/// @param context The plugin context.
	/// @param handle The handle from a successful combat listener registration.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound No current registration has this handle.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive The context is unknown or D2RLoader could not access the plugin for cleanup.
	/// @retval Unavailable D2RLoader caught an exception during removal.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::UnregisterListenerFn unregisterListener;

	/// Registers a listener that can skip a game effect handler before it runs.
	///
	/// ItemStatCost.txt selects the handlers in itemeventfunc1 and itemeventfunc2. Skills use the same handler table.
	/// For an item stat, argument holds the stat ID in bits 32 to 47 and the layer in the low 32 bits.
	/// Mirrored Blades sends this event as handler 16. Set action to Skip to stop the handler and the remaining listeners.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to ItemEffectListenerSize and flags to zero. Set handler to a
	/// value from 1 to 40 or AnyHandler for all handlers.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval InvalidArgument handler is outside 1 to 40 and is not AnyHandler. Also returned if listener, its callback,
	/// or handle is null, or structSize is too small.
	/// @retval Unsupported flags is not zero.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterItemEffectListenerFn registerItemEffectListener;

	/// Registers a listener that can cancel an item skill proc and receive its result.
	///
	/// This covers handlers 20 (on hit or attack), 21 (when struck), and 30 (on death).
	/// After a successful roll and before the cast, result is Pending. Set action to Cancel to stop the cast and the rest
	/// of the Pending callbacks. The second event reports Cast, Failed, or Cancelled. It also reaches registered
	/// listeners that missed Pending because a listener cancelled the cast. D2RLoader ignores changes in the second event.
	/// For a proc prepared during an item change, the second event waits until D2RLoader applies the change.
	/// It can arrive after later decisions. If preparation fails, there is no second event.
	///
	/// Cast means skill setup and start handlers ran, even if the skill has no effect. The caster owns the item stat
	/// unless the skill uses ItemTgtDo. Then the target casts it. An ItemTgtDo proc without a target sends no event.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault. During Pending it restores the game's decision
	/// before the next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to ProcCastListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterProcCastListenerFn registerProcCastListener;

	/// Registers a listener that can change damage an item stat returns to the attacker before the game applies it.
	///
	/// This covers handlers 6 (physical), 10 (lightning), 11 (fire), and 12 (cold). Set damage in 8.8 fixed-point units.
	/// A value of 256 is one hit point. Only cold uses duration, in game frames. Set resultFlags to at most 0xFFFF.
	/// The retail flags are NativeReflectedResultFlags (0x4021). If damage is zero or less after all listeners, the game
	/// applies no damage. Later listeners can still change damage that an earlier listener removed.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to ReflectedDamageListenerSize and flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterReflectedDamageListenerFn registerReflectedDamageListener;

	/// Registers a listener that can change the cost of a player's skill.
	///
	/// Zero flags preserves the host life and mana events. ListenerIncludeClient adds client checks, mana prediction,
	/// and the tooltip mana number. ListenerIncludeCharges adds charge and ammunition events.
	/// In Payment, Handled stops the remaining listeners and skips the game's payment.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillCostListenerSize and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags has an unknown bit or reserved is nonzero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterSkillCostListenerFn registerSkillCostListener;

	/// Registers a listener that can change one damage type of a hit after resistance and absorb, before the hit total.
	///
	/// This covers physical, fire, lightning, cold, magic, and poison damage. A type sends an event only if baseDamage
	/// was positive before resistance. This includes hits against immune targets. Set damage in 8.8 fixed-point units.
	/// A value of 256 is one hit point. Negative damage counts as zero. For a missile hit, attacker is the missile.
	///
	/// If the listener faults, D2RLoader logs the fault and restores the game's damage before the next listener.
	/// D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to DamageListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Combat::RegisterDamageListenerFn registerDamageListener;

	/// Registers a listener that can change the chance of each roll of a hit, or force its result.
	///
	/// This covers the chance to hit, the shield block, the weapon block, dodge, avoid, evade, and the three critical
	/// rolls. The commit point is the roll: nothing of the hit has happened yet. A forced result stops the remaining
	/// listeners. With no change, the game rolls as usual.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to HitRollListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterHitRollListenerFn registerHitRollListener;

	/// Registers a listener that can change the six damage amounts of a hit after the game built them, before resistance.
	///
	/// The commit point is the start of the resistance step. The rolls already ran.
	///
	/// The event comes one time for each damage record that the game builds. A missile that applies one record to
	/// several targets (in the stock game: Miasma Chains) gives the event with the first target, and the amounts carry
	/// to the later targets. Each later target is its own hit, with the mitigation event and the hit event, but no
	/// damage build event. Put a change for one target into the mitigation listener or the hit listener. A direct
	/// effect that does not reach the resistance step gives no damage build event.
	///
	/// If the listener faults, D2RLoader logs the fault and restores the game's damage before the next listener.
	/// D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to DamageBuildListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterDamageBuildListenerFn registerDamageBuildListener;

	/// Registers a listener that can change the resistance, the flat reduction, and the absorb of one damage type of a hit.
	///
	/// The commit point is the resistance step of the type. The changes apply only to this hit. The damage listeners
	/// then see the amount that results.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener Set structSize to MitigationListenerSize. Use zero or ListenerResistanceFloor for flags.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags contains an unknown bit or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterMitigationListenerFn registerMitigationListener;

	/// Registers a listener that can change the total of a hit or cancel the hit before the game writes the life of the
	/// target.
	///
	/// The commit point is the life write. The hit effects of items and skills (procs, reflection, leech) already ran,
	/// and a cancel does not undo them. A cancel removes no life, gives the target no status of this hit (cold, poison,
	/// burn, freeze, knockback), and shows no hit reaction. It stops the remaining listeners.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to HitListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterHitListenerFn registerHitListener;

	/// Registers a listener for the result of each hit, after the life write and the hit reaction. A cancelled hit also
	/// gives one result, with HitResultCancelled.
	///
	/// If the listener faults, D2RLoader logs the fault. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to HitResultListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterHitResultListenerFn registerHitResultListener;

	/// Copies the resistance that the game uses for one attacker and one target now, with the immunity result.
	///
	/// On the game thread the call reads the host copy, which the game uses for the hit. On the UI thread it reads the
	/// client copy. The client copy can differ from the host copy: the host does not send each resistance, maximum
	/// resistance, and pierce stat to a client, so a change that only the host has (for example from a list of the host)
	/// is not in the client result.
	/// @param context The plugin context.
	/// @param attacker The unit that would hit. For a missile, use the missile or its shooter.
	/// @param target The unit that would receive the hit.
	/// @param type The damage type.
	/// @param result Receives the values. Set structSize to ResistanceInfoSize. It cannot be null.
	/// @retval Success result has the values.
	/// @retval Unsupported This D2RLoader build cannot calculate the resistance.
	/// @retval InvalidArgument context or result is null, type is unknown, or structSize is too small.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle A handle belongs to a game that ended.
	/// @retval NotFound A unit is not in the read copy.
	/// @retval CallbackFault D2RLoader caught a fault while it read the units or wrote result.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Combat::GetEffectiveResistanceFn getEffectiveResistance;

	/// Deals a hit from a source to a target with six damage amounts. The hit passes the hit listeners with HitPlugin.
	///
	/// This is the supported way to replay or forward a hit. During a hit, including Crushing Blow and proc callbacks,
	/// only a different target can take a new hit. Even then, an indirect effect can conflict with a pending change.
	/// For a when-struck proc, the hit target is the item owner. The proc can target the attacker.
	///
	/// With resistance, the game uses the missile or skill hit form. ApplyNoResistance uses the melee hit form with
	/// final amounts, as the game does after melee mitigation. The hit form selects which item events the game sends.
	///
	/// | Flags | Hit form | Hit and kill effects | Health Link |
	/// |-|-|-|-|
	/// | None | Missile or skill | Hit: 6 (source), 2 (target). Kill: 9 and 10 if the hit kills. | Shares damage. |
	/// | ApplyNoResistance | Melee with final amounts | Hit: 5 (source), 1 (target). Kill: 9 and 10 if the hit kills. | No sharing without the resistance step. |
	/// | ApplyNoHitEffects | Secondary damage | None, see ApplyNoHitEffects. | No sharing. |
	/// | ApplyNoResistance + ApplyNoHitEffects | Secondary damage | None, see ApplyNoHitEffects. | No sharing. |
	///
	/// The hit does not steal life or mana and does not trigger Thorns. The poison amount is direct damage with no
	/// poison tick.
	/// @param context The plugin context.
	/// @param request The hit. Set structSize to DamageRequestSize. It cannot be null.
	/// @param result Receives the hitId and the life loss. Set structSize to DamageResultSize. It cannot be null.
	/// @retval Success The game applied the hit, or a listener cancelled it. result has the values.
	/// @retval Unsupported request.flags has an unknown bit.
	/// @retval InvalidArgument A pointer is null, a size is too small, an amount is negative, or a unit is not a player
	/// or a monster.
	/// @retval Busy A hit callback is active for this target, or the hit needs a value reserved by an item change.
	/// This can include the attacker's life for retaliation or a cast ID for a proc. Wait for the hit or item change
	/// to finish before considering another hit.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game, the game left the hit before the hit decision, or
	/// D2RLoader could not allocate the record of the hit. No hit result notice is sent in these cases, and a failed
	/// allocation leaves the target unchanged.
	/// @retval StaleHandle A handle belongs to a game that ended.
	/// @retval NotFound A unit is not in the game.
	/// @retval CallbackFault D2RLoader could not read the arguments or unit, or write result. It checks the result buffer
	/// before the hit. If the buffer becomes unwritable during the hit, the final write can fail after damage was dealt.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::ApplyDamageFn applyDamage;

	/// Registers a listener that can change or skip a regeneration tick that removes life of a monster or a player.
	///
	/// This covers poison, burn, open wounds, and drains. The commit point is the life write of the tick.
	///
	/// An unlisted action counts as a fault. D2RLoader logs each fault and restores the original action and amount
	/// before the next listener. It keeps the first valid choice of kill credit and removes a listener after its third fault.
	/// @param context The plugin context.
	/// @param listener Set structSize to LifeTickListenerSize. Use zero or ListenerSelectLifeTickCredit for flags.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags contains an unknown bit or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterLifeTickListenerFn registerLifeTickListener;

	/// Registers a listener that can spare a monster, a player, or a pet that the host is about to kill.
	///
	/// The commit point is the start of the death: the life is zero, and the death effects and the drop did not run.
	/// With Spare, the unit lives with event.life (at least one hit point). The remaining listeners do not run.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to UnitDeathListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterUnitDeathListenerFn registerUnitDeathListener;

	/// Registers a listener for each kill, sent when the unit's life reaches zero, before the death effects and the drop.
	/// UnitKilledEvent describes the rare cases in which no death follows.
	///
	/// The monster death notice of LifecycleService still comes after the drop.
	///
	/// If the listener faults, D2RLoader logs the fault. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to UnitKilledListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterUnitKilledListenerFn registerUnitKilledListener;

	/// Registers a listener for each timed state list that ends on a host unit, with the reason.
	///
	/// D2RLoader sends the notice one time for each list, after the game detached it.
	///
	/// If the listener faults, D2RLoader logs the fault. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to TimedStateEndListenerSize, flags to zero, and stateId
	/// to one state or AnyState.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterTimedStateEndListenerFn registerTimedStateEndListener;

	/// Puts a timed state with up to 16 stats on a unit. The application passes the timed state listeners with the
	/// origin Plugin, as a state of a skill does.
	///
	/// A duration of zero gives a list without an end. The game shows the state to the clients as for a skill state.
	/// A nonzero life regeneration stat at layer zero starts regeneration for a living monster, as it does in the game.
	/// If a listener selects a curse that is no longer on this target, result.action is Reject and result.listId is zero.
	/// @param context The plugin context.
	/// @param request The state. Set structSize to TimedStateRequestSize. It cannot be null.
	/// @param result Receives the action and the listId. Set structSize to TimedStateResultSize. It cannot be null.
	/// @retval Success The listeners ran. result.action is Reject when the unit got no list.
	/// @retval Busy A pending change reserves the state, a list it can replace, or a value the effect can change.
	/// @retval Unsupported request.flags or a reserved field is not zero.
	/// @retval InvalidArgument A pointer is null, a size is too small, stateId is not a States.txt row, the duration is
	/// negative, statCount is above MaxTimedStateStats, a statId is above 32,767, or unit is not a player or a monster.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @retval StaleHandle A handle belongs to a game that ended.
	/// @retval NotFound A unit is not in the game.
	/// @retval CallbackFault D2RLoader could not read the arguments or unit, or write result. It checks the result buffer
	/// before it applies the state. If the buffer becomes unwritable during the call, the state may already be active.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::ApplyTimedStateFn applyTimedState;

	/// Ends one timed state list of a unit with the normal removal of the game.
	/// The RemovedByPlugin notice comes after this call returns.
	/// @param context The plugin context.
	/// @param unit The unit that has the list.
	/// @param listId The listId from StatListInfo, a timed state event, or applyTimedState.
	/// @retval Success The list ended.
	/// @retval Busy A pending change needs the list or a value that removing it would change.
	/// @retval NotFound The unit is not in the game, or it has no timed list with listId.
	/// @retval InvalidArgument context is null or listId is zero.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @retval StaleHandle The handle belongs to a game that ended.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::EndTimedStateFn endTimedState;

	/// Sets the time left of one timed state list. The list then ends after framesLeft game frames.
	/// @param context The plugin context.
	/// @param unit The unit that has the list.
	/// @param listId The listId of a timed list of the unit.
	/// @param framesLeft The game frames until the end, at 25 frames per second. Zero ends the list at the next frame.
	/// @retval Success The list has the new expiry.
	/// @retval Busy A pending change prevents updating this list or its timer.
	/// @retval NotFound The unit is not in the game, or it has no timed list with listId.
	/// @retval InvalidArgument context is null or listId is zero.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @retval StaleHandle The handle belongs to a game that ended.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::SetTimedStateExpiryFn setTimedStateExpiry;

	/// Sets one stat of one timed state list, for example the rate of one poison list. The unit gets the change at once.
	/// @param context The plugin context.
	/// @param unit The unit that has the list.
	/// @param listId The listId of a timed list of the unit.
	/// @param statId The ItemStatCost.txt row, from 0 to 32,767.
	/// @param layer The layer of the stat. Most stats use layer zero.
	/// @param value The new value of the stat in the list.
	/// @retval Success The list has the new value.
	/// @retval Busy A pending change prevents writing this list or a value that depends on it.
	/// @retval NotFound The unit is not in the game, or it has no timed list with listId.
	/// @retval InvalidArgument context is null, listId is zero, or statId is above 32,767.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @retval StaleHandle The handle belongs to a game that ended.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::SetTimedStateStatFn setTimedStateStat;

	/// Registers a listener that can skip the cast of an aura pulse. A skip does not end the aura.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to AuraTickListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive context is null or unknown, the plugin is not loading or active, or its lease failed.
	/// @retval Unavailable D2RLoader caught an exception while creating or saving the registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example when reading listener or writing handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterAuraTickListenerFn registerAuraTickListener;

	/// Starts an aura that pulses until stopAura, plugin unload, unit death or removal, or game end.
	///
	/// It also ends when the game changes the monster into another form in place. This can happen during
	/// the special end of a monster's death, when the Overseer's whip changes a monster, or when Baal changes
	/// from his throne form to his stairs form.
	///
	/// The plugin aura uses item aura levels and timing. It pulses after all item auras in the same frame.
	/// A frozen monster still pulses. The recurring pulses of the plugin and item auras of the same skill use
	/// the sum of the plugin level and the equipped item levels, as for two items. An aura of the selected skill
	/// keeps its own level. All auras of one skill on a unit share one aura state. When another aura of the same
	/// skill ends or the last item of the skill is removed, the game clears the shared state. The next pulse of
	/// the plugin aura sets it again.
	/// A mod item with an aura level above about 2.1 billion minus 99 is not supported with a plugin aura of the same skill.
	///
	/// Only one plugin aura of each skill can run on a unit, across all plugins. The game stores the item aura level
	/// per skill. A second plugin aura usually means the first one was not stopped. It would make the skill pulse
	/// twice at the sum of both levels. To change the level, call stopAura, then startAura.
	/// @param context The plugin context.
	/// @param request The aura to start. Set structSize to AuraStartRequestSize and flags to zero. Use a level from 1 through
	/// the skill level limit of the game (MaxLvl of the first row of Experience.txt, 99 in the stock game).
	/// @param aura Receives the aura handle on success.
	/// @retval Success The aura started and aura received its handle.
	/// @retval InvalidArgument A pointer is null, the size is too small, flags is not zero, level is outside that range,
	/// or the unit or skill is not valid for an aura.
	/// @retval AlreadyExists The unit already has a plugin aura of this skill. The first aura stays active.
	/// @retval Unsupported This D2RLoader build cannot read the skill table.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Busy A pending change blocks the aura or an effect of its first immediate pulse.
	/// @retval Unavailable The host game thread has no active game, or D2RLoader could not add the aura's stat list.
	/// @retval StaleHandle The unit handle belongs to a game that ended.
	/// @retval NotFound The unit is not in the game.
	/// @retval CallbackFault D2RLoader caught a fault while it read or wrote the arguments or read the unit. It checks
	/// the handle buffer before it starts the aura. If the final write fails, it removes the aura's stat list.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::StartAuraFn startAura;

	/// Ends the plugin aura and removes its level from the total. The handle is no longer valid.
	///
	/// If another aura of the same skill still runs, the game clears their shared state. The next pulse of
	/// that aura can set it again.
	/// @param context The plugin context.
	/// @param aura The handle from startAura.
	/// @retval Success The aura ended.
	/// @retval Busy D2RLoader is transferring the aura, or a pending change prevents its removal.
	/// @retval NotFound The aura already ended or the handle is unknown.
	/// @retval OwnerMismatch Another plugin started the aura.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::StopAuraFn stopAura;

	/// Registers a skill use listener. Its decision applies before the game starts or refuses the skill.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillUseListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle for unregisterListener.
	/// @retval Success The listener is registered. A listener registered during load starts after load succeeds.
	/// @retval InvalidArgument listener or handle is null, structSize is too small, or callback is null.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader could not read listener or write handle.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterSkillUseListenerFn registerSkillUseListener;

	/// Registers a skill start listener. Its decision applies before the host runs the start effect.
	///
	/// Events are guaranteed only for casts that start after registration.
	/// A cast that starts earlier can give later events or no events.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillStartListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle for unregisterListener.
	/// @retval Success The listener is registered. A listener registered during load starts after load succeeds.
	/// @retval InvalidArgument listener or handle is null, structSize is too small, or callback is null.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader could not read listener or write handle.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterSkillStartListenerFn registerSkillStartListener;

	/// Registers a skill do listener. Its decision applies before the host runs the effect. Aura pulses use AuraTickEvent.
	///
	/// Events are guaranteed only for casts that start after registration.
	/// A cast that starts earlier can give later events or no events.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillDoListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle for unregisterListener.
	/// @retval Success The listener is registered. A listener registered during load starts after load succeeds.
	/// @retval InvalidArgument listener or handle is null, structSize is too small, or callback is null.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader could not read listener or write handle.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterSkillDoListenerFn registerSkillDoListener;

	/// Registers a listener for the outcome of a host cast. D2RLoader calls it after the final decision or effect.
	/// A prepared item effect gives no result event if the item change fails before transfer.
	///
	/// Register before the cast starts to receive its result when the game applies it.
	/// A cast that starts earlier can give later events or no events.
	///
	/// If the listener faults, D2RLoader logs the fault. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillResultListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle for unregisterListener.
	/// @retval Success The listener is registered. A listener registered during load starts after load succeeds.
	/// @retval InvalidArgument listener or handle is null, structSize is too small, or callback is null.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader could not read listener or write handle.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterSkillResultListenerFn registerSkillResultListener;

	/// Casts a skill at a unit or a point. The game uses its item cast path and can send the cast to clients.
	///
	/// This path pays no cost and sets no cooldown. It runs the host cast listeners before this call returns.
	/// A cast inside another cast listener uses that listener's cast as its parent.
	/// @param context The plugin context.
	/// @param request The cast request. Set structSize to CastSkillRequestSize and flags to zero.
	/// @param result Receives the cast outcome and ID. Set structSize to CastSkillResultSize before the call.
	/// @retval Success The host attempted the cast. See result for the outcome.
	/// @retval Busy A pending change blocks the cast or a possible effect. The host did not attempt the cast.
	/// @retval InvalidArgument An argument is null, a size is too small, a handle is invalid, or a value is out of range.
	/// @retval Unsupported Request flags are nonzero.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @retval StaleHandle A unit handle belongs to a different game session.
	/// @retval NotFound A unit is no longer in the game.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval CallbackFault D2RLoader caught a fault during the call. It checks the result buffer before the cast.
	/// If the final write fails, the game may already have applied the skill.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::CastSkillFn                        castSkill;
	/// Reads the remaining player skill cooldown from the copy of the game on the calling thread.
	/// @param context The plugin context.
	/// @param unit The player whose cooldown to read.
	/// @param skillId The Skills.txt row or GlobalSkillCooldown.
	/// @param frames Receives the frames left, or zero if there is no cooldown.
	/// @retval Success D2RLoader wrote the current duration to frames.
	/// @retval InvalidArgument An argument is null, a handle is invalid, the unit is not a player, or the row is unknown.
	/// @retval WrongThread The call came from outside the game and UI threads.
	/// @retval Unavailable There is no active game on the calling side.
	/// @retval StaleHandle The unit handle belongs to a different game session.
	/// @retval NotFound The unit is no longer in the game.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval CallbackFault D2RLoader caught a fault when reading the cooldown or writing frames.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Combat::GetSkillCooldownFn                 getSkillCooldown;
	/// Sets the player skill cooldown before the call returns. Zero clears it.
	///
	/// The player's client shows a changed host value even without the plugin. A client call changes only its local prediction.
	/// @param context The plugin context.
	/// @param unit The player whose cooldown to set.
	/// @param skillId The Skills.txt row or GlobalSkillCooldown.
	/// @param frames The duration, from 0 through MaxSkillCooldownFrames.
	/// @retval Success D2RLoader set the cooldown.
	/// @retval Refused The player is dead and frames is positive. The cooldown did not change.
	/// @retval Busy A pending change prevents writing or clearing the cooldown or updating its timers.
	/// @retval InvalidArgument A handle is invalid, the unit is not a player, the row is unknown, or frames is out of range.
	/// @retval WrongThread The call came from outside the game and UI threads.
	/// @retval Unavailable There is no active game or the game could not create the cooldown.
	/// @retval StaleHandle The unit handle belongs to a different game session.
	/// @retval NotFound The unit is no longer in the game.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Combat::SetSkillCooldownFn                 setSkillCooldown;
	/// Registers a listener that can change the frames of a cooldown before the game writes it.
	/// The listener runs on both sides. It does not run when the client applies a host correction.
	///
	/// If the listener faults, D2RLoader logs the fault and restores the game's duration before the next listener.
	/// D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillCooldownListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success. Use unregisterListener to remove it.
	/// @retval Success D2RLoader registered the listener. A registration during load starts after load succeeds.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive The plugin is not loading or active, or D2RLoader could not obtain its lease.
	/// @retval Unavailable D2RLoader could not save the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading listener or writing handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterSkillCooldownListenerFn    registerSkillCooldownListener;
	/// Registers a notice that runs after the game changes the skill or giving item on a hand.
	///
	/// If the listener faults, D2RLoader logs the fault. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to ActiveSkillListenerSize and set flags and reserved to zero.
	/// @param handle Receives the listener handle on success. Use unregisterListener to remove it.
	/// @retval Success D2RLoader registered the listener. A registration during load starts after load succeeds.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is too small.
	/// @retval OwnerInactive The plugin is not loading or active, or D2RLoader could not obtain its lease.
	/// @retval Unavailable D2RLoader could not save the registration.
	/// @retval CallbackFault D2RLoader caught a fault when reading listener or writing handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterActiveSkillListenerFn      registerActiveSkillListener;
	/// Selects an available skill on the host. The selection changes before the call returns and the client receives it.
	/// @param context The plugin context.
	/// @param player The player whose skill to select.
	/// @param hand The hand to change.
	/// @param skillId The Skills.txt row of the skill.
	/// @param ownerItem The item that gives the skill, or InvalidUnitHandle for a learned skill.
	/// @retval Success The game applied the selection.
	/// @retval NotFound The player or item is missing, or the player lacks that skill and item combination at a positive level.
	/// @retval Refused The skill does not allow that hand or is the internal left-hand swing skill (row 5).
	/// @retval Busy A pending change reserves the skill or the hand's selection.
	/// @retval InvalidArgument An argument is null or invalid, or skillId is unknown.
	/// @retval WrongThread The call came from outside the game and UI threads.
	/// @retval NotAuthoritative The call came from the client copy of the game.
	/// @retval Unavailable There is no active host game.
	/// @retval StaleHandle A unit handle belongs to a different game session.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::SetActiveSkillFn                   setActiveSkill;
	/// Changes the base rank directly when flags is zero, without using points or checking requirements.
	/// RankUsePoints and RankCheckRequirements together buy ranks as the player does.
	///
	/// The highest rank is the smallest of the skill's maxlvl (20 when zero or negative), the game's skill level limit,
	/// and 255. The game reads a skill rank only up to MaxLvl of the first row of Experience.txt, 99 in the stock game.
	/// It keeps the rank in one byte in the save and in messages to the client at join and after a change.
	///
	/// The change takes effect before the call returns. Removal stops at zero, removes the learned entry at zero,
	/// and does not check requirements. With RankUsePoints, each removed rank refunds the price at that base rank.
	/// @param context The plugin context.
	/// @param player The player whose learned skill to change.
	/// @param skillId The Skills.txt row of the skill.
	/// @param delta The nonzero number of ranks to add or remove.
	/// @param flags RankUsePoints to spend or refund points, and RankCheckRequirements to check requirements on addition.
	/// @param rank Receives the new base rank on success.
	/// @retval Success D2RLoader changed the rank, wrote rank, and sent the update if the player has a client.
	/// @retval Refused The requested rank is above the limit, the player lacks points or does not meet the requirements,
	/// the point calculation cannot give a valid balance, or the base rank is already zero on removal. Nothing changes.
	/// @retval InvalidArgument A pointer is null, the handle does not identify a player, delta is zero, or skillId is unknown.
	/// @retval Busy A pending change reserves the skill or prevents updating the player's skill points.
	/// @retval Unsupported flags has an unknown bit.
	/// @retval WrongThread The call came from outside the game and UI threads.
	/// @retval NotAuthoritative The call came from the client copy of the game.
	/// @retval Unavailable There is no active host game.
	/// @retval StaleHandle The player handle belongs to a different game session.
	/// @retval NotFound The player is no longer in the game.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval CallbackFault D2RLoader caught a fault during the call. It writes rank before it changes the skill.
	/// If the game faults during the change, rank may contain the proposed rank and the change may be incomplete.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::ChangeSkillRankFn                  changeSkillRank;
	/// Registers a missile creation listener. Missiles reconstructed from a host message do not call it.
	///
	/// The first Skip stops the listeners and prevents allocation when SkillEventCanSkip is set. Otherwise Skip has no effect.
	/// For a missile prepared by an item effect aimed at a point, this is a notice only. It runs during transfer,
	/// possibly after another skill decision. It cannot cancel the missile and does not run if preparation fails.
	///
	/// An invalid decision counts as a fault. D2RLoader logs each fault and restores the game's decision before the
	/// next listener. D2RLoader removes the listener after its third fault.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to MissileCreateListenerSize and reserved to zero.
	/// @param handle Receives the handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument listener or handle is null, the size is too small, or the callback is null.
	/// @retval Unsupported flags or reserved has an unsupported value.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterMissileCreateListenerFn    registerMissileCreateListener;
	/// Creates a host missile and passes it to the native sender for clients that can see it.
	///
	/// Creation and the call to the sender occur before this function returns.
	/// @param context The plugin context.
	/// @param request The missile to create. Set structSize to MissileRequestSize and flags to zero.
	/// @param missile Receives the new missile handle on Success or InvalidUnitHandle on Refused or Busy.
	/// @retval Success D2RLoader created the missile, called the sender, and wrote the handle.
	/// @retval Refused A missile listener selected Skip.
	/// @retval Busy After the listener decision, a pending change blocked allocation. It can reserve the game's
	/// random seed, a missile ID or space on the map. Another attempt can call the listener again.
	/// @retval InvalidArgument An argument is null, the size is too small, the level is outside 0 through 255,
	/// the row is unknown, the source skill ID is out of range, or a unit handle or owner type is invalid.
	/// The game sends the missile level to the client in one byte.
	/// @retval Unsupported flags is not zero.
	/// @retval WrongThread The call came from outside the game and UI threads.
	/// @retval NotAuthoritative The call came from the client copy of the game.
	/// @retval Unavailable There is no active host game or the game could not create the missile.
	/// @retval StaleHandle A unit handle belongs to a different game session.
	/// @retval NotFound The owner or target is no longer in the game.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval CallbackFault D2RLoader caught a fault during the call. It checks the handle buffer before creation.
	/// If the final write fails, the missile may already exist.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::CreateMissileFn                    createMissile;
	/// Registers a decision before a host missile hits a candidate. Nested collision checks during this decision use
	/// the game's normal behavior.
	/// @param context The plugin context.
	/// @param listener Set structSize to MissileCollisionListenerSize and flags and reserved to zero.
	/// @param handle Receives the handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument listener or handle is null, the size is too small, or the callback is null.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Combat::RegisterMissileCollisionListenerFn registerMissileCollisionListener;
	/// Creates a host missile with selected damage or duration values before the game sends it to clients.
	/// @param context The plugin context.
	/// @param request The normal createMissile request.
	/// @param overrides The fields to replace. Set structSize to MissileOverridesSize.
	/// @param missile Receives the handle on success or InvalidUnitHandle on Refused or Busy.
	/// @retval Success The host created the missile and wrote its handle.
	/// @retval Refused A listener skipped creation.
	/// @retval Busy A pending change blocked allocation.
	/// @retval InvalidArgument An argument is null, a size is too small, a unit or row is invalid, level is outside
	/// 0 through 255, skillId exceeds 32767, the mask has unknown bits, or a selected range or duration is invalid.
	/// @retval Unsupported The request contains unsupported flags.
	/// @retval WrongThread The calling thread does not own the game.
	/// @retval NotAuthoritative The call came from the client copy.
	/// @retval Unavailable There is no active host game or creation failed.
	/// @retval StaleHandle A unit handle belongs to a different session.
	/// @retval NotFound The owner or target left the game.
	/// @retval OwnerInactive The plugin is not active.
	/// @retval CallbackFault D2RLoader caught a fault. A failed final write can leave a created missile.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::CreateMissileWithOverridesFn       createMissileWithOverrides;
};

inline constexpr uint32_t CombatServiceRequiredSize                             = static_cast<uint32_t>(offsetof(CombatService, registerDamageListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterHitRollListenerFieldEnd          = static_cast<uint32_t>(offsetof(CombatService, registerHitRollListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterDamageBuildListenerFieldEnd      = static_cast<uint32_t>(offsetof(CombatService, registerDamageBuildListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterMitigationListenerFieldEnd       = static_cast<uint32_t>(offsetof(CombatService, registerMitigationListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterHitListenerFieldEnd              = static_cast<uint32_t>(offsetof(CombatService, registerHitListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterHitResultListenerFieldEnd        = static_cast<uint32_t>(offsetof(CombatService, registerHitResultListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceGetEffectiveResistanceFieldEnd           = static_cast<uint32_t>(offsetof(CombatService, getEffectiveResistance) + sizeof(void*));
inline constexpr uint32_t CombatServiceApplyDamageFieldEnd                      = static_cast<uint32_t>(offsetof(CombatService, applyDamage) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterLifeTickListenerFieldEnd         = static_cast<uint32_t>(offsetof(CombatService, registerLifeTickListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterUnitDeathListenerFieldEnd        = static_cast<uint32_t>(offsetof(CombatService, registerUnitDeathListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterUnitKilledListenerFieldEnd       = static_cast<uint32_t>(offsetof(CombatService, registerUnitKilledListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterTimedStateEndListenerFieldEnd    = static_cast<uint32_t>(offsetof(CombatService, registerTimedStateEndListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceApplyTimedStateFieldEnd                  = static_cast<uint32_t>(offsetof(CombatService, applyTimedState) + sizeof(void*));
inline constexpr uint32_t CombatServiceEndTimedStateFieldEnd                    = static_cast<uint32_t>(offsetof(CombatService, endTimedState) + sizeof(void*));
inline constexpr uint32_t CombatServiceSetTimedStateExpiryFieldEnd              = static_cast<uint32_t>(offsetof(CombatService, setTimedStateExpiry) + sizeof(void*));
inline constexpr uint32_t CombatServiceSetTimedStateStatFieldEnd                = static_cast<uint32_t>(offsetof(CombatService, setTimedStateStat) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterAuraTickListenerFieldEnd         = static_cast<uint32_t>(offsetof(CombatService, registerAuraTickListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceStartAuraFieldEnd                        = static_cast<uint32_t>(offsetof(CombatService, startAura) + sizeof(void*));
inline constexpr uint32_t CombatServiceStopAuraFieldEnd                         = static_cast<uint32_t>(offsetof(CombatService, stopAura) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterSkillUseListenerFieldEnd         = static_cast<uint32_t>(offsetof(CombatService, registerSkillUseListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterSkillStartListenerFieldEnd       = static_cast<uint32_t>(offsetof(CombatService, registerSkillStartListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterSkillDoListenerFieldEnd          = static_cast<uint32_t>(offsetof(CombatService, registerSkillDoListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterSkillResultListenerFieldEnd      = static_cast<uint32_t>(offsetof(CombatService, registerSkillResultListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceCastSkillFieldEnd                        = static_cast<uint32_t>(offsetof(CombatService, castSkill) + sizeof(void*));
inline constexpr uint32_t CombatServiceGetSkillCooldownFieldEnd                 = static_cast<uint32_t>(offsetof(CombatService, getSkillCooldown) + sizeof(void*));
inline constexpr uint32_t CombatServiceSetSkillCooldownFieldEnd                 = static_cast<uint32_t>(offsetof(CombatService, setSkillCooldown) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterSkillCooldownListenerFieldEnd    = static_cast<uint32_t>(offsetof(CombatService, registerSkillCooldownListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterActiveSkillListenerFieldEnd      = static_cast<uint32_t>(offsetof(CombatService, registerActiveSkillListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceSetActiveSkillFieldEnd                   = static_cast<uint32_t>(offsetof(CombatService, setActiveSkill) + sizeof(void*));
inline constexpr uint32_t CombatServiceChangeSkillRankFieldEnd                  = static_cast<uint32_t>(offsetof(CombatService, changeSkillRank) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterMissileCreateListenerFieldEnd    = static_cast<uint32_t>(offsetof(CombatService, registerMissileCreateListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceCreateMissileFieldEnd                    = static_cast<uint32_t>(offsetof(CombatService, createMissile) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterMissileCollisionListenerFieldEnd = offsetof(CombatService, registerMissileCollisionListener) + sizeof(void*);
inline constexpr uint32_t CombatServiceCreateMissileWithOverridesFieldEnd       = offsetof(CombatService, createMissileWithOverrides) + sizeof(void*);
inline constexpr uint32_t CombatServiceSize                                     = static_cast<uint32_t>(sizeof(CombatService));

inline auto HasCombatServiceField(const CombatService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == CombatService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<CombatService> && std::is_trivially_copyable_v<CombatService>);
static_assert(CombatServiceRequiredSize == 72);
static_assert(offsetof(CombatService, registerHitRollListener) == 72);
static_assert(offsetof(CombatService, registerDamageBuildListener) == 80);
static_assert(offsetof(CombatService, registerMitigationListener) == 88);
static_assert(offsetof(CombatService, registerHitListener) == 96);
static_assert(offsetof(CombatService, registerHitResultListener) == 104);
static_assert(offsetof(CombatService, getEffectiveResistance) == 112);
static_assert(offsetof(CombatService, applyDamage) == 120);
static_assert(offsetof(CombatService, registerLifeTickListener) == 128);
static_assert(offsetof(CombatService, registerUnitDeathListener) == 136);
static_assert(offsetof(CombatService, registerUnitKilledListener) == 144);
static_assert(offsetof(CombatService, registerTimedStateEndListener) == 152);
static_assert(offsetof(CombatService, applyTimedState) == 160);
static_assert(offsetof(CombatService, endTimedState) == 168);
static_assert(offsetof(CombatService, setTimedStateExpiry) == 176);
static_assert(offsetof(CombatService, setTimedStateStat) == 184);
static_assert(CombatServiceSetTimedStateStatFieldEnd == 192);
static_assert(offsetof(CombatService, registerAuraTickListener) == 192);
static_assert(offsetof(CombatService, startAura) == 200);
static_assert(offsetof(CombatService, stopAura) == 208);
static_assert(CombatServiceRegisterAuraTickListenerFieldEnd == 200);
static_assert(CombatServiceStartAuraFieldEnd == 208);
static_assert(CombatServiceStopAuraFieldEnd == 216);
static_assert(offsetof(CombatService, registerSkillUseListener) == 216);
static_assert(offsetof(CombatService, registerSkillStartListener) == 224);
static_assert(offsetof(CombatService, registerSkillDoListener) == 232);
static_assert(offsetof(CombatService, registerSkillResultListener) == 240);
static_assert(offsetof(CombatService, castSkill) == 248);
static_assert(CombatServiceRegisterSkillUseListenerFieldEnd == 224);
static_assert(CombatServiceRegisterSkillStartListenerFieldEnd == 232);
static_assert(CombatServiceRegisterSkillDoListenerFieldEnd == 240);
static_assert(CombatServiceRegisterSkillResultListenerFieldEnd == 248);
static_assert(CombatServiceCastSkillFieldEnd == 256);
static_assert(offsetof(CombatService, getSkillCooldown) == 256);
static_assert(offsetof(CombatService, setSkillCooldown) == 264);
static_assert(offsetof(CombatService, registerSkillCooldownListener) == 272);
static_assert(offsetof(CombatService, registerActiveSkillListener) == 280);
static_assert(offsetof(CombatService, setActiveSkill) == 288);
static_assert(offsetof(CombatService, changeSkillRank) == 296);
static_assert(offsetof(CombatService, registerMissileCreateListener) == 304);
static_assert(offsetof(CombatService, createMissile) == 312);
static_assert(CombatServiceGetSkillCooldownFieldEnd == 264);
static_assert(CombatServiceSetSkillCooldownFieldEnd == 272);
static_assert(CombatServiceRegisterSkillCooldownListenerFieldEnd == 280);
static_assert(CombatServiceRegisterActiveSkillListenerFieldEnd == 288);
static_assert(CombatServiceSetActiveSkillFieldEnd == 296);
static_assert(CombatServiceChangeSkillRankFieldEnd == 304);
static_assert(CombatServiceRegisterMissileCreateListenerFieldEnd == 312);
static_assert(CombatServiceCreateMissileFieldEnd == 320);
static_assert(offsetof(CombatService, registerMissileCollisionListener) == 320);
static_assert(CombatServiceRegisterMissileCollisionListenerFieldEnd == 328);
static_assert(offsetof(CombatService, createMissileWithOverrides) == 328);
static_assert(CombatServiceCreateMissileWithOverridesFieldEnd == 336);
static_assert(sizeof(CombatService) == 336);

}
