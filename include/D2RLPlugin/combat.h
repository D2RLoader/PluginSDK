#pragma once

#include <D2RLPlugin/lifecycle_events.h>
#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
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
	/// D2RLoader caught a fault during registration, for example while reading input or writing the handle.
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
	/// The call is not possible now. Nothing changed. Call it again later, for example after the listener returned.
	/// @since 0.6.0
	Busy             = 11,
	/// The object that the call would create exists already. Nothing changed. The same call fails until the existing
	/// object ends.
	/// @since 0.6.0
	AlreadyExists    = 12,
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
/// If a listener sets an unlisted action, D2RLoader ignores all edits from that call.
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
	/// With replaceList, remove that list instead of the list that the game selected.
	ReplaceExisting = 3,
	/// Create a new list and keep each existing list of the state. For a curse, the unit then has more than one curse.
	/// Each list ends at its own time.
	/// @since 0.6.0
	AddSeparate     = 4,
};

/// Describes a timed state before the game applies it. D2RLoader fills the event after curse resistance and immunity
/// checks, but before it decides what to do with an existing state.
///
/// The listener can change value, duration, action, and the level of an ordinary state. For burn and poison,
/// a value or duration of zero or less prevents the application, as Reject does.
/// With stacking poison, the existing state matches the source, skill ID, level, and contributor ID.
///
/// Before you read the fields from difficulty through sourceRootOwnerUnit, call HasTimedStateEventField with
/// TimedStateEventRootOwnerFieldEnd. A D2RLoader that sends a smaller event also ignores changes to level.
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
	/// The game's skill ID for the effect. Burn supplies zero. Poison supplies the skill ID of the hit.
	uint32_t                skillId;
	/// The level to store with the state. A listener can use it to store a count for an ordinary state.
	/// With Native and the same skill, the new level determines whether to refresh, reject, or replace the state.
	/// Burn supplies zero. Poison supplies the level of the hit, which can identify a stack.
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
};

// The game's effect handler table has the handlers 1 to 40. ItemStatCost.txt
// selects them in itemeventfunc1 and itemeventfunc2, and skills use the same
// table.
inline constexpr uint32_t LastItemEffectHandler = 40;

/// Selects whether an item or skill effect handler runs. The listener can change this action.
/// If a listener sets an unlisted action, D2RLoader ignores the edit.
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
/// If a listener sets an unlisted action, D2RLoader ignores the edit.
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
	/// A listener can change them. If the value is above 0xFFFF, D2RLoader ignores all edits from that call.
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
};

/// Selects who pays the cost of a skill. The listener can change this action only in Payment.
/// In either phase, an unlisted action causes D2RLoader to ignore all edits from that call.
/// @origin d2rloader
/// @since 0.4.0
enum class SkillCostAction : uint32_t {
	/// Let D2RLoader apply the payment rules to the cost and resource selected by the listeners.
	Native  = 0,
	/// The plugin handles payment. D2RLoader does not pay the cost and does not call any later payment listeners.
	Handled = 1,
};

