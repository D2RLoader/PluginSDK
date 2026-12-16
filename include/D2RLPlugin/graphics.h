#pragma once

#include <D2RLPlugin/overlay.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

struct ID3D12Device;
struct ID3D12CommandQueue;
struct ID3D12GraphicsCommandList;
struct ID3D12Resource;

namespace D2RL::Graphics {

/// Identifies a device or render listener owned by the plugin. Zero is invalid.
/// @origin d2rloader
/// @since 0.6.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidListenerHandle = 0;

/// Reports the outcome of a GraphicsService call.
/// @origin d2rloader
/// @since 0.6.0
enum class Result : uint32_t {
	/// D2RLoader completed the operation.
	Success          = 0,
	/// An argument is missing or invalid.
	InvalidArgument  = 1,
	/// A flag, reserved value, or render phase is unsupported.
	Unsupported      = 2,
	/// No graphics device is available.
	NotReady         = 3,
	/// D2RLoader could not obtain access for the plugin in its current state.
	OwnerInactive    = 4,
	/// The registration belongs to a different plugin instance.
	OwnerMismatch    = 5,
	/// No live registration matches the handle.
	NotFound         = 6,
	/// The calling thread is not the SDK UI thread.
	WrongThread      = 7,
	/// The process runs only the game host and has no client renderer.
	NotAuthoritative = 8,
	/// D2RLoader caught a fault during the service call.
	CallbackFault    = 9,
	/// D2RLoader could not complete the operation.
	Unavailable      = 10,
};

/// Selects the change that a device listener receives.
/// @origin d2rloader
/// @since 0.6.0
enum class DeviceChange : uint32_t {
	/// The device is ready. The plugin can create GPU objects.
	DeviceReady   = 0,
	/// The game waits for the listeners before it releases the old back buffers.
	/// Release all plugin references to the old back buffers before returning.
	BeforeResize  = 1,
	/// The event reports the new back buffer size and format.
	AfterResize   = 2,
	/// The device or plugin is about to close. D2RLoader has proved that the GPU no longer uses this plugin's recorded commands.
	/// Release the plugin's GPU objects before returning. On unload this notice precedes removal of the plugin's code.
	DeviceClosing = 3,
};

/// Describes when a device notice permits removal of an object used by the GPU.
/// @origin d2rloader
/// @since 0.6.0
enum class DeviceEventFlags : uint32_t {
	/// D2RLoader proved that no commands recorded by this plugin can still use its objects.
	GpuIdle = 1,
};

/// Describes properties of the target in a RenderFrame.
/// @origin d2rloader
/// @since 0.6.0
enum class RenderFrameFlags : uint32_t {
	/// The target is a swap chain back buffer.
	BackBuffer = 1,
};

/// Describes the Direct3D 12 device, queue, and back buffers for the local client.
///
/// D2RLoader lends the device and queue without adding a reference. Do not release the borrowed references.
/// If the plugin takes its own reference, it must release that reference by the end of DeviceClosing.
/// @origin d2rloader
/// @since 0.6.0
struct DeviceInfo {
	/// The size in bytes. Set it to DeviceInfoSize for getDeviceInfo. D2RLoader also sets it in a DeviceEvent.
	uint32_t            structSize; // 0
	/// No flags are defined. Set this to zero for getDeviceInfo.
	uint32_t            flags; // 4
	/// The borrowed device for creating GPU objects.
	ID3D12Device*       device; // 8
	/// The borrowed command queue for the graphics device.
	ID3D12CommandQueue* queue; // 16
	/// The back buffer format as a DXGI_FORMAT value.
	uint32_t            format; // 24
	/// The back buffer color space as a DXGI_COLOR_SPACE_TYPE value.
	uint32_t            colorSpace; // 28
	/// The number of back buffers in the swap chain.
	uint32_t            backBufferCount; // 32
	/// The back buffer width in pixels.
	uint32_t            width; // 36
	/// The back buffer height in pixels.
	uint32_t            height;   // 40
	uint32_t            reserved; // 44
};

/// Reports one device change. D2RLoader fills the event and lends it for the callback only.
/// @origin d2rloader
/// @since 0.6.0
struct DeviceEvent {
	/// The size in bytes. D2RLoader sets it to DeviceEventSize.
	uint32_t       structSize; // 0
	/// DeviceEventFlags bits. DeviceClosing always sets GpuIdle.
	uint32_t       flags; // 4
	/// The handle of the listener that receives this notice.
	ListenerHandle listener; // 8
	/// The step of the device or back buffer lifecycle that caused the notice.
	DeviceChange   change;   // 16
	uint32_t       reserved; // 20
	/// The device and back buffer description for this change.
	DeviceInfo     info; // 24
};

/// Describes the target and command list for one render callback. D2RLoader fills the frame.
/// @origin d2rloader
/// @since 0.6.0
struct RenderFrame {
	/// The size in bytes. D2RLoader sets it to RenderFrameSize.
	uint32_t                   structSize; // 0
	/// The applicable RenderFrameFlags bits.
	uint32_t                   flags; // 4
	/// The open command list for recording this callback's draw commands.
	ID3D12GraphicsCommandList* commandList; // 8
	/// The resource bound as the render target.
	ID3D12Resource*            target; // 16
	/// The CPU descriptor handle for the target view, as D3D12_CPU_DESCRIPTOR_HANDLE::ptr.
	uintptr_t                  targetView; // 24
	/// The render target format as a DXGI_FORMAT value.
	uint32_t                   format; // 32
	/// The render target width in pixels.
	uint32_t                   width; // 36
	/// The render target height in pixels.
	uint32_t                   height; // 40
	/// The index in the swap chain, or UINT32_MAX when the target is not a back buffer.
	uint32_t                   backBufferIndex; // 44
	/// The frame number from the same sample as Overlay::Frame.
	uint64_t                   frameNumber; // 48
	/// The render point for this callback.
	Overlay::Phase             phase;    // 56
	uint32_t                   reserved; // 60
};

/// Receives a device or back buffer change on the thread where the event occurs.
///
/// A DeviceReady notice at the next eligible render point runs on the SDK UI thread.
/// A DeviceClosing notice during plugin unload runs on the cleanup thread.
/// BeforeResize always requires the plugin to release references to the old back buffers.
/// Release or replace your own GPU objects in a resize notice only when GpuIdle is set.
/// If the flag is clear, keep those objects alive. DeviceClosing always has GpuIdle.
/// @param context The plugin context.
/// @param event The device notice. The pointer is valid only during this call.
/// @param userData The pointer from DeviceListenerRegistration. It can be null.
/// @side client
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using DeviceCallback = void(__cdecl*)(const PluginContext* context, const DeviceEvent* event, void* userData) noexcept;

/// Records drawing into the active render target. The frame and its command list, target, and view are valid only during
/// this call.
///
/// D2RLoader owns the command list, target, and view. At entry the target is bound in D3D12_RESOURCE_STATE_RENDER_TARGET.
/// The viewport and scissor cover the whole target. The plugin can change the pipeline, descriptor heaps, viewport,
/// and scissor. Do not close, reset, or execute the command list. Do not present the frame. Leave the target in
/// D3D12_RESOURCE_STATE_RENDER_TARGET.
/// D2RLoader sets the state needed for the next drawing, even after a callback fault.
/// Keep every object that your commands use alive until the next device notice with GpuIdle.
/// This version has no service function for earlier release.
/// @param context The plugin context.
/// @param frame The command list and target for this invocation.
/// @param userData The pointer from RenderListenerRegistration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using RenderCallback = void(__cdecl*)(const PluginContext* context, const RenderFrame* frame, void* userData) noexcept;

/// Specifies how a plugin receives device notices. The plugin fills the registration.
/// @origin d2rloader
/// @since 0.6.0
struct DeviceListenerRegistration {
	/// The size in bytes. Set it to DeviceListenerRegistrationSize.
	uint32_t       structSize; // 0
	/// Set this to zero. No flags are defined.
	uint32_t       flags; // 4
	/// Higher priorities receive each notice first.
	int32_t        priority; // 8
	uint32_t       reserved; // 12
	/// The function to call for a device change. It cannot be null.
	DeviceCallback callback; // 16
	/// Optional pointer. D2RLoader passes it to the callback unchanged and does not read through it.
	void*          userData; // 24
};

/// Specifies when a plugin records drawing. The plugin fills the registration.
/// @origin d2rloader
/// @since 0.6.0
struct RenderListenerRegistration {
	/// The size in bytes. Set it to RenderListenerRegistrationSize.
	uint32_t       structSize; // 0
	/// Set this to zero. No flags are defined.
	uint32_t       flags; // 4
	/// Higher priorities draw first in the shared overlay and render draw order.
	int32_t        priority; // 8
	uint32_t       reserved; // 12
	/// Set this to Overlay::Phase::AfterGameUi to draw into the back buffer.
	Overlay::Phase phase;     // 16
	uint32_t       reserved2; // 20
	/// The function to call during command recording. It cannot be null.
	RenderCallback callback; // 24
	/// Optional pointer. D2RLoader passes it to the callback unchanged and does not read through it.
	void*          userData; // 32
};

inline constexpr uint32_t DeviceInfoSize                         = static_cast<uint32_t>(sizeof(DeviceInfo));
inline constexpr uint32_t DeviceInfoRequiredSize                 = DeviceInfoSize;
inline constexpr uint32_t DeviceEventSize                        = static_cast<uint32_t>(sizeof(DeviceEvent));
inline constexpr uint32_t RenderFrameSize                        = static_cast<uint32_t>(sizeof(RenderFrame));
inline constexpr uint32_t DeviceListenerRegistrationSize         = static_cast<uint32_t>(sizeof(DeviceListenerRegistration));
inline constexpr uint32_t DeviceListenerRegistrationRequiredSize = DeviceListenerRegistrationSize;
inline constexpr uint32_t RenderListenerRegistrationSize         = static_cast<uint32_t>(sizeof(RenderListenerRegistration));
inline constexpr uint32_t RenderListenerRegistrationRequiredSize = RenderListenerRegistrationSize;

using GetDeviceInfoFn          = Result(__cdecl*)(const PluginContext* context, DeviceInfo* info) noexcept;
using RegisterDeviceListenerFn = Result(__cdecl*)(const PluginContext* context, const DeviceListenerRegistration* registration, ListenerHandle* handle) noexcept;
using RegisterRenderListenerFn = Result(__cdecl*)(const PluginContext* context, const RenderListenerRegistration* registration, ListenerHandle* handle) noexcept;
using UnregisterListenerFn     = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

static_assert(std::is_standard_layout_v<DeviceInfo> && std::is_trivially_copyable_v<DeviceInfo>);
static_assert(std::is_standard_layout_v<DeviceEvent> && std::is_trivially_copyable_v<DeviceEvent>);
static_assert(std::is_standard_layout_v<RenderFrame> && std::is_trivially_copyable_v<RenderFrame>);
static_assert(std::is_standard_layout_v<DeviceListenerRegistration> && std::is_trivially_copyable_v<DeviceListenerRegistration>);
static_assert(std::is_standard_layout_v<RenderListenerRegistration> && std::is_trivially_copyable_v<RenderListenerRegistration>);

}

