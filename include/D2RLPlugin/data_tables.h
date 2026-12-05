#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace DataTables {

/// Reports the outcome of a DataTableService query. D2RLoader returns this value.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader wrote the requested view.
	Success         = 0,
	/// An argument is missing or fails validation.
	InvalidArgument = 1,
	/// D2RLoader cannot provide the requested table or lookup.
	Unsupported     = 2,
	/// The tables are not ready, the bank is unavailable, or D2RLoader caught a C++ exception.
	Unavailable     = 3,
	/// DataTableService does not report conflicts.
	Conflict        = 4,
	/// The lookup did not find a readable row.
	NotFound        = 5,
	/// D2RLoader could not confirm that the query came from the thread that finished loading the tables.
	Busy            = 6,
	/// The context is unknown or the plugin is neither loading nor active.
	OwnerInactive   = 7,
	/// DataTableService does not report ownership mismatches.
	OwnerMismatch   = 8,
	/// DataTableService does not use row or table handles.
	StaleHandle     = 9,
	/// D2RLoader caught a structured exception during the query.
	CallbackFault   = 10,
};

/// Selects the game version's data table bank. The plugin supplies one bank for each query.
/// @origin d2rloader
/// @since 0.2.0
enum class Bank : uint32_t {
	/// Selects the Classic data bank.
	Classic = 1,
	/// Selects the Lord of Destruction data bank.
	Lod     = 2,
	/// Selects the Reign of the Warlock data bank.
	Rotw    = 3,
};