/// Describes the resource cost of a player skill. D2RLoader fills the event during the affordability check or payment.
///
/// Use the same rule for cost and resourceStat in both phases, so the check and payment agree.
/// For affordability, the player needs at least the cost. A life cost without Blood Mana requires more life than the cost.
/// The game uses its Blood Mana payment rule when the state is active and the cost still uses life.
///
/// Item skills that use charges send no cost event. Some free casts bypass the affordability event.
/// The client uses separate code for its skill display. If the plugin moves a cost from mana to life,
/// it must also handle that display.
/// @origin d2rloader
/// @since 0.4.0
struct SkillCostEvent {
	/// The size of the event in bytes. D2RLoader sets it to SkillCostEventSize.
	uint32_t                structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t                flags;
	/// Whether the game is checking the player's resources or paying the cost.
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
	/// The cost in the game's 8.8 fixed-point format, where 256 is one point of the resource. The listener can change it.
	/// A cost of zero or less deducts nothing.
	int32_t                 cost;
	/// The game's stat ID for the resource: 6 for life or 8 for mana. D2RLoader starts with life under Blood Mana
	/// and mana otherwise. The listener can change it. Any other ID invalidates all edits from that call.
	uint32_t                resourceStat;
	/// One if the caster has the Blood Mana state, zero otherwise.
	uint32_t                bloodMana;
	/// How to pay the cost. D2RLoader starts with Native and keeps edits only during Payment.
	SkillCostAction         action;
	/// Reserved for future use. D2RLoader sets it to zero.
	uint32_t                reserved;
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
	/// The poison damage amount that the game applies over time, not the poison duration.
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
	/// The damage component that this event describes. Poison is damage the game applies over time.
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

/// Selects the result of a roll. The listener can change this action. If a listener sets an unlisted action,
/// D2RLoader ignores all edits from that call.
/// @origin d2rloader
/// @since 0.6.0
enum class HitRollAction : uint32_t {
	/// Roll with chance.
	Roll    = 0,
	/// The roll succeeds without a roll. Do not call any later listeners.
	Succeed = 1,
	/// The roll fails without a roll. Do not call any later listeners.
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
	/// A value outside 0 to 100 invalidates all edits from that call.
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
	/// 100 removes all damage of the type. A value outside -100 to 100 invalidates all edits from that call.
	int32_t     resistance;
	/// The flat reduction in 8.8 fixed point, zero or more. The listener can change it.
	int32_t     flatReduction;
	/// The absorb in percent, from 0 to 40. The listener can change it within that range.
	int32_t     absorbPercent;
	/// The flat absorb in 8.8 fixed point, zero or more. The listener can change it.
	int32_t     absorbFlat;
	/// MitigationImmune when the game counts the target as immune to the type (resistance 100 or more).
	uint32_t    flags;
};

/// Selects what happens to a hit at the hit decision. If a listener sets an unlisted action,
/// D2RLoader ignores all edits from that call.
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
	/// The amounts after mitigation, indexed by DamageType. Poison is the part that the game applies over time.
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

/// Selects what happens to a life tick. If a listener sets an unlisted action, D2RLoader ignores all edits from that call.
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
};

/// Selects what happens at a death decision. If a listener sets an unlisted action, D2RLoader ignores all edits from
/// that call.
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

/// Reports a kill that is certain, before the death effects and the drop. D2RLoader fills it.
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
inline constexpr uint32_t ApplyNoResistance  = 1U << 0;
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
	/// The amounts in 8.8 fixed point, indexed by DamageType. Each amount is zero or more. Poison applies over time.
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
/// Receives a pending item skill cast or its final result. Only a change to action during Pending affects the cast.
///
/// Do not free units or start a new effect on the target during this call.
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
/// Receives a player skill cost during Check or Payment. Change the cost or resource, or take over payment during Payment.
///
/// Do not free units or start a new effect on the caster during this call.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The skill cost event. It cannot be null. The event and its native pointers are valid only for this call.
/// @param userData The pointer supplied in SkillCostListener. It can be null.
/// @side server
/// @thread game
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
/// Receives a kill that is certain, before the death effects and the drop.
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
/// Do not free units during this call.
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
	/// Registration flags. Set this field to zero.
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
	/// Registration flags. Set this field to zero.
	uint32_t          flags;
	/// The order for Check and Payment calls. Higher values run first, and ties use registration order.
	int32_t           priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t          reserved;
	/// The function that receives affordability checks and payments. It cannot be null.
	SkillCostCallback callback;
	/// A plugin pointer passed to callback in either skill cost phase. It can be null.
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
	/// Registration flags. Set this field to zero.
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
	/// Registration flags. Set this field to zero.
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

