#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

namespace D2RL {

struct PluginContext;
using UnitHandle = uint64_t;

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
	/// A table reload is pending, or an existing query ran outside the permitted threads.
	Busy            = 6,
	/// The context is unknown or the plugin is neither loading nor active.
	OwnerInactive   = 7,
	/// A table edit registration belongs to another plugin.
	OwnerMismatch   = 8,
	/// A row view or listener registration is no longer current.
	StaleHandle     = 9,
	/// D2RLoader caught a structured exception during the query.
	CallbackFault   = 10,
	/// The caller is not on a thread that can perform this operation.
	/// @since 0.6.0
	WrongThread = 11,
	/// The expected column type differs from the compiled column type.
	/// @since 0.6.0
	TypeMismatch = 12,
	/// The value does not fit the column or the output buffer.
	/// @since 0.6.0
	OutOfRange = 13,
	/// The caller is not inside its table edit callback.
	/// @since 0.6.0
	OutsideCallback = 14,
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
	/// Compiled level records from Levels. findRowById compares the level ID of each row.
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
	/// Compiled sound definitions.
	/// @since 0.6.0
	Sounds = 77,
	/// Compiled sound environment definitions.
	/// @since 0.6.0
	SoundEnviron = 78,
	/// Sorted gambling entries. Each row is a 32-bit row index in Items.
	/// @since 0.6.0
	Gamble = 79,
	/// Preset object records indexed by act. The records contain native vectors.
	/// @since 0.6.0
	ObjPreset = 80,
	/// Object animation modes.
	/// @since 0.6.0
	ObjMode = 81,
	/// Level substitution records in their native runtime layout.
	/// @since 0.6.0
	LvlSub = 82,
	/// Automap tile records in their native runtime layout. All banks use the same list.
	/// @since 0.6.0
	AutoMap = 83,
	/// Player animation types.
	/// @since 0.6.0
	PlrType = 84,
	/// Combined RareSuffix and RarePrefix rows, in that order.
	/// @since 0.6.0
	RareAffixes = 85,
	/// Custom NPC entries that select dialog tables.
	/// @since 0.6.0
	CustomNpcs = 86,
};

/// Describes an active compiled table. D2RLoader fills this structure when getTable succeeds.
///
/// Read rows on the table load thread, the client UI thread, or the host game thread.
/// Do not save, change, or free the borrowed pointer. Use it only during the callback that obtains it.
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

/// Selects the native inventory screen for a unit's layout lookup.
/// @origin d2rloader
/// @since 0.6.0
enum class InventoryPage : uint32_t {
	/// Selects the main inventory.
	Inventory = 0,
	/// Selects the equipment layout.
	Equip = 1,
	/// Selects the trade layout.
	Trade = 2,
	/// Selects the Horadric Cube layout.
	Cube = 3,
	/// Selects the Classic or expansion stash layout.
	Stash = 4,
};

/// Describes the compiled representation of a column.
/// @origin d2rloader
/// @since 0.6.0
enum class ColumnType : uint32_t {
	/// A signed 8-bit integer.
	Int8 = 1,
	/// An unsigned 8-bit integer.
	UInt8 = 2,
	/// A signed 16-bit integer.
	Int16 = 3,
	/// An unsigned 16-bit integer.
	UInt16 = 4,
	/// A signed 32-bit integer.
	Int32 = 5,
	/// An unsigned 32-bit integer.
	UInt32 = 6,
	/// Fixed-size ASCII text.
	Ascii = 7,
	/// A packed four-byte code.
	Code = 8,
	/// A single bit in a compiled word.
	Bit = 9,
	/// An 8-bit row index resolved from a name.
	Link8 = 10,
	/// A 16-bit row index resolved from a name.
	Link16 = 11,
	/// A 32-bit row index resolved from a name.
	Link32 = 12,
};

