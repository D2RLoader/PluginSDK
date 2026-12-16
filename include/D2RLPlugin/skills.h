#pragma once

#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Skills {

/// Selects which level of a skill entry getSkillLevel gives.
/// @origin d2rloader
/// @since 0.6.0
enum class LevelKind : uint32_t {
	/// The stored level without bonuses, even if it exceeds the current game limit. This is the learned level or the
	/// level that the item gives.
	Base      = 0,
	/// The level with the bonuses of items, states, and the class, as the game calculates it for the unit.
	Effective = 1,
};

inline constexpr uint32_t NoSkill = 0xFFFFFFFFU; // ActiveSkill::skillId when the slot has no skill

/// One selected skill of a unit, in ActiveSkills. D2RLoader fills it.
/// @origin d2rloader
/// @since 0.6.0
struct ActiveSkill {
	/// The Skills.txt row of the skill, or NoSkill when the slot has no skill.
	uint32_t   skillId;
	/// Reserved. D2RLoader sets it to zero.
	uint32_t   reserved;
	/// The handle of the item that gives the skill, or InvalidUnitHandle for a learned skill or an empty slot.
	UnitHandle ownerItem;
};

/// The selected left skill, the selected right skill, and the skill in use of a unit. The plugin sets structSize before
/// the call.
///
/// The client copy of a unit can differ from the host copy, for example while a cast command is on its way to the host.
/// @origin d2rloader
/// @since 0.6.0
struct ActiveSkills {
	/// The size of this structure in bytes. Set it to ActiveSkillsSize. D2RLoader writes back the size that it filled.
	uint32_t    structSize;
	/// Flags. D2RLoader sets this field to zero.
	uint32_t    flags;
	/// The skill of the left mouse button.
	ActiveSkill left;
	/// The skill of the right mouse button.
	ActiveSkill right;
	/// The skill that the unit uses now, also the skill of a cast command that has no skill ID of its own.
	ActiveSkill inUse;
};

// SkillEntry::flags
inline constexpr uint32_t SkillFromItem   = 1U << 0; // an item gives the entry; ownerItem is set
inline constexpr uint32_t SkillHasCharges = 1U << 1; // charges is not zero

/// One skill entry of a unit, for forEachSkill. D2RLoader fills it.
///
/// A unit has one learned entry for each learned skill, and one entry for each item that gives a skill.
/// @origin d2rloader
/// @since 0.6.0
struct SkillEntry {
	/// The Skills.txt row of the skill.
	uint32_t   skillId;
	/// SkillFromItem and SkillHasCharges.
	uint32_t   flags;
	/// The handle of the item that gives the entry, or InvalidUnitHandle for a learned entry.
	UnitHandle ownerItem;
	/// The level that the entry stores, without bonuses or the current game limit.
	int32_t    baseLevel;
	/// The level with bonuses, as the game calculates it for the unit.
	int32_t    effectiveLevel;
	/// The current number of charges of the entry, not the maximum. Zero for an entry without charges.
	int32_t    charges;
	/// Reserved. D2RLoader sets it to zero.
	int32_t    reserved;
};