inline constexpr uint32_t CrushingBlowEventSize               = static_cast<uint32_t>(sizeof(CrushingBlowEvent));
inline constexpr uint32_t TimedStateEventSize                 = static_cast<uint32_t>(sizeof(TimedStateEvent));
inline constexpr uint32_t TimedStateEventRootOwnerFieldEnd    = static_cast<uint32_t>(offsetof(TimedStateEvent, sourceRootOwnerUnit) + sizeof(void*));
inline constexpr uint32_t ItemEffectEventSize                 = static_cast<uint32_t>(sizeof(ItemEffectEvent));
inline constexpr uint32_t ProcCastEventSize                   = static_cast<uint32_t>(sizeof(ProcCastEvent));
inline constexpr uint32_t ReflectedDamageEventSize            = static_cast<uint32_t>(sizeof(ReflectedDamageEvent));
inline constexpr uint32_t SkillCostEventSize                  = static_cast<uint32_t>(sizeof(SkillCostEvent));
inline constexpr uint32_t DamageEventSize                     = static_cast<uint32_t>(sizeof(DamageEvent));
inline constexpr uint32_t CrushingBlowListenerSize            = static_cast<uint32_t>(sizeof(CrushingBlowListener));
inline constexpr uint32_t CrushingBlowListenerRequiredSize    = CrushingBlowListenerSize;
inline constexpr uint32_t TimedStateListenerSize              = static_cast<uint32_t>(sizeof(TimedStateListener));
inline constexpr uint32_t TimedStateListenerRequiredSize      = TimedStateListenerSize;
inline constexpr uint32_t ItemEffectListenerSize              = static_cast<uint32_t>(sizeof(ItemEffectListener));
inline constexpr uint32_t ItemEffectListenerRequiredSize      = ItemEffectListenerSize;
inline constexpr uint32_t ProcCastListenerSize                = static_cast<uint32_t>(sizeof(ProcCastListener));
inline constexpr uint32_t ProcCastListenerRequiredSize        = ProcCastListenerSize;
inline constexpr uint32_t ReflectedDamageListenerSize         = static_cast<uint32_t>(sizeof(ReflectedDamageListener));
inline constexpr uint32_t ReflectedDamageListenerRequiredSize = ReflectedDamageListenerSize;
inline constexpr uint32_t SkillCostListenerSize               = static_cast<uint32_t>(sizeof(SkillCostListener));
inline constexpr uint32_t SkillCostListenerRequiredSize       = SkillCostListenerSize;
inline constexpr uint32_t DamageListenerSize                  = static_cast<uint32_t>(sizeof(DamageListener));
inline constexpr uint32_t DamageListenerRequiredSize          = DamageListenerSize;
inline constexpr uint32_t TimedStateEventReplaceListFieldEnd  = static_cast<uint32_t>(offsetof(TimedStateEvent, replaceList) + sizeof(uint64_t));
inline constexpr uint32_t DamageEventHitIdFieldEnd            = static_cast<uint32_t>(offsetof(DamageEvent, hitId) + sizeof(uint64_t));
inline constexpr uint32_t HitRollEventSize                    = static_cast<uint32_t>(sizeof(HitRollEvent));
inline constexpr uint32_t DamageBuildEventSize                = static_cast<uint32_t>(sizeof(DamageBuildEvent));
inline constexpr uint32_t MitigationEventSize                 = static_cast<uint32_t>(sizeof(MitigationEvent));
inline constexpr uint32_t HitEventSize                        = static_cast<uint32_t>(sizeof(HitEvent));
inline constexpr uint32_t HitResultEventSize                  = static_cast<uint32_t>(sizeof(HitResultEvent));
inline constexpr uint32_t LifeTickEventSize                   = static_cast<uint32_t>(sizeof(LifeTickEvent));
inline constexpr uint32_t UnitDeathEventSize                  = static_cast<uint32_t>(sizeof(UnitDeathEvent));
inline constexpr uint32_t UnitKilledEventSize                 = static_cast<uint32_t>(sizeof(UnitKilledEvent));
inline constexpr uint32_t TimedStateEndEventSize              = static_cast<uint32_t>(sizeof(TimedStateEndEvent));
inline constexpr uint32_t ResistanceInfoSize                  = static_cast<uint32_t>(sizeof(ResistanceInfo));
inline constexpr uint32_t DamageRequestSize                   = static_cast<uint32_t>(sizeof(DamageRequest));
inline constexpr uint32_t DamageResultSize                    = static_cast<uint32_t>(sizeof(DamageResult));
inline constexpr uint32_t TimedStateRequestSize               = static_cast<uint32_t>(sizeof(TimedStateRequest));
inline constexpr uint32_t TimedStateResultSize                = static_cast<uint32_t>(sizeof(TimedStateResult));
inline constexpr uint32_t HitRollListenerSize                 = static_cast<uint32_t>(sizeof(HitRollListener));
inline constexpr uint32_t DamageBuildListenerSize             = static_cast<uint32_t>(sizeof(DamageBuildListener));
inline constexpr uint32_t MitigationListenerSize              = static_cast<uint32_t>(sizeof(MitigationListener));
inline constexpr uint32_t HitListenerSize                     = static_cast<uint32_t>(sizeof(HitListener));
inline constexpr uint32_t HitResultListenerSize               = static_cast<uint32_t>(sizeof(HitResultListener));
inline constexpr uint32_t LifeTickListenerSize                = static_cast<uint32_t>(sizeof(LifeTickListener));
inline constexpr uint32_t UnitDeathListenerSize               = static_cast<uint32_t>(sizeof(UnitDeathListener));
inline constexpr uint32_t UnitKilledListenerSize              = static_cast<uint32_t>(sizeof(UnitKilledListener));
inline constexpr uint32_t TimedStateEndListenerSize           = static_cast<uint32_t>(sizeof(TimedStateEndListener));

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
static_assert(sizeof(ProcCastEvent) == 128);
static_assert(offsetof(ProcCastEvent, game) == 64);
static_assert(offsetof(ProcCastEvent, gameFrame) == 96);
static_assert(offsetof(ProcCastEvent, action) == 116);
static_assert(offsetof(ProcCastEvent, result) == 120);
static_assert(sizeof(ReflectedDamageEvent) == 80);
static_assert(offsetof(ReflectedDamageEvent, resultFlags) == 12);
static_assert(offsetof(ReflectedDamageEvent, game) == 48);
static_assert(offsetof(ReflectedDamageEvent, damage) == 72);
static_assert(offsetof(ReflectedDamageEvent, duration) == 76);
static_assert(sizeof(SkillCostEvent) == 72);
static_assert(offsetof(SkillCostEvent, game) == 32);
static_assert(offsetof(SkillCostEvent, cost) == 52);
static_assert(offsetof(SkillCostEvent, action) == 64);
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
static_assert(sizeof(TimedStateEvent) == 160);
static_assert(offsetof(TimedStateEvent, sameKindCount) == 144);
static_assert(offsetof(TimedStateEvent, replaceList) == 152);
static_assert(TimedStateEventReplaceListFieldEnd == 160);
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
static_assert(sizeof(DamageBuildEvent) == 112);
static_assert(offsetof(DamageBuildEvent, nativeDamage) == 64);
static_assert(offsetof(DamageBuildEvent, damage) == 88);
static_assert(sizeof(MitigationEvent) == 88);
static_assert(offsetof(MitigationEvent, baseDamage) == 64);
static_assert(offsetof(MitigationEvent, flags) == 84);
static_assert(sizeof(HitEvent) == 104);
static_assert(offsetof(HitEvent, total) == 64);
static_assert(offsetof(HitEvent, lifeBefore) == 92);
static_assert(sizeof(HitResultEvent) == 80);
static_assert(offsetof(HitResultEvent, lifeAfter) == 72);
static_assert(sizeof(LifeTickEvent) == 48);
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
	/// of earlier listeners. D2RLoader logs a callback that faults and ignores its changes.
	/// Game and unit pointers are valid only during the callback. Do not free units or start a new effect on the same
	/// target from the callback. A registration made during load starts after load succeeds. D2RLoader removes the
	/// listener when the plugin unloads.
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
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to TimedStateListenerSize and flags to zero. Set stateId to one
	/// state or AnyState for all states.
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
	/// @since 0.4.0
	Combat::RegisterTimedStateListenerFn registerTimedStateListener;

	/// Removes a combat listener that belongs to the calling plugin.
	///
	/// A listener can remove itself from its callback. Other removals wait for running calls to that listener to finish.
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
	///
	/// Cast means skill setup and start handlers ran, even if the skill has no effect. The caster owns the item stat
	/// unless the skill uses ItemTgtDo. Then the target casts it. An ItemTgtDo proc without a target sends no event.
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

	/// Registers a listener that can change the cost of a player's skill during Check and Payment.
	///
	/// Set resourceStat to 6 for life or 8 for mana. Set cost in 8.8 fixed-point units, where 256 is one point.
	/// Use the same rule in Check and Payment. A life cost must leave life above zero unless Blood Mana applies.
	/// In Payment, set action to Handled if the plugin pays the cost. This stops the remaining listeners and skips
	/// the game's payment. Check ignores action. Charged item skills send no cost event.
	/// The client uses its own cost checks for the skill display. If the plugin moves a cost from mana to life, it must
	/// also handle the display.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to SkillCostListenerSize and set flags and reserved to zero.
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
	Combat::RegisterSkillCostListenerFn registerSkillCostListener;

	/// Registers a listener that can change one damage type of a hit after resistance and absorb, before the hit total.
	///
	/// This covers physical, fire, lightning, cold, magic, and poison damage. A type sends an event only if baseDamage
	/// was positive before resistance. This includes hits against immune targets. Set damage in 8.8 fixed-point units.
	/// A value of 256 is one hit point. Negative damage counts as zero. For a missile hit, attacker is the missile.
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
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to MitigationListenerSize and set flags and reserved to zero.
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
	Combat::RegisterMitigationListenerFn registerMitigationListener;

	/// Registers a listener that can change the total of a hit or cancel the hit before the game writes the life of the
	/// target.
	///
	/// The commit point is the life write. The hit effects of items and skills (procs, reflection, leech) already ran,
	/// and a cancel does not undo them. A cancel removes no life, gives the target no status of this hit (cold, poison,
	/// burn, freeze, knockback), and shows no hit reaction. It stops the remaining listeners.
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
	/// This is the supported way to replay or forward a hit. Do not call it from a combat listener of the same target.
	/// @param context The plugin context.
	/// @param request The hit. Set structSize to DamageRequestSize. It cannot be null.
	/// @param result Receives the hitId and the life loss. Set structSize to DamageResultSize. It cannot be null.
	/// @retval Success The game applied the hit, or a listener cancelled it. result has the values.
	/// @retval Unsupported request.flags has an unknown bit, or this D2RLoader build cannot deal a plugin hit.
	/// @retval InvalidArgument A pointer is null, a size is too small, an amount is negative, or a unit is not a player
	/// or a monster.
	/// @retval Busy The call came from a combat listener of a hit on the same target. Nothing changed. Call it again
	/// after the listener returned, for example from a game loop callback.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @retval StaleHandle A handle belongs to a game that ended.
	/// @retval NotFound A unit is not in the game.
	/// @retval CallbackFault D2RLoader caught a fault while it read request or wrote result.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::ApplyDamageFn applyDamage;

	/// Registers a listener that can change or skip a regeneration tick that removes life of a monster or a player.
	///
	/// This covers poison, burn, open wounds, and drains. The commit point is the life write of the tick.
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to LifeTickListenerSize and set flags and reserved to zero.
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
	Combat::RegisterLifeTickListenerFn registerLifeTickListener;

	/// Registers a listener that can spare a monster, a player, or a pet that the host is about to kill.
	///
	/// The commit point is the start of the death: the life is zero, and the death effects and the drop did not run.
	/// With Spare, the unit lives with event.life (at least one hit point). The remaining listeners do not run.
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

	/// Registers a listener for each kill that is certain, before the death effects and the drop.
	///
	/// The monster death notice of LifecycleService still comes after the drop.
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
	/// @param context The plugin context.
	/// @param listener The listener to copy. Set structSize to TimedStateEndListenerSize, flags and both reserved fields
	/// to zero, and stateId to one state or AnyState.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or a reserved field is not zero.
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
	/// @param context The plugin context.
	/// @param request The state. Set structSize to TimedStateRequestSize. It cannot be null.
	/// @param result Receives the action and the listId. Set structSize to TimedStateResultSize. It cannot be null.
	/// @retval Success The listeners ran. result.action is Reject when the unit got no list.
	/// @retval Unsupported request.flags or a reserved field is not zero.
	/// @retval InvalidArgument A pointer is null, a size is too small, stateId is not a States.txt row, the duration is
	/// negative, statCount is above MaxTimedStateStats, a statId is above 32,767, or unit is not a player or a monster.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is not active.
	/// @retval WrongThread The call did not come from the host game thread.
	/// @retval NotAuthoritative The call came from the UI thread, which has only the client copy of the game.
	/// @retval Unavailable The host game thread has no active game.
	/// @retval StaleHandle A handle belongs to a game that ended.
	/// @retval NotFound A unit is not in the game.
	/// @retval CallbackFault D2RLoader caught a fault while it read request or wrote result.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Combat::ApplyTimedStateFn applyTimedState;

	/// Ends one timed state list of a unit with the normal removal of the game. The end notice has the reason
	/// RemovedByPlugin.
	/// @param context The plugin context.
	/// @param unit The unit that has the list.
	/// @param listId The listId from StatListInfo, a timed state event, or applyTimedState.
	/// @retval Success The list ended.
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
};

