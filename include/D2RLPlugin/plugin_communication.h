#pragma once

#include <D2RLPlugin/lifecycle.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace D2RL {

struct PluginContext;
struct PluginCommunicationService;

namespace PluginCommunication {

/// Identifies a service table acquisition that D2RLoader created for a consumer plugin.
/// Keep it until the last call through the table finishes. InvalidServiceHandle does not identify an acquisition.
/// @origin d2rloader
/// @since 0.3.0
using ServiceHandle      = uint64_t;
/// Identifies an event subscription that D2RLoader created for a subscriber plugin.
/// Pass it with that plugin's context to unsubscribeEvent. InvalidSubscriptionHandle does not identify a subscription.
/// @origin d2rloader
/// @since 0.3.0
using SubscriptionHandle = uint64_t;

inline constexpr ServiceHandle      InvalidServiceHandle      = 0;
inline constexpr SubscriptionHandle InvalidSubscriptionHandle = 0;
inline constexpr uint32_t           MaxNameBytes              = 127;
inline constexpr uint32_t           MaxEventDataBytes         = 1U * 1'024U * 1'024U;

/// Reports the result of a PluginCommunicationService operation.
/// @origin d2rloader
/// @since 0.3.0
enum class Result : uint32_t {
	/// D2RLoader completed the operation. An event publication can succeed without calling a subscriber.
	Success            = 0,
	/// An argument did not pass validation, or D2RLoader caught a fault outside a subscriber callback.
	InvalidArgument    = 1,
	/// The current service functions do not return this value.
	Unsupported        = 2,
	/// D2RLoader could not prepare or complete the operation because of an internal error.
	Unavailable        = 3,
	/// The provider already has a service with this name that is not closing.
	AlreadyPublished   = 4,
	/// No active publication matches the requested service, or no record matches the supplied handle.
	NotFound           = 5,
	/// The published service version is lower than the requested minimum.
	UnsupportedVersion = 6,
	/// The published table size in bytes is smaller than the requested minimum.
	TableTooSmall      = 7,
	/// The acquisition would make the consumer depend on itself, or D2RLoader could not complete the cycle check.
	DependencyCycle    = 8,
	/// D2RLoader could not obtain access to the plugin in a phase that the operation accepts.
	OwnerInactive      = 9,
	/// The handle belongs to a different plugin instance.
	OwnerMismatch      = 10,
	/// An event subscriber or a plugin list callback faulted.
	CallbackFault      = 11,
	/// The thread reached the nesting limit for event callbacks or plugin load result callbacks.
	LimitExceeded      = 12,
	/// D2RLoader has not finished loading plugins. No final results are available yet.
	/// @since 0.6.0
	NotReady           = 13,
};

/// Describes a service table that a plugin wants to publish. The calling plugin fills this request and owns the table.
///
/// D2RLoader uses the calling plugin as the provider. Other providers can publish their own tables with the same name.
/// If the provider publishes during loading, consumers can acquire the table only after the provider becomes active.
/// @origin d2rloader
/// @since 0.3.0
struct PublishServiceRequest {
	/// The size of this structure in bytes. Set it to PublishServiceRequestSize.
	uint32_t    structSize;
	/// Publication flags. Set this field to zero.
	uint32_t    flags;
	/// The service name within the provider plugin. Supply 1 to 127 bytes followed by a null terminator.
	/// Use lowercase ASCII letters or digits. Put periods, underscores, or hyphens only between letters or digits.
	const char* name;
	/// The version of the table that this plugin provides. Set this field to a nonzero value.
	uint32_t    serviceVersion;
	/// The size of the published table in bytes. Set this field to a nonzero value.
	uint32_t    tableSize;
	/// The function table to publish. It must not be null and must remain valid until the provider unloads.
	const void* table;
};

/// Selects a service table to acquire. The consumer plugin fills this request.
///
/// A higher version must still support older callers. Add new fields at the end of the table.
/// Use a new service name for a change that breaks compatibility.
/// @origin d2rloader
/// @since 0.3.0
struct AcquireServiceRequest {
	/// The size of this structure in bytes. Set it to AcquireServiceRequestSize.
	uint32_t    structSize;
	/// Acquisition flags. Set this field to zero.
	uint32_t    flags;
	/// The ID of the plugin that published the service. Supply 1 to 127 bytes followed by a null terminator.
	/// Use lowercase ASCII letters or digits. Put periods, underscores, or hyphens only between letters or digits.
	const char* providerPluginId;
	/// The published name of the service within that plugin. It follows the same format as providerPluginId.
	const char* name;
	/// The lowest table version the consumer accepts. Set this field to a nonzero value.
	uint32_t    minimumVersion;
	/// The smallest table size in bytes that the consumer can use. Set this field to a nonzero value.
	uint32_t    minimumTableSize;
};

/// Holds a service table acquired from another plugin. D2RLoader fills this structure after the consumer sets structSize.
///
/// Keep the handle until the last call through the table finishes. While the handle is held, the consumer unloads before
/// the provider. Releasing the handle removes that unload dependency for this acquisition.
/// @origin d2rloader
/// @since 0.3.0
struct AcquiredService {
	/// The size of this structure in bytes. Set it to AcquiredServiceSize before calling acquireService.
	uint32_t      structSize;
	/// Flags for the acquired table. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// The handle for this acquisition. Pass it to releaseService when the consumer no longer uses the table.
	ServiceHandle handle;
	/// The provider's function table. D2RLoader returns the same pointer that the provider published.
	const void*   table;
	/// The table version that the provider published.
	uint32_t      serviceVersion;
	/// The size in bytes that the provider published for this table.
	uint32_t      tableSize;
};

/// Describes an event to send to plugins in the same process. The publishing plugin fills this request.
///
/// D2RLoader copies the data before callbacks begin. Each callback receives an EventView of that copy.
/// @origin d2rloader
/// @since 0.3.0
struct PublishEventRequest {
	/// The size of this structure in bytes. Set it to PublishEventRequestSize.
	uint32_t    structSize;
	/// Event publication flags. Set this field to zero.
	uint32_t    flags;
	/// The event name within the publishing plugin. Supply 1 to 127 bytes followed by a null terminator.
	/// Use lowercase ASCII letters or digits. Put periods, underscores, or hyphens only between letters or digits.
	const char* name;
	/// The version of the event data. Set a nonzero value that subscribers can compare with their minimumVersion.
	uint32_t    eventVersion;
	/// The number of bytes to copy from data. Supply at most 1 MiB. Use zero for an event without data.
	uint32_t    dataSize;
	/// The bytes to send with the event. This pointer can be null only when dataSize is zero.
	const void* data;
};

/// Holds a published event and its copied data. D2RLoader fills this structure for the subscriber callback.
///
/// The view, its strings, and its data are valid only during the callback.
/// @origin d2rloader
/// @since 0.3.0
struct EventView {
	/// The size of this structure in bytes. D2RLoader sets it to EventViewSize.
	uint32_t    structSize;
	/// Flags for the delivered event. D2RLoader sets this field to zero.
	uint32_t    flags;
	/// The null-terminated ID of the plugin that called publishEvent.
	const char* publisherPluginId;
	/// The null-terminated name that the publisher supplied for this event.
	const char* name;
	/// The version that the publisher supplied for the event data.
	uint32_t    eventVersion;
	/// The number of bytes in the copied event data.
	uint32_t    dataSize;
	/// The copy of the published event data. It is null when dataSize is zero.
	const void* data;
};

/// Receives a matching event while the subscriber plugin is active. D2RLoader calls it before publishEvent returns.
///
/// If two threads publish matching events at the same time, they can call the same callback at the same time.
/// @param context The context of the plugin that subscribed to the event.
/// @param event The event view. The view, its strings, and its data are valid only during the callback.
/// @param userData The pointer the subscriber supplied when it registered. It can be null.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.3.0
using EventCallback = void(__cdecl*)(const PluginContext* context, const EventView* event, void* userData) noexcept;

/// Selects which events a callback receives. The subscribing plugin fills this request.
///
/// A plugin can subscribe before the publisher loads. The callback runs on the thread that calls publishEvent.
/// @origin d2rloader
/// @since 0.3.0
struct EventSubscription {
	/// The size of this structure in bytes. Set it to EventSubscriptionSize.
	uint32_t      structSize;
	/// Subscription flags. Set this field to zero.
	uint32_t      flags;
	/// The ID of the plugin whose events this subscription receives. Supply 1 to 127 bytes and a null terminator.
	/// Use lowercase ASCII letters or digits. Put periods, underscores, or hyphens only between letters or digits.
	const char*   publisherPluginId;
	/// The name of the event to receive. It follows the same format as publisherPluginId.
	const char*   name;
	/// The lowest event version that the callback accepts. Set this field to a nonzero value.
	uint32_t      minimumVersion;
	/// The smallest event payload in bytes that the callback accepts. Zero also accepts events without data.
	uint32_t      minimumDataSize;
	/// The function to call for a matching event. It must not be null.
	EventCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to the callback. It can be null.
	void*         userData;
};

/// Describes the state of a plugin when forEachPlugin copies the live list.
/// @origin d2rloader
/// @since 0.6.0
enum class PluginState : uint32_t {
	/// The plugin is loading. Only the thread that runs D2RLoaderLoadPlugin sees this entry.
	Loading = 1,
	/// D2RLoader recorded a successful load.
	Active  = 2,
	/// The load failed or D2RLoader recorded a runtime error. A load can fail before D2RLoaderLoadPlugin runs.
	Failed  = 3,
};

/// Describes one plugin during forEachPlugin. D2RLoader fills it.
///
/// The texts are null-terminated and never null. They can be empty if the load failed before D2RLoader read PluginInfo.
/// @origin d2rloader
/// @since 0.6.0
struct PluginListEntry {
	/// The size of this structure in bytes. D2RLoader sets it to PluginListEntrySize.
	uint32_t    structSize;
	/// How far the load of the plugin is.
	PluginState state;
	/// The ID of the plugin.
	const char* id;
	/// The display name of the plugin.
	const char* name;
	/// The version text of the plugin.
	const char* version;
};

/// Receives one plugin during forEachPlugin.
/// @param entry The plugin. The entry and its texts are valid only during the call.
/// @param userData The pointer that the plugin gave to forEachPlugin.
/// @return True to continue with the next plugin, false to stop.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using PluginListCallback = bool(__cdecl*)(const PluginListEntry* entry, void* userData) noexcept;

/// Describes one loader record at the end of plugin loading. Later changes to a plugin do not change this value.
/// @origin d2rloader
/// @since 0.6.0
enum class PluginLoadStatus : uint32_t {
	/// D2RLoader loaded the plugin successfully.
	Loaded   = 1,
	/// D2RLoader skipped this file, for example because its folder was disabled or a mod supplied the same plugin.
	Disabled = 2,
	/// D2RLoader refused the plugin, for example because of an incompatible ABI or a duplicate ID.
	Rejected = 3,
	/// The plugin failed to load or to finish registration.
	Failed   = 4,
	/// The plugin loaded, but D2RLoader recorded a runtime error before loading finished.
	Errored  = 5,
};

/// Contains the final result for one plugin file. D2RLoader copies the recorded fields without reading the file again.
///
/// Texts end with a null byte. Missing texts and texts with a slash, backslash or ASCII control byte are empty.
/// A disabled folder gives only file names, scope and status. A skipped duplicate can have more information.
/// IDs can be empty or repeated. Keep each row, even when another row has the same ID or file name.
/// @origin d2rloader
/// @since 0.6.0
struct PluginLoadResult {
	/// Size in bytes. D2RLoader sets it to PluginLoadResultSize.
	uint32_t         structSize;
	/// The outcome for this file at completion.
	PluginLoadStatus status;
	/// The folder of the active mod or the global folder.
	LoadScope        scope;
	/// The normalized role and flags, or None when absent. A rejected plugin can have invalid bits.
	PluginFlags      flags;
	/// The plugin ABI from PluginInfo, or zero when absent.
	uint32_t         abiVersion;
	/// The DLL file name only, up to 127 bytes. A conversion failure gives the loader's unknown file marker.
	char             fileName[128];
	/// The recorded ID, up to 127 bytes. An early failure can have no ID.
	char             id[128];
	/// The recorded display name, up to 127 bytes.
	char             name[128];
	/// The version from the loader record, up to 63 bytes. D2RLoader uses invalid for a malformed version.
	char             version[64];
};

/// Receives a copy of one final result during forEachPluginLoadResult.
/// @param entry The result. This pointer is valid only during the call.
/// @param userData The pointer supplied to forEachPluginLoadResult. It can be null.
/// @return True to continue or false to stop successfully.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using PluginLoadResultCallback = bool(__cdecl*)(const PluginLoadResult* entry, void* userData) noexcept;

inline constexpr uint32_t PublishServiceRequestSize         = static_cast<uint32_t>(sizeof(PublishServiceRequest));
inline constexpr uint32_t PublishServiceRequestRequiredSize = PublishServiceRequestSize;
inline constexpr uint32_t AcquireServiceRequestSize         = static_cast<uint32_t>(sizeof(AcquireServiceRequest));
inline constexpr uint32_t AcquireServiceRequestRequiredSize = AcquireServiceRequestSize;
inline constexpr uint32_t AcquiredServiceSize               = static_cast<uint32_t>(sizeof(AcquiredService));
inline constexpr uint32_t AcquiredServiceRequiredSize       = AcquiredServiceSize;
inline constexpr uint32_t PublishEventRequestSize           = static_cast<uint32_t>(sizeof(PublishEventRequest));
inline constexpr uint32_t PublishEventRequestRequiredSize   = PublishEventRequestSize;
inline constexpr uint32_t EventViewSize                     = static_cast<uint32_t>(sizeof(EventView));
inline constexpr uint32_t EventViewRequiredSize             = EventViewSize;
inline constexpr uint32_t EventSubscriptionSize             = static_cast<uint32_t>(sizeof(EventSubscription));
inline constexpr uint32_t EventSubscriptionRequiredSize     = EventSubscriptionSize;
inline constexpr uint32_t PluginListEntrySize               = static_cast<uint32_t>(sizeof(PluginListEntry));
inline constexpr uint32_t PluginLoadResultSize              = static_cast<uint32_t>(sizeof(PluginLoadResult));

using PublishServiceFn          = Result(__cdecl*)(const PluginContext* context, const PublishServiceRequest* request) noexcept;
using AcquireServiceFn          = Result(__cdecl*)(const PluginContext* context, const AcquireServiceRequest* request, AcquiredService* acquired) noexcept;
using ReleaseServiceFn          = Result(__cdecl*)(const PluginContext* context, ServiceHandle handle) noexcept;
using SubscribeEventFn          = Result(__cdecl*)(const PluginContext* context, const EventSubscription* subscription, SubscriptionHandle* handle) noexcept;
using UnsubscribeEventFn        = Result(__cdecl*)(const PluginContext* context, SubscriptionHandle handle) noexcept;
using PublishEventFn            = Result(__cdecl*)(const PluginContext* context, const PublishEventRequest* request) noexcept;
using ForEachPluginFn           = Result(__cdecl*)(const PluginContext* context, PluginListCallback callback, void* userData, uint32_t* count) noexcept;
using ForEachPluginLoadResultFn = Result(__cdecl*)(const PluginContext* context, PluginLoadResultCallback callback, void* userData, uint32_t* count) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<PublishServiceRequest> && std::is_trivially_copyable_v<PublishServiceRequest>);
static_assert(std::is_standard_layout_v<AcquireServiceRequest> && std::is_trivially_copyable_v<AcquireServiceRequest>);
static_assert(std::is_standard_layout_v<AcquiredService> && std::is_trivially_copyable_v<AcquiredService>);
static_assert(std::is_standard_layout_v<PublishEventRequest> && std::is_trivially_copyable_v<PublishEventRequest>);
static_assert(std::is_standard_layout_v<EventView> && std::is_trivially_copyable_v<EventView>);
static_assert(std::is_standard_layout_v<EventSubscription> && std::is_trivially_copyable_v<EventSubscription>);
static_assert(sizeof(PublishServiceRequest) == 32);
static_assert(sizeof(AcquireServiceRequest) == 32);
static_assert(sizeof(AcquiredService) == 32);
static_assert(sizeof(PublishEventRequest) == 32);
static_assert(sizeof(EventView) == 40);
static_assert(sizeof(EventSubscription) == 48);
static_assert(sizeof(PluginState) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<PluginListEntry> && std::is_trivially_copyable_v<PluginListEntry>);
static_assert(sizeof(PluginListEntry) == 32);
static_assert(offsetof(PluginListEntry, id) == 8);
static_assert(sizeof(PluginLoadStatus) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<PluginLoadResult> && std::is_trivially_copyable_v<PluginLoadResult>);
static_assert(offsetof(PluginLoadResult, structSize) == 0);
static_assert(offsetof(PluginLoadResult, status) == 4);
static_assert(offsetof(PluginLoadResult, scope) == 8);
static_assert(offsetof(PluginLoadResult, flags) == 12);
static_assert(offsetof(PluginLoadResult, abiVersion) == 16);
static_assert(offsetof(PluginLoadResult, fileName) == 20);
static_assert(offsetof(PluginLoadResult, id) == 148);
static_assert(offsetof(PluginLoadResult, name) == 276);
static_assert(offsetof(PluginLoadResult, version) == 404);
static_assert(PluginLoadResultSize == 468);

