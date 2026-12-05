#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Overlay {

using CallbackHandle = uint64_t;
using CanvasHandle   = uint64_t;

inline constexpr CallbackHandle InvalidCallbackHandle = 0;
inline constexpr CanvasHandle   InvalidCanvasHandle   = 0;
inline constexpr uint32_t       MaxTextBytes          = 4'096;

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unsupported     = 2,
	OwnerInactive   = 3,
	Busy            = 4,
	NotFound        = 5,
	OwnerMismatch   = 6,
	NotReady        = 7,
	WrongThread     = 8,
	StaleCanvas     = 9,
	LimitExceeded   = 10,
	CallbackFault   = 11,
	Unavailable     = 12,
};

enum class Phase : uint32_t {
	AfterGameUi = 0,
};

struct Point {
	float x;
	float y;
};

struct Rect {
	float left;
	float top;
	float right;
	float bottom;
};

// Each color channel uses a value from 0.0 to 1.0.
struct Color {
	float red;
	float green;
	float blue;
	float alpha;
};

// Coordinates use the top-left corner as (0, 0). The canvas is valid only
// while the callback is running and only on the callback thread.
struct Frame {
	uint32_t     structSize;
	uint32_t     flags;
	CanvasHandle canvas;
	uint64_t     frameNumber;
	float        screenWidth;
	float        screenHeight;
	float        deltaTimeSeconds;
	float        defaultTextSize;
};

using FrameCallback = void(__cdecl*)(const PluginContext* context, const Frame* frame, void* userData) noexcept;

// Higher priority callbacks run first. Callbacks with the same priority run in
// registration order. V1 supports only AfterGameUi and flags must be zero.
struct CallbackRegistration {
	uint32_t      structSize;
	uint32_t      flags;
	Phase         phase;
	int32_t       priority;
	FrameCallback callback;
	void*         userData;
};

// getMetrics returns the values from the latest overlay frame. Set structSize
// before the call and set flags to zero.
struct Metrics {
	uint32_t structSize;
	uint32_t flags;
	uint64_t frameNumber;
	float    screenWidth;
	float    screenHeight;
	float    deltaTimeSeconds;
	float    defaultTextSize;
};

// Set flags and reserved fields to zero in V1. Rectangle edges must be in
// order: left <= right and top <= bottom. Thickness must be greater than zero.
// Rounding can be zero but cannot be negative.
struct LineRequest {
	uint32_t     structSize;
	uint32_t     flags;
	CanvasHandle canvas;
	Point        start;
	Point        end;
	Color        color;
	float        thickness;
	uint32_t     reserved;
};

struct RectangleRequest {
	uint32_t     structSize;
	uint32_t     flags;
	CanvasHandle canvas;
	Rect         rect;
	Color        color;
	float        rounding;
	float        thickness;
};

struct FilledRectangleRequest {
	uint32_t     structSize;
	uint32_t     flags;
	CanvasHandle canvas;
	Rect         rect;
	Color        color;
	float        rounding;
	uint32_t     reserved;
};

// Text is UTF-8 and does not need a trailing null byte. textLength cannot
// exceed MaxTextBytes. For example, 4,096 bytes is accepted, but 4,097 is not.
// Set textSize to zero to use Frame::defaultTextSize.
struct TextRequest {
	uint32_t     structSize;
	uint32_t     flags;
	CanvasHandle canvas;
	Point        position;
	Color        color;
	float        textSize;
	uint32_t     reserved;
	const char*  text;
	uint32_t     textLength;
	uint32_t     reserved2;
};

struct MeasureTextRequest {
	uint32_t     structSize;
	uint32_t     flags;
	CanvasHandle canvas;
	float        textSize;
	uint32_t     reserved;
	const char*  text;
	uint32_t     textLength;
	uint32_t     reserved2;
};

// Set structSize before measureText and set flags to zero.
struct TextMetrics {
	uint32_t structSize;
	uint32_t flags;
	float    width;
	float    height;
};