/// Describes the location and representation of a column in a compiled row. D2RLoader fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct ColumnInfo {
	/// The size in bytes. Set it to ColumnInfoSize.
	uint32_t structSize;
	/// D2RLoader sets these flags to zero.
	uint32_t flags;
	/// The ID of the table that owns this column.
	TableId tableId;
	/// The compiled representation of the column.
	ColumnType type;
	/// The byte offset from the start of the row.
	uint32_t offset;
	/// The size of the field in bytes.
	uint32_t size;
	/// The zero-based bit index within the field for a Bit column. Zero for other columns.
	uint32_t bitIndex;
	/// For a link, the table that contains its target row. Unknown if the target cannot be identified.
	TableId linkTableId;
	/// D2RLoader sets this field to zero.
	uint32_t reserved;
};

/// Carries a typed value for a compiled column. The plugin supplies the expected type, even for a read.
/// @origin d2rloader
/// @since 0.6.0
struct ColumnValue {
	/// The size in bytes. Set it to ColumnValueSize.
	uint32_t structSize;
	/// The expected column type.
	ColumnType type;
	/// The integer, link index, or bit value. A bit uses zero or one.
	int64_t integer;
	/// The packed value of a Code column.
	uint32_t code;
	/// The capacity of text for a read or its size for a write, in bytes including the trailing null.
	uint32_t textSize;
	/// A plugin buffer for the null-terminated value of an Ascii column.
	char* text;
	/// Set this field to zero.
	uint64_t reserved;
};

/// Identifies the load revision available to a table edit callback. D2RLoader fills this event.
/// @origin d2rloader
/// @since 0.6.0
struct TableEditEvent {
	/// The event size in bytes.
	uint32_t structSize;
	/// D2RLoader sets these flags to zero.
	uint32_t flags;
	/// The load revision that the callback can edit.
	uint64_t revision;
};

/// Receives a table edit notice on the thread that loads the data tables.
/// @param context The plugin context.
/// @param event The event. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using TableEditCallback = void(__cdecl*)(const PluginContext* context, const TableEditEvent* event, void* userData) noexcept;

/// Configures a callback that may edit compiled tables before D2RLoader publishes the load revision.
/// @origin d2rloader
/// @since 0.6.0
struct TableEditListener {
	/// The size in bytes. Set it to TableEditListenerSize.
	uint32_t structSize;
	/// The flags. Set them to zero.
	uint32_t flags;
	/// Within one plugin, higher priorities run first. Ties follow registration order.
	int32_t priority;
	/// Set this field to zero.
	uint32_t reserved;
	/// The function D2RLoader calls after the tables load.
	TableEditCallback callback;
	/// A pointer D2RLoader passes to the callback. It can be null.
	void* userData;
};

/// Identifies a table edit listener registration owned by one plugin.
/// @origin d2rloader
/// @since 0.6.0
using TableEditListenerHandle = uint64_t;

inline constexpr uint32_t ColumnInfoSize = sizeof(ColumnInfo);
inline constexpr uint32_t ColumnValueSize = sizeof(ColumnValue);
inline constexpr uint32_t TableEditEventSize = sizeof(TableEditEvent);
inline constexpr uint32_t TableEditListenerSize = sizeof(TableEditListener);

static_assert(sizeof(ColumnInfo) == 36);
static_assert(offsetof(ColumnInfo, linkTableId) == 28);
static_assert(offsetof(ColumnInfo, reserved) == 32);

