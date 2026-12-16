#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Resources {

/// Identifies a resource registration. D2RLoader assigns it when registration succeeds.
///
/// InvalidHandle does not identify a registration. Only the plugin instance that registered the resource can use
/// its handle to inspect or remove the registration. D2RLoader removes the registration when that instance unloads.
/// @origin d2rloader
/// @since 0.2.0
using RegistrationHandle = uint64_t;

inline constexpr RegistrationHandle InvalidHandle = 0;

/// Identifies a read-only game file opened by this plugin load. Zero is invalid.
/// @origin d2rloader
/// @since 0.6.0
using GameFileHandle = uint64_t;

inline constexpr GameFileHandle InvalidGameFileHandle = 0;

/// Reports the outcome of a ResourceService call. D2RLoader returns one of these values.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader completed the requested registration, removal, or metadata query.
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// The registration requests nonzero flags, which this version does not support.
	Unsupported     = 2,
	/// An internal error prevented D2RLoader from completing the operation.
	Unavailable     = 3,
	/// A conflicting owner or path, or a failed localization refresh, prevented registration.
	Conflict        = 4,
	/// No current registration has the specified handle.
	NotFound        = 5,
	/// A busy operation result. ResourceService does not currently return it.
	Busy            = 6,
	/// D2RLoader could not obtain access for the calling plugin.
	OwnerInactive   = 7,
	/// The registration belongs to a different plugin instance.
	OwnerMismatch   = 8,
	/// A stale handle result. ResourceService currently returns NotFound when a registration no longer exists.
	StaleHandle     = 9,
	/// D2RLoader could not access supplied memory or caught a structured exception during the call.
	CallbackFault   = 10,
	/// The resource would exceed the limit for one file or the total registered bytes for this plugin instance.
	TooLarge        = 11,
	/// The function cannot run on the calling thread.
	/// @since 0.6.0
	WrongThread     = 12,
	/// The plugin has reached the limit for the requested resource.
	/// @since 0.6.0
	LimitReached    = 13,
};

/// Describes the lifetime of a resource registration. D2RLoader reports the state in RegistrationInfo.
/// @origin d2rloader
/// @since 0.2.0
enum class RegistrationState : uint32_t {
	/// No registration state is specified. A successful getRegistrationInfo does not report this value.
	Unknown = 0,
	/// The resource is registered but is not available for file lookup until D2RLoader activates its owner's resources.
	/// A registration during the plugin load is staged until the load succeeds. A later registration is active at once.
	Staged  = 1,
	/// D2RLoader activated the registration. File lookups can now use it.
	Active  = 2,
	/// D2RLoader is closing the owner. File lookups cannot select this registration.
	Closing = 3,
};

/// Describes a file to register from memory. The plugin fills this structure before calling registerResource.
///
/// D2RLoader copies the path and file contents before registerResource returns. The plugin can then release both buffers.
/// @origin d2rloader
/// @since 0.2.0
struct ResourceRegistration {
	/// The size of this structure in bytes. Set it to ResourceRegistrationSize.
	uint32_t    structSize;
	/// Registration flags. Set this field to zero in version 1.
	uint32_t    flags;
	/// The full virtual path as a null-terminated string of at most 512 printable ASCII characters.
	/// Start with data/. Use the plugin's d2rloader/<plugin-id>/ namespace or its layout namespace under
	/// data/global/ui/layouts/, including controller variants. Use forward slashes as separators.
	/// D2RLoader also converts backslashes to forward slashes and converts ASCII letters to lowercase.
	/// Do not use empty, dot, or dot-dot segments, or colon, asterisk, question mark, double quote, less than,
	/// greater than, or vertical bar characters.
	const char* path;
	/// The file contents. This pointer may be null only if byteCount is zero.
	const void* bytes;
	/// The number of bytes to copy. One resource can use at most 64 MiB. The current registrations of one plugin
	/// instance can use at most 256 MiB in total.
	uint64_t    byteCount;
};