/// Holds a typed service table and owns its acquisition handle. The SDK fills this lease on a successful Acquire call.
///
/// The lease can move but cannot be copied. Reset and destruction attempt to release the handle.
/// Keep the lease until the last call through the table finishes.
/// @origin d2rloader
/// @since 0.3.0
template <typename Table>
class ServiceLease {
  public:
	ServiceLease() noexcept                               = default;
	ServiceLease(const ServiceLease&)                     = delete;
	auto operator =(const ServiceLease&) -> ServiceLease& = delete;
	ServiceLease(ServiceLease&& other) noexcept;
	auto operator =(ServiceLease&& other) noexcept -> ServiceLease&;
	~ServiceLease();

	[[nodiscard]]
	auto Get() const noexcept -> const Table* {
		return table;
	}

	[[nodiscard]]
	auto operator ->() const noexcept -> const Table* {
		return table;
	}

	[[nodiscard]]
	explicit operator bool() const noexcept {
		return table != nullptr && handle != InvalidServiceHandle;
	}

	[[nodiscard]]
	auto Version() const noexcept -> uint32_t {
		return serviceVersion;
	}

	[[nodiscard]]
	auto Size() const noexcept -> uint32_t {
		return tableSize;
	}

	auto Reset() noexcept -> Result;

  private:
	void Adopt(const PluginContext* owner, const PluginCommunicationService* ownerService, const AcquiredService& acquired) noexcept;