/// Identifies a compiled table in the DataTableService catalog. The plugin supplies the ID for each query.
///
/// These SDK IDs keep the same values across releases. New releases can add IDs.
/// @origin d2rloader
/// @since 0.2.0
enum class TableId : uint32_t {
	/// Does not identify a table. DataTableService rejects this value.
	Unknown              = 0,
	/// Player class names and codes from PlayerClass.
	PlayerClass          = 1,
	/// Equipment slot codes from BodyLocs.
	BodyLocs             = 2,
	/// Vendor page codes from StorePage.
	StorePage            = 3,
	/// Element codes from ElemTypes.
	ElemTypes            = 4,
	/// Hit class codes from HitClass.
	HitClass             = 5,
	/// Full compiled monster mode rows, including the mode names.
	MonMode              = 6,
	/// Player animation modes from PlrMode.
	PlrMode              = 7,
	/// Act codes from ActCode.
	ActCode              = 8,
	/// Act settings such as town and starting level from ActInfo.
	ActInfo              = 9,
	/// Codes for skill calculations from SkillCalc.
	SkillCalc            = 10,
	/// Codes for missile calculations from MissCalc.
	MissCalc             = 11,
	/// Full compiled skill rows. findRowById uses the skill ID stored in each row.
	Skills               = 12,
	/// Event identifiers from Events.
	Events               = 13,
	/// Component codes from CompCode.
	CompCode             = 14,
	/// Monster AI identifiers from MonAi.
	MonAi                = 15,
	/// Property definitions from Properties.
	Properties           = 16,
	/// Groups of property descriptors from PropertyGroups.
	PropertyGroups       = 17,
	/// Unit state definitions from States.
	States               = 18,
	/// Hireling definitions, including base stats and growth per level.
	Hireling             = 19,
	/// NPC trade settings, including price multipliers.
	Npc                  = 20,
	/// Color codes from Colors.
	Colors               = 21,
	/// Main monster definitions from MonStats.
	MonStats             = 22,
	/// Monster sound assignments from MonSounds.
	MonSounds            = 23,
	/// Secondary monster definitions from MonStats2.
	MonStats2            = 24,
	/// Monster placement codes from MonPlace.
	MonPlace             = 25,
	/// Preset monster entries from MonPreset.
	MonPreset            = 26,
	/// Monster class entries from WanderingMon.
	WanderingMon         = 27,
	/// Named super unique monster definitions from SuperUniques.
	SuperUniques         = 28,
	/// Projectile definitions from Missiles.
	Missiles             = 29,
	/// Monster stat scaling by level from MonLvl.
	MonLvl               = 30,
	/// Monster animation sequence entries from MonSeq.
	MonSeq               = 31,
	/// Skill display settings such as tooltip strings and skill tree positions.
	SkillDesc            = 32,
	/// Visual effect overlay definitions from Overlay.
	Overlay              = 33,
	/// Character class stats such as starting attributes and gains per level.
	CharStats            = 34,
	/// Stat definitions from ItemStatCost, including save and display settings.
	ItemStatCost         = 35,
	/// Monster equipment entries from MonEquip.
	MonEquip             = 36,
	/// Compiled monster pet settings from MonPet.
	MonPet               = 37,
	/// Pet type definitions, including limits and icon settings.
	PetType              = 38,
	/// Item categories for the game interface.
	ItemUiCategories     = 39,
	/// Runeword categories for the game interface.
	RunewordUiCategories = 40,
	/// Item type definitions. findRowById uses the row index. findRowByCode uses the item type code.
	ItemTypes            = 41,
	/// Definitions of item sets and their group bonuses.
	Sets                 = 42,
	/// Definitions of the individual items that belong to sets.
	SetItems             = 43,
	/// Unique item definitions. This is separate from the base item table.
	UniqueItems          = 44,
	/// Property assignments for monsters from MonProp.
	MonProp              = 45,
	/// Monster type definitions and their type equivalences.
	MonType              = 46,
	/// Unique monster modifier definitions from MonUMod.
	MonUMod              = 47,
	/// Compiled level records from Levels. findRowById compares only the low byte of each row's level ID.
	Levels               = 48,
	/// Level group definitions, including parent groups.
	LevelGroups          = 49,
	/// Level generation settings from Levels, compiled separately from the Levels rows.
	LevelDefs            = 50,
	/// Preset map definitions from LvlPrest, including their source files.
	LvlPrest             = 51,
	/// Character experience values by level and class.
	Experience           = 52,
	/// Rules for each difficulty from DifficultyLevels.
	DifficultyLevels     = 53,
	/// Map object definitions from Objects.
	Objects              = 54,
	/// Map object groups with density and probability entries.
	ObjGroup             = 55,
	/// Belt slot layouts from Belts.
	Belts                = 56,
	/// Horadric Cube recipe definitions from the compiled CubeMain table.
	CubeMain             = 57,
	/// Inventory layouts, including grid dimensions.
	Inventory            = 58,
	/// Combined base item rows from Weapons, Armor, and Misc, in that order.
	/// findRowById uses the row index. findRowByCode uses the base item code.
	Items                = 59,
	/// Combined affix rows from MagicSuffix, MagicPrefix, and AutoMagic.
	MagicAffixes         = 60,
	/// Modifiers for superior items and the kinds of items that can receive them.
	QualityItems         = 61,
	/// Socket effects from Gems, including properties for different kinds of equipment.
	Gems                 = 62,
	/// Book and scroll settings, including their skill IDs.
	Books                = 63,
	/// Names of low-quality item variants from LowQualityItems.
	LowQualityItems      = 64,
	/// Parameters for rolling item quality, such as the chance to roll a unique item.
	ItemRatio            = 65,
	/// Runeword recipes from the active Runes table.
	Runes                = 66,
	/// Level type records with tile file names and an act number.
	LvlTypes             = 67,
	/// Level transition definitions, including entry and exit positions.
	LvlWarp              = 68,
	/// Maze generation settings, including room counts and dimensions.
	LvlMaze              = 69,
	/// Name entries from the UniquePrefix table.
	UniquePrefix         = 70,
	/// Name entries from the UniqueSuffix table.
	UniqueSuffix         = 71,
	/// Name entries from the separate UniqueAppellation table.
	UniqueAppellation    = 72,
	/// Shrine definitions from Shrines.
	Shrines              = 73,
	/// Names of animation components from Composit.
	Composit             = 74,
	/// Names of arm types from ArmType.
	ArmType              = 75,
	/// Compiled runtime treasure classes from TreasureClassEx, with dynamic item lists.
	/// findRowById uses the row index.
	/// @since 0.3.0
	TreasureClasses      = 76,
};