/// Holds read-only metadata for one resource registration. D2RLoader fills it for the plugin that owns the handle.
///
/// D2RLoader owns the registration. Changing this copy does not change the registration.
/// @origin d2rloader
/// @since 0.2.0
struct RegistrationInfo {
	/// The size of this structure in bytes. Set it to RegistrationInfoSize before calling getRegistrationInfo.
	/// D2RLoader replaces it with the size it supports. It writes no more than the input size.
	uint32_t           structSize;
	/// The reported registration flags. D2RLoader writes zero in version 1.
	uint32_t           flags;
	/// The handle that D2RLoader assigned when the plugin registered the resource.
	RegistrationHandle handle;
	/// The generation number that D2RLoader assigned to this load of the plugin.
	uint64_t           ownerGeneration;
	/// The number of stored bytes in the registered file.
	uint64_t           byteCount;
	/// The registration state when D2RLoader read the metadata.
	RegistrationState  state;
	uint32_t           reserved;
};

/// Describes rows that the plugin adds to a stock table. D2RLoader copies the name and text.
/// @origin d2rloader
/// @since 0.6.0
struct TableRowsRegistration {
	/// Set to TableRowsRegistrationSize, in bytes.
	uint32_t structSize;
	/// Set to zero.
	uint32_t flags;
	uint32_t reserved;
	/// The null-terminated stock file name without a folder or extension, such as skills.
	const char* tableName;
	/// UTF-8 tab-separated text. The first line names the columns.
	const char* text;
	/// Number of bytes in text, excluding any terminating null.
	uint32_t textSize;
	/// Bit 0 selects LoD and bit 1 selects RotW. Zero selects both banks.
	uint32_t banks;
};

/// Describes entries that the plugin adds to a game JSON file. D2RLoader copies the path and text.
/// @origin d2rloader
/// @since 0.6.0
struct JsonEntriesRegistration {
	/// Set to JsonEntriesRegistrationSize, in bytes.
	uint32_t structSize;
	/// Set to zero.
	uint32_t flags;
	uint32_t reserved;
	/// The null-terminated game path of a JSON file under data/.
	const char* path;
	/// UTF-8 text with one JSON object or array.
	const char* json;
	/// Number of bytes in json, excluding any terminating null.
	uint32_t jsonSize;
};

inline constexpr uint32_t TableRowsRegistrationSize = static_cast<uint32_t>(sizeof(TableRowsRegistration));
inline constexpr uint32_t TableRowsRegistrationRequiredSize = static_cast<uint32_t>(offsetof(TableRowsRegistration, banks) + sizeof(uint32_t));
inline constexpr uint32_t JsonEntriesRegistrationSize = static_cast<uint32_t>(sizeof(JsonEntriesRegistration));
inline constexpr uint32_t JsonEntriesRegistrationRequiredSize = static_cast<uint32_t>(offsetof(JsonEntriesRegistration, jsonSize) + sizeof(uint32_t));
inline constexpr uint32_t ResourceRegistrationSize         = static_cast<uint32_t>(sizeof(ResourceRegistration));
inline constexpr uint32_t ResourceRegistrationRequiredSize = static_cast<uint32_t>(offsetof(ResourceRegistration, byteCount) + sizeof(uint64_t));
inline constexpr uint32_t RegistrationInfoSize             = static_cast<uint32_t>(sizeof(RegistrationInfo));
inline constexpr uint32_t RegistrationInfoRequiredSize     = static_cast<uint32_t>(offsetof(RegistrationInfo, reserved));

