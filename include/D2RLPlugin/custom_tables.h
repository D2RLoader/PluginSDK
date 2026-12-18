#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace CustomTables {

/// Identifies a table that D2RLoader registered for a plugin. InvalidHandle identifies no table.
/// @origin d2rloader
/// @since 0.2.0
using TableHandle = uint64_t;

inline constexpr TableHandle InvalidHandle = 0;

/// Reports the outcome of a CustomTableService call.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader completed the requested operation.
	Success         = 0,
	/// An argument is missing or fails validation.
	InvalidArgument = 1,
	/// The registration requests a bank mask, flags, or a column format that D2RLoader does not support.
	Unsupported     = 2,
	/// The bank failed to load, or D2RLoader encountered an internal error.
	Unavailable     = 3,
	/// A table or column name is already in use, or column fields overlap in a row.
	Conflict        = 4,
	/// No registration matches the handle, or the registration does not include the requested bank.
	NotFound        = 5,
	/// The plugin is no longer in its load phase, or the bank is not ready to copy.
	Busy            = 6,
	/// D2RLoader could not obtain access for the plugin.
	OwnerInactive   = 7,
	/// The table belongs to a different plugin context or load generation.
	OwnerMismatch   = 8,
	/// Represents an expired table handle. Current service calls return NotFound for a removed registration.
	StaleHandle     = 9,
	/// D2RLoader caught a fault during the call, for example while accessing plugin memory.
	CallbackFault   = 10,
	/// The registration exceeds a table, row, column, or stride limit, or the row size is zero.
	TooLarge        = 11,
	/// The ready bank has a different revision from the requested one. D2RLoader did not write any rows.
	StaleRevision   = 12,
	/// The output buffer cannot hold all the rows in the requested snapshot.
	BufferTooSmall  = 13,
};

/// Selects the data banks of a custom table. getTableInfo and copyRows take exactly one bank: Base or Rotw.
/// @origin d2rloader
/// @since 0.2.0
enum class TableBank : uint32_t {
	/// Selects no bank. Do not use this value to register or query a table.
	None = 0,
	/// Selects the bank used by Classic and Lord of Destruction.
	Base = 1,
	/// Selects the bank used by Reign of the Warlock.
	Rotw = 2,
	/// Selects both banks. Use this value only as a registration mask.
	All  = 3,
};

/// Selects the data type that D2RLoader stores for a column in each compiled row.
/// @origin d2rloader
/// @since 0.2.0
enum class ColumnType : uint32_t {
	/// A null-terminated ASCII string in a field of fixed byte capacity.
	Ascii = 1,
	/// An unsigned 8-bit integer.
	Byte  = 2,
	/// An unsigned 16-bit integer.
	Word  = 3,
	/// An unsigned 32-bit integer.
	Dword = 4,
	/// A signed 8-bit integer from -128 to 127.
	/// @since 0.6.0
	Int8  = 5,
	/// A signed 16-bit integer from -32768 to 32767.
	/// @since 0.6.0
	Int16 = 6,
	/// A signed 32-bit integer from -2147483648 to 2147483647.
	/// @since 0.6.0
	Int32 = 7,
};

/// Reports the registration or load state of one bank in TableInfo.
/// @origin d2rloader
/// @since 0.2.0
enum class TableState : uint32_t {
	/// The initial state of a bank that the registration did not select.
	Unknown = 0,
	/// The plugin registered the bank, but D2RLoader has not committed the registration.
	Staged  = 1,
	/// D2RLoader committed the registration, but has not started loading the bank.
	Active  = 2,
	/// A load or reload is in progress. The rows are not available to copy.
	Loading = 3,
	/// D2RLoader published a snapshot. Its rows can be copied with the matching revision.
	Ready   = 4,
	/// The latest load failed. D2RLoader discarded any previous rows in this bank.
	Failed  = 5,
	/// The owning plugin is closing. The rows are no longer available to copy.
	Closing = 6,
};

