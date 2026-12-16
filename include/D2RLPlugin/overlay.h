#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Overlay {

/// Identifies a frame callback registration. D2RLoader returns this handle for use with unregisterFrameCallback.
/// InvalidCallbackHandle does not identify a registration.
/// @origin d2rloader
/// @since 0.3.0
using CallbackHandle = uint64_t;
/// Identifies the canvas that D2RLoader supplies to one frame callback invocation.
/// Use it only during that invocation and only on its thread. InvalidCanvasHandle does not identify a canvas.
/// @origin d2rloader
/// @since 0.3.0
using CanvasHandle   = uint64_t;

inline constexpr CallbackHandle InvalidCallbackHandle = 0;
inline constexpr CanvasHandle   InvalidCanvasHandle   = 0;
inline constexpr uint32_t       MaxTextBytes          = 4'096;

/// Reports the result of an overlay service call.
/// @origin d2rloader
/// @since 0.3.0
enum class Result : uint32_t {
	/// The operation completed successfully.
	Success          = 0,
	/// A required argument is missing, a value is invalid, or popClip has no clip to remove.
	InvalidArgument  = 1,
	/// The call requested unsupported flags or an unsupported callback phase.
	Unsupported      = 2,
	/// D2RLoader could not obtain access for the plugin in its current state.
	OwnerInactive    = 3,
	/// The plugin tried to register a frame callback when it was not loading.
	Busy             = 4,
	/// The callback handle does not identify a current registration.
	NotFound         = 5,
	/// The callback registration or canvas belongs to a different plugin.
	OwnerMismatch    = 6,
	/// D2RLoader has not sampled overlay metrics yet.
	NotReady         = 7,
	/// The call came from a different thread than the frame callback that owns the canvas.
	WrongThread      = 8,
	/// The handle does not match a canvas in a running frame callback.
	StaleCanvas      = 9,
	/// The text is longer than MaxTextBytes or the canvas already has 64 pushed clips.
	/// @since 0.6.0
	LimitReached     = 10,
	/// D2RLoader caught a fault during the service call, for example while reading input or writing output.
	CallbackFault    = 11,
	/// D2RLoader could not complete the operation, for example because the drawing buffer or font was not ready.
	Unavailable      = 12,
	/// The process runs only the game host and has no overlay.
	/// @since 0.6.0
	NotAuthoritative = 13,
};

/// Selects when D2RLoader runs a frame callback.
/// @origin d2rloader
/// @since 0.3.0
enum class Phase : uint32_t {
	/// Runs after the normal game UI. This is the only supported phase in version 1.
	AfterGameUi = 0,
};

/// Describes a position in the overlay. Its origin is the top-left corner of the game window's client area.
/// Both coordinates must be finite.
/// @origin d2rloader
/// @since 0.3.0
struct Point {
	/// Horizontal distance in pixels from the left edge of the client area.
	float x;
	/// Vertical distance in pixels from the top edge of the client area.
	float y;
};

/// Describes an axis-aligned rectangle in overlay coordinates. All four edges must be finite.
/// The left edge cannot exceed the right edge, and the top edge cannot exceed the bottom edge.
/// @origin d2rloader
/// @since 0.3.0
struct Rect {
	/// Position of the left edge in pixels from the overlay origin.
	float left;
	/// Position of the top edge in pixels from the overlay origin.
	float top;
	/// Position of the right edge in pixels from the overlay origin.
	float right;
	/// Position of the bottom edge in pixels from the overlay origin.
	float bottom;
};

/// Describes an overlay color. Each channel must be finite and between 0.0 and 1.0, inclusive.
/// @origin d2rloader
/// @since 0.3.0
struct Color {
	/// Red intensity, from no red at 0.0 to full red at 1.0.
	float red;
	/// Green intensity, from no green at 0.0 to full green at 1.0.
	float green;
	/// Blue intensity, from no blue at 0.0 to full blue at 1.0.
	float blue;
	/// Opacity, from fully transparent at 0.0 to fully opaque at 1.0.
	float alpha;
};

/// Holds the canvas and metrics that D2RLoader supplies to a frame callback.
/// Overlay coordinates use the top-left corner of the client area as (0, 0).
/// The frame pointer is valid only during the callback.
/// @origin d2rloader
/// @since 0.3.0
struct Frame {
	/// The size in bytes. D2RLoader sets this to FrameSize.
	uint32_t     structSize;
	/// Frame flags. D2RLoader sets this field to zero.
	uint32_t     flags;
	/// The handle for drawing, measuring text, or clipping during this callback on its thread.
	CanvasHandle canvas;
	/// The overlay frame number. All callbacks in the same overlay frame receive the same number.
	uint64_t     frameNumber;
	/// Width of the game window's client area in pixels.
	float        screenWidth;
	/// Height of the game window's client area in pixels.
	float        screenHeight;
	/// Seconds since the previous overlay timing sample.
	float        deltaTimeSeconds;
	/// Text size in pixels used when a draw or measure request sets textSize to zero.
	float        defaultTextSize;
};

