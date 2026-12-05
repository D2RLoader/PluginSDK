#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace CustomTables {

using TableHandle = uint64_t;

inline constexpr TableHandle InvalidHandle = 0;

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unsupported     = 2,
	Unavailable     = 3,
	Conflict        = 4,
	NotFound        = 5,
	Busy            = 6,
	OwnerInactive   = 7,
	OwnerMismatch   = 8,
	StaleHandle     = 9,
	CallbackFault   = 10,
	TooLarge        = 11,
	StaleRevision   = 12,
	BufferTooSmall  = 13,
};

// Use All only as a registration mask. getTableInfo and copyRows need one exact
// bank: Base or Rotw.
enum class TableBank : uint32_t {
	None = 0,
	Base = 1,
	Rotw = 2,
	All  = 3,
};

enum class ColumnType : uint32_t {
	Ascii = 1,
	Byte  = 2,
	Word  = 3,
	Dword = 4,
};

enum class TableState : uint32_t {
	Unknown = 0,
	Staged  = 1,
	Active  = 2,
	Loading = 3,
	Ready   = 4,
	Failed  = 5,
	Closing = 6,
};

// Set structSize to ColumnDefinitionSize. D2RLoader copies the column and its
// name before registerTable returns. For Ascii, length is the full destination
// capacity, including the trailing NUL. Leave it zero for Byte, Word, and
// Dword. flags and reserved are also zero in v1. Names use 1-64 printable ASCII
// characters and are matched without case; changing capitalization does not
// make a duplicate name unique.
struct ColumnDefinition {
	uint32_t    structSize;
	uint32_t    flags;
	const char* name;
	ColumnType  type;
	uint32_t    offset;
	uint32_t    length;
	uint32_t    reserved;
};

// Set structSize to TableRegistrationSize and columnStride to
// ColumnDefinitionSize for a v1 array. name is one file-name segment such as
// "charminv", not a path or extension. It uses 1-64 lowercase ASCII characters,
// starts with a letter or digit, and may also contain '.', '_', or '-'. D2RCore
// expands it to "d2rloader/<plugin-id>/<name>". Put Rotw resources below
// data/global/excel/ and Base resources below data/global/excel/base/.
//
// TXT input is strict tab-separated text. The printable-ASCII header must be
// unique and contain every registered column once. Every nonblank data row
// needs the same cell count, printable-ASCII values, and a final line feed.
// Numeric cells are empty (zero) or unsigned decimal values that fit the field.
// A header by itself is a valid empty table.
//
// D2RCore copies the name, columns, and every column name. columnStride lets a
// later SDK append fields without changing how a v1 array is read. flags is zero
// in v1. The v1 limits are 349 non-overlapping columns, a 1 MiB row, and a
// 4096-byte column stride.
struct TableRegistration {
	uint32_t                structSize;
	uint32_t                flags;
	const char*             name;
	TableBank               banks;
	uint32_t                rowSize;
	const ColumnDefinition* columns;
	uint32_t                columnCount;
	uint32_t                columnStride;
};

// Set structSize to TableInfoSize before calling getTableInfo. It reports one
// exact bank. revision changes when that bank publishes a new snapshot or a
// load fails. D2RCore owns the rows; copyRows is the only way to receive them.
struct TableInfo {
	uint32_t    structSize;
	uint32_t    flags;
	TableHandle handle;
	uint64_t    ownerGeneration;
	uint64_t    revision;
	TableBank   bank;
	TableState  state;
	uint32_t    rowSize;
	uint32_t    rowCount;
	uint64_t    byteCount;
	uint64_t    reserved;
};

inline constexpr uint32_t ColumnDefinitionSize          = static_cast<uint32_t>(sizeof(ColumnDefinition));
inline constexpr uint32_t ColumnDefinitionRequiredSize  = static_cast<uint32_t>(offsetof(ColumnDefinition, reserved) + sizeof(uint32_t));
inline constexpr uint32_t TableRegistrationSize         = static_cast<uint32_t>(sizeof(TableRegistration));
inline constexpr uint32_t TableRegistrationRequiredSize = static_cast<uint32_t>(offsetof(TableRegistration, columnStride) + sizeof(uint32_t));
inline constexpr uint32_t TableInfoSize                 = static_cast<uint32_t>(sizeof(TableInfo));
inline constexpr uint32_t TableInfoRequiredSize         = static_cast<uint32_t>(offsetof(TableInfo, reserved));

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
static_assert(sizeof(TableRegistration) == 40);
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

	uint32_t                        serviceSize;
	uint32_t                        serviceVersion;

	/// Registers a custom table for one or both data banks. This call stages the table and does not load any rows.
	///
	/// D2RLoader copies the registration, the column definitions, and all their names before the call returns.
	/// The table becomes active after the plugin load succeeds. D2RLoader loads it when it rebuilds the data tables.
	///
	/// Put Rotw resources under data/global/excel/ and Base resources under data/global/excel/base/.
	/// Within that directory, put the table file in the d2rloader directory under a subdirectory named for the plugin ID.
	/// The table name uses 1 to 64 lowercase ASCII characters. It starts with a letter or digit and may also
	/// contain a hyphen, underscore, or period. Column names use 1 to 64 printable ASCII characters.
	/// For Ascii columns, length is the full capacity in bytes, including the terminating zero byte.
	///
	/// Separate TXT cells with tabs. The header must list each registered column exactly once. Each nonblank data row
	/// must have the same number of cells and end with a line feed. Use printable ASCII in the header and cells.
	/// Numeric cells are empty for zero or contain unsigned decimal values that fit the field. A header alone is valid.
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
	/// fields, an unknown column type, an Ascii length less than 2 bytes, or a nonzero length for Byte, Word, or Dword.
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
	CustomTables::RegisterTableFn   registerTable;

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
	CustomTables::GetTableInfoFn    getTableInfo;

	/// Copies all compiled rows of one Ready bank into a buffer owned by the calling plugin.
	///
	/// D2RLoader owns the original rows. Use getTableInfo to read the revision and byte count before copying.
	/// If a reload publishes a different Ready revision before this call selects the rows, the call returns
	/// StaleRevision without writing to the buffer.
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
	CustomTables::CopyRowsFn        copyRows;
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