// A clip rectangle limits later commands from the same callback. Each push
// should have a matching pop. The loader restores any clips left by a callback.
struct ClipRequest {
	uint32_t     structSize;
	uint32_t     flags;
	CanvasHandle canvas;
	Rect         rect;
};

inline constexpr uint32_t FrameSize                          = static_cast<uint32_t>(sizeof(Frame));
inline constexpr uint32_t FrameRequiredSize                  = FrameSize;
inline constexpr uint32_t CallbackRegistrationSize           = static_cast<uint32_t>(sizeof(CallbackRegistration));
inline constexpr uint32_t CallbackRegistrationRequiredSize   = CallbackRegistrationSize;
inline constexpr uint32_t MetricsSize                        = static_cast<uint32_t>(sizeof(Metrics));
inline constexpr uint32_t MetricsRequiredSize                = MetricsSize;
inline constexpr uint32_t LineRequestSize                    = static_cast<uint32_t>(sizeof(LineRequest));
inline constexpr uint32_t LineRequestRequiredSize            = LineRequestSize;
inline constexpr uint32_t RectangleRequestSize               = static_cast<uint32_t>(sizeof(RectangleRequest));
inline constexpr uint32_t RectangleRequestRequiredSize       = RectangleRequestSize;
inline constexpr uint32_t FilledRectangleRequestSize         = static_cast<uint32_t>(sizeof(FilledRectangleRequest));
inline constexpr uint32_t FilledRectangleRequestRequiredSize = FilledRectangleRequestSize;
inline constexpr uint32_t TextRequestSize                    = static_cast<uint32_t>(sizeof(TextRequest));
inline constexpr uint32_t TextRequestRequiredSize            = TextRequestSize;
inline constexpr uint32_t MeasureTextRequestSize             = static_cast<uint32_t>(sizeof(MeasureTextRequest));
inline constexpr uint32_t MeasureTextRequestRequiredSize     = MeasureTextRequestSize;
inline constexpr uint32_t TextMetricsSize                    = static_cast<uint32_t>(sizeof(TextMetrics));
inline constexpr uint32_t TextMetricsRequiredSize            = TextMetricsSize;
inline constexpr uint32_t ClipRequestSize                    = static_cast<uint32_t>(sizeof(ClipRequest));
inline constexpr uint32_t ClipRequestRequiredSize            = ClipRequestSize;

using RegisterFrameCallbackFn   = Result(__cdecl*)(const PluginContext* context, const CallbackRegistration* registration, CallbackHandle* handle) noexcept;
using UnregisterFrameCallbackFn = Result(__cdecl*)(const PluginContext* context, CallbackHandle handle) noexcept;
using GetMetricsFn              = Result(__cdecl*)(const PluginContext* context, Metrics* metrics) noexcept;
using DrawLineFn                = Result(__cdecl*)(const PluginContext* context, const LineRequest* request) noexcept;
using DrawRectangleFn           = Result(__cdecl*)(const PluginContext* context, const RectangleRequest* request) noexcept;
using DrawFilledRectangleFn     = Result(__cdecl*)(const PluginContext* context, const FilledRectangleRequest* request) noexcept;
using DrawTextFn                = Result(__cdecl*)(const PluginContext* context, const TextRequest* request) noexcept;
using MeasureTextFn             = Result(__cdecl*)(const PluginContext* context, const MeasureTextRequest* request, TextMetrics* metrics) noexcept;
using PushClipFn                = Result(__cdecl*)(const PluginContext* context, const ClipRequest* request) noexcept;
using PopClipFn                 = Result(__cdecl*)(const PluginContext* context, CanvasHandle canvas) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Phase) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<Frame> && std::is_trivially_copyable_v<Frame>);
static_assert(std::is_standard_layout_v<CallbackRegistration> && std::is_trivially_copyable_v<CallbackRegistration>);
static_assert(std::is_standard_layout_v<Metrics> && std::is_trivially_copyable_v<Metrics>);
static_assert(std::is_standard_layout_v<LineRequest> && std::is_trivially_copyable_v<LineRequest>);
static_assert(std::is_standard_layout_v<RectangleRequest> && std::is_trivially_copyable_v<RectangleRequest>);
static_assert(std::is_standard_layout_v<FilledRectangleRequest> && std::is_trivially_copyable_v<FilledRectangleRequest>);
static_assert(std::is_standard_layout_v<TextRequest> && std::is_trivially_copyable_v<TextRequest>);
static_assert(std::is_standard_layout_v<MeasureTextRequest> && std::is_trivially_copyable_v<MeasureTextRequest>);
static_assert(std::is_standard_layout_v<TextMetrics> && std::is_trivially_copyable_v<TextMetrics>);
static_assert(std::is_standard_layout_v<ClipRequest> && std::is_trivially_copyable_v<ClipRequest>);

}