/// Lets a plugin draw an overlay during the local client's render pass.
///
/// D2RLoader calls it on the render thread, the thread that draws the frame. Use the canvas only in this callback.
/// @param context The context of the plugin that registered the callback.
/// @param frame The current overlay frame. This pointer is valid only until the callback returns.
/// @param userData The pointer supplied in CallbackRegistration. It can be null.
/// @side client
/// @thread render
/// @origin d2rloader
/// @since 0.3.0
using FrameCallback = void(__cdecl*)(const PluginContext* context, const Frame* frame, void* userData) noexcept;

/// Describes a frame callback. The plugin fills this structure and registers it during plugin load.
/// @origin d2rloader
/// @since 0.3.0
struct CallbackRegistration {
	/// The size of the registration in bytes. Set this to CallbackRegistrationSize.
	uint32_t      structSize;
	/// Registration flags. Set this to zero in version 1.
	uint32_t      flags;
	/// The phase for the callback. Set this to AfterGameUi in version 1.
	Phase         phase;
	/// Higher priorities run first. Callbacks with the same priority run in registration order.
	int32_t       priority;
	/// The function to call during the overlay pass. It cannot be null.
	FrameCallback callback;
	/// Optional plugin pointer. D2RLoader passes it unchanged to the callback and does not read through it.
	void*         userData;
};

/// Identifies a listener for use with unregisterListener. Zero is invalid.
/// @origin d2rloader
/// @since 0.6.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidListenerHandle = 0;

/// Selects which drawing D2RLoader displays for a frame listener.
/// @origin d2rloader
/// @since 0.6.0
enum class FrameResult : uint32_t {
	/// Display and keep the drawing from this call.
	Drawn        = 0,
	/// Ignore new drawing and display the last kept drawing, if any.
	KeepPrevious = 1,
	/// Display nothing and clear the kept drawing.
	Nothing      = 2,
};

/// Lets a plugin draw after the game UI. D2RLoader calls the listener once it has a view sample.
///
/// A change to the view clears the kept drawing and bypasses the interval on the next frame.
/// A fault clears the new and kept drawing. D2RLoader removes the listener after three faults.
/// @param context The plugin context.
/// @param frame The frame and canvas. Both are valid only during this call and on this thread.
/// @param userData The pointer from FrameListenerRegistration. It can be null.
/// @retval Drawn Display and keep the drawing from this call.
/// @retval KeepPrevious Ignore new drawing and display the last kept drawing, if any.
/// @retval Nothing Display nothing and clear the kept drawing.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using FrameListenerCallback = FrameResult(__cdecl*)(const PluginContext* context, const Frame* frame, void* userData) noexcept;

/// Describes a frame listener. The plugin fills this structure before it registers the listener.
/// @origin d2rloader
/// @since 0.6.0
struct FrameListenerRegistration {
	/// The size in bytes. Set this to FrameListenerRegistrationSize.
	uint32_t              structSize; // 0
	/// Set this to zero. No registration flags are defined.
	uint32_t              flags; // 4
	/// Higher priorities run first.
	int32_t               priority; // 8
	uint32_t              reserved; // 12
	/// The render point. Set this to AfterGameUi.
	Phase                 phase; // 16
	/// Minimum time between calls in milliseconds. Zero calls the listener every eligible frame.
	/// Between calls, D2RLoader displays the kept drawing.
	uint32_t              minIntervalMs; // 20
	/// The function to call. It cannot be null.
	FrameListenerCallback callback; // 24
	/// Optional pointer. D2RLoader passes it unchanged and does not read through it.
	void*                 userData; // 32
};

/// Holds the latest overlay metrics. The plugin sets structSize and flags before calling getMetrics.
/// D2RLoader samples metrics even if the plugin has no frame callback.
/// @origin d2rloader
/// @since 0.3.0
struct Metrics {
	/// Set this byte count to MetricsSize before the call. D2RLoader writes MetricsSize on success.
	uint32_t structSize;
	/// Metrics flags. Set this to zero. D2RLoader writes zero on success.
	uint32_t flags;
	/// Number of the most recent overlay frame. It starts at 1 and skips zero when the counter wraps.
	uint64_t frameNumber;
	/// Latest sampled width of the game window's client area in pixels.
	float    screenWidth;
	/// Latest sampled height of the game window's client area in pixels.
	float    screenHeight;
	/// Seconds that elapsed between the last two overlay timing samples.
	float    deltaTimeSeconds;
	/// Default text size in pixels for the sampled frame, with a minimum of one pixel.
	float    defaultTextSize;
};