namespace D2RL {

struct GraphicsService {
	static constexpr ServiceId Id         = ServiceId::Graphics;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Reads the current graphics device and back buffer description.
	///
	/// The device and queue pointers are borrowed. See DeviceInfo for the reference lifetime.
	/// @param context The plugin context.
	/// @param info Receives the device description. Set structSize to DeviceInfoSize and flags and reserved to zero.
	/// @retval Success D2RLoader wrote the description.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval NotReady No device is available.
	/// @retval WrongThread The call came from outside the SDK UI thread.
	/// @retval InvalidArgument context or info is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the active plugin.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example while accessing info.
	/// @retval Unavailable D2RLoader could not copy the device description.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Graphics::GetDeviceInfoFn getDeviceInfo;

	/// Registers a listener for device creation, back buffer resize, and device or plugin teardown.
	///
	/// A registration made during loading starts when the plugin becomes active. If the device already exists,
	/// D2RLoader sends DeviceReady before the plugin's next render callback.
	///
	/// See DeviceCallback for the thread of each notice. D2RLoader orders device listeners by descending priority, then plugin
	/// load order, then registration order. For the same plugin, a device notice never runs concurrently with another notice
	/// or a render callback.
	/// D2RLoader sends DeviceClosing only when it has proved that the GPU is finished with the plugin's commands.
	/// If it cannot prove this before unload, D2RLoader keeps the plugin module loaded and skips DeviceClosing.
	/// The unload export must preserve GPU objects in that case.
	///
	/// D2RLoader logs faults in the listener and removes it after its third fault. Faults in D2RLoader or the game do not
	/// count.
	/// @param context The plugin context.
	/// @param registration D2RLoader copies this structure. Set structSize to DeviceListenerRegistrationSize and flags and
	/// reserved to zero. callback must not be null. Keep any data that the callback uses valid for the registration lifetime.
	/// @param handle Receives the listener handle for unregisterListener on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval InvalidArgument An argument or the callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval CallbackFault D2RLoader caught a fault during the registration call.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Graphics::RegisterDeviceListenerFn registerDeviceListener;