using GetUnitBankFn = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, Bank* bank) noexcept;
using FindRowByNameFn = Result(__cdecl*)(const PluginContext* context, Bank bank, TableId tableId, const char* name, RowView* row) noexcept;
using GetColumnInfoFn = Result(__cdecl*)(const PluginContext* context, TableId tableId, const char* columnName, ColumnInfo* info) noexcept;
using ReadColumnFn = Result(__cdecl*)(const PluginContext* context, const RowView* row, const ColumnInfo* column, ColumnValue* value) noexcept;
using GetInventoryRecordIdFn = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, InventoryPage page, uint32_t* recordId) noexcept;
using RegisterTableEditListenerFn = Result(__cdecl*)(const PluginContext* context, const TableEditListener* listener, TableEditListenerHandle* handle) noexcept;
using UnregisterTableEditListenerFn = Result(__cdecl*)(const PluginContext* context, TableEditListenerHandle handle) noexcept;
using WriteColumnFn = Result(__cdecl*)(const PluginContext* context, const RowView* row, const ColumnInfo* column, const ColumnValue* value) noexcept;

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
	/// The view reports the row pointer, count, size in bytes, bank, and the load revision of DataTablesLoadedEvent.
	/// Check rowSize against the layout of the running game before you cast rows. TreasureClasses uses the compiled
	/// runtime form of TreasureClassEx, which has a dynamic item list.
	///
	/// Follow the thread and pointer lifetime rules of TableView.
	/// @param context The plugin context.
	/// @param bank The table bank: Classic, Lod, or Rotw.
	/// @param tableId The stable ID of the table.
	/// @param view Receives the table view. Set structSize to TableViewSize in bytes before the call.
	/// @retval Success view contains the table view.
	/// @retval Unsupported The table ID is not supported, or the table has more than 4,294,967,295 rows.
	/// @retval InvalidArgument context or view is null, bank is invalid, tableId is Unknown, or structSize is too small.
	/// @retval Unavailable The tables are not ready, the bank is unavailable, or D2RLoader caught a C++ exception.
	/// @retval Busy Reload is pending, or the call is outside the table load, client UI, and host game threads.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::GetTableFn      getTable;
	/// Gets a read-only view of one compiled row by its position in the table.
	///
	/// Check rowSize before casting row. Follow the thread and pointer lifetime rules of RowView.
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
	/// @retval Busy Reload is pending, or the call is outside the table load, client UI, and host game threads.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::GetRowFn        getRow;
	/// Finds a compiled row by its ID and gives a read-only view of the row.
	///
	/// Skills, Levels, MonStats, Missiles, States, and ItemStatCost use the first matching logical ID in row order.
	/// Items, ItemTypes, TreasureClasses, Objects, SuperUniques, and LvlPrest use zero-based row indexes.
	/// RareAffixes uses one-based row indexes.
	///
	/// Check rowSize before casting row. Follow the thread and pointer lifetime rules of RowView.
	/// @param context The plugin context.
	/// @param bank The table bank: Classic, Lod, or Rotw.
	/// @param tableId The stable ID of the table.
	/// @param id The 16-bit logical ID or the row index used by the table.
	/// @param view Receives the row view. Set structSize to RowViewSize in bytes before the call.
	/// @retval Success view contains the row view, including the physical row index.
	/// @retval NotFound The table has no row with this ID.
	/// @retval Unsupported The table does not support ID lookup, or it has more than 4,294,967,295 rows.
	/// @retval InvalidArgument context or view is null, bank is invalid, tableId is Unknown, or structSize is too small.
	/// @retval Unavailable The tables are not ready, the bank is unavailable, or D2RLoader caught a C++ exception.
	/// @retval Busy Reload is pending, or the call is outside the table load, client UI, and host game threads.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::FindRowByIdFn   findRowById;
	/// Finds a compiled row by its four-byte code and gives a read-only view of the row.
	///
	/// Only Items and ItemTypes support this lookup. It uses the first matching row in table order.
	///
	/// Check rowSize before casting row. Follow the thread and pointer lifetime rules of RowView.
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
	/// @retval Busy Reload is pending, or the call is outside the table load, client UI, and host game threads.
	/// @retval OwnerInactive The context is unknown, or the plugin is neither loading nor active.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example while reading or writing view.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.2.0
	DataTables::FindRowByCodeFn findRowByCode;
	/// Gets the data table bank of a unit. A Classic unit reports Classic even if the storage is shared with LoD.
	/// @param context The plugin context.
	/// @param unit A unit handle from the host game thread or client UI thread.
	/// @param bank Receives the unit's bank.
	/// @retval Success bank contains the unit's bank.
	/// @retval InvalidArgument An argument is null or the handle is malformed.
	/// @retval NotFound No unit matches the handle.
	/// @retval StaleHandle The handle is from another game session.
	/// @retval Unavailable No session is active or the unit has no supported bank.
	/// @retval WrongThread The caller is outside the host game and client UI threads.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	DataTables::GetUnitBankFn getUnitBank;
	/// Resolves a name or packed code through the native table linker.
	/// For a table indexed by row, the linked index selects that row. For a table
	/// with a stored link ID, the first row with that ID is returned.
	/// @param context The plugin context.
	/// @param bank The table bank.
	/// @param tableId The stable ID of the table.
	/// @param name A null-terminated name. Codes match all four bytes, including padding.
	/// @param row Receives the row view. Set structSize to RowViewSize.
	/// @retval Success row contains a borrowed row view. Follow the lifetime rules of RowView.
	/// @retval NotFound The lookup did not find a physical row.
	/// @retval Unsupported The table has no supported name lookup.
	/// @retval InvalidArgument An argument is missing or invalid, or structSize is too small.
	/// @retval Busy Reload is pending.
	/// @retval Unavailable The table bank is not ready, or D2RLoader caught a C++ exception.
	/// @retval WrongThread The caller is outside the threads listed in RowView.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	DataTables::FindRowByNameFn findRowByName;
	/// Gets column metadata for a compiled table.
	/// The description applies to both physical banks. A scalar reports its signed storage width unless the descriptor is unsigned.
	/// Columns that use a callback and tables with different bank layouts are unsupported.
	/// @param context The plugin context.
	/// @param tableId The stable ID of the table.
	/// @param columnName The null-terminated source column name.
	/// @param info Receives the description. Set structSize to ColumnInfoSize.
	/// @retval Success info describes the column.
	/// @retval Unsupported There is no supported descriptor for the column or table.
	/// @retval NotFound No descriptor has that name.
	/// @retval Busy Reload is pending.
	/// @retval Unavailable The tables are not ready.
	/// @retval InvalidArgument An argument is invalid.
	/// @retval WrongThread The caller is outside the threads listed in RowView.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	DataTables::GetColumnInfoFn getColumnInfo;
	/// Reads one compiled column from a row.
	/// @param context The plugin context.
	/// @param row The current row view.
	/// @param column The description from getColumnInfo.
	/// @param value Receives the value. Set structSize and the expected type before calling.
	/// @retval Success value contains the column value.
	/// @retval TypeMismatch The requested type has a different width or kind. Either signedness works for a scalar of the same width.
	/// @retval OutOfRange The output text buffer is too small.
	/// @retval StaleHandle The row belongs to another table revision.
	/// @retval Unsupported The column or table is unsupported.
	/// @retval Busy Reload is pending.
	/// @retval Unavailable The tables are not ready.
	/// @retval InvalidArgument An argument is invalid.
	/// @retval WrongThread The caller is outside the threads listed in RowView.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	DataTables::ReadColumnFn readColumn;
	/// Gets the native inventory layout record ID for a unit and screen.
	/// @param context The plugin context.
	/// @param unit A unit handle from the host game thread or client UI thread.
	/// @param page The inventory screen to look up.
	/// @param recordId Receives the record ID before any high-resolution layout offset.
	/// @retval Success recordId contains the record ID.
	/// @retval InvalidArgument An argument is invalid or the handle is malformed.
	/// @retval NotFound No unit or layout matches the arguments.
	/// @retval StaleHandle The handle is from another game session.
	/// @retval Unavailable No session is active or the unit has no supported bank.
	/// @retval WrongThread The caller is outside the host game and client UI threads.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread ui-or-game
	/// @when any
	/// @since 0.6.0
	DataTables::GetInventoryRecordIdFn getInventoryRecordId;
	/// Registers a callback that can edit the compiled data tables. D2RLoader removes it after its third fault.
	///
	/// Callbacks run in plugin load order after custom tables load and before D2RLoader publishes the new revision.
	/// Unloading the plugin stops future calls. It does not undo changes to the current revision. See writeColumn.
	/// @param context The plugin context.
	/// @param listener The callback and its options.
	/// @param handle Receives the registration handle.
	/// @retval Success The listener is registered.
	/// @retval InvalidArgument An argument is missing or invalid.
	/// @retval WrongThread The caller is outside the permitted threads.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable Registration failed.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	DataTables::RegisterTableEditListenerFn registerTableEditListener;
	/// Removes a table edit listener. Removal on another thread waits for its running callback.
	/// @param context The plugin context.
	/// @param handle The registration handle.
	/// @retval Success The listener is removed.
	/// @retval InvalidArgument An argument is missing or invalid.
	/// @retval StaleHandle There is no such registration.
	/// @retval OwnerMismatch Another plugin owns the registration.
	/// @retval WrongThread The caller is outside the permitted threads.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval Unavailable Removal failed.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread owner
	/// @when any
	/// @since 0.6.0
	DataTables::UnregisterTableEditListenerFn unregisterTableEditListener;
	/// Writes a compiled column before the load revision is published.
	///
	/// A link value must identify a row in its target table in the same bank. D2RLoader includes successful writes
	/// in multiplayer compatibility checks. Use getColumnInfo to check support. A readable table does not always
	/// have editable columns. For example, TreasureClasses has none.
	///
	/// A value stays in the current revision until another write replaces it or the tables load again. Removing the
	/// listener or unloading the plugin does not restore the previous value.
	/// @param context The plugin context.
	/// @param row The current row view from this edit callback.
	/// @param column The description from getColumnInfo.
	/// @param value The typed value to write. Set structSize and type before calling.
	/// @retval Success The column has the new value.
	/// @retval OutsideCallback The caller is outside its table edit callback.
	/// @retval TypeMismatch The supplied type has a different width or kind. Either signedness works for a scalar of the same width.
	/// @retval OutOfRange The value does not fit, or the link is outside its target table.
	/// @retval StaleHandle The row belongs to another table revision.
	/// @retval Unsupported The column or table is unsupported, or the column links to an unknown target table.
	/// @retval InvalidArgument An argument is invalid.
	/// @retval WrongThread The caller is not on the table load thread.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval Unavailable D2RLoader could not prepare the write.
	/// @retval Busy The tables are loading on another thread.
	/// @retval CallbackFault D2RLoader caught a structured exception.
	/// @side shared
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	DataTables::WriteColumnFn writeColumn;
};