	/// The consumer plugin context used to release the handle, or null when empty.
	const PluginContext*              context        = nullptr;
	/// The SDK service used to release the acquisition, or null when empty.
	const PluginCommunicationService* service        = nullptr;
	/// The owned acquisition handle, or InvalidServiceHandle when empty.
	ServiceHandle                     handle         = InvalidServiceHandle;
	/// The acquired table as a pointer to Table, or null when empty.
	const Table*                      table          = nullptr;
	/// The provider's table version, or zero when empty.
	uint32_t                          serviceVersion = 0;
	/// The acquired table size in bytes, or zero when empty.
	uint32_t                          tableSize      = 0;

	template <typename OtherTable>
	friend auto Acquire(const PluginContext* context,
		const PluginCommunicationService*    service,
		const char*                          providerPluginId,
		const char*                          name,
		uint32_t                             minimumVersion,
		uint32_t                             minimumTableSize,
		ServiceLease<OtherTable>*            acquired) noexcept -> Result;
};

template <typename Table>
auto Acquire(const PluginContext*     context,
	const PluginCommunicationService* service,
	const char*                       providerPluginId,
	const char*                       name,
	uint32_t                          minimumVersion,
	uint32_t                          minimumTableSize,
	ServiceLease<Table>*              acquired) noexcept -> Result;

}

