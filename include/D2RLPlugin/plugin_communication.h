#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace D2RL {

struct PluginContext;
struct PluginCommunicationService;

namespace PluginCommunication {

using ServiceHandle      = uint64_t;
using SubscriptionHandle = uint64_t;

inline constexpr ServiceHandle      InvalidServiceHandle      = 0;
inline constexpr SubscriptionHandle InvalidSubscriptionHandle = 0;
inline constexpr uint32_t           MaxNameBytes              = 127;
inline constexpr uint32_t           MaxEventDataBytes         = 1U * 1'024U * 1'024U;

enum class Result : uint32_t {
	Success            = 0,
	InvalidArgument    = 1,
	Unsupported        = 2,
	Unavailable        = 3,
	AlreadyPublished   = 4,
	NotFound           = 5,
	UnsupportedVersion = 6,
	TableTooSmall      = 7,
	DependencyCycle    = 8,
	OwnerInactive      = 9,
	OwnerMismatch      = 10,
	CallbackFault      = 11,
	LimitExceeded      = 12,
};

// The loader uses the calling plugin as the provider. name is local to that
// provider, so two plugins may use the same short name. The table must remain
// valid until the provider unloads.
struct PublishServiceRequest {
	uint32_t    structSize;
	uint32_t    flags;
	const char* name;
	uint32_t    serviceVersion;
	uint32_t    tableSize;
	const void* table;
};

// A higher service version must still support older callers. Add new table
// fields at the end. Use a new service name for a breaking change.
struct AcquireServiceRequest {
	uint32_t    structSize;
	uint32_t    flags;
	const char* providerPluginId;
	const char* name;
	uint32_t    minimumVersion;
	uint32_t    minimumTableSize;
};

// Keep handle until the last call through table has finished. Releasing it lets
// the provider unload after this consumer.
struct AcquiredService {
	uint32_t      structSize;
	uint32_t      flags;
	ServiceHandle handle;
	const void*   table;
	uint32_t      serviceVersion;
	uint32_t      tableSize;
};

// publishEvent copies data before callbacks begin. Event callbacks receive a
// view of that copy. The pointers in EventView are valid only for the callback.
struct PublishEventRequest {
	uint32_t    structSize;
	uint32_t    flags;
	const char* name;
	uint32_t    eventVersion;
	uint32_t    dataSize;
	const void* data;
};

struct EventView {
	uint32_t    structSize;
	uint32_t    flags;
	const char* publisherPluginId;
	const char* name;
	uint32_t    eventVersion;
	uint32_t    dataSize;
	const void* data;
};

using EventCallback = void(__cdecl*)(const PluginContext* context, const EventView* event, void* userData) noexcept;

// A subscription may be registered before its publisher loads. A matching
// event runs on the thread that calls publishEvent.
struct EventSubscription {
	uint32_t      structSize;
	uint32_t      flags;
	const char*   publisherPluginId;
	const char*   name;
	uint32_t      minimumVersion;
	uint32_t      minimumDataSize;
	EventCallback callback;
	void*         userData;
};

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

using PublishServiceFn   = Result(__cdecl*)(const PluginContext* context, const PublishServiceRequest* request) noexcept;
using AcquireServiceFn   = Result(__cdecl*)(const PluginContext* context, const AcquireServiceRequest* request, AcquiredService* acquired) noexcept;
using ReleaseServiceFn   = Result(__cdecl*)(const PluginContext* context, ServiceHandle handle) noexcept;
using SubscribeEventFn   = Result(__cdecl*)(const PluginContext* context, const EventSubscription* subscription, SubscriptionHandle* handle) noexcept;
using UnsubscribeEventFn = Result(__cdecl*)(const PluginContext* context, SubscriptionHandle handle) noexcept;
using PublishEventFn     = Result(__cdecl*)(const PluginContext* context, const PublishEventRequest* request) noexcept;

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

	const PluginContext*              context        = nullptr;
	const PluginCommunicationService* service        = nullptr;
	ServiceHandle                     handle         = InvalidServiceHandle;
	const Table*                      table          = nullptr;
	uint32_t                          serviceVersion = 0;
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

	uint32_t                                serviceSize;
	uint32_t                                serviceVersion;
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
	PluginCommunication::PublishServiceFn   publishService;
	/// Acquires a function table from another plugin by provider plugin ID and service name.
	///
	/// Keep the handle until the last call through the table finishes. Providers must keep higher versions
	/// compatible with older callers. Add fields at the end and use a new name for a breaking change.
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
	PluginCommunication::AcquireServiceFn   acquireService;
	/// Releases a handle from acquireService. Release the handle only after the last call through the table finishes.
	///
	/// While the handle is held, the consumer must unload before the provider. Releasing it removes that
	/// dependency for this acquisition. The call also accepts faulted or closing plugins.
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
	PluginCommunication::ReleaseServiceFn   releaseService;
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
	PluginCommunication::SubscribeEventFn   subscribeEvent;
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
	PluginCommunication::UnsubscribeEventFn unsubscribeEvent;
	/// Sends an event from the calling plugin to matching subscribers in the same process.
	///
	/// D2RLoader copies the data before calling subscribers on the calling thread. The event view and its pointers
	/// are valid only during the callback. A fault in one callback does not cancel delivery to other subscribers.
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
	PluginCommunication::PublishEventFn     publishEvent;
};

inline constexpr uint32_t PluginCommunicationServiceSize         = static_cast<uint32_t>(sizeof(PluginCommunicationService));
inline constexpr uint32_t PluginCommunicationServiceRequiredSize = PluginCommunicationServiceSize;

inline auto HasPluginCommunicationServiceField(const PluginCommunicationService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == PluginCommunicationService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<PluginCommunicationService> && std::is_trivially_copyable_v<PluginCommunicationService>);
static_assert(sizeof(PluginCommunicationService) == 56);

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