inline constexpr uint32_t CombatServiceRequiredSize                          = static_cast<uint32_t>(offsetof(CombatService, registerDamageListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterHitRollListenerFieldEnd       = static_cast<uint32_t>(offsetof(CombatService, registerHitRollListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterDamageBuildListenerFieldEnd   = static_cast<uint32_t>(offsetof(CombatService, registerDamageBuildListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterMitigationListenerFieldEnd    = static_cast<uint32_t>(offsetof(CombatService, registerMitigationListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterHitListenerFieldEnd           = static_cast<uint32_t>(offsetof(CombatService, registerHitListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterHitResultListenerFieldEnd     = static_cast<uint32_t>(offsetof(CombatService, registerHitResultListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceGetEffectiveResistanceFieldEnd        = static_cast<uint32_t>(offsetof(CombatService, getEffectiveResistance) + sizeof(void*));
inline constexpr uint32_t CombatServiceApplyDamageFieldEnd                   = static_cast<uint32_t>(offsetof(CombatService, applyDamage) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterLifeTickListenerFieldEnd      = static_cast<uint32_t>(offsetof(CombatService, registerLifeTickListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterUnitDeathListenerFieldEnd     = static_cast<uint32_t>(offsetof(CombatService, registerUnitDeathListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterUnitKilledListenerFieldEnd    = static_cast<uint32_t>(offsetof(CombatService, registerUnitKilledListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceRegisterTimedStateEndListenerFieldEnd = static_cast<uint32_t>(offsetof(CombatService, registerTimedStateEndListener) + sizeof(void*));
inline constexpr uint32_t CombatServiceApplyTimedStateFieldEnd               = static_cast<uint32_t>(offsetof(CombatService, applyTimedState) + sizeof(void*));
inline constexpr uint32_t CombatServiceEndTimedStateFieldEnd                 = static_cast<uint32_t>(offsetof(CombatService, endTimedState) + sizeof(void*));
inline constexpr uint32_t CombatServiceSetTimedStateExpiryFieldEnd           = static_cast<uint32_t>(offsetof(CombatService, setTimedStateExpiry) + sizeof(void*));
inline constexpr uint32_t CombatServiceSetTimedStateStatFieldEnd             = static_cast<uint32_t>(offsetof(CombatService, setTimedStateStat) + sizeof(void*));
inline constexpr uint32_t CombatServiceSize                                  = static_cast<uint32_t>(sizeof(CombatService));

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
static_assert(sizeof(CombatService) == 192);

}