/// Describes an active compiled table. D2RLoader fills this structure when getTable succeeds.
///
/// Use rows only on the thread that finished loading the tables. Do not change or free the data.
/// Stop using rows when the tables unload or the next table load starts.
/// @origin d2rloader
/// @since 0.2.0
struct TableView {
	/// The size in bytes. Set it to TableViewSize before calling getTable.
	/// D2RLoader requires at least TableViewRequiredSize and returns the number of bytes it wrote.
	uint32_t    structSize;
	/// View flags. D2RLoader sets them to zero.
	uint32_t    flags;
	/// The SDK table ID supplied to getTable.
	TableId     tableId;
	/// The game version's data bank selected by getTable's bank argument.
	Bank        bank;
	/// The load revision. This value matches the revision in DataTablesLoadedEvent for this load.
	uint64_t    revision;
	/// Borrowed pointer to the contiguous array of compiled rows. An empty table can have a null pointer.
	const void* rows;
	/// The number of compiled rows in the array. Zero means the table is empty.
	uint32_t    rowCount;
	/// The size of each row in bytes. Check it against the expected layout before casting rows.
	uint32_t    rowSize;
	/// Reserved. D2RLoader writes zero to the bytes of this field that fit in the supplied size.
	uint64_t    reserved;
};

/// Describes one compiled table row. D2RLoader fills this structure on a successful row query.
///
/// The row pointer follows the same ownership, lifetime, and thread rules as TableView::rows.
/// @origin d2rloader
/// @since 0.2.0
struct RowView {
	/// The size in bytes. Set it to RowViewSize before the lookup.
	/// D2RLoader requires at least RowViewRequiredSize and returns the number of bytes it wrote.
	uint32_t    structSize;
	/// Row view flags. D2RLoader sets them to zero.
	uint32_t    flags;
	/// The SDK ID of the table in which the lookup found the row.
	TableId     tableId;
	/// The game version's data bank in which the lookup found the row.
	Bank        bank;
	/// The load revision of the row's table. It matches the revision in DataTablesLoadedEvent for this load.
	uint64_t    revision;
	/// Borrowed, read-only pointer to the compiled row.
	const void* row;
	/// The zero-based position of the row in its compiled table, even when the lookup used an ID or code.
	uint32_t    rowIndex;
	/// The size of the selected row in bytes. Check it against the expected layout before casting row.
	uint32_t    rowSize;
	/// Reserved. D2RLoader writes zero to the bytes of this field that fit in the supplied size.
	uint64_t    reserved;
};

inline constexpr uint32_t TableViewSize         = static_cast<uint32_t>(sizeof(TableView));
inline constexpr uint32_t TableViewRequiredSize = static_cast<uint32_t>(offsetof(TableView, reserved));
inline constexpr uint32_t RowViewSize           = static_cast<uint32_t>(sizeof(RowView));
inline constexpr uint32_t RowViewRequiredSize   = static_cast<uint32_t>(offsetof(RowView, reserved));

inline auto HasTableViewField(const TableView* view, uint32_t fieldEndOffset) noexcept -> bool {
	return view != nullptr && view->structSize >= fieldEndOffset;
}

inline auto HasRowViewField(const RowView* view, uint32_t fieldEndOffset) noexcept -> bool {
	return view != nullptr && view->structSize >= fieldEndOffset;
}

template <typename Row>
inline auto Rows(const TableView* view) noexcept -> std::span<const Row> {
	if (!HasTableViewField(view, TableViewRequiredSize)) {
		return {};
	}

	if (view->rowSize != sizeof(Row)) {
		return {};
	}

	if (view->rowCount != 0 && view->rows == nullptr) {
		return {};
	}

	const auto* rows = static_cast<const Row*>(view->rows);
	return { rows, view->rowCount };
}

template <typename Row>
inline auto AsRow(const RowView* view) noexcept -> const Row* {
	return HasRowViewField(view, RowViewRequiredSize) && view->rowSize == sizeof(Row) ? static_cast<const Row*>(view->row) : nullptr;
}

constexpr auto MakeFourCC(char a, char b = '\0', char c = '\0', char d = '\0') noexcept -> uint32_t {
	return static_cast<uint32_t>(static_cast<uint8_t>(a)) | (static_cast<uint32_t>(static_cast<uint8_t>(b)) << 8U) | (static_cast<uint32_t>(static_cast<uint8_t>(c)) << 16U)
	     | (static_cast<uint32_t>(static_cast<uint8_t>(d)) << 24U);
}