inline auto HasResourceRegistrationField(const ResourceRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

inline auto HasRegistrationInfoField(const RegistrationInfo* info, uint32_t fieldEndOffset) noexcept -> bool {
	return info != nullptr && info->structSize >= fieldEndOffset;
}

using RegisterResourceFn    = Result(__cdecl*)(const PluginContext* context, const ResourceRegistration* registration, RegistrationHandle* handle) noexcept;
// Handles belong to one plugin load. Only that owner may inspect or unregister
// them. D2RCore also removes them automatically when the owner unloads.
using UnregisterResourceFn  = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle) noexcept;
using GetRegistrationInfoFn = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle, RegistrationInfo* info) noexcept;
using RegisterTableRowsFn = Result(__cdecl*)(const PluginContext* context, const TableRowsRegistration* registration, RegistrationHandle* handle) noexcept;
using UnregisterTableRowsFn = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle) noexcept;
using RegisterJsonEntriesFn = Result(__cdecl*)(const PluginContext* context, const JsonEntriesRegistration* registration, RegistrationHandle* handle) noexcept;
using UnregisterJsonEntriesFn = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle) noexcept;
using OpenGameFileFn = Result(__cdecl*)(const PluginContext* context, const char* path, GameFileHandle* file) noexcept;
using GetGameFileSizeFn = Result(__cdecl*)(const PluginContext* context, GameFileHandle file, uint64_t* size) noexcept;
using ReadGameFileFn = Result(__cdecl*)(const PluginContext* context, GameFileHandle file, uint64_t offset, void* buffer, uint32_t size, uint32_t* bytesRead) noexcept;
using CloseGameFileFn = Result(__cdecl*)(const PluginContext* context, GameFileHandle file) noexcept;
using GameFileExistsFn = Result(__cdecl*)(const PluginContext* context, const char* path, bool* result) noexcept;

static_assert(sizeof(RegistrationHandle) == sizeof(uint64_t));
static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(RegistrationState) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ResourceRegistration>);
static_assert(std::is_trivially_copyable_v<ResourceRegistration>);
static_assert(std::is_standard_layout_v<RegistrationInfo>);
static_assert(std::is_trivially_copyable_v<RegistrationInfo>);
static_assert(offsetof(ResourceRegistration, structSize) == 0);
static_assert(offsetof(ResourceRegistration, flags) == 4);
static_assert(offsetof(ResourceRegistration, path) == 8);
static_assert(offsetof(ResourceRegistration, bytes) == 16);
static_assert(offsetof(ResourceRegistration, byteCount) == 24);
static_assert(ResourceRegistrationRequiredSize == 32);
static_assert(sizeof(ResourceRegistration) == 32);
static_assert(offsetof(RegistrationInfo, structSize) == 0);
static_assert(offsetof(RegistrationInfo, flags) == 4);
static_assert(offsetof(RegistrationInfo, handle) == 8);
static_assert(offsetof(RegistrationInfo, ownerGeneration) == 16);
static_assert(offsetof(RegistrationInfo, byteCount) == 24);
static_assert(offsetof(RegistrationInfo, state) == 32);
static_assert(offsetof(RegistrationInfo, reserved) == 36);
static_assert(RegistrationInfoRequiredSize == 36);
static_assert(sizeof(RegistrationInfo) == 40);
static_assert(sizeof(GameFileHandle) == 8);
static_assert(sizeof(TableRowsRegistration) == 40);
static_assert(offsetof(TableRowsRegistration, structSize) == 0);
static_assert(offsetof(TableRowsRegistration, flags) == 4);
static_assert(offsetof(TableRowsRegistration, reserved) == 8);
static_assert(offsetof(TableRowsRegistration, tableName) == 16);
static_assert(offsetof(TableRowsRegistration, text) == 24);
static_assert(offsetof(TableRowsRegistration, textSize) == 32);
static_assert(offsetof(TableRowsRegistration, banks) == 36);
static_assert(TableRowsRegistrationRequiredSize == 40);
static_assert(sizeof(JsonEntriesRegistration) == 40);
static_assert(offsetof(JsonEntriesRegistration, structSize) == 0);
static_assert(offsetof(JsonEntriesRegistration, flags) == 4);
static_assert(offsetof(JsonEntriesRegistration, reserved) == 8);
static_assert(offsetof(JsonEntriesRegistration, path) == 16);
static_assert(offsetof(JsonEntriesRegistration, json) == 24);
static_assert(offsetof(JsonEntriesRegistration, jsonSize) == 32);
static_assert(JsonEntriesRegistrationRequiredSize == 36);

}