struct OverlayService {
	static constexpr ServiceId Id         = ServiceId::Overlay;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                           serviceSize;
	uint32_t                           serviceVersion;
	/// Registers a frame callback that draws after the normal game UI.
	///
	/// Register while the plugin loads. The callback runs on the render thread after the plugin becomes active.
	/// Higher priorities run first. Callbacks with equal priority run in registration order.
	/// D2RLoader removes the callback when the plugin unloads.
	/// @param context The plugin context.
	/// @param registration Set structSize to CallbackRegistrationSize, flags to zero, and phase to AfterGameUi.
	/// The callback must not be null. userData can be null. D2RLoader passes it to the callback unchanged.
	/// @param handle Receives the callback handle on success.
	/// @retval Success D2RLoader registered the callback and wrote its handle.
	/// @retval Busy The plugin is already active.
	/// @retval Unsupported The registration has nonzero flags or a phase other than AfterGameUi.
	/// @retval InvalidArgument context, registration, handle, or the callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin. The plugin must be loading or active.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading or writing a pointer.
	/// @side client
	/// @thread any
	/// @when load
	/// @since 0.3.0
	Overlay::RegisterFrameCallbackFn   registerFrameCallback;
	/// Removes a frame callback. This call waits for a running callback to finish unless the callback removes itself.
	///
	/// The plugin can remove a callback while it loads, while it is active, or during cleanup.
	/// @param context The plugin context.
	/// @param handle The callback handle that registerFrameCallback returned.
	/// @retval Success D2RLoader removed the callback registration.
	/// @retval NotFound D2RLoader has no registration with this handle.
	/// @retval OwnerMismatch The registration belongs to a different plugin instance.
	/// @retval InvalidArgument context is null or handle is InvalidCallbackHandle.
	/// @retval OwnerInactive D2RLoader could not acquire cleanup access to the plugin.
	/// @retval Unavailable D2RLoader encountered an exception while removing the callback or waiting for it to finish.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Overlay::UnregisterFrameCallbackFn unregisterFrameCallback;
	/// Reads the metrics of the latest overlay frame. A plugin does not need to register a callback to read them.
	/// @param context The plugin context.
	/// @param metrics Receives the frame number, screen dimensions and default text size in pixels,
	/// and time between frames in seconds. Set structSize to MetricsSize and flags to zero before the call.
	/// @retval Success metrics has the latest overlay metrics.
	/// @retval NotReady D2RLoader has not recorded overlay metrics yet.
	/// @retval Unsupported metrics has nonzero flags.
	/// @retval InvalidArgument context or metrics is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin. The plugin must be loading or active.
	/// @retval Unavailable D2RLoader encountered an exception while reading the metrics.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading or writing metrics.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.3.0
	Overlay::GetMetricsFn              getMetrics;
	/// Draws a line between two points on the overlay.
	///
	/// Call from inside the frame callback with the canvas of that callback.
	/// @param context The plugin context.
	/// @param request Line endpoints in pixels from the top-left corner and a positive thickness in pixels.
	/// Each color channel must be from 0.0 to 1.0. Set structSize to LineRequestSize and set flags and reserved to zero.
	/// @retval Success D2RLoader accepted the line.
	/// @retval InvalidArgument context or request is null, structSize is too small, or canvas is InvalidCanvasHandle.
	/// An endpoint is not finite, a color channel is out of range, thickness is zero, negative, or not finite,
	/// or reserved is nonzero.
	/// @retval Unsupported The request has nonzero flags.
	/// @retval StaleCanvas The handle does not identify the current callback's canvas.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval OwnerMismatch The canvas belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader could not prepare the drawing buffer or add the line to it.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading the request.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.3.0
	Overlay::DrawLineFn                drawLine;
	/// Draws a rectangle outline with sharp corners.
	///
	/// Call from inside the frame callback with the canvas of that callback.
	/// A positive rounding value leaves the corners sharp.
	/// @param context The plugin context.
	/// @param request Rectangle edges in pixels from the top-left corner and a positive thickness in pixels.
	/// Each color channel must be from 0.0 to 1.0. Set structSize to RectangleRequestSize and flags to zero.
	/// @retval Success D2RLoader accepted the rectangle outline.
	/// @retval InvalidArgument context or request is null, structSize is too small, or canvas is InvalidCanvasHandle.
	/// Rectangle edges are not finite or in order, a color channel is out of range, rounding is negative or not finite,
	/// or thickness is zero, negative, or not finite.
	/// @retval Unsupported The request has nonzero flags.
	/// @retval StaleCanvas The handle does not identify the current callback's canvas.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval OwnerMismatch The canvas belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader could not prepare the drawing buffer or add the rectangle to it.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading the request.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.3.0
	Overlay::DrawRectangleFn           drawRectangle;
	/// Draws a filled rectangle with sharp corners.
	///
	/// Call from inside the frame callback with the canvas of that callback.
	/// A positive rounding value leaves the corners sharp.
	/// @param context The plugin context.
	/// @param request Rectangle edges in pixels from the top-left corner. Each color channel must be from 0.0 to 1.0.
	/// Set structSize to FilledRectangleRequestSize and set flags and reserved to zero.
	/// @retval Success D2RLoader accepted the filled rectangle.
	/// @retval InvalidArgument context or request is null, structSize is too small, or canvas is InvalidCanvasHandle.
	/// Rectangle edges are not finite or in order, a color channel is out of range, rounding is negative or not finite,
	/// or reserved is nonzero.
	/// @retval Unsupported The request has nonzero flags.
	/// @retval StaleCanvas The handle does not identify the current callback's canvas.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval OwnerMismatch The canvas belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader could not prepare the drawing buffer or add the rectangle to it.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading the request.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.3.0
	Overlay::DrawFilledRectangleFn     drawFilledRectangle;
	/// Draws UTF-8 text on the overlay.
	///
	/// Call from inside the frame callback with the canvas of that callback.
	/// Use a text size greater than zero and at most 512 pixels, or zero for the default size of the frame.
	/// @param context The plugin context.
	/// @param request Text and its position in pixels from the top-left corner.
	/// Each color channel must be from 0.0 to 1.0. Set structSize to TextRequestSize.
	/// Set flags, reserved, and reserved2 to zero.
	/// textLength counts up to 4,096 bytes. The text needs no trailing null byte.
	/// text can be null if textLength is zero.
	/// @retval Success D2RLoader accepted the text. Empty text draws nothing.
	/// @retval LimitExceeded textLength is greater than 4,096 bytes.
	/// @retval InvalidArgument context or request is null, structSize is too small, or canvas is InvalidCanvasHandle.
	/// The position is not finite, the text size or a color channel is invalid, a reserved field is nonzero,
	/// or text is null with a nonzero textLength.
	/// @retval Unsupported The request has nonzero flags.
	/// @retval StaleCanvas The handle does not identify the current callback's canvas.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval OwnerMismatch The canvas belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable The drawing buffer is not ready, D2RLoader could not add the text,
	/// or D2RLoader caught a C++ exception.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading the request or text.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.3.0
	Overlay::DrawTextFn                drawText;
	/// Measures UTF-8 text in pixels without drawing it.
	///
	/// Call from inside the frame callback with the canvas of that callback.
	/// Use a text size greater than zero and at most 512 pixels, or zero for the default size of the frame.
	/// @param context The plugin context.
	/// @param request Text and its size. Set structSize to MeasureTextRequestSize.
	/// Set flags, reserved, and reserved2 to zero. textLength counts up to 4,096 bytes.
	/// The text needs no trailing null byte. text can be null if textLength is zero.
	/// @param metrics Receives the width and height in pixels. Set structSize to TextMetricsSize and flags to zero.
	/// @retval Success metrics has the width and height. Empty text has zero width and the height of one line.
	/// @retval LimitExceeded textLength is greater than 4,096 bytes.
	/// @retval InvalidArgument context, request, or metrics is null, or either structSize is too small.
	/// The canvas is InvalidCanvasHandle, the text size is out of range or not finite, a reserved field is nonzero,
	/// or text is null with a nonzero textLength.
	/// @retval Unsupported request or metrics has nonzero flags.
	/// @retval StaleCanvas The handle does not identify the current callback's canvas.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval OwnerMismatch The canvas belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable The overlay font is unavailable, or D2RLoader caught a C++ exception.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading text or writing metrics.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.3.0
	Overlay::MeasureTextFn             measureText;
	/// Limits later drawing to the area where the requested rectangle and the current clip overlap.
	///
	/// Call from inside the frame callback with the canvas of that callback. Match each pushClip with a popClip.
	/// D2RLoader restores any clips left at the end of the callback, even when the callback fails.
	/// @param context The plugin context.
	/// @param request Clip rectangle edges in pixels from the top-left corner.
	/// Set structSize to ClipRequestSize and flags to zero.
	/// @retval Success D2RLoader applied the new clip.
	/// @retval LimitExceeded The callback already has 64 clips on its stack.
	/// @retval InvalidArgument context or request is null, structSize is too small, or canvas is InvalidCanvasHandle.
	/// The rectangle edges are not finite or in order.
	/// @retval Unsupported The request has nonzero flags.
	/// @retval StaleCanvas The handle does not identify the current callback's canvas.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval OwnerMismatch The canvas belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader could not prepare the drawing buffer.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example when reading the request.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.3.0
	Overlay::PushClipFn                pushClip;
	/// Removes the most recent clip and restores the previous clip.
	///
	/// Call from inside the frame callback with the canvas of that callback. Use popClip after a successful pushClip.
	/// @param context The plugin context.
	/// @param canvas The canvas handle from the current frame callback.
	/// @retval Success D2RLoader removed the top clip and restored the preceding clip.
	/// @retval InvalidArgument context is null, canvas is InvalidCanvasHandle, or the clip stack is empty.
	/// @retval StaleCanvas The handle does not identify the current callback's canvas.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval OwnerMismatch The canvas belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not acquire access to the plugin.
	/// @retval Unavailable D2RLoader could not prepare the drawing buffer.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.3.0
	Overlay::PopClipFn                 popClip;
};

inline constexpr uint32_t OverlayServiceSize         = static_cast<uint32_t>(sizeof(OverlayService));
inline constexpr uint32_t OverlayServiceRequiredSize = OverlayServiceSize;

inline auto HasOverlayServiceField(const OverlayService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == OverlayService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<OverlayService> && std::is_trivially_copyable_v<OverlayService>);

}
