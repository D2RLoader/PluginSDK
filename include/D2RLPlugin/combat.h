#pragma once

#include <D2RLPlugin/lifecycle_events.h>
#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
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
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// A registration has nonzero flags or a nonzero reserved field.
	Unsupported     = 2,
	/// D2RLoader could not complete the operation because of an internal error.
	Unavailable     = 3,
	/// The handle does not identify a registered listener.
	NotFound        = 4,
	/// D2RLoader could not obtain access for the plugin in its current phase.
	OwnerInactive   = 5,
	/// The handle belongs to a different plugin.
	OwnerMismatch   = 6,
	/// D2RLoader caught a fault during registration, for example while reading input or writing the handle.
	CallbackFault   = 7,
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
	ReplaceExisting = 3,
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

inline auto HasTimedStateEventField(const TimedStateEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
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
static_assert(sizeof(TimedStateEvent) == 144);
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
static_assert(sizeof(DamageEvent) == 80);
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
};

inline constexpr uint32_t CombatServiceSize         = static_cast<uint32_t>(sizeof(CombatService));
inline constexpr uint32_t CombatServiceRequiredSize = CombatServiceSize;

inline auto HasCombatServiceField(const CombatService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == CombatService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<CombatService> && std::is_trivially_copyable_v<CombatService>);
static_assert(sizeof(CombatService) == 72);

}