using GetTableFn      = Result(__cdecl*)(const PluginContext* context, Bank bank, TableId tableId, TableView* view) noexcept;
using GetRowFn        = Result(__cdecl*)(const PluginContext* context, Bank bank, TableId tableId, uint32_t rowIndex, RowView* view) noexcept;
using FindRowByIdFn   = Result(__cdecl*)(const PluginContext* context, Bank bank, TableId tableId, uint32_t id, RowView* view) noexcept;
using FindRowByCodeFn = Result(__cdecl*)(const PluginContext* context, Bank bank, TableId tableId, uint32_t code, RowView* view) noexcept;

// getTable and getRow support every listed table. findRowById supports Items,
// ItemTypes, TreasureClasses, Skills, and Levels. Items, ItemTypes, and
// TreasureClasses use their row indexes. findRowByCode supports Items and
// ItemTypes.
// Calls made off the captured game thread return Busy.

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Bank) == sizeof(uint32_t));
static_assert(sizeof(TableId) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<TableView>);
static_assert(std::is_trivially_copyable_v<TableView>);
static_assert(std::is_standard_layout_v<RowView>);
static_assert(std::is_trivially_copyable_v<RowView>);
static_assert(offsetof(TableView, structSize) == 0);
static_assert(offsetof(TableView, flags) == 4);
static_assert(offsetof(TableView, tableId) == 8);
static_assert(offsetof(TableView, bank) == 12);
static_assert(offsetof(TableView, revision) == 16);
static_assert(offsetof(TableView, rows) == 24);
static_assert(offsetof(TableView, rowCount) == 32);
static_assert(offsetof(TableView, rowSize) == 36);
static_assert(offsetof(TableView, reserved) == 40);
static_assert(TableViewRequiredSize == 40);
static_assert(sizeof(TableView) == 48);
static_assert(offsetof(RowView, structSize) == 0);
static_assert(offsetof(RowView, flags) == 4);
static_assert(offsetof(RowView, tableId) == 8);
static_assert(offsetof(RowView, bank) == 12);
static_assert(offsetof(RowView, revision) == 16);
static_assert(offsetof(RowView, row) == 24);
static_assert(offsetof(RowView, rowIndex) == 32);
static_assert(offsetof(RowView, rowSize) == 36);
static_assert(offsetof(RowView, reserved) == 40);
static_assert(RowViewRequiredSize == 40);
static_assert(sizeof(RowView) == 48);

}