struct ResourceService {
	static constexpr ServiceId Id         = ServiceId::Resource;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers a file from memory at a virtual path. D2RLoader copies the path and bytes before the call returns.
	///
	/// The path is null-terminated, has at most 512 printable ASCII characters, starts with data/, and uses forward
	/// slashes. Put it under d2rloader/ followed by the plugin ID, or under the plugin's panel layout namespace in
	/// data/global/ui/layouts/. Do not use empty, . or .. segments, or the characters colon, asterisk, question
	/// mark, double quote, less than, greater than, or vertical bar.
	///
	/// A resource registered during plugin load starts as Staged. It becomes Active when D2RLoader commits
	/// the plugin's resources after a successful load. A resource registered after the load is Active at once.
	///
	/// An active registration takes the place of the same file in the plugin's companion MPQ, and the active mod
	/// can still override it. D2RLoader removes the remaining registrations when the plugin unloads.
	/// @param context The plugin context. It cannot be null.
	/// @param registration The file description. It cannot be null. Set structSize to ResourceRegistrationSize
	/// and flags to zero. byteCount is in bytes. bytes can be null only if byteCount is zero.
	/// @param handle Receives the registration handle. It cannot be null.
	/// @retval Success handle has the new registration handle.
	/// @retval TooLarge The file exceeds 64 MiB, or the plugin would have more than 256 MiB registered at once.
	/// @retval Conflict The path is already registered in the same load scope, the owner's resource record is closing
	/// or conflicts with another record, or D2RLoader could not refresh the strings for an active registration.
	/// @retval Unsupported registration.flags is not zero.
	/// @retval InvalidArgument context, registration, handle, or registration.path is null, structSize is smaller
	/// than ResourceRegistrationRequiredSize, or the path is invalid or outside the plugin's namespace.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin in its Loading or Active phase.
	/// @retval Unavailable A C++ exception prevented the registration.
	/// @retval CallbackFault bytes is null for a nonempty file, or D2RLoader caught a fault during the call,
	/// for example while reading the input or writing the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Resources::RegisterResourceFn registerResource;

	/// Removes a resource that the calling plugin registered. The handle is no longer valid after removal.
	///
	/// A plugin in the Faulted or Closing phase can also call it. The removal of an active string file also
	/// refreshes the string tables. Success confirms the removal even if that refresh fails.
	/// @param context The plugin context. It cannot be null.
	/// @param handle The handle of the registration to remove. It must belong to this plugin load.
	/// @retval Success D2RLoader removed the registration.
	/// @retval NotFound No registration has this handle. This includes handles that D2RLoader already removed.
	/// @retval OwnerMismatch The handle belongs to a different plugin load.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin for cleanup.
	/// @retval Unavailable A C++ exception prevented the operation.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Resources::UnregisterResourceFn unregisterResource;

	/// Reads the state and metadata of a registration owned by the calling plugin.
	///
	/// A plugin in the Faulted or Closing phase can also call it. The call writes at most the input structSize
	/// bytes. On success, it sets structSize to RegistrationInfoSize.
	/// @param context The plugin context. It cannot be null.
	/// @param handle The handle of the registration to inspect. It must belong to this plugin load.
	/// @param info Receives the metadata, including the size of the resource in bytes. It cannot be null.
	/// Set structSize to RegistrationInfoSize before the call.
	/// @retval Success info contains the registration metadata that fits in the specified size.
	/// @retval NotFound No registration has this handle. This includes handles that D2RLoader already removed.
	/// @retval OwnerMismatch The handle belongs to a different plugin load.
	/// @retval InvalidArgument context or info is null, handle is InvalidHandle, or structSize is smaller
	/// than RegistrationInfoRequiredSize.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin for cleanup.
	/// @retval Unavailable A C++ exception prevented the operation.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example while reading structSize or writing info.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Resources::GetRegistrationInfoFn getRegistrationInfo;

	/// Adds rows to a stock table each time it loads. The rows follow the mod rows in plugin load and registration order.
	///
	/// Columns match by name without regard to ASCII case. D2RLoader ignores unknown or unnamed columns and cells
	/// beyond the header. Missing columns stay empty. Name the first column of the stock table in the header to supply
	/// the key. D2RLoader skips a row if that key is missing, empty or already in the table.
	///
	/// D2RLoader refuses the whole registration if the active mod ships the table as a .bin file without its .txt file
	/// in any selected bank.
	/// If D2RLoader can only identify this case when the table loads, it skips the rows for that load.
	/// @param context The plugin context. It cannot be null.
	/// @param registration The table name, selected banks, and text. It cannot be null.
	/// @param handle Receives the registration handle. It cannot be null.
	/// @retval Success D2RLoader copied the input for the next table load.
	/// @retval InvalidArgument A required argument is missing or the name or text is invalid.
	/// @retval Unsupported A flag, reserved field or bank bit is not supported, or the active mod ships the table as a
	/// .bin file without its .txt file in a selected bank.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault D2RLoader could not read the input or write the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::RegisterTableRowsFn registerTableRows;