// Set flags and reserved fields to zero in V1. Rectangle edges must be in
// order: left <= right and top <= bottom. Thickness must be greater than zero.
// Rounding can be zero but cannot be negative.
/// Describes the line segment that the plugin passes to drawLine.
/// @origin d2rloader
/// @since 0.3.0
struct LineRequest {
	/// The request size in bytes. Set this to LineRequestSize.
	uint32_t     structSize;
	/// Line drawing flags. Set this to zero in version 1.
	uint32_t     flags;
	/// The canvas from the frame callback that draws the line.
	CanvasHandle canvas;
	/// Starting point of the line in overlay coordinates.
	Point        start;
	/// Ending point of the line in overlay coordinates.
	Point        end;
	/// Color and opacity of the line.
	Color        color;
	/// Line width in pixels. It must be finite and greater than zero. Values up to one use the same one-pixel line.
	float        thickness;
	/// Reserved for future use. Set this to zero.
	uint32_t     reserved;
};

/// Describes the rectangle outline that the plugin passes to drawRectangle.
/// @origin d2rloader
/// @since 0.3.0
struct RectangleRequest {
	/// The request size in bytes. Set this to RectangleRequestSize.
	uint32_t     structSize;
	/// Rectangle outline flags. Set this to zero in version 1.
	uint32_t     flags;
	/// The canvas from the frame callback that draws the outline.
	CanvasHandle canvas;
	/// Edges of the outlined rectangle in overlay coordinates.
	Rect         rect;
	/// Color and opacity of the outline.
	Color        color;
	/// Requested corner radius in pixels. It must be finite and nonnegative.
	/// The outline has sharp corners even when this value is positive.
	float        rounding;
	/// Outline width in pixels. It must be finite and positive. Values up to one use a one-pixel outline.
	float        thickness;
};

/// Describes the filled rectangle that the plugin passes to drawFilledRectangle.
/// @origin d2rloader
/// @since 0.3.0
struct FilledRectangleRequest {
	/// The request size in bytes. Set this to FilledRectangleRequestSize.
	uint32_t     structSize;
	/// Rectangle fill flags. Set this to zero in version 1.
	uint32_t     flags;
	/// The canvas from the frame callback that draws the fill.
	CanvasHandle canvas;
	/// Bounds of the fill in overlay coordinates.
	Rect         rect;
	/// Color and opacity of the fill.
	Color        color;
	/// Requested corner radius in pixels. It must be finite and nonnegative.
	/// The fill has sharp corners. A positive value smooths the edges, and zero gives a plain fill.
	float        rounding;
	/// Reserved for future use. Set this to zero.
	uint32_t     reserved;
};

// Text is UTF-8 and does not need a trailing null byte. textLength cannot
// exceed MaxTextBytes. For example, 4,096 bytes is accepted, but 4,097 is not.
// Set textSize to zero to use Frame::defaultTextSize.
/// Describes the text that the plugin passes to drawText.
/// @origin d2rloader
/// @since 0.3.0
struct TextRequest {
	/// The request size in bytes. Set this to TextRequestSize.
	uint32_t     structSize;
	/// Text drawing flags. Set this to zero in version 1.
	uint32_t     flags;
	/// The canvas from the frame callback that draws the text.
	CanvasHandle canvas;
	/// Starting position of the text in overlay coordinates.
	Point        position;
	/// Color and opacity of the text.
	Color        color;
	/// Text size in pixels. Use a finite value from 0 to 512. Zero selects Frame::defaultTextSize.
	float        textSize;
	/// Reserved for future use. Set this to zero.
	uint32_t     reserved;
	/// UTF-8 bytes to draw. A trailing null is not required. This pointer can be null when textLength is zero.
	const char*  text;
	/// Number of text bytes to read. The maximum is MaxTextBytes (4,096 bytes).
	uint32_t     textLength;
	/// Reserved for future use. Set this to zero.
	uint32_t     reserved2;
};