struct DataTableService {
	static constexpr ServiceId Id         = ServiceId::DataTable;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                    serviceSize;
	uint32_t                    serviceVersion;
	/// Gets a read-only view of an active compiled Excel table.
	///
	/// The view reports the row pointer, count, size in bytes, bank, and load revision. The revision matches
	/// DataTablesLoadedEvent. Check rowSize against the layout of the running game before you cast rows.
	/// TreasureClasses uses the compiled runtime form of TreasureClassEx, which has a dynamic item list.
	///
	/// Call on the thread that loaded the tables, for example in a DataTablesLoadedEvent callback.
	/// Do not save, change, or free the row pointer. It expires when the next table load starts.
	/// @param context The plugin context.
	/// @param bank The table bank: Classic, Lod, or Rotw.
	/// @param tableId The stable ID of the table.
	/// @param view Receives the table view. Set structSize to TableViewSize in bytes before the call.
	/// @retval Success view contains the table view.
	/// @retval Unsupported The table ID is not supported, or the table has more than 4,294,967,295 rows.
	/// @retval InvalidArgument context or view is null, bank is invalid, tableId is Unknown, or structSize is too small.
	/// @retval Unavailable The tables are not ready, the bank is unavailable, or D2RLoader caught a C++ exception.
	/// @retval Busy D2RLoader could not confirm that the call came from the thread that loaded the tables.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::GetTableFn      getTable;
	/// Gets a read-only view of one compiled row by its position in the table.
	///
	/// Call on the thread that loaded the tables, for example in a DataTablesLoadedEvent callback.
	/// Check rowSize against the layout of the running game before you cast row. Do not save, change, or free
	/// the row pointer. It expires when the next table load starts.
	/// @param context The plugin context.
	/// @param bank The table bank: Classic, Lod, or Rotw.
	/// @param tableId The stable ID of the table.
	/// @param rowIndex The zero-based position in the compiled table, less than its row count.
	/// @param view Receives the row view. Set structSize to RowViewSize in bytes before the call.
	/// @retval Success view contains the row view.
	/// @retval NotFound The index is outside the table, or the table has no row storage.
	/// @retval Unsupported The table ID is not supported, or the table has more than 4,294,967,295 rows.
	/// @retval InvalidArgument context or view is null, bank is invalid, tableId is Unknown, or structSize is too small.
	/// @retval Unavailable The tables are not ready, the bank is unavailable, or D2RLoader caught a C++ exception.
	/// @retval Busy D2RLoader could not confirm that the call came from the thread that loaded the tables.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::GetRowFn        getRow;
	/// Finds a compiled row by its ID and gives a read-only view of the row.
	///
	/// Skills and Levels use logical IDs. The lookup uses the first matching row in table order.
	/// Items, ItemTypes, and TreasureClasses use zero-based row indexes as IDs.
	///
	/// Call on the thread that loaded the tables, for example in a DataTablesLoadedEvent callback.
	/// Check rowSize against the layout of the running game before you cast row. Do not save, change, or free
	/// the row pointer. It expires when the next table load starts.
	/// @param context The plugin context.
	/// @param bank The table bank: Classic, Lod, or Rotw.
	/// @param tableId The stable ID of the table.
	/// @param id A 16-bit skill ID, an 8-bit level ID, or a zero-based row index for the other supported tables.
	/// @param view Receives the row view. Set structSize to RowViewSize in bytes before the call.
	/// @retval Success view contains the row view, including the physical row index.
	/// @retval NotFound The table has no row with this ID.
	/// @retval Unsupported The table does not support ID lookup, or it has more than 4,294,967,295 rows.
	/// @retval InvalidArgument context or view is null, bank is invalid, tableId is Unknown, or structSize is too small.
	/// @retval Unavailable The tables are not ready, the bank is unavailable, or D2RLoader caught a C++ exception.
	/// @retval Busy D2RLoader could not confirm that the call came from the thread that loaded the tables.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::FindRowByIdFn   findRowById;
	/// Finds a compiled row by its four-byte code and gives a read-only view of the row.
	///
	/// Only Items and ItemTypes support this lookup. The lookup uses the first matching row in table order.
	///
	/// Call on the thread that loaded the tables, for example in a DataTablesLoadedEvent callback.
	/// Check rowSize against the layout of the running game before you cast row. Do not save, change, or free
	/// the row pointer. It expires when the next table load starts.
	/// @param context The plugin context.
	/// @param bank The table bank: Classic, Lod, or Rotw.
	/// @param tableId The stable ID of the table.
	/// @param code The four bytes of the table code. Use MakeFourCC and match all four bytes, including any padding.
	/// @param view Receives the row view. Set structSize to RowViewSize in bytes before the call.
	/// @retval Success view contains the row view, including the physical row index.
	/// @retval NotFound The table has no row with this code.
	/// @retval Unsupported The table does not support code lookup, or it has more than 4,294,967,295 rows.
	/// @retval InvalidArgument context or view is null, bank is invalid, tableId is Unknown, or structSize is too small.
	/// @retval Unavailable The tables are not ready, the bank is unavailable, or D2RLoader caught a C++ exception.
	/// @retval Busy D2RLoader could not confirm that the call came from the thread that loaded the tables.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::FindRowByCodeFn findRowByCode;
};

inline constexpr uint32_t DataTableServiceSize         = static_cast<uint32_t>(sizeof(DataTableService));
inline constexpr uint32_t DataTableServiceRequiredSize = static_cast<uint32_t>(offsetof(DataTableService, findRowByCode) + sizeof(DataTables::FindRowByCodeFn));

inline auto HasDataTableServiceField(const DataTableService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == DataTableService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<DataTableService>);
static_assert(std::is_trivially_copyable_v<DataTableService>);
static_assert(offsetof(DataTableService, serviceSize) == 0);
static_assert(offsetof(DataTableService, serviceVersion) == 4);
static_assert(offsetof(DataTableService, getTable) == 8);
static_assert(offsetof(DataTableService, getRow) == 16);
static_assert(offsetof(DataTableService, findRowById) == 24);
static_assert(offsetof(DataTableService, findRowByCode) == 32);
static_assert(DataTableServiceRequiredSize == 40);
static_assert(sizeof(DataTableService) == 40);

}