	/// Removes a stock table row registration. Loaded rows stay in place until the next table load.
	/// @param context The plugin context. It cannot be null.
	/// @param handle The handle from registerTableRows.
	/// @retval Success D2RLoader removed the registration.
	/// @retval InvalidArgument context is null or handle is zero.
	/// @retval NotFound No row registration has this handle.
	/// @retval OwnerMismatch This registration belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::UnregisterTableRowsFn unregisterTableRows;

	/// Adds entries to a game JSON file in memory. Arrays gain elements and objects gain missing keys.
	///
	/// D2RLoader can add missing keys inside a nested object. Existing values stay in place.
	/// @param context The plugin context. It cannot be null.
	/// @param registration The game path and JSON text. It cannot be null.
	/// @param handle Receives the registration handle. It cannot be null.
	/// @retval Success D2RLoader copied the input for later reads.
	/// @retval InvalidArgument A required argument is missing, the path is invalid, or the input is not an object or array.
	/// @retval Unsupported A flag or reserved field is not supported.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable D2RLoader could not complete the registration.
	/// @retval CallbackFault D2RLoader could not read the input or write the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::RegisterJsonEntriesFn registerJsonEntries;

	/// Removes a JSON entry registration from future file reads.
	/// @param context The plugin context. It cannot be null.
	/// @param handle The handle from registerJsonEntries.
	/// @retval Success D2RLoader removed the registration.
	/// @retval InvalidArgument context is null or handle is zero.
	/// @retval NotFound No JSON entry registration has this handle.
	/// @retval OwnerMismatch This registration belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin for cleanup.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::UnregisterJsonEntriesFn unregisterJsonEntries;

	/// Opens a game file for reading. Each plugin can open up to 16 files at a time.
	/// @param context The plugin context. It cannot be null.
	/// @param path The null-terminated game path under data/.
	/// @param file Receives the file handle. It cannot be null.
	/// @retval Success file has the new handle. D2RLoader also closes it when the plugin unloads.
	/// @retval InvalidArgument A required argument is missing or the path is invalid.
	/// @retval NotFound The game could not open this path.
	/// @retval LimitReached The plugin already has 16 open files.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable The archives are not available or the open could not complete.
	/// @retval CallbackFault D2RLoader could not read the path or write the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::OpenGameFileFn openGameFile;

	/// Reads the size of an open game file.
	/// @param context The plugin context. It cannot be null.
	/// @param file A handle from openGameFile.
	/// @param size Receives the size in bytes. It cannot be null.
	/// @retval Success size has the file size.
	/// @retval InvalidArgument A required argument is missing or file is zero.
	/// @retval NotFound No open game file has this handle.
	/// @retval OwnerMismatch The file belongs to another plugin load.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable The archives are not available or the query could not complete.
	/// @retval CallbackFault D2RLoader could not write the size.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::GetGameFileSizeFn getGameFileSize;

	/// Reads bytes at a specified offset in an open game file.
	/// @param context The plugin context. It cannot be null.
	/// @param file A handle from openGameFile.
	/// @param offset The offset in bytes from the start of the file.
	/// @param buffer Receives the bytes. It must have space for size bytes and can be null if size is zero.
	/// @param size The maximum number of bytes to read.
	/// @param bytesRead Receives the number of bytes read. It cannot be null.
	/// @retval Success bytesRead contains the number of bytes read, which can be smaller than size at the end of the file.
	/// @retval InvalidArgument A required argument is missing or file is zero.
	/// @retval NotFound No open game file has this handle.
	/// @retval OwnerMismatch The file belongs to another plugin load.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable The archives are not available or the read could not complete.
	/// @retval CallbackFault D2RLoader could not write the bytes or their count.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::ReadGameFileFn readGameFile;