/// Describes one column in the table layout that the plugin supplies to registerTable.
///
/// D2RLoader copies the definition and its name before registerTable returns.
/// @origin d2rloader
/// @since 0.2.0
struct ColumnDefinition {
	/// The size of this structure in bytes. Set it to ColumnDefinitionSize. It must not exceed columnStride.
	uint32_t    structSize;
	/// Column flags. Set this field to zero in version 1.
	uint32_t    flags;
	/// The null-terminated column name, with 1 to 64 printable ASCII characters before the terminator.
	/// D2RLoader matches names without regard to case. Capitalization alone cannot make a name unique.
	const char* name;
	/// The format and storage width of the field. For Ascii, length gives the width.
	ColumnType  type;
	/// The byte offset from the start of each row. The field must fit in the row and not overlap another field.
	uint32_t    offset;
	/// For Ascii, the full destination capacity in bytes, including the null terminator. Use at least 2 bytes.
	/// Set this field to zero for all integer columns.
	uint32_t    length;
	/// Reserved. Set this field to zero in version 1.
	uint32_t    reserved;
};

/// Describes a custom table and its row layout. The plugin fills this structure before calling registerTable.
///
/// D2RLoader copies the name, columns, and each column name before registerTable returns.
/// Put Rotw resources under data/global/excel/ and Base resources under data/global/excel/base/.
///
/// TXT input uses tabs to separate cells and a line feed to end each line. The first line contains column names.
/// Use printable ASCII names, list each registered column once, and do not repeat a name, even in a different case.
/// Each data row must have the same number of cells as the header, with only printable ASCII in each cell.
/// Do not include blank rows or rows with all cells empty. A header by itself is a valid empty table.
/// For an integer column, use an empty cell for zero or decimal digits within the column's range.
/// Only Int8, Int16 and Int32 accept a leading minus sign. Do not include spaces, a plus sign or a decimal point.
/// An invalid integer prevents the affected bank from loading. The error gives the table, row, column, value and range.
/// Row numbers count the header as row 1. For values longer than 96 bytes, the error shows the first 96 bytes.
/// @origin d2rloader
/// @since 0.2.0
struct TableRegistration {
	/// The size of this structure in bytes. Set it to TableRegistrationSize.
	uint32_t                structSize;
	/// Registration flags. Set this field to zero in version 1.
	uint32_t                flags;
	/// The null-terminated file name stem, such as charminv, without a path or extension.
	/// Use 1 to 64 ASCII characters. Start with a lowercase letter or digit. The rest can also contain '.', '_', or '-'.
	/// D2RLoader builds the resource name as d2rloader/<plugin-id>/<name> before adding the extension.
	const char*             name;
	/// The banks to register. Set this to Base, Rotw, or All.
	TableBank               banks;
	/// The size in bytes of each compiled row. Use 1 byte to 1 MiB.
	uint32_t                rowSize;
	/// The array of non-overlapping column definitions. This pointer cannot be null.
	const ColumnDefinition* columns;
	/// The number of definitions in columns. Use 1 to 349 columns.
	uint32_t                columnCount;
	/// The distance in bytes between consecutive definitions. Set this to ColumnDefinitionSize for a version 1 array.
	/// The limit is 4,096 bytes. With this stride, a later SDK version can add fields and still read version 1 arrays.
	uint32_t                columnStride;
	/// The stock table file name without a folder or extension, or null for an independent table.
	/// D2RLoader treats this field as null if structSize is below TableRegistrationExtendsTableFieldEnd.
	/// The extension follows the stock row order. Use copyRows and the stock row index to read its columns.
	/// A column absent from the decoded BIN link text reads as zero.
	/// @since 0.6.0
	const char*             extendsTable;
};

/// Describes one exact table bank. D2RLoader fills this structure when getTableInfo succeeds.
///
/// D2RLoader owns the rows. Use copyRows to receive a copy when the bank is Ready.
/// @origin d2rloader
/// @since 0.2.0
struct TableInfo {
	/// Set this to TableInfoSize in bytes before getTableInfo. D2RLoader replaces it with the number of bytes written.
	uint32_t    structSize;
	/// The flags from the registration. D2RLoader reports zero in version 1.
	uint32_t    flags;
	/// The handle that D2RLoader assigned to the registered table.
	TableHandle handle;
	/// The load generation of the plugin that registered the table.
	uint64_t    ownerGeneration;
	/// The bank revision. Zero means no load result yet. It changes when D2RLoader publishes a snapshot or a load fails.
	uint64_t    revision;
	/// The bank that D2RLoader queried. It is Base or Rotw, not All.
	TableBank   bank;
	/// The registration or load state of the bank. Only Ready permits a row copy.
	TableState  state;
	/// The number of bytes in one compiled row, as specified at registration.
	uint32_t    rowSize;
	/// The number of rows in the published snapshot. A failed load resets this count to zero.
	uint32_t    rowCount;
	/// The total size of the published rows in bytes. It is zero with no snapshot or with an empty snapshot.
	uint64_t    byteCount;
	/// Reserved. D2RLoader writes zero if the supplied size includes this field.
	uint64_t    reserved;
};