inline constexpr uint32_t DataTableServiceSize         = static_cast<uint32_t>(sizeof(DataTableService));
inline constexpr uint32_t DataTableServiceRequiredSize = static_cast<uint32_t>(offsetof(DataTableService, findRowByCode) + sizeof(DataTables::FindRowByCodeFn));
inline constexpr uint32_t DataTableServiceGetUnitBankFieldEnd = offsetof(DataTableService, getUnitBank) + sizeof(DataTables::GetUnitBankFn);
inline constexpr uint32_t DataTableServiceFindRowByNameFieldEnd = offsetof(DataTableService, findRowByName) + sizeof(DataTables::FindRowByNameFn);
inline constexpr uint32_t DataTableServiceGetColumnInfoFieldEnd = offsetof(DataTableService, getColumnInfo) + sizeof(DataTables::GetColumnInfoFn);
inline constexpr uint32_t DataTableServiceReadColumnFieldEnd = offsetof(DataTableService, readColumn) + sizeof(DataTables::ReadColumnFn);
inline constexpr uint32_t DataTableServiceGetInventoryRecordIdFieldEnd = offsetof(DataTableService, getInventoryRecordId) + sizeof(DataTables::GetInventoryRecordIdFn);
inline constexpr uint32_t DataTableServiceRegisterTableEditListenerFieldEnd = offsetof(DataTableService, registerTableEditListener) + sizeof(DataTables::RegisterTableEditListenerFn);
inline constexpr uint32_t DataTableServiceUnregisterTableEditListenerFieldEnd = offsetof(DataTableService, unregisterTableEditListener) + sizeof(DataTables::UnregisterTableEditListenerFn);
inline constexpr uint32_t DataTableServiceWriteColumnFieldEnd = offsetof(DataTableService, writeColumn) + sizeof(DataTables::WriteColumnFn);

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
static_assert(offsetof(DataTableService, getUnitBank) == 40);
static_assert(offsetof(DataTableService, findRowByName) == 48);
static_assert(offsetof(DataTableService, getColumnInfo) == 56);
static_assert(offsetof(DataTableService, readColumn) == 64);
static_assert(offsetof(DataTableService, getInventoryRecordId) == 72);
static_assert(offsetof(DataTableService, registerTableEditListener) == 80);
static_assert(offsetof(DataTableService, unregisterTableEditListener) == 88);
static_assert(offsetof(DataTableService, writeColumn) == 96);
static_assert(sizeof(DataTableService) == 104);

}