	/// Registers a listener to record Direct3D 12 commands after the game UI.
	///
	/// A registration made during loading starts when the plugin becomes active. In a phase, legacy overlay callbacks,
	/// overlay frame listeners, and render listeners share one draw order. Higher priorities draw first, then plugin load
	/// order, then registration order. The relative order of legacy callbacks stays the same. Later drawing appears above earlier
	/// drawing.
	///
	/// Callback order differs from draw order. D2RLoader first calls legacy overlay callbacks and overlay frame listeners
	/// in their relative order. It then calls render listeners in order while recording the drawings in the shared order.
	/// Callbacks for the same frame never run concurrently. A device notice never runs concurrently with a render callback
	/// of the same plugin.
	///
	/// See RenderCallback for the lifetime and state of the objects used to draw. D2RLoader logs the first fault in the
	/// listener and removes it. Faults in D2RLoader or the game do not count.
	/// @param context The plugin context.
	/// @param registration D2RLoader copies this structure. Set structSize to RenderListenerRegistrationSize and flags,
	/// reserved, and reserved2 to zero. Set phase to Overlay::Phase::AfterGameUi. callback must not be null. Keep any data
	/// that the callback uses valid for the registration lifetime.
	/// @param handle Receives the listener handle for unregisterListener on success.
	/// @retval Success D2RLoader registered the listener and wrote its handle.
	/// @retval Unsupported flags, reserved, or reserved2 is nonzero, or phase is not AfterGameUi. Phase values 1 and 2 are rejected.
	/// @retval InvalidArgument An argument or the callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval CallbackFault D2RLoader caught a fault during the registration call.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Graphics::RegisterRenderListenerFn registerRenderListener;