/// Selects one calculation column of a Skills.txt row, for evaluateSkillCalc.
///
/// The values follow the order of the columns in the compiled Skills row. findSkillCalcField gives the value for a
/// column name.
/// @origin d2rloader
/// @since 0.6.0
enum class SkillCalcField : uint32_t {
	/// No column. evaluateSkillCalc gives InvalidArgument.
	Invalid        = 0,
	/// The column prgcalc1.
	PrgCalc1       = 1,
	/// The column prgcalc2.
	PrgCalc2       = 2,
	/// The column prgcalc3.
	PrgCalc3       = 3,
	/// The column auralencalc.
	AuraLenCalc    = 4,
	/// The column aurarangecalc.
	AuraRangeCalc  = 5,
	/// The column aurastatcalc1.
	AuraStatCalc1  = 6,
	/// The column aurastatcalc2.
	AuraStatCalc2  = 7,
	/// The column aurastatcalc3.
	AuraStatCalc3  = 8,
	/// The column aurastatcalc4.
	AuraStatCalc4  = 9,
	/// The column aurastatcalc5.
	AuraStatCalc5  = 10,
	/// The column aurastatcalc6.
	AuraStatCalc6  = 11,
	/// The column passivecalc1.
	PassiveCalc1   = 12,
	/// The column passivecalc2.
	PassiveCalc2   = 13,
	/// The column passivecalc3.
	PassiveCalc3   = 14,
	/// The column passivecalc4.
	PassiveCalc4   = 15,
	/// The column passivecalc5.
	PassiveCalc5   = 16,
	/// The column passivecalc6.
	PassiveCalc6   = 17,
	/// The column passivecalc7.
	PassiveCalc7   = 18,
	/// The column passivecalc8.
	PassiveCalc8   = 19,
	/// The column passivecalc9.
	PassiveCalc9   = 20,
	/// The column passivecalc10.
	PassiveCalc10  = 21,
	/// The column passivecalc11.
	PassiveCalc11  = 22,
	/// The column passivecalc12.
	PassiveCalc12  = 23,
	/// The column passivecalc13.
	PassiveCalc13  = 24,
	/// The column passivecalc14.
	PassiveCalc14  = 25,
	/// The column petmax.
	PetMax         = 26,
	/// The column sumsk1calc.
	SumSk1Calc     = 27,
	/// The column sumsk2calc.
	SumSk2Calc     = 28,
	/// The column sumsk3calc.
	SumSk3Calc     = 29,
	/// The column sumsk4calc.
	SumSk4Calc     = 30,
	/// The column sumsk5calc.
	SumSk5Calc     = 31,
	/// The column sumumod.
	SumUMod        = 32,
	/// The column cltcalc1.
	CltCalc1       = 33,
	/// The column cltcalc2.
	CltCalc2       = 34,
	/// The column cltcalc3.
	CltCalc3       = 35,
	/// The column perdelay.
	PerDelay       = 36,
	/// The column calc1.
	Calc1          = 37,
	/// The column calc2.
	Calc2          = 38,
	/// The column calc3.
	Calc3          = 39,
	/// The column calc4.
	Calc4          = 40,
	/// The column calc5.
	Calc5          = 41,
	/// The column calc6.
	Calc6          = 42,
	/// The column calc7.
	Calc7          = 43,
	/// The column calc8.
	Calc8          = 44,
	/// The column calc9.
	Calc9          = 45,
	/// The column calc10.
	Calc10         = 46,
	/// The column skpoints.
	SkPoints       = 47,
	/// The column globaldelay.
	GlobalDelay    = 48,
	/// The column localdelay.
	LocalDelay     = 49,
	/// The column ToHitCalc.
	ToHitCalc      = 50,
	/// The column DmgSymPerCalc.
	DmgSymPerCalc  = 51,
	/// The column EDmgSymPerCalc.
	EDmgSymPerCalc = 52,
	/// The column ELenSymPerCalc.
	ELenSymPerCalc = 53,
};

/// Receives one skill entry of forEachSkill. Do not learn, remove, or change a skill here.
/// @param context The context of the plugin that called forEachSkill.
/// @param entry A copy of the entry. It is valid only during this call.
/// @param userData The pointer that the plugin gave to forEachSkill.
/// @retval Continue Visit the next entry, if any.
/// @retval Stop End the list. forEachSkill returns Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using SkillCallback = Units::Visit(__cdecl*)(const PluginContext* context, const SkillEntry* entry, void* userData) noexcept;

using GetSkillLevelFn      = Units::Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t skillId, UnitHandle ownerItem, LevelKind kind, int32_t* level) noexcept;
using GetActiveSkillsFn    = Units::Result(__cdecl*)(const PluginContext* context, UnitHandle unit, ActiveSkills* skills) noexcept;
using ForEachSkillFn       = Units::Result(__cdecl*)(const PluginContext* context, UnitHandle unit, SkillCallback callback, void* userData, uint32_t* count) noexcept;
using EvaluateSkillCalcFn  = Units::Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t skillId, int32_t level, SkillCalcField field, int32_t* value) noexcept;
using FindSkillCalcFieldFn = Units::Result(__cdecl*)(const PluginContext* context, const char* columnName, SkillCalcField* field) noexcept;
using EvaluateCalcFn       = Units::Result(__cdecl*)(const PluginContext* context, UnitHandle unit, uint32_t skillId, int32_t level, uint32_t calc, int32_t* value) noexcept;

inline constexpr uint32_t ActiveSkillsSize         = static_cast<uint32_t>(sizeof(ActiveSkills));
inline constexpr uint32_t ActiveSkillsRequiredSize = ActiveSkillsSize;
inline constexpr uint32_t SkillEntrySize           = static_cast<uint32_t>(sizeof(SkillEntry));
inline constexpr uint32_t SkillCalcFieldCount      = 53; // the last value of SkillCalcField