struct PluginCommunicationService {
	static constexpr ServiceId Id         = ServiceId::PluginCommunication;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                       serviceSize;
	uint32_t                                       serviceVersion;
	/// Publishes a named function table for other plugins. The calling plugin is the provider.
	///
	/// Other plugins can use the same name for their own services. A service published during loading becomes
	/// available when the provider becomes active. Keep the table valid until the provider unloads.
	/// @param context The provider plugin context. It must not be null.
	/// @param request The publication request. Set structSize to at least PublishServiceRequestRequiredSize and flags
	/// to zero. Use a null-terminated name of 1 to 127 bytes. Use lowercase letters or digits, with periods,
	/// underscores, or hyphens only between letters or digits. Set a nonzero version and table size in bytes.
	/// The request and table pointers must not be null.
	/// @retval Success D2RLoader registered the table.
	/// @retval AlreadyPublished The provider already has a service with this name that is loading or active.
	/// @retval InvalidArgument An argument or the provider plugin ID is not valid, or D2RLoader caught a fault.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active provider.
	/// @retval Unavailable D2RLoader could not prepare or store the publication.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	PluginCommunication::PublishServiceFn          publishService;
	/// Acquires a function table from another plugin by provider plugin ID and service name.
	///
	/// Keep the handle until the last call through the table finishes. While the handle is held, the consumer unloads
	/// before the provider.
	/// @param context The consumer plugin context. It must not be null.
	/// @param request The acquisition request. It must not be null. Set structSize to at least
	/// AcquireServiceRequestRequiredSize and flags to zero. Use null-terminated names of 1 to 127 bytes for the
	/// provider ID and the service name. Use lowercase letters or digits, with periods, underscores, or hyphens
	/// only between letters or digits. Set a nonzero minimum version and minimum table size in bytes.
	/// @param acquired Receives the handle, table pointer, version, and table size in bytes. It must not be null
	/// and must be readable and writable. Set structSize to at least AcquiredServiceRequiredSize before the call.
	/// @retval Success acquired contains the table and its handle.
	/// @retval NotFound No active publication matches the provider ID and service name.
	/// @retval UnsupportedVersion The published version is below minimumVersion.
	/// @retval TableTooSmall The published table size in bytes is below minimumTableSize.
	/// @retval DependencyCycle The consumer would depend on itself, directly or indirectly, or the cycle check failed.
	/// @retval InvalidArgument An argument is not valid, including the output buffer, or D2RLoader caught a fault.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active consumer.
	/// @retval Unavailable D2RLoader could not prepare or store the acquisition.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	PluginCommunication::AcquireServiceFn          acquireService;
	/// Releases a handle from acquireService. Release the handle only after the last call through the table finishes.
	///
	/// Release removes the unload order between consumer and provider for this acquisition. The call also accepts
	/// faulted or closing plugins.
	/// @param context The consumer plugin context. It must not be null.
	/// @param handle A handle that this plugin acquired. It must not be InvalidServiceHandle.
	/// @retval Success D2RLoader released the handle.
	/// @retval NotFound D2RLoader has no acquisition with this handle.
	/// @retval OwnerMismatch The handle belongs to a different plugin instance.
	/// @retval InvalidArgument context is null, handle is InvalidServiceHandle, or D2RLoader caught a fault.
	/// @retval OwnerInactive D2RLoader could not get cleanup access to the consumer.
	/// @retval Unavailable D2RLoader could not remove the acquisition.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	PluginCommunication::ReleaseServiceFn          releaseService;
	/// Registers a callback for events from a named publisher. The publisher does not have to be loaded yet.
	///
	/// The subscriber must be active before its callback can run. The callback runs on the thread that calls
	/// publishEvent. It receives events with the requested name and at least the requested version and data size.
	/// @param context The subscriber plugin context. It must not be null.
	/// @param subscription The subscription request. It must not be null. Set structSize to at least
	/// EventSubscriptionRequiredSize and flags to zero. Use null-terminated publisher ID and event name strings of
	/// 1 to 127 bytes. Use lowercase letters or digits, with periods, underscores, or hyphens only between letters or
	/// digits. Set a nonzero minimum version and a minimum data size in bytes. callback must not be null.
	/// userData passes to the callback and can be null.
	/// @param handle A writable location that receives the subscription handle. It must not be null.
	/// @retval Success handle contains the subscription handle.
	/// @retval InvalidArgument An argument or a field of the subscription is not valid, or D2RLoader caught a fault.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active subscriber.
	/// @retval Unavailable D2RLoader could not prepare or store the subscription.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	PluginCommunication::SubscribeEventFn          subscribeEvent;
	/// Removes a subscription created by subscribeEvent.
	///
	/// The call can wait for callbacks for this subscription on other threads. The call also accepts faulted or
	/// closing plugins.
	/// @param context The subscriber plugin context. It must not be null.
	/// @param handle A subscription handle that this plugin owns. It must not be InvalidSubscriptionHandle.
	/// @retval Success D2RLoader removed the subscription.
	/// @retval NotFound D2RLoader has no subscription with this handle.
	/// @retval OwnerMismatch The handle belongs to a different plugin instance.
	/// @retval InvalidArgument context is null, handle is InvalidSubscriptionHandle, or D2RLoader caught a fault.
	/// @retval OwnerInactive D2RLoader could not get cleanup access to the subscriber.
	/// @retval Unavailable D2RLoader could not remove the subscription.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.3.0
	PluginCommunication::UnsubscribeEventFn        unsubscribeEvent;
	/// Sends an event from the calling plugin to matching subscribers in the same process.
	///
	/// D2RLoader copies the data, then calls the subscribers on the calling thread before the function returns. The event
	/// view and its pointers are valid only during the callback. A fault in one callback does not stop delivery to the
	/// other subscribers.
	/// @param context The publisher plugin context. It must not be null.
	/// @param request The event request. It must not be null. Set structSize to at least PublishEventRequestRequiredSize
	/// and flags to zero. Use a null-terminated name of 1 to 127 bytes. Use lowercase letters or digits, with periods,
	/// underscores, or hyphens only between letters or digits. Set a nonzero event version. The data size is in bytes
	/// and must not exceed 1,048,576. data can be null only when the size is zero.
	/// @retval Success D2RLoader finished dispatch without a reported fault or depth limit, even if no callback ran.
	/// @retval CallbackFault A subscriber callback faulted. D2RLoader tries to stop callbacks for that plugin.
	/// @retval LimitExceeded D2RLoader skipped a callback because 64 callbacks were already nested on this thread.
	/// @retval InvalidArgument An argument or the publisher plugin ID is not valid, or the loader caught a fault
	/// outside a subscriber callback.
	/// @retval OwnerInactive D2RLoader could not get access to an active publisher.
	/// @retval Unavailable D2RLoader could not prepare or dispatch the event.
	/// @side shared
	/// @thread any
	/// @when active
	/// @since 0.3.0
	PluginCommunication::PublishEventFn            publishEvent;
	/// Visits a copy of the live plugin list in record order. Only Active indicates a successful load at that time.
	///
	/// During D2RLoaderLoadPlugin, a call on the load thread includes the loading plugin at the end of the list.
	/// A call on another thread can succeed without that entry. Plugins that load later are not yet in the list.
	///
	/// If Windows cannot load a DLL, the list shows Failed. It omits Disabled and Rejected records. For example,
	/// D2RLoader rejects a DLL that lacks a required entry point. Use forEachPluginLoadResult for the results that
	/// D2RLoader saves at the end of loading. Later errors do not change those results.
	/// @param context The plugin context. It must not be null.
	/// @param callback The function to call for each plugin. Pass null to get only the count.
	/// @param userData A plugin pointer that D2RLoader passes unchanged to the callback. It can be null.
	/// @param count Receives the number of plugins in the list, also when the callback stops early. It can be null
	/// when callback is not null.
	/// @retval Success D2RLoader set count and called the callback, if any, for each plugin or until it returned false.
	/// @retval CallbackFault The callback faulted.
	/// @retval InvalidArgument context is null, callback and count are both null, or D2RLoader caught a fault outside
	/// the callback.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin from context.
	/// @retval Unavailable D2RLoader could not prepare the list.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	PluginCommunication::ForEachPluginFn           forEachPlugin;
	/// Lists the final results of plugin loading in the order that D2RLoader recorded them, including skipped files.
	///
	/// The snapshot is available at the PluginLoadComplete notice and afterwards. It stays the same even if a plugin
	/// later faults. Use forEachPlugin for the current list. A successful count of zero means loading finished with
	/// no records. Before completion, the call leaves count unchanged and calls no visitor.
	/// @param context The non-null plugin context.
	/// @param callback Receives each result. Pass null for the count only.
	/// @param userData A pointer for callback. It can be null.
	/// @param count Receives the total before the first callback, even if it stops early. Optional with a callback.
	/// @retval Success D2RLoader returned the count or visited the results until the end or until callback returned false.
	/// @retval NotReady Plugin loading has not finished.
	/// @retval CallbackFault The visitor faulted. D2RLoader stops this call and logs the first such fault per plugin.
	/// @retval LimitExceeded This thread already has 32 nested plugin load result callbacks.
	/// @retval InvalidArgument context is null, both callback and count are null, or D2RLoader could not write count.
	/// @retval OwnerInactive The plugin is not loading or active, or it lost access before a callback.
	/// @retval Unavailable D2RLoader could not save the snapshot or represent its count.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	PluginCommunication::ForEachPluginLoadResultFn forEachPluginLoadResult;
};