	/// Closes a game file that this plugin opened.
	/// @param context The plugin context. It cannot be null.
	/// @param file A handle from openGameFile.
	/// @retval Success D2RLoader closed the file and invalidated the handle.
	/// @retval InvalidArgument context is null or file is zero.
	/// @retval NotFound No open game file has this handle.
	/// @retval OwnerMismatch The file belongs to another plugin load.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin for cleanup.
	/// @retval Unavailable The archives are not available or the close could not complete.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::CloseGameFileFn closeGameFile;

	/// Checks whether a game path resolves to a file.
	/// @param context The plugin context. It cannot be null.
	/// @param path The null-terminated game path under data/.
	/// @param result Receives true if the file exists and false if it does not. It cannot be null.
	/// @retval Success result contains the answer.
	/// @retval InvalidArgument A required argument is missing or the path is invalid.
	/// @retval OwnerInactive The plugin is not loading or active.
	/// @retval Unavailable The archives are not available or the lookup could not complete.
	/// @retval CallbackFault D2RLoader could not read the path or write the result.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Resources::GameFileExistsFn gameFileExists;
};

inline constexpr uint32_t ResourceServiceSize         = static_cast<uint32_t>(sizeof(ResourceService));
inline constexpr uint32_t ResourceServiceRequiredSize = static_cast<uint32_t>(offsetof(ResourceService, getRegistrationInfo) + sizeof(Resources::GetRegistrationInfoFn));
inline constexpr uint32_t ResourceServiceRegisterTableRowsFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, registerTableRows) + sizeof(Resources::RegisterTableRowsFn));
inline constexpr uint32_t ResourceServiceUnregisterTableRowsFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, unregisterTableRows) + sizeof(Resources::UnregisterTableRowsFn));
inline constexpr uint32_t ResourceServiceRegisterJsonEntriesFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, registerJsonEntries) + sizeof(Resources::RegisterJsonEntriesFn));
inline constexpr uint32_t ResourceServiceUnregisterJsonEntriesFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, unregisterJsonEntries) + sizeof(Resources::UnregisterJsonEntriesFn));
inline constexpr uint32_t ResourceServiceOpenGameFileFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, openGameFile) + sizeof(Resources::OpenGameFileFn));
inline constexpr uint32_t ResourceServiceGetGameFileSizeFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, getGameFileSize) + sizeof(Resources::GetGameFileSizeFn));
inline constexpr uint32_t ResourceServiceReadGameFileFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, readGameFile) + sizeof(Resources::ReadGameFileFn));
inline constexpr uint32_t ResourceServiceCloseGameFileFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, closeGameFile) + sizeof(Resources::CloseGameFileFn));
inline constexpr uint32_t ResourceServiceGameFileExistsFieldEnd = static_cast<uint32_t>(offsetof(ResourceService, gameFileExists) + sizeof(Resources::GameFileExistsFn));

inline auto HasResourceServiceField(const ResourceService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ResourceService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<ResourceService>);
static_assert(std::is_trivially_copyable_v<ResourceService>);
static_assert(offsetof(ResourceService, serviceSize) == 0);
static_assert(offsetof(ResourceService, serviceVersion) == 4);
static_assert(offsetof(ResourceService, registerResource) == 8);
static_assert(offsetof(ResourceService, unregisterResource) == 16);
static_assert(offsetof(ResourceService, getRegistrationInfo) == 24);
static_assert(offsetof(ResourceService, registerTableRows) == 32);
static_assert(offsetof(ResourceService, unregisterTableRows) == 40);
static_assert(offsetof(ResourceService, registerJsonEntries) == 48);
static_assert(offsetof(ResourceService, unregisterJsonEntries) == 56);
static_assert(offsetof(ResourceService, openGameFile) == 64);
static_assert(offsetof(ResourceService, getGameFileSize) == 72);
static_assert(offsetof(ResourceService, readGameFile) == 80);
static_assert(offsetof(ResourceService, closeGameFile) == 88);
static_assert(offsetof(ResourceService, gameFileExists) == 96);
static_assert(ResourceServiceRequiredSize == 32);
static_assert(sizeof(ResourceService) == 104);

}