/// Describes the text that the plugin passes to measureText.
/// @origin d2rloader
/// @since 0.3.0
struct MeasureTextRequest {
	/// The request size in bytes. Set this to MeasureTextRequestSize.
	uint32_t     structSize;
	/// Text measurement flags. Set this to zero in version 1.
	uint32_t     flags;
	/// The canvas from the frame callback that measures the text.
	CanvasHandle canvas;
	/// Size to measure in pixels. It must be finite and between 0 and 512, inclusive.
	/// Zero uses the default text size of the current frame.
	float        textSize;
	/// Reserved for future use. Set this to zero.
	uint32_t     reserved;
	/// UTF-8 bytes to measure. The buffer needs no trailing null. It can be null when textLength is zero.
	const char*  text;
	/// Length of the text to measure in bytes. Do not exceed MaxTextBytes (4,096 bytes).
	uint32_t     textLength;
	/// Reserved for future use. Set this to zero.
	uint32_t     reserved2;
};

/// Holds the dimensions that D2RLoader returns from measureText. The plugin sets structSize and flags before the call.
/// @origin d2rloader
/// @since 0.3.0
struct TextMetrics {
	/// Set this byte count to TextMetricsSize before the call. D2RLoader writes TextMetricsSize on success.
	uint32_t structSize;
	/// Text metrics flags. Set this to zero. D2RLoader writes zero on success.
	uint32_t flags;
	/// Measured width in pixels. Empty text has zero width.
	float    width;
	/// Measured height in pixels. Empty text has the height of one line at the selected size.
	float    height;
};

/// Describes the clip rectangle that the plugin passes to pushClip.
///
/// A clip limits later drawing in the same callback. Match each push with a pop to restore the previous clip.
/// D2RLoader restores any clips still on the stack when the callback ends.
/// @origin d2rloader
/// @since 0.3.0
struct ClipRequest {
	/// The request size in bytes. Set this to ClipRequestSize.
	uint32_t     structSize;
	/// Clip flags. Set this to zero in version 1.
	uint32_t     flags;
	/// The canvas from the frame callback that sets the clip.
	CanvasHandle canvas;
	/// Bounds to intersect with the current clip, in overlay coordinates.
	Rect         rect;
};