static_assert(sizeof(LevelKind) == sizeof(uint32_t));
static_assert(sizeof(SkillCalcField) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ActiveSkill> && std::is_trivially_copyable_v<ActiveSkill>);
static_assert(std::is_standard_layout_v<ActiveSkills> && std::is_trivially_copyable_v<ActiveSkills>);
static_assert(std::is_standard_layout_v<SkillEntry> && std::is_trivially_copyable_v<SkillEntry>);
static_assert(sizeof(ActiveSkill) == 16);
static_assert(offsetof(ActiveSkill, ownerItem) == 8);
static_assert(sizeof(ActiveSkills) == 56);
static_assert(offsetof(ActiveSkills, left) == 8);
static_assert(offsetof(ActiveSkills, right) == 24);
static_assert(offsetof(ActiveSkills, inUse) == 40);
static_assert(sizeof(SkillEntry) == 32);
static_assert(offsetof(SkillEntry, ownerItem) == 8);
static_assert(offsetof(SkillEntry, baseLevel) == 16);
static_assert(offsetof(SkillEntry, effectiveLevel) == 20);
static_assert(offsetof(SkillEntry, charges) == 24);
static_assert(static_cast<uint32_t>(SkillCalcField::ELenSymPerCalc) == SkillCalcFieldCount);

}

// Each function except findSkillCalcField reads the copy of the scope that calls it. On the
// host game thread it reads the host copy. On the UI thread it reads the client copy. Another
// thread gets WrongThread, and D2RLoader reads nothing. The client copy of a unit can differ
// from the host copy, for example in a bonus stat that the host does not send.
struct SkillService {
	static constexpr ServiceId Id         = ServiceId::Skill;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Gives the level of one skill entry of a unit: the learned entry, or the entry that one item gives.
	///
	/// For the level of a cast, give this level to evaluateSkillCalc.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param skillId The Skills.txt row of the skill.
	/// @param ownerItem InvalidUnitHandle selects the learned entry. The handle of an item selects the entry that this
	/// item gives.
	/// @param kind Base for the stored rank, or Effective for the level with bonuses and the current game limit.
	/// @param level Receives the level. It cannot be null.
	/// @retval Success level has the level of the entry.
	/// @retval InvalidArgument context or level is null, unit is InvalidUnitHandle, kind is not Base or Effective,
	/// or ownerItem is not the handle of an item.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle unit or ownerItem belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy, or it has no entry of this skill and owner item.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or the level, or wrote level.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Skills::GetSkillLevelFn getSkillLevel;

	/// Copies the selected left skill, the selected right skill, and the skill in use of a unit.
	///
	/// A unit without skills, for example an item, gives NoSkill in each slot.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param skills Receives the copy. Set structSize to ActiveSkillsSize. It cannot be null.
	/// @retval Success skills has the copy.
	/// @retval InvalidArgument context or skills is null, unit is InvalidUnitHandle, or structSize is less than
	/// ActiveSkillsRequiredSize.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the unit or skills, or wrote skills.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Skills::GetActiveSkillsFn getActiveSkills;

	/// Calls callback one time for each skill entry of a unit, before it returns.
	///
	/// callback must not learn, remove, or change a skill of the unit.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit.
	/// @param callback Receives each entry. It cannot be null.
	/// @param userData A value that D2RLoader passes to callback unchanged. It can be null.
	/// @param count Receives the number of visited entries. It can be null.
	/// @retval Success The list ended, also when callback returned Stop.
	/// @retval InvalidArgument context or callback is null, or unit is InvalidUnitHandle.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault callback faulted or returned an unknown value, or D2RLoader caught a fault while it read
	/// an entry or wrote count.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Skills::ForEachSkillFn forEachSkill;

	/// Evaluates one calculation column of a Skills.txt row for a unit and a skill level, with the formula evaluator of the
	/// game.
	///
	/// D2RLoader reads the row from the data bank of the read copy. A blank column gives 0, as in the game. The level
	/// does not have to be the current level of the unit. For the current level, give the result of getSkillLevel.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit for which the formula reads stats and skill levels.
	/// @param skillId The Skills.txt row.
	/// @param level The skill level for the formula.
	/// @param field The column. findSkillCalcField gives the value for a column name.
	/// @param value Receives the result. It cannot be null.
	/// @retval Success value has the result.
	/// @retval InvalidArgument context or value is null, unit is InvalidUnitHandle, field is not a column value of
	/// SkillCalcField, or the data bank has no Skills row skillId.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read the row, evaluated the formula, or wrote value.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Skills::EvaluateSkillCalcFn evaluateSkillCalc;

