#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Resources {

using RegistrationHandle = uint64_t;

inline constexpr RegistrationHandle InvalidHandle = 0;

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
};

enum class RegistrationState : uint32_t {
	Unknown = 0,
	Staged  = 1,
	Active  = 2,
	Closing = 3,
};

// Set structSize to ResourceRegistrationSize. path is a full normalized virtual
// path beginning with "data/". Keep it in either the normal
// ".../d2rloader/<plugin-id>/..." namespace or the panel-layout namespace
// "data/global/ui/layouts/<plugin-id>/...". Forward slashes are separators.
// D2RLoader copies path and bytes before registerResource returns, so the plugin
// may release both input buffers after the call. In v1, paths use
// printable ASCII and are limited to 512 characters. One resource is limited
// to 64 MiB, and one plugin load may register at most 256 MiB. flags must be
// zero in v1.
struct ResourceRegistration {
	uint32_t    structSize;
	uint32_t    flags;
	const char* path;
	const void* bytes;
	uint64_t    byteCount;
};

// Set structSize to RegistrationInfoSize. This reports read-only metadata for a
// registration owned by the calling plugin. D2RLoader owns the registration.
struct RegistrationInfo {
	uint32_t           structSize;
	uint32_t           flags;
	RegistrationHandle handle;
	uint64_t           ownerGeneration;
	uint64_t           byteCount;
	RegistrationState  state;
	uint32_t           reserved;
};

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

}

struct ResourceService {
	static constexpr ServiceId Id         = ServiceId::Resource;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                         serviceSize;
	uint32_t                         serviceVersion;

	/// Registers a file from memory at a virtual path. D2RLoader copies the path and bytes before the call returns.
	///
	/// Use a null-terminated path of at most 512 printable ASCII characters. Start with data/ and use forward
	/// slashes. Include d2rloader/ followed by the plugin ID and the file path, or use the plugin's panel layout
	/// namespace under data/global/ui/layouts/. Do not use empty path segments, . or .. segments, or the
	/// characters colon, asterisk, question mark, double quote, less than, greater than, or vertical bar.
	///
	/// A resource registered during plugin load starts as Staged. It becomes Active when D2RLoader commits
	/// the plugin's resources. A new resource is immediately Active if the plugin already has an active
	/// resource record. If the plugin finishes loading without a resource record, later registrations stay Staged.
	///
	/// An active registration takes the place of the same file in the plugin's companion MPQ. The active mod
	/// can still override the file. D2RLoader removes remaining registrations when the plugin unloads.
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
	Resources::RegisterResourceFn    registerResource;

	/// Removes a resource that the calling plugin registered. The handle is no longer valid after removal.
	///
	/// The call also accepts a plugin in the Faulted or Closing phase. Removing an active string file attempts
	/// to refresh the string tables. Success confirms removal even if that refresh fails.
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
	Resources::UnregisterResourceFn  unregisterResource;

	/// Reads the state and metadata of a registration owned by the calling plugin.
	///
	/// The call also accepts a plugin in the Faulted or Closing phase. It writes at most the input structSize
	/// bytes and sets the output structSize to RegistrationInfoSize on success.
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
};

inline constexpr uint32_t ResourceServiceSize         = static_cast<uint32_t>(sizeof(ResourceService));
inline constexpr uint32_t ResourceServiceRequiredSize = static_cast<uint32_t>(offsetof(ResourceService, getRegistrationInfo) + sizeof(Resources::GetRegistrationInfoFn));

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
static_assert(ResourceServiceRequiredSize == 32);
static_assert(sizeof(ResourceService) == 32);

}