	/// Removes a device or render listener owned by the plugin.
	///
	/// This call waits for the listener's callback if it is running on another thread. A callback can remove itself without
	/// waiting. In that case, keep the data it uses valid until the callback returns.
	/// @param context The plugin context.
	/// @param handle The handle from registerDeviceListener or registerRenderListener.
	/// @retval Success D2RLoader removed the registration.
	/// @retval NotFound No live registration matches the handle.
	/// @retval OwnerMismatch The registration belongs to another plugin instance.
	/// @retval InvalidArgument context is null or handle is InvalidListenerHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access to the plugin.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval CallbackFault D2RLoader caught a fault during the removal call.
	/// @retval Unavailable D2RLoader could not remove the listener or wait for its callback.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Graphics::UnregisterListenerFn unregisterListener;
};

inline constexpr uint32_t GraphicsServiceSize                           = static_cast<uint32_t>(sizeof(GraphicsService));
inline constexpr uint32_t GraphicsServiceGetDeviceInfoFieldEnd          = offsetof(GraphicsService, getDeviceInfo) + sizeof(GraphicsService::getDeviceInfo);
inline constexpr uint32_t GraphicsServiceRegisterDeviceListenerFieldEnd = offsetof(GraphicsService, registerDeviceListener) + sizeof(GraphicsService::registerDeviceListener);
inline constexpr uint32_t GraphicsServiceRegisterRenderListenerFieldEnd = offsetof(GraphicsService, registerRenderListener) + sizeof(GraphicsService::registerRenderListener);
inline constexpr uint32_t GraphicsServiceUnregisterListenerFieldEnd     = offsetof(GraphicsService, unregisterListener) + sizeof(GraphicsService::unregisterListener);
inline constexpr uint32_t GraphicsServiceRequiredSize                   = GraphicsServiceUnregisterListenerFieldEnd;

/// Checks whether a queried service contains a field of this ABI version.
/// @param service The queried table, or null when the query did not supply a table.
/// @param fieldEndOffset The field's end offset in bytes. Use its FieldEnd constant.
/// @return True if the version matches and the table includes the field.
inline auto HasGraphicsServiceField(const GraphicsService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == GraphicsService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<GraphicsService> && std::is_trivially_copyable_v<GraphicsService>);
static_assert(offsetof(GraphicsService, serviceSize) == 0);
static_assert(offsetof(GraphicsService, serviceVersion) == 4);
static_assert(offsetof(GraphicsService, getDeviceInfo) == 8);
static_assert(offsetof(GraphicsService, registerDeviceListener) == 16);
static_assert(offsetof(GraphicsService, registerRenderListener) == 24);
static_assert(offsetof(GraphicsService, unregisterListener) == 32);
static_assert(GraphicsServiceSize == 40);

}