inline constexpr uint32_t PluginCommunicationServiceSize                  = static_cast<uint32_t>(sizeof(PluginCommunicationService));
inline constexpr uint32_t PluginCommunicationServiceRequiredSize          = static_cast<uint32_t>(offsetof(PluginCommunicationService, publishEvent) + sizeof(PluginCommunication::PublishEventFn));
inline constexpr uint32_t PluginCommunicationServiceForEachPluginFieldEnd = static_cast<uint32_t>(offsetof(PluginCommunicationService, forEachPlugin) + sizeof(PluginCommunication::ForEachPluginFn));
inline constexpr uint32_t PluginCommunicationServiceForEachPluginLoadResultFieldEnd
    = offsetof(PluginCommunicationService, forEachPluginLoadResult) + sizeof(PluginCommunication::ForEachPluginLoadResultFn);

inline auto HasPluginCommunicationServiceField(const PluginCommunicationService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == PluginCommunicationService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<PluginCommunicationService> && std::is_trivially_copyable_v<PluginCommunicationService>);
static_assert(PluginCommunicationServiceRequiredSize == 56);
static_assert(PluginCommunicationServiceForEachPluginFieldEnd == 64);
static_assert(offsetof(PluginCommunicationService, forEachPluginLoadResult) == 64);
static_assert(PluginCommunicationServiceForEachPluginLoadResultFieldEnd == 72);
static_assert(sizeof(PluginCommunicationService) == 72);