inline constexpr uint32_t ColumnDefinitionSize                  = static_cast<uint32_t>(sizeof(ColumnDefinition));
inline constexpr uint32_t ColumnDefinitionRequiredSize          = static_cast<uint32_t>(offsetof(ColumnDefinition, reserved) + sizeof(uint32_t));
inline constexpr uint32_t TableRegistrationSize                 = static_cast<uint32_t>(sizeof(TableRegistration));
inline constexpr uint32_t TableRegistrationRequiredSize         = static_cast<uint32_t>(offsetof(TableRegistration, columnStride) + sizeof(uint32_t));
inline constexpr uint32_t TableRegistrationExtendsTableFieldEnd = static_cast<uint32_t>(offsetof(TableRegistration, extendsTable) + sizeof(const char*));
inline constexpr uint32_t TableInfoSize                         = static_cast<uint32_t>(sizeof(TableInfo));
inline constexpr uint32_t TableInfoRequiredSize                 = static_cast<uint32_t>(offsetof(TableInfo, reserved));

inline auto HasColumnDefinitionField(const ColumnDefinition* column, uint32_t fieldEndOffset) noexcept -> bool {
	return column != nullptr && column->structSize >= fieldEndOffset;
}

inline auto HasTableRegistrationField(const TableRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

inline auto HasTableInfoField(const TableInfo* info, uint32_t fieldEndOffset) noexcept -> bool {
	return info != nullptr && info->structSize >= fieldEndOffset;
}

using RegisterTableFn   = Result(__cdecl*)(const PluginContext* context, const TableRegistration* registration, TableHandle* handle) noexcept;
using UnregisterTableFn = Result(__cdecl*)(const PluginContext* context, TableHandle handle) noexcept;
using GetTableInfoFn    = Result(__cdecl*)(const PluginContext* context, TableHandle handle, TableBank bank, TableInfo* info) noexcept;
// expectedRevision must match the Ready snapshot from getTableInfo, and
// outputByteCount must cover TableInfo::byteCount. If a reload lands between
// the calls, copyRows returns StaleRevision without writing a partial result. A
// Ready empty table accepts a null output with zero bytes.
using CopyRowsFn        = Result(__cdecl*)(const PluginContext* context, TableHandle handle, TableBank bank, uint64_t expectedRevision, void* output, uint64_t outputByteCount) noexcept;

static_assert(sizeof(TableHandle) == sizeof(uint64_t));
static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(TableBank) == sizeof(uint32_t));
static_assert(sizeof(ColumnType) == sizeof(uint32_t));
static_assert(sizeof(TableState) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ColumnDefinition>);
static_assert(std::is_trivially_copyable_v<ColumnDefinition>);
static_assert(std::is_standard_layout_v<TableRegistration>);
static_assert(std::is_trivially_copyable_v<TableRegistration>);
static_assert(std::is_standard_layout_v<TableInfo>);
static_assert(std::is_trivially_copyable_v<TableInfo>);
static_assert(offsetof(ColumnDefinition, structSize) == 0);
static_assert(offsetof(ColumnDefinition, flags) == 4);
static_assert(offsetof(ColumnDefinition, name) == 8);
static_assert(offsetof(ColumnDefinition, type) == 16);
static_assert(offsetof(ColumnDefinition, offset) == 20);
static_assert(offsetof(ColumnDefinition, length) == 24);
static_assert(offsetof(ColumnDefinition, reserved) == 28);
static_assert(ColumnDefinitionRequiredSize == 32);
static_assert(sizeof(ColumnDefinition) == 32);
static_assert(offsetof(TableRegistration, structSize) == 0);
static_assert(offsetof(TableRegistration, flags) == 4);
static_assert(offsetof(TableRegistration, name) == 8);
static_assert(offsetof(TableRegistration, banks) == 16);
static_assert(offsetof(TableRegistration, rowSize) == 20);
static_assert(offsetof(TableRegistration, columns) == 24);
static_assert(offsetof(TableRegistration, columnCount) == 32);
static_assert(offsetof(TableRegistration, columnStride) == 36);
static_assert(TableRegistrationRequiredSize == 40);
static_assert(offsetof(TableRegistration, extendsTable) == 40);
static_assert(sizeof(TableRegistration) == 48);
static_assert(offsetof(TableInfo, structSize) == 0);
static_assert(offsetof(TableInfo, flags) == 4);
static_assert(offsetof(TableInfo, handle) == 8);
static_assert(offsetof(TableInfo, ownerGeneration) == 16);
static_assert(offsetof(TableInfo, revision) == 24);
static_assert(offsetof(TableInfo, bank) == 32);
static_assert(offsetof(TableInfo, state) == 36);
static_assert(offsetof(TableInfo, rowSize) == 40);
static_assert(offsetof(TableInfo, rowCount) == 44);
static_assert(offsetof(TableInfo, byteCount) == 48);
static_assert(offsetof(TableInfo, reserved) == 56);
static_assert(TableInfoRequiredSize == 56);
static_assert(sizeof(TableInfo) == 64);

}