inline constexpr uint32_t FrameSize                             = static_cast<uint32_t>(sizeof(Frame));
inline constexpr uint32_t FrameRequiredSize                     = FrameSize;
inline constexpr uint32_t CallbackRegistrationSize              = static_cast<uint32_t>(sizeof(CallbackRegistration));
inline constexpr uint32_t CallbackRegistrationRequiredSize      = CallbackRegistrationSize;
inline constexpr uint32_t FrameListenerRegistrationSize         = static_cast<uint32_t>(sizeof(FrameListenerRegistration));
inline constexpr uint32_t FrameListenerRegistrationRequiredSize = offsetof(FrameListenerRegistration, userData) + sizeof(FrameListenerRegistration::userData);
inline constexpr uint32_t MetricsSize                           = static_cast<uint32_t>(sizeof(Metrics));
inline constexpr uint32_t MetricsRequiredSize                   = MetricsSize;
inline constexpr uint32_t LineRequestSize                       = static_cast<uint32_t>(sizeof(LineRequest));
inline constexpr uint32_t LineRequestRequiredSize               = LineRequestSize;
inline constexpr uint32_t RectangleRequestSize                  = static_cast<uint32_t>(sizeof(RectangleRequest));
inline constexpr uint32_t RectangleRequestRequiredSize          = RectangleRequestSize;
inline constexpr uint32_t FilledRectangleRequestSize            = static_cast<uint32_t>(sizeof(FilledRectangleRequest));
inline constexpr uint32_t FilledRectangleRequestRequiredSize    = FilledRectangleRequestSize;
inline constexpr uint32_t TextRequestSize                       = static_cast<uint32_t>(sizeof(TextRequest));
inline constexpr uint32_t TextRequestRequiredSize               = TextRequestSize;
inline constexpr uint32_t MeasureTextRequestSize                = static_cast<uint32_t>(sizeof(MeasureTextRequest));
inline constexpr uint32_t MeasureTextRequestRequiredSize        = MeasureTextRequestSize;
inline constexpr uint32_t TextMetricsSize                       = static_cast<uint32_t>(sizeof(TextMetrics));
inline constexpr uint32_t TextMetricsRequiredSize               = TextMetricsSize;
inline constexpr uint32_t ClipRequestSize                       = static_cast<uint32_t>(sizeof(ClipRequest));
inline constexpr uint32_t ClipRequestRequiredSize               = ClipRequestSize;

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
using RegisterFrameListenerFn   = Result(__cdecl*)(const PluginContext* context, const FrameListenerRegistration* registration, ListenerHandle* handle) noexcept;
using UnregisterListenerFn      = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Phase) == sizeof(uint32_t));
static_assert(sizeof(FrameResult) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<FrameListenerRegistration> && std::is_trivially_copyable_v<FrameListenerRegistration>);
static_assert(FrameListenerRegistrationSize == 40);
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
	/// The callback runs on the render thread after the plugin becomes active. Higher priorities run first.
	/// Callbacks with equal priority run in registration order. D2RLoader removes the callback when the plugin unloads.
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
	/// Draws a line between two points on the overlay. Use the canvas of the current frame callback.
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
	/// Use the canvas of the current frame callback. A positive rounding value leaves the corners sharp.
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
	/// Use the canvas of the current frame callback. A positive rounding value leaves the corners sharp.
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
	/// Use the canvas of the current frame callback. Use a text size greater than zero and at most 512 pixels,
	/// or zero for the default size of the frame.
	/// @param context The plugin context.
	/// @param request Text and its position in pixels from the top-left corner.
	/// Each color channel must be from 0.0 to 1.0. Set structSize to TextRequestSize.
	/// Set flags, reserved, and reserved2 to zero.
	/// textLength counts up to 4,096 bytes. The text needs no trailing null byte.
	/// text can be null if textLength is zero.
	/// @retval Success D2RLoader accepted the text. Empty text draws nothing.
	/// @retval LimitReached textLength is greater than 4,096 bytes.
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
	/// Use the canvas of the current frame callback. Use a text size greater than zero and at most 512 pixels,
	/// or zero for the default size of the frame.
	/// @param context The plugin context.
	/// @param request Text and its size. Set structSize to MeasureTextRequestSize.
	/// Set flags, reserved, and reserved2 to zero. textLength counts up to 4,096 bytes.
	/// The text needs no trailing null byte. text can be null if textLength is zero.
	/// @param metrics Receives the width and height in pixels. Set structSize to TextMetricsSize and flags to zero.
	/// @retval Success metrics has the width and height. Empty text has zero width and the height of one line.
	/// @retval LimitReached textLength is greater than 4,096 bytes.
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
	/// Use the canvas of the current frame callback. Match each pushClip with a popClip.
	/// D2RLoader restores any clips left at the end of the callback, even when the callback fails.
	/// @param context The plugin context.
	/// @param request Clip rectangle edges in pixels from the top-left corner.
	/// Set structSize to ClipRequestSize and flags to zero.
	/// @retval Success D2RLoader applied the new clip.
	/// @retval LimitReached The callback already has 64 clips on its stack.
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
	/// Use the canvas of the current frame callback. Call popClip only after a successful pushClip.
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

	/// Registers a listener that can keep and display its drawing across frames.
	///
	/// Overlay callbacks and listeners share one order within a phase. Higher priorities run first.
	/// At equal priority, plugin load order comes first, then registration order within each plugin.
	/// Later drawing appears above earlier drawing. A listener registered during load starts when the plugin becomes active.
	/// @param context The plugin context.
	/// @param registration The listener to register. Set structSize to FrameListenerRegistrationSize and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener.
	/// @retval Unsupported The phase is not AfterGameUi, or flags or reserved is not zero.
	/// @retval InvalidArgument A required pointer or callback is null, or structSize is too small.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the request or writing the handle.
	/// @retval Unavailable D2RLoader could not store the listener.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::RegisterFrameListenerFn registerFrameListener;

	/// Removes an overlay listener and ends its kept drawing.
	///
	/// The call waits for this listener's callback on another thread to finish. A listener can remove itself without waiting.
	/// @param context The plugin context.
	/// @param handle The listener handle to remove.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound No current listener has this handle.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidListenerHandle.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not complete the removal.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::UnregisterListenerFn unregisterListener;
};

inline constexpr uint32_t OverlayServiceSize                          = static_cast<uint32_t>(sizeof(OverlayService));
inline constexpr uint32_t OverlayServiceRequiredSize                  = offsetof(OverlayService, popClip) + sizeof(OverlayService::popClip);
inline constexpr uint32_t OverlayServiceRegisterFrameListenerFieldEnd = offsetof(OverlayService, registerFrameListener) + sizeof(OverlayService::registerFrameListener);
inline constexpr uint32_t OverlayServiceUnregisterListenerFieldEnd    = offsetof(OverlayService, unregisterListener) + sizeof(OverlayService::unregisterListener);

inline auto HasOverlayServiceField(const OverlayService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == OverlayService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<OverlayService> && std::is_trivially_copyable_v<OverlayService>);
static_assert(offsetof(OverlayService, registerFrameListener) == 88);
static_assert(offsetof(OverlayService, unregisterListener) == 96);

}