	/// Gives the SkillCalcField of a Skills.txt column name, for example "aurarangecalc" or "Calc1".
	///
	/// The match ignores the case of ASCII letters. Use it for a column name that the plugin reads from its settings.
	/// @param context The plugin context. It cannot be null.
	/// @param columnName The column name as in the header line of Skills.txt, a null-terminated string. It cannot be null.
	/// @param field Receives the value. It cannot be null.
	/// @retval Success field has the value of the column.
	/// @retval InvalidArgument context, columnName, or field is null.
	/// @retval NotFound No calculation column of SkillCalcField has this name.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it read columnName or wrote field.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Skills::FindSkillCalcFieldFn findSkillCalcField;

	/// Evaluates a compiled calculation value with the formula evaluator of the game, for a unit, a skill, and a level.
	///
	/// The value is an offset into the compiled Skills.txt formulas of the data bank of the read copy, for example a
	/// value that the plugin read from a Skills row with DataTableService. A value of another table, for example a
	/// Missiles.txt column, points into other formulas and gives a wrong result. A blank value (0xFFFFFFFF) or a value
	/// past the end of the formulas gives 0, as in the game.
	/// @param context The plugin context. It cannot be null.
	/// @param unit The handle of the unit for which the formula reads stats and skill levels.
	/// @param skillId The Skills.txt row for the skill terms of the formula.
	/// @param level The skill level for the formula.
	/// @param calc The compiled calculation value as the table row stores it.
	/// @param value Receives the result. It cannot be null.
	/// @retval Success value has the result.
	/// @retval InvalidArgument context or value is null, unit is InvalidUnitHandle, or the data bank has no Skills row
	/// skillId.
	/// @retval Unavailable No game session is active.
	/// @retval WrongThread The call came from neither the host game thread nor the UI thread.
	/// @retval StaleHandle The handle belongs to a game session that ended.
	/// @retval NotFound The unit is not in the read copy.
	/// @retval OwnerInactive D2RLoader does not recognize the plugin, or it is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a fault while it evaluated the formula or wrote value.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	Skills::EvaluateCalcFn evaluateCalc;
};

inline constexpr uint32_t SkillServiceSize                       = static_cast<uint32_t>(sizeof(SkillService));
inline constexpr uint32_t SkillServiceRequiredSize               = SkillServiceSize;
inline constexpr uint32_t SkillServiceGetSkillLevelFieldEnd      = static_cast<uint32_t>(offsetof(SkillService, getSkillLevel) + sizeof(Skills::GetSkillLevelFn));
inline constexpr uint32_t SkillServiceGetActiveSkillsFieldEnd    = static_cast<uint32_t>(offsetof(SkillService, getActiveSkills) + sizeof(Skills::GetActiveSkillsFn));
inline constexpr uint32_t SkillServiceForEachSkillFieldEnd       = static_cast<uint32_t>(offsetof(SkillService, forEachSkill) + sizeof(Skills::ForEachSkillFn));
inline constexpr uint32_t SkillServiceEvaluateSkillCalcFieldEnd  = static_cast<uint32_t>(offsetof(SkillService, evaluateSkillCalc) + sizeof(Skills::EvaluateSkillCalcFn));
inline constexpr uint32_t SkillServiceFindSkillCalcFieldFieldEnd = static_cast<uint32_t>(offsetof(SkillService, findSkillCalcField) + sizeof(Skills::FindSkillCalcFieldFn));
inline constexpr uint32_t SkillServiceEvaluateCalcFieldEnd       = static_cast<uint32_t>(offsetof(SkillService, evaluateCalc) + sizeof(Skills::EvaluateCalcFn));

inline auto HasSkillServiceField(const SkillService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == SkillService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<SkillService> && std::is_trivially_copyable_v<SkillService>);
static_assert(offsetof(SkillService, getSkillLevel) == 8);
static_assert(offsetof(SkillService, getActiveSkills) == 16);
static_assert(offsetof(SkillService, forEachSkill) == 24);
static_assert(offsetof(SkillService, evaluateSkillCalc) == 32);
static_assert(offsetof(SkillService, findSkillCalcField) == 40);
static_assert(offsetof(SkillService, evaluateCalc) == 48);
static_assert(SkillServiceEvaluateCalcFieldEnd == 56);
static_assert(sizeof(SkillService) == 56);

}