struct CustomTableService {
	static constexpr ServiceId Id         = ServiceId::CustomTable;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers a custom table for one or both data banks. This call stages the table and does not load any rows.
	///
	/// The table becomes active after the plugin load succeeds, and D2RLoader loads it when it rebuilds the data tables.
	/// D2RLoader copies the registration, the column definitions, and all their names before the call returns.
	///
	/// Put Rotw resources under data/global/excel/ and Base resources under data/global/excel/base/. In that folder, put
	/// the table file in d2rloader/<plugin-id>/. TableRegistration and ColumnDefinition give the name rules and the TXT
	/// format.
	/// @param context The plugin context. It must not be null.
	/// @param registration The table definition. It must not be null. Set structSize to TableRegistrationSize.
	/// For a v1 array, set columnStride to ColumnDefinitionSize and each column's structSize to ColumnDefinitionSize.
	/// @param handle Receives the table handle. It must not be null. The call sets it to InvalidHandle first.
	/// @retval Success The table is staged and handle contains its handle.
	/// @retval Busy The plugin is active. Register the table while the plugin loads.
	/// @retval Conflict The plugin ID and table name are already registered, column names match without regard to case,
	/// or column fields overlap.
	/// @retval TooLarge The row size is zero or greater than 1 MiB, there are more than 349 columns, the column stride
	/// exceeds 4,096 bytes, or the registry has 64 tables for this plugin instance or 256 tables in total.
	/// @retval Unsupported The bank mask is not Base, Rotw, or All. This also covers nonzero flags or column reserved
	/// fields, an unknown column type, an Ascii length less than 2 bytes, or a nonzero length for an integer column.
	/// @retval InvalidArgument registration, handle, the table name, the column array, or a column name is null.
	/// This also covers a name or plugin ID with an invalid format, zero columns, a registration or column structure
	/// below its required size, a stride below ColumnDefinitionRequiredSize, a column structure larger than the stride,
	/// overflow when computing a column address, or a field outside the row.
	/// @retval OwnerInactive The plugin context is unknown, the plugin is neither loading nor active,
	/// or D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader caught a C++ exception while it prepared or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault during the call, such as a read or write through an invalid pointer.
	/// @side shared
	/// @thread any
	/// @when load
	/// @since 0.2.0
	CustomTables::RegisterTableFn registerTable;

	/// Removes a custom table owned by the calling plugin. The handle no longer identifies a registered table.
	/// @param context The plugin context. It must not be null.
	/// @param handle The table handle from registerTable.
	/// @retval Success D2RLoader removed the registration.
	/// @retval NotFound The handle does not identify a registered table.
	/// @retval InvalidArgument handle is InvalidHandle.
	/// @retval OwnerMismatch The handle belongs to a different plugin instance.
	/// @retval OwnerInactive The plugin context is unknown, the plugin phase does not permit the call,
	/// or D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader caught a C++ exception while it accessed the registry.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	CustomTables::UnregisterTableFn unregisterTable;