namespace PluginCommunication {

template <typename Table>
ServiceLease<Table>::ServiceLease(ServiceLease&& other) noexcept :
	context(std::exchange(other.context, nullptr)),
	service(std::exchange(other.service, nullptr)),
	handle(std::exchange(other.handle, InvalidServiceHandle)),
	table(std::exchange(other.table, nullptr)),
	serviceVersion(std::exchange(other.serviceVersion, 0)),
	tableSize(std::exchange(other.tableSize, 0)) {}

template <typename Table>
auto ServiceLease<Table>::operator =(ServiceLease&& other) noexcept -> ServiceLease& {
	if (this != &other) {
		Reset();
		context        = std::exchange(other.context, nullptr);
		service        = std::exchange(other.service, nullptr);
		handle         = std::exchange(other.handle, InvalidServiceHandle);
		table          = std::exchange(other.table, nullptr);
		serviceVersion = std::exchange(other.serviceVersion, 0);
		tableSize      = std::exchange(other.tableSize, 0);
	}
	return *this;
}

template <typename Table>
ServiceLease<Table>::~ServiceLease() {
	Reset();
}

template <typename Table>
auto ServiceLease<Table>::Reset() noexcept -> Result {
	Result result = Result::Success;
	if (service != nullptr && service->releaseService != nullptr && context != nullptr && handle != InvalidServiceHandle) {
		result = service->releaseService(context, handle);
	}
	context        = nullptr;
	service        = nullptr;
	handle         = InvalidServiceHandle;
	table          = nullptr;
	serviceVersion = 0;
	tableSize      = 0;
	return result;
}

template <typename Table>
void ServiceLease<Table>::Adopt(const PluginContext* owner, const PluginCommunicationService* ownerService, const AcquiredService& acquired) noexcept {
	context        = owner;
	service        = ownerService;
	handle         = acquired.handle;
	table          = static_cast<const Table*>(acquired.table);
	serviceVersion = acquired.serviceVersion;
	tableSize      = acquired.tableSize;
}

template <typename Table>
auto Acquire(const PluginContext*     context,
	const PluginCommunicationService* service,
	const char*                       providerPluginId,
	const char*                       name,
	uint32_t                          minimumVersion,
	uint32_t                          minimumTableSize,
	ServiceLease<Table>*              acquired) noexcept -> Result {
	static_assert(!std::is_void_v<Table>);
	if (acquired == nullptr) {
		return Result::InvalidArgument;
	}

	acquired->Reset();
	if (context == nullptr || service == nullptr || service->acquireService == nullptr || service->releaseService == nullptr) {
		return Result::Unavailable;
	}

	const AcquireServiceRequest request {
		.structSize       = AcquireServiceRequestSize,
		.flags            = 0,
		.providerPluginId = providerPluginId,
		.name             = name,
		.minimumVersion   = minimumVersion,
		.minimumTableSize = minimumTableSize,
	};
	AcquiredService value { .structSize = AcquiredServiceSize };
	const Result    result = service->acquireService(context, &request, &value);
	if (result == Result::Success) {
		acquired->Adopt(context, service, value);
	}
	return result;
}

}

}