	/// Reads the state, revision, row size, row count, and byte count of one bank owned by the calling plugin.
	///
	/// Each bank changes its revision when it publishes new rows or a load fails. A successful call can report a
	/// bank that is not Ready. Use the revision and byte count of a Ready bank to call copyRows.
	/// @param context The plugin context. It must not be null.
	/// @param handle The table handle from registerTable.
	/// @param bank The bank to read. Use Base or Rotw.
	/// @param info Receives the bank information. It must not be null. Set structSize to TableInfoSize before the call.
	/// @retval Success info contains the bank information.
	/// @retval NotFound The handle does not identify a registered table, or the table does not have this bank.
	/// @retval InvalidArgument handle is InvalidHandle, bank is not Base or Rotw, info is null,
	/// or info.structSize is less than TableInfoRequiredSize.
	/// @retval OwnerMismatch The handle belongs to a different plugin instance.
	/// @retval OwnerInactive The plugin context is unknown, the plugin phase does not permit the call,
	/// or D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader caught a C++ exception while it accessed the registry.
	/// @retval CallbackFault D2RLoader caught a fault during the call, such as when it could not read or write info.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	CustomTables::GetTableInfoFn getTableInfo;

	/// Copies all compiled rows of one Ready bank into a buffer owned by the calling plugin.
	///
	/// Before the copy, read the revision and byte count with getTableInfo. If a reload publishes a new revision between
	/// the two calls, call getTableInfo again.
	/// @param context The plugin context. It must not be null.
	/// @param handle The table handle from registerTable.
	/// @param bank The bank to copy. Use Base or Rotw.
	/// @param expectedRevision The nonzero revision of the Ready bank from getTableInfo.
	/// @param output Receives the compiled rows. It can be null if the Ready bank has no rows.
	/// @param outputByteCount The capacity of output in bytes. It must be at least the byteCount from getTableInfo.
	/// Zero bytes are enough for a Ready bank with no rows.
	/// @retval Success The buffer contains all rows. An empty bank does not write any bytes.
	/// @retval Busy The bank has no Ready snapshot to copy and is not in the Failed state.
	/// @retval StaleRevision The Ready snapshot has a different revision. The call did not write any rows.
	/// @retval BufferTooSmall outputByteCount is less than the size of the selected rows in bytes.
	/// @retval NotFound The handle does not identify a registered table, or the table does not have this bank.
	/// @retval InvalidArgument handle is InvalidHandle, bank is not Base or Rotw, expectedRevision is zero,
	/// or output is null when the call would copy nonempty rows.
	/// @retval OwnerMismatch The handle belongs to a different plugin instance.
	/// @retval OwnerInactive The plugin context is unknown, the plugin phase does not permit the call,
	/// or D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable The bank is in the Failed state, or D2RLoader caught a C++ exception.
	/// @retval CallbackFault D2RLoader caught a fault during the call, such as when it could not write the output buffer.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	CustomTables::CopyRowsFn copyRows;
};

inline constexpr uint32_t CustomTableServiceSize         = static_cast<uint32_t>(sizeof(CustomTableService));
inline constexpr uint32_t CustomTableServiceRequiredSize = static_cast<uint32_t>(offsetof(CustomTableService, copyRows) + sizeof(CustomTables::CopyRowsFn));

inline auto HasCustomTableServiceField(const CustomTableService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == CustomTableService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<CustomTableService>);
static_assert(std::is_trivially_copyable_v<CustomTableService>);
static_assert(offsetof(CustomTableService, serviceSize) == 0);
static_assert(offsetof(CustomTableService, serviceVersion) == 4);
static_assert(offsetof(CustomTableService, registerTable) == 8);
static_assert(offsetof(CustomTableService, unregisterTable) == 16);
static_assert(offsetof(CustomTableService, getTableInfo) == 24);
static_assert(offsetof(CustomTableService, copyRows) == 32);
static_assert(CustomTableServiceRequiredSize == 40);
static_assert(sizeof(CustomTableService) == 40);

}
