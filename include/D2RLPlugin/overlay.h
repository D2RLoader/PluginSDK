#pragma once

#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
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
	/// The call exceeds a limit on input, drawing, or resources. See the limits for the function.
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

/// Selects where a frame callback's drawing appears in the picture.
/// @origin d2rloader
/// @since 0.3.0
enum class Phase : uint32_t {
	/// Draws over the normal game UI. The legacy frame callback accepts only this phase.
	AfterGameUi  = 0,
	/// Draws over the world and under the game UI. Picture settings apply as they do to the world.
	/// Runs only when ViewFlags::EarlyPhasesAvailable is set for the current frame.
	/// @since 0.6.0
	BeforeGameUi = 1,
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
	/// The layer for the drawing. Use AfterGameUi or BeforeGameUi.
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

/// Identifies an image that the plugin created or loaded. Only that plugin can use or release it.
/// InvalidImageHandle identifies no image. Pass it to drawTriangles to draw without a texture.
/// @origin d2rloader
/// @since 0.6.0
using ImageHandle = uint64_t;

/// No image. Pass this to drawTriangles for untextured triangles.
/// @since 0.6.0
inline constexpr ImageHandle InvalidImageHandle = 0;

/// Describes the image that createImage copies into the overlay.
/// @origin d2rloader
/// @since 0.6.0
struct ImageDescription {
	/// Set this to ImageDescriptionSize.
	/// @since 0.6.0
	uint32_t       structSize;
	/// Set this to zero.
	/// @since 0.6.0
	uint32_t       flags;
	/// The image width, from 1 to 8,192 pixels.
	/// @since 0.6.0
	uint32_t       width;
	/// The image height, from 1 to 8,192 pixels.
	/// @since 0.6.0
	uint32_t       height;
	/// Top-down, straight-alpha RGBA8 bytes. Null creates a transparent black image.
	/// @since 0.6.0
	const uint8_t* pixels;
	/// Bytes per row. If pixels is non-null, this is at least width times four.
	/// @since 0.6.0
	uint32_t       pitch;
	/// Set this to zero.
	/// @since 0.6.0
	uint32_t       reserved;
};

/// Describes the frame that loadImage selected.
/// @origin d2rloader
/// @since 0.6.0
struct ImageInfo {
	/// Set this to ImageInfoSize before the call.
	/// @since 0.6.0
	uint32_t structSize;
	/// Set this to zero.
	/// @since 0.6.0
	uint32_t flags;
	/// The logical width of the selected frame in pixels.
	/// @since 0.6.0
	uint32_t width;
	/// The logical height of the selected frame in pixels.
	/// @since 0.6.0
	uint32_t height;
	/// Number of frames in the image, including the selected frame.
	/// @since 0.6.0
	uint32_t frameCount;
	/// Set this to zero.
	/// @since 0.6.0
	uint32_t reserved;
};

/// A rectangle in logical image pixels. Width and height must be nonzero.
/// @origin d2rloader
/// @since 0.6.0
struct ImageRect {
	/// The left edge measured from the left of the image or selected frame.
	/// @since 0.6.0
	uint32_t x;
	/// The top edge measured from the top of the image or selected frame.
	/// @since 0.6.0
	uint32_t y;
	/// The rectangle width in logical image pixels. It must be greater than zero.
	/// @since 0.6.0
	uint32_t width;
	/// The rectangle height in logical image pixels. It must be greater than zero.
	/// @since 0.6.0
	uint32_t height;
};

/// A triangle vertex in overlay coordinates.
/// @origin d2rloader
/// @since 0.6.0
struct Vertex {
	/// Position in client pixels, measured from the upper left.
	/// @since 0.6.0
	Point position;
	/// Texture coordinates normalized to the selected image frame.
	/// @since 0.6.0
	Point uv;
	/// Vertex color. Each channel must be from zero to one.
	/// @since 0.6.0
	Color color;
};

/// Identifies a font owned by the plugin that obtained it. Use releaseFont when the plugin no longer needs it.
/// InvalidFontHandle identifies no font.
/// @origin d2rloader
/// @since 0.6.0
using FontHandle = uint64_t;

/// No owned font.
/// @since 0.6.0
inline constexpr FontHandle InvalidFontHandle = 0;

/// Where D2RLoader finds the font.
/// @origin d2rloader
/// @since 0.6.0
enum class FontSource : uint32_t {
	/// A game font face, such as Exocet.
	/// @since 0.6.0
	GameFace     = 0,
	/// A font file resolved through the game file resolver.
	/// @since 0.6.0
	ResourceFile = 1,
	/// A font family installed in Windows.
	/// @since 0.6.0
	SystemFamily = 2,
};

/// Text alignment relative to the requested horizontal position.
/// @origin d2rloader
/// @since 0.6.0
enum class TextAlignment : uint32_t {
	/// Each line starts at the position.
	/// @since 0.6.0
	Left   = 0,
	/// Each line is centered on the position.
	/// @since 0.6.0
	Center = 1,
	/// Each line ends at the position.
	/// @since 0.6.0
	Right  = 2,
};

/// Options for an owned font.
/// @origin d2rloader
/// @since 0.6.0
enum class FontFlags : uint32_t {
	/// For missing glyphs, try the global face and then a system font.
	/// @since 0.6.0
	None       = 0,
	/// Use only the selected face.
	/// @since 0.6.0
	NoFallback = 1,
};

/// Options for text layout.
/// @origin d2rloader
/// @since 0.6.0
enum class TextStyleFlags : uint32_t {
	/// Treat text as ordinary UTF-8.
	/// @since 0.6.0
	None           = 0,
	/// Interpret the game's inline color codes.
	/// @since 0.6.0
	GameColorCodes = 1,
};

/// Bits in the field mask from getProfileTextStyle. Each bit shows that the profile sets that part of the style.
/// @origin d2rloader
/// @since 0.6.0
enum class ProfileTextFields : uint32_t {
	/// The profile specifies a font. getProfileTextStyle returns an owned font if the caller requests it.
	/// @since 0.6.0
	Font        = 1,
	/// The profile sets TextStyle::size.
	/// @since 0.6.0
	Size        = 2,
	/// The profile sets TextStyle::color.
	/// @since 0.6.0
	Color       = 4,
	/// The profile specifies an outline, described by outlineColor and outlineWidth.
	/// @since 0.6.0
	Outline     = 8,
	/// The profile specifies a shadow, described by shadowColor and shadowOffset.
	/// @since 0.6.0
	Shadow      = 16,
	/// The profile sets TextStyle::alignment.
	/// @since 0.6.0
	Alignment   = 32,
	/// The profile sets TextStyle::wrapWidth.
	/// @since 0.6.0
	WrapWidth   = 64,
	/// The profile sets TextStyle::lineSpacing.
	/// @since 0.6.0
	LineSpacing = 128,
	/// The profile sets TextStyle::flags.
	/// @since 0.6.0
	Flags       = 256,
};

/// Describes a font to load.
/// @origin d2rloader
/// @since 0.6.0
struct FontDescription {
	/// Set this to FontDescriptionSize.
	uint32_t    structSize;
	/// Controls use of fallback faces.
	FontFlags   flags;
	/// Specifies how to resolve name.
	FontSource  source;
	/// Set this to zero.
	uint32_t    reserved;
	/// A nonempty UTF-8 game face, data/ path, or system family name. Use at most 512 bytes before the terminating null.
	const char* name;
};

/// Layout and colors for styled text.
/// @origin d2rloader
/// @since 0.6.0
struct TextStyle {
	/// Set this to TextStyleSize.
	uint32_t       structSize;
	/// Controls interpretation of game color codes.
	TextStyleFlags flags;
	/// Text size in pixels, greater than zero and at most 512 when drawing or measuring.
	float          size;
	/// How each line aligns to the requested X position.
	TextAlignment  alignment;
	/// Text color with each channel from zero to one.
	Color          color;
	/// Outline color with each channel from zero to one.
	Color          outlineColor;
	/// Shadow color with each channel from zero to one.
	Color          shadowColor;
	/// Shadow displacement in pixels.
	Point          shadowOffset;
	/// Outline width in pixels. Zero disables the outline.
	float          outlineWidth;
	/// Wrap width in pixels. Zero disables wrapping.
	float          wrapWidth;
	/// Extra pixels between lines. Zero uses the font's line spacing.
	float          lineSpacing;
	/// Set this to zero.
	uint32_t       reserved;
};

inline constexpr uint32_t FrameSize                             = static_cast<uint32_t>(sizeof(Frame));
inline constexpr uint32_t FrameRequiredSize                     = FrameSize;
inline constexpr uint32_t CallbackRegistrationSize              = static_cast<uint32_t>(sizeof(CallbackRegistration));
inline constexpr uint32_t CallbackRegistrationRequiredSize      = CallbackRegistrationSize;
inline constexpr uint32_t FrameListenerRegistrationSize         = static_cast<uint32_t>(sizeof(FrameListenerRegistration));
inline constexpr uint32_t FrameListenerRegistrationRequiredSize = offsetof(FrameListenerRegistration, userData) + sizeof(FrameListenerRegistration::userData);
/// Graphics mode in the latest view sample.
/// @origin d2rloader
/// @since 0.6.0
enum class ViewMode : uint32_t {
	/// The game uses HD graphics.
	/// @since 0.6.0
	Hd      = 0,
	/// The game uses classic graphics.
	/// @since 0.6.0
	Classic = 1,
};

/// Optional drawing capabilities of the sampled mode.
/// @origin d2rloader
/// @since 0.6.0
enum class ViewFlags : uint32_t {
	/// BeforeGameUi drawing is unavailable in this frame. AfterGameUi remains available.
	/// @since 0.6.0
	None                 = 0,
	/// BeforeGameUi drawing is available in this frame, in fully HD mode with an 8-bit UNORM world target.
	/// @since 0.6.0
	EarlyPhasesAvailable = 1,
};

/// Requests the origin or the point above a unit used for text placement.
/// @origin d2rloader
/// @since 0.6.0
enum class UnitAnchor : uint32_t {
	/// Project the unit's position. In classic mode this matches worldToScreen at that position.
	/// @since 0.6.0
	Origin = 0,
	/// Project the point above the unit. In classic mode, the game uses this point to place its text.
	/// Layout can move the text. Missiles and tiles have no classic Top anchor.
	/// @since 0.6.0
	Top    = 1,
};

/// Placement of the automap in client pixels.
/// @origin d2rloader
/// @since 0.6.0
enum class AutomapMode : uint32_t {
	/// The map uses the centered placement.
	/// @since 0.6.0
	Center = 0,
	/// The map uses the left placement.
	/// @since 0.6.0
	Left   = 1,
	/// The map uses the right placement.
	/// @since 0.6.0
	Right  = 2,
};

/// Bits that describe which values changed between view samples.
/// @origin d2rloader
/// @since 0.6.0
enum class ViewChange : uint32_t {
	/// The graphics mode changed.
	/// @since 0.6.0
	Mode       = 1,
	/// The client width or height changed.
	/// @since 0.6.0
	ClientSize = 2,
	/// The render width or height changed.
	/// @since 0.6.0
	RenderSize = 4,
	/// The game picture rectangle in client pixels changed.
	/// @since 0.6.0
	Picture    = 8,
	/// The window's DPI scale changed.
	/// @since 0.6.0
	Dpi        = 16,
	/// The ViewFlags bits changed.
	/// @since 0.6.0
	Flags      = 32,
};

/// A ground position in the local player's level, in subtiles.
/// @origin d2rloader
/// @since 0.6.0
struct WorldPosition {
	/// The x coordinate in subtiles.
	/// @since 0.6.0
	float x; // 0
	/// The y coordinate in subtiles.
	/// @since 0.6.0
	float y; // 4
};

/// A snapshot of the view. Client coordinates start at the top-left of the window client area.
/// @origin d2rloader
/// @since 0.6.0
struct ViewInfo {
	/// The size in bytes. Set this to ViewInfoSize before calling getViewInfo.
	/// @since 0.6.0
	uint32_t structSize; // 0
	/// Set this to zero before calling getViewInfo. The output contains the applicable ViewFlags bits.
	/// @since 0.6.0
	uint32_t flags; // 4
	/// The graphics mode at the time of the sample.
	/// @since 0.6.0
	ViewMode mode; // 8
	/// The width of the window's client area in pixels.
	/// @since 0.6.0
	uint32_t clientWidth; // 12
	/// The height of the window's client area in pixels.
	/// @since 0.6.0
	uint32_t clientHeight; // 16
	/// The width of the game render in pixels.
	/// @since 0.6.0
	uint32_t renderWidth; // 20
	/// The height of the game render in pixels.
	/// @since 0.6.0
	uint32_t renderHeight; // 24
	/// The window's DPI scale factor.
	/// @since 0.6.0
	float    dpiScale; // 28
	/// The rectangle that the game picture occupies, in client pixels.
	/// @since 0.6.0
	Rect     picture; // 32
	/// The frame number of this sample. A change to this field alone does not issue a view notice.
	/// @since 0.6.0
	uint64_t frameNumber; // 48
};

/// A view change notice. The event and its view are valid only during the call.
/// @origin d2rloader
/// @since 0.6.0
struct ViewChangedEvent {
	/// The size in bytes. D2RLoader sets this to ViewChangedEventSize.
	/// @since 0.6.0
	uint32_t       structSize; // 0
	/// D2RLoader sets this to zero. No event flags are defined.
	/// @since 0.6.0
	uint32_t       flags; // 4
	/// The handle of the listener that receives the notice.
	/// @since 0.6.0
	ListenerHandle listener; // 8
	/// The ViewChange bits for the values that changed since the previous sample.
	/// @since 0.6.0
	uint32_t       changes; // 16
	/// Reserved. D2RLoader sets this to zero.
	/// @since 0.6.0
	uint32_t       reserved; // 20
	/// The new view sample.
	/// @since 0.6.0
	ViewInfo       view; // 24
};

/// Receives a view change on the UI thread, after the new view is available.
///
/// The first view sample does not issue a notice. A change to the frame number alone does not issue a notice.
/// @param context The context of the plugin that registered the listener.
/// @param event The view change and new sample. Both are valid only during this call.
/// @param userData The pointer from ViewChangedListenerRegistration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using ViewChangedCallback = void(__cdecl*)(const PluginContext* context, const ViewChangedEvent* event, void* userData) noexcept;

/// Parameters for a listener that receives view changes.
/// @origin d2rloader
/// @since 0.6.0
struct ViewChangedListenerRegistration {
	/// The size in bytes. Set this to ViewChangedListenerRegistrationSize.
	/// @since 0.6.0
	uint32_t            structSize; // 0
	/// Set this to zero. No registration flags are defined.
	/// @since 0.6.0
	uint32_t            flags; // 4
	/// Higher priorities run first. Ties follow plugin load order, then registration order.
	/// @since 0.6.0
	int32_t             priority; // 8
	/// Set this to zero.
	/// @since 0.6.0
	uint32_t            reserved; // 12
	/// The function to call for a view change. It cannot be null.
	/// @since 0.6.0
	ViewChangedCallback callback; // 16
	/// Optional pointer. D2RLoader passes it to the callback unchanged and does not read through it.
	/// @since 0.6.0
	void*               userData; // 24
};

/// The automap placement and rectangle in client pixels. A hidden map has a zero rectangle.
/// @origin d2rloader
/// @since 0.6.0
struct AutomapInfo {
	/// The size in bytes. Set this to AutomapInfoSize before calling getAutomapInfo.
	/// @since 0.6.0
	uint32_t    structSize; // 0
	/// Set this to zero before calling getAutomapInfo. No flags are defined.
	/// @since 0.6.0
	uint32_t    flags; // 4
	/// The effective map placement after the game adjusts for side panels.
	/// @since 0.6.0
	AutomapMode mode; // 8
	/// One when the map is visible, zero when it is hidden.
	/// @since 0.6.0
	uint32_t    shown; // 12
	/// The automap clip rectangle in client pixels. All edges are zero when the map is hidden.
	/// @since 0.6.0
	Rect        rectangle; // 16
};

inline constexpr uint32_t MetricsSize                                 = static_cast<uint32_t>(sizeof(Metrics));
inline constexpr uint32_t MetricsRequiredSize                         = MetricsSize;
inline constexpr uint32_t LineRequestSize                             = static_cast<uint32_t>(sizeof(LineRequest));
inline constexpr uint32_t LineRequestRequiredSize                     = LineRequestSize;
inline constexpr uint32_t RectangleRequestSize                        = static_cast<uint32_t>(sizeof(RectangleRequest));
inline constexpr uint32_t RectangleRequestRequiredSize                = RectangleRequestSize;
inline constexpr uint32_t FilledRectangleRequestSize                  = static_cast<uint32_t>(sizeof(FilledRectangleRequest));
inline constexpr uint32_t FilledRectangleRequestRequiredSize          = FilledRectangleRequestSize;
inline constexpr uint32_t TextRequestSize                             = static_cast<uint32_t>(sizeof(TextRequest));
inline constexpr uint32_t TextRequestRequiredSize                     = TextRequestSize;
inline constexpr uint32_t MeasureTextRequestSize                      = static_cast<uint32_t>(sizeof(MeasureTextRequest));
inline constexpr uint32_t MeasureTextRequestRequiredSize              = MeasureTextRequestSize;
inline constexpr uint32_t TextMetricsSize                             = static_cast<uint32_t>(sizeof(TextMetrics));
inline constexpr uint32_t TextMetricsRequiredSize                     = TextMetricsSize;
inline constexpr uint32_t ClipRequestSize                             = static_cast<uint32_t>(sizeof(ClipRequest));
inline constexpr uint32_t ClipRequestRequiredSize                     = ClipRequestSize;
inline constexpr uint32_t ImageDescriptionSize                        = static_cast<uint32_t>(sizeof(ImageDescription));
inline constexpr uint32_t ImageDescriptionRequiredSize                = offsetof(ImageDescription, pitch) + sizeof(ImageDescription::pitch);
inline constexpr uint32_t ImageInfoSize                               = static_cast<uint32_t>(sizeof(ImageInfo));
inline constexpr uint32_t ImageInfoRequiredSize                       = offsetof(ImageInfo, frameCount) + sizeof(ImageInfo::frameCount);
inline constexpr uint32_t FontDescriptionSize                         = static_cast<uint32_t>(sizeof(FontDescription));
inline constexpr uint32_t FontDescriptionRequiredSize                 = offsetof(FontDescription, name) + sizeof(FontDescription::name);
inline constexpr uint32_t TextStyleSize                               = static_cast<uint32_t>(sizeof(TextStyle));
inline constexpr uint32_t TextStyleRequiredSize                       = offsetof(TextStyle, lineSpacing) + sizeof(TextStyle::lineSpacing);
inline constexpr uint32_t ViewInfoSize                                = static_cast<uint32_t>(sizeof(ViewInfo));
inline constexpr uint32_t ViewInfoRequiredSize                        = ViewInfoSize;
inline constexpr uint32_t ViewChangedEventSize                        = static_cast<uint32_t>(sizeof(ViewChangedEvent));
inline constexpr uint32_t ViewChangedListenerRegistrationSize         = static_cast<uint32_t>(sizeof(ViewChangedListenerRegistration));
inline constexpr uint32_t ViewChangedListenerRegistrationRequiredSize = ViewChangedListenerRegistrationSize;
inline constexpr uint32_t AutomapInfoSize                             = static_cast<uint32_t>(sizeof(AutomapInfo));
inline constexpr uint32_t AutomapInfoRequiredSize                     = AutomapInfoSize;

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
using CreateImageFn             = Result(__cdecl*)(const PluginContext* context, const ImageDescription* description, ImageHandle* handle) noexcept;
using LoadImageFn               = Result(__cdecl*)(const PluginContext* context, const char* path, uint32_t frame, ImageHandle* handle, ImageInfo* info) noexcept;
using UpdateImageFn             = Result(__cdecl*)(const PluginContext* context, ImageHandle handle, const ImageRect* rectangle, const uint8_t* pixels, uint32_t pitch) noexcept;
using ReleaseImageFn            = Result(__cdecl*)(const PluginContext* context, ImageHandle handle) noexcept;
using DrawImageFn               = Result(__cdecl*)(const PluginContext* context, CanvasHandle canvas, ImageHandle image, const Rect* destination, const ImageRect* source, const Color* tint) noexcept;
using DrawTrianglesFn
    = Result(__cdecl*)(const PluginContext* context, CanvasHandle canvas, ImageHandle image, const Vertex* vertices, uint32_t vertexCount, const uint16_t* indices, uint32_t indexCount) noexcept;
using DrawPolylineFn     = Result(__cdecl*)(const PluginContext* context, CanvasHandle canvas, const Point* points, uint32_t pointCount, const Color* color, float thickness, bool closed) noexcept;
using DrawCircleFn       = Result(__cdecl*)(const PluginContext* context, CanvasHandle canvas, const Point* center, float radius, const Color* color, float thickness) noexcept;
using DrawFilledCircleFn = Result(__cdecl*)(const PluginContext* context, CanvasHandle canvas, const Point* center, float radius, const Color* color) noexcept;
using CreateFontFn       = Result(__cdecl*)(const PluginContext* context, const FontDescription* description, FontHandle* handle) noexcept;
using ReleaseFontFn      = Result(__cdecl*)(const PluginContext* context, FontHandle font) noexcept;
using DrawStyledTextFn
    = Result(__cdecl*)(const PluginContext* context, CanvasHandle canvas, FontHandle font, const char* text, uint32_t length, const Point* position, const TextStyle* style) noexcept;
using MeasureStyledTextFn           = Result(__cdecl*)(const PluginContext* context, FontHandle font, const char* text, uint32_t length, const TextStyle* style, Rect* bounds) noexcept;
using GetProfileTextStyleFn         = Result(__cdecl*)(const PluginContext* context, const char* name, FontHandle* font, TextStyle* style, uint32_t* fields) noexcept;
using GetViewInfoFn                 = Result(__cdecl*)(const PluginContext* context, ViewInfo* info) noexcept;
using RegisterViewChangedListenerFn = Result(__cdecl*)(const PluginContext* context, const ViewChangedListenerRegistration* registration, ListenerHandle* handle) noexcept;
using UnitToScreenFn                = Result(__cdecl*)(const PluginContext* context, UnitHandle unit, UnitAnchor anchor, Point* point, bool* visible) noexcept;
using WorldToScreenFn               = Result(__cdecl*)(const PluginContext* context, const WorldPosition* position, Point* point, bool* visible) noexcept;
using ScreenToWorldFn               = Result(__cdecl*)(const PluginContext* context, const Point* point, WorldPosition* position, bool* found) noexcept;
using GetAutomapInfoFn              = Result(__cdecl*)(const PluginContext* context, AutomapInfo* info) noexcept;
using WorldToAutomapFn              = Result(__cdecl*)(const PluginContext* context, const WorldPosition* position, Point* point, bool* visible) noexcept;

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
static_assert(std::is_standard_layout_v<ImageDescription> && std::is_trivially_copyable_v<ImageDescription>);
static_assert(std::is_standard_layout_v<ImageInfo> && std::is_trivially_copyable_v<ImageInfo>);
static_assert(std::is_standard_layout_v<ImageRect> && std::is_trivially_copyable_v<ImageRect>);
static_assert(std::is_standard_layout_v<Vertex> && std::is_trivially_copyable_v<Vertex>);
static_assert(ImageDescriptionSize == 32 && ImageDescriptionRequiredSize == 28);
static_assert(offsetof(ImageDescription, pixels) == 16);
static_assert(ImageInfoSize == 24 && ImageInfoRequiredSize == 20);
static_assert(sizeof(ImageRect) == 16);
static_assert(sizeof(Vertex) == 32 && offsetof(Vertex, color) == 16);
static_assert(std::is_standard_layout_v<FontDescription> && std::is_trivially_copyable_v<FontDescription>);
static_assert(std::is_standard_layout_v<TextStyle> && std::is_trivially_copyable_v<TextStyle>);
static_assert(FontDescriptionSize == 24 && FontDescriptionRequiredSize == 24);
static_assert(offsetof(FontDescription, name) == 16);
static_assert(TextStyleSize == 88 && TextStyleRequiredSize == 84);
static_assert(offsetof(TextStyle, color) == 16 && offsetof(TextStyle, shadowOffset) == 64);
static_assert(std::is_standard_layout_v<WorldPosition> && std::is_trivially_copyable_v<WorldPosition>);
static_assert(std::is_standard_layout_v<ViewInfo> && std::is_trivially_copyable_v<ViewInfo>);
static_assert(std::is_standard_layout_v<ViewChangedEvent> && std::is_trivially_copyable_v<ViewChangedEvent>);
static_assert(std::is_standard_layout_v<ViewChangedListenerRegistration> && std::is_trivially_copyable_v<ViewChangedListenerRegistration>);
static_assert(std::is_standard_layout_v<AutomapInfo> && std::is_trivially_copyable_v<AutomapInfo>);
static_assert(sizeof(WorldPosition) == 8);
static_assert(ViewInfoSize == 56 && offsetof(ViewInfo, frameNumber) == 48);
static_assert(ViewChangedEventSize == 80 && offsetof(ViewChangedEvent, view) == 24);
static_assert(ViewChangedListenerRegistrationSize == 32 && offsetof(ViewChangedListenerRegistration, callback) == 16);
static_assert(AutomapInfoSize == 32 && offsetof(AutomapInfo, rectangle) == 16);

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
	/// Draws a rectangle outline.
	///
	/// Use the canvas of the current frame callback. A positive rounding value rounds all four corners.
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
	/// Draws a filled rectangle.
	///
	/// Use the canvas of the current frame callback. A positive rounding value rounds all four corners.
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
	/// D2RLoader calls eligible listeners once per frame after the game prepares it, subject to the listener interval.
	/// The phase selects the layer of the drawing. A listener must not depend on a call before the game UI code.
	/// D2RLoader first calls BeforeGameUi listeners, then legacy callbacks and AfterGameUi listeners, then render listeners
	/// during recording. Within a phase, drawing shares one order by descending priority, plugin load order, and
	/// registration order. Later drawing in that order appears above earlier drawing.
	/// A listener registered during load starts when the plugin becomes active.
	/// @param context The plugin context.
	/// @param registration The listener to register. Set structSize to FrameListenerRegistrationSize and reserved to zero.
	/// @param handle Receives the listener handle on success.
	/// @retval Success D2RLoader registered the listener.
	/// @retval Unsupported The phase is not AfterGameUi or BeforeGameUi, or flags or reserved is not zero.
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

	/// Removes a frame or view listener. For a frame listener, this also ends its kept drawing.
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

	/// Creates an image from the plugin's pixels. The call copies the pixels before it returns.
	/// @param context The plugin context.
	/// @param description The dimensions and pixels. Null pixels create a transparent black image.
	/// @param handle Receives the owned image handle on success.
	/// @retval Success The image is ready to draw.
	/// @retval InvalidArgument A required pointer is null, the structure is too small, or the dimensions or pitch are invalid.
	/// @retval Unsupported flags or reserved is nonzero.
	/// @retval LimitReached The image exceeds the size limit, or the plugin reached 256 image handles or 256 MiB of pixels.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not store the image.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::CreateImageFn createImage;

	/// Loads a PNG or HD sprite through the game file resolver.
	/// @param context The plugin context.
	/// @param path A null-terminated data/ path. Mod replacements take precedence as in ResourceService::openGameFile.
	/// Classic palette files, such as .dc6, are unsupported.
	/// @param frame The zero-based sprite frame. Use zero for PNG.
	/// @param handle Receives the owned image handle on success.
	/// @param info Optional information about the selected frame.
	/// @retval Success The image is ready to draw.
	/// @retval InvalidArgument A required pointer is null, the path or info size is invalid, or the frame is out of range.
	/// @retval Unsupported The file format, info flags, or info reserved field is unsupported.
	/// @retval NotFound The resolver did not find the file.
	/// @retval LimitReached The image exceeds the size limit, or the plugin reached its image handle or pixel limit.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not read or store the image.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::LoadImageFn loadImage;

	/// Copies new pixels to an image from createImage. They are visible from the next frame.
	///
	/// D2RLoader copies the input rectangle first. During a frame, the first update of an image allocates a second
	/// image until the frame ends. Even a one-pixel update can copy the whole image (up to 256 MiB) while other
	/// image operations wait for the same lock. Later updates in that frame use the same copy. The copy does not
	/// count toward the image limit.
	/// @param context The plugin context.
	/// @param handle The image to update.
	/// @param rectangle The destination texel rectangle, or null for the whole image.
	/// @param pixels Top-down, straight-alpha RGBA8 bytes for the rectangle.
	/// @param pitch Bytes per row, at least the rectangle width times four.
	/// @retval Success D2RLoader accepted the update.
	/// @retval InvalidArgument A required pointer is null, the handle is zero, or the rectangle or pitch is invalid.
	/// @retval NotFound No live image has this handle.
	/// @retval OwnerMismatch The image belongs to another plugin instance.
	/// @retval Unsupported The image came from loadImage.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not prepare the update.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::UpdateImageFn updateImage;

	/// Releases an image. Kept drawing skips it after release. Already recorded frames can finish using it.
	/// @param context The plugin context.
	/// @param handle The image to release.
	/// @retval Success D2RLoader released the handle.
	/// @retval InvalidArgument context is null or the handle is zero.
	/// @retval NotFound No live image has this handle.
	/// @retval OwnerMismatch The image belongs to another plugin instance.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not release the image.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::ReleaseImageFn releaseImage;

	/// Draws an image from its selected frame into a rectangle on the current canvas.
	/// @param context The plugin context.
	/// @param canvas The current callback's canvas.
	/// @param image The owned image to draw.
	/// @param destination Bounds in client pixels.
	/// @param source Bounds in logical image pixels, or null for the entire frame.
	/// @param tint A color to multiply with the texels, or null for opaque white.
	/// @retval Success D2RLoader accepted the drawing.
	/// @retval InvalidArgument A required pointer or handle is missing, or the bounds or tint are invalid.
	/// @retval NotFound No live image has this handle.
	/// @retval OwnerMismatch The canvas or image belongs to another plugin instance.
	/// @retval StaleCanvas The canvas is from a different invocation.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not add the drawing.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	Overlay::DrawImageFn drawImage;

	/// Draws indexed triangles with interpolated color and an optional image.
	/// @param context The plugin context.
	/// @param canvas The current callback's canvas.
	/// @param image An owned image, or InvalidImageHandle for untextured drawing.
	/// @param vertices The vertex array. The call copies its contents.
	/// @param vertexCount Number of vertices, at most 65,536.
	/// @param indices The 16-bit index array, with each entry less than vertexCount. The call copies its contents.
	/// @param indexCount Number of indices, a positive multiple of three.
	/// @retval Success D2RLoader accepted the drawing.
	/// @retval InvalidArgument A required pointer or canvas is missing, or a vertex, index, or count is invalid.
	/// @retval LimitReached vertexCount exceeds 65,536, or this call alone needs more than 4,294,967,295 upload bytes
	/// including the projection, vertices, indices and alignment.
	/// @retval NotFound No live image has the specified nonzero handle.
	/// @retval OwnerMismatch The canvas or image belongs to another plugin instance.
	/// @retval StaleCanvas The canvas is from a different invocation.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not add the drawing.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	Overlay::DrawTrianglesFn drawTriangles;

	/// Draws connected line segments through the supplied points.
	/// @param context The plugin context.
	/// @param canvas The current callback's canvas.
	/// @param points An array of finite positions in client pixels.
	/// @param pointCount Number of points, from 2 to 65,536.
	/// @param color The line color, with each channel from zero to one.
	/// @param thickness Line width in pixels. It must be finite and positive.
	/// @param closed True connects the last point to the first.
	/// @retval Success D2RLoader accepted the drawing.
	/// @retval InvalidArgument A required pointer or canvas is missing, or the points, count, color, or width are invalid.
	/// @retval LimitReached pointCount exceeds 65,536.
	/// @retval OwnerMismatch The canvas belongs to another plugin instance.
	/// @retval StaleCanvas The canvas is from a different invocation.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not add the drawing.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	Overlay::DrawPolylineFn drawPolyline;

	/// Draws a circle outline around the given center.
	/// @param context The plugin context.
	/// @param canvas The current callback's canvas.
	/// @param center A finite position in client pixels.
	/// @param radius A finite, positive radius in pixels.
	/// @param color The line color, with each channel from zero to one.
	/// @param thickness Line width in pixels. It must be finite and positive.
	/// @retval Success D2RLoader accepted the drawing.
	/// @retval InvalidArgument A required pointer or canvas is missing, or a drawing parameter is invalid.
	/// @retval OwnerMismatch The canvas belongs to another plugin instance.
	/// @retval StaleCanvas The canvas is from a different invocation.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not add the drawing.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	Overlay::DrawCircleFn drawCircle;

	/// Draws a filled circle around the given center.
	/// @param context The plugin context.
	/// @param canvas The current callback's canvas.
	/// @param center A finite position in client pixels.
	/// @param radius A finite, positive radius in pixels.
	/// @param color The fill color, with each channel from zero to one.
	/// @retval Success D2RLoader accepted the drawing.
	/// @retval InvalidArgument A required pointer or canvas is missing, or a drawing parameter is invalid.
	/// @retval OwnerMismatch The canvas belongs to another plugin instance.
	/// @retval StaleCanvas The canvas is from a different invocation.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not add the drawing.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	Overlay::DrawFilledCircleFn drawFilledCircle;

	/// Creates an owned font from a game face, a game resource file, or a system family.
	///
	/// Reading a game face or resource file temporarily uses one of the plugin's 16 open game files. This also
	/// applies when D2RLoader needs to read the global face for a missing glyph. If the read fails temporarily,
	/// drawing and measurement return the error instead of caching a substitute. D2RLoader can retry the read for
	/// that font after one second, or use the face as soon as another font loads it.
	/// @param context The plugin context.
	/// @param description The font source, name, and fallback options.
	/// @param handle Receives a font handle to release with releaseFont.
	/// @retval Success D2RLoader created the font.
	/// @retval InvalidArgument A required pointer is null, the request is too small, or the name is invalid.
	/// @retval Unsupported A source, flag, reserved field, or font format is unsupported.
	/// @retval NotFound The named font or file does not exist.
	/// @retval LimitReached The plugin already owns 16 fonts, the font file exceeds 64 MiB, or the plugin already
	/// has 16 game files open when D2RLoader needs to open another one.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not load the font.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::CreateFontFn createFont;

	/// Releases an owned font. Kept drawing skips the text that uses it.
	/// @param context The plugin context.
	/// @param font The font handle to release.
	/// @retval Success D2RLoader released the handle.
	/// @retval InvalidArgument context is null or the handle is zero.
	/// @retval NotFound No live font has this handle.
	/// @retval OwnerMismatch The font belongs to another plugin instance.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not release the font.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::ReleaseFontFn releaseFont;

	/// Draws styled text on the current canvas.
	/// @param context The plugin context.
	/// @param canvas The current callback's canvas.
	/// @param font The plugin's font.
	/// @param text UTF-8 bytes. The buffer needs no trailing null and can be null if length is zero.
	/// @param length Number of bytes to read, at most 4,096.
	/// @param position The text origin in client pixels. Alignment positions each line relative to its X coordinate.
	/// @param style The text size, layout, colors, and effects.
	/// @retval Success D2RLoader accepted the text.
	/// @retval InvalidArgument A required pointer, handle, position, or style value is invalid.
	/// @retval LimitReached The text exceeds 4,096 bytes, the font has no room for another glyph or outline, or
	/// D2RLoader could not open the global face because the plugin had 16 game files open.
	/// @retval NotFound No live font has this handle.
	/// @retval Unsupported The style has an unsupported option or a nonzero reserved field.
	/// @retval OwnerMismatch The canvas or font belongs to another plugin instance.
	/// @retval StaleCanvas The canvas is from a different invocation.
	/// @retval WrongThread The call came from a different thread than the callback.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not lay out, rasterize, or add the text.
	/// @side client
	/// @thread callback
	/// @when active
	/// @since 0.6.0
	Overlay::DrawStyledTextFn drawStyledText;

	/// Measures the visible bounds of styled text, including its outline and shadow, without a canvas.
	/// @param context The plugin context.
	/// @param font The plugin's font.
	/// @param text UTF-8 bytes. The buffer needs no trailing null and can be null if length is zero.
	/// @param length Number of bytes to read, at most 4,096.
	/// @param style The same layout and effects as drawStyledText.
	/// @param bounds Receives bounds in pixels relative to the draw position.
	/// @retval Success D2RLoader wrote the bounds.
	/// @retval InvalidArgument A required pointer, handle, or style value is invalid.
	/// @retval LimitReached The text exceeds 4,096 bytes, the font has no room for another glyph or outline, or
	/// D2RLoader could not open the global face because the plugin had 16 game files open.
	/// @retval NotFound No live font has this handle.
	/// @retval Unsupported The style has an unsupported option or a nonzero reserved field.
	/// @retval OwnerMismatch The font belongs to another plugin instance.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not lay out or rasterize the text.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Overlay::MeasureStyledTextFn measureStyledText;

	/// Reads a named text style from the active layout profile. Read it again after the view mode changes.
	/// @param context The plugin context.
	/// @param name A nonempty UTF-8 style name without the leading $. Use at most 512 bytes before the terminating null.
	/// @param font Optional output for an owned font when the profile sets Font. Otherwise receives InvalidFontHandle.
	/// @param style Required style output. Set structSize to TextStyleSize, flags to None, and reserved to zero before the call.
	/// @param fields Required output mask of ProfileTextFields bits. An omitted field in style remains zero.
	/// @retval Success D2RLoader wrote the fields that the profile sets.
	/// @retval InvalidArgument A required pointer is null, the output is too small, or the name is invalid.
	/// @retval LimitReached D2RLoader needs to create a requested font and the file exceeds 64 MiB, the plugin
	/// already owns 16 fonts, or the plugin already has 16 game files open.
	/// @retval NotReady The game has no active profile.
	/// @retval NotFound The profile has no style with that name, or D2RLoader could not find the requested font.
	/// @retval Unsupported The output flags or reserved value, or a profile field, is unsupported.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not resolve the style or load the font.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Overlay::GetProfileTextStyleFn getProfileTextStyle;

	/// Copies the latest view sample. A frame listener always has a sample.
	/// @param context The plugin context.
	/// @param info Receives the view. Set structSize to ViewInfoSize and flags to zero before the call.
	/// @retval Success D2RLoader wrote the view.
	/// @retval InvalidArgument A required pointer is null or the output is too small.
	/// @retval Unsupported The input flags are nonzero.
	/// @retval NotReady No view sample is available yet.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not copy the view.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::GetViewInfoFn getViewInfo;

	/// Registers a view listener. The first sample and frame number changes do not issue notices.
	/// @param context The plugin context.
	/// @param registration The callback, priority, and data. D2RLoader copies the registration.
	/// @param handle Receives the listener handle for unregisterListener.
	/// @retval Success D2RLoader registered the listener.
	/// @retval InvalidArgument A required pointer or the callback is null, or the registration is too small.
	/// @retval Unsupported The flags or reserved field is nonzero.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not register the listener.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Overlay::RegisterViewChangedListenerFn registerViewChangedListener;

	/// Projects a client unit into client pixels.
	/// @param context The plugin context.
	/// @param unit A handle to the unit in the local player's level.
	/// @param anchor Origin, or Top. In classic mode, Top is the initial point for the game's text. Layout can move that text.
	/// @param point Receives the projected point, or zero when there is no projection.
	/// @param visible Receives whether the point is inside the game picture.
	/// @retval Success D2RLoader wrote the result.
	/// @retval InvalidArgument A required pointer is null or the handle is zero.
	/// @retval Unsupported The anchor is unknown, or the unit has no classic Top anchor.
	/// @retval NotReady The client has no active level or view.
	/// @retval NotFound The handle no longer resolves to a unit in the level.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not project the unit.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Overlay::UnitToScreenFn unitToScreen;

	/// Projects a ground position in the local player's level into client pixels.
	/// @param context The plugin context.
	/// @param position The ground position in subtiles.
	/// @param point Receives the projected point, or zero when there is no projection.
	/// @param visible Receives whether the point is inside the game picture.
	/// @retval Success D2RLoader wrote the result.
	/// @retval InvalidArgument A required pointer is null or a coordinate is not finite.
	/// @retval NotReady The client has no active level or view.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not project the position.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Overlay::WorldToScreenFn worldToScreen;

	/// Applies the game's click conversion and clamp to the supplied point without moving the pointer.
	/// @param context The plugin context.
	/// @param point A point in client pixels.
	/// @param position Receives subtiles, or zero on a ray miss. A click uses the integer part of each coordinate.
	/// @param found Receives whether the conversion found a ground position.
	/// @retval Success D2RLoader wrote the result, including on a miss.
	/// @retval InvalidArgument A required pointer is null or a coordinate is invalid.
	/// @retval NotReady The client has no active level or view.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not convert the point.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Overlay::ScreenToWorldFn screenToWorld;

	/// Gives the current automap mode, visibility, and clip in client pixels.
	/// @param context The plugin context.
	/// @param info Receives the automap state. Set structSize to AutomapInfoSize and flags to zero before the call.
	/// @retval Success D2RLoader wrote the state. A hidden map has a zero rectangle.
	/// @retval InvalidArgument A required pointer is null or the output is too small.
	/// @retval Unsupported The input flags are nonzero.
	/// @retval NotReady The client has no active level or view.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not copy the state.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Overlay::GetAutomapInfoFn getAutomapInfo;

	/// Projects a ground position onto the automap in client pixels.
	/// @param context The plugin context.
	/// @param position The ground position in subtiles in the local player's level.
	/// @param point Receives the projected point. A hidden map gives zero.
	/// @param visible Receives whether the point is inside a visible map's clip.
	/// @retval Success D2RLoader wrote the result. A hidden map gives visible=false.
	/// @retval InvalidArgument A required pointer is null or a coordinate is invalid.
	/// @retval NotReady The client has no active level or view.
	/// @retval WrongThread The call came from outside the UI thread.
	/// @retval NotAuthoritative The process runs only the game host.
	/// @retval OwnerInactive D2RLoader could not obtain live access to the plugin.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @retval Unavailable D2RLoader could not project the position.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Overlay::WorldToAutomapFn worldToAutomap;
};

inline constexpr uint32_t OverlayServiceSize                                = static_cast<uint32_t>(sizeof(OverlayService));
inline constexpr uint32_t OverlayServiceRequiredSize                        = offsetof(OverlayService, popClip) + sizeof(OverlayService::popClip);
inline constexpr uint32_t OverlayServiceRegisterFrameListenerFieldEnd       = offsetof(OverlayService, registerFrameListener) + sizeof(OverlayService::registerFrameListener);
inline constexpr uint32_t OverlayServiceUnregisterListenerFieldEnd          = offsetof(OverlayService, unregisterListener) + sizeof(OverlayService::unregisterListener);
inline constexpr uint32_t OverlayServiceCreateImageFieldEnd                 = offsetof(OverlayService, createImage) + sizeof(OverlayService::createImage);
inline constexpr uint32_t OverlayServiceLoadImageFieldEnd                   = offsetof(OverlayService, loadImage) + sizeof(OverlayService::loadImage);
inline constexpr uint32_t OverlayServiceUpdateImageFieldEnd                 = offsetof(OverlayService, updateImage) + sizeof(OverlayService::updateImage);
inline constexpr uint32_t OverlayServiceReleaseImageFieldEnd                = offsetof(OverlayService, releaseImage) + sizeof(OverlayService::releaseImage);
inline constexpr uint32_t OverlayServiceDrawImageFieldEnd                   = offsetof(OverlayService, drawImage) + sizeof(OverlayService::drawImage);
inline constexpr uint32_t OverlayServiceDrawTrianglesFieldEnd               = offsetof(OverlayService, drawTriangles) + sizeof(OverlayService::drawTriangles);
inline constexpr uint32_t OverlayServiceDrawPolylineFieldEnd                = offsetof(OverlayService, drawPolyline) + sizeof(OverlayService::drawPolyline);
inline constexpr uint32_t OverlayServiceDrawCircleFieldEnd                  = offsetof(OverlayService, drawCircle) + sizeof(OverlayService::drawCircle);
inline constexpr uint32_t OverlayServiceDrawFilledCircleFieldEnd            = offsetof(OverlayService, drawFilledCircle) + sizeof(OverlayService::drawFilledCircle);
inline constexpr uint32_t OverlayServiceCreateFontFieldEnd                  = offsetof(OverlayService, createFont) + sizeof(OverlayService::createFont);
inline constexpr uint32_t OverlayServiceReleaseFontFieldEnd                 = offsetof(OverlayService, releaseFont) + sizeof(OverlayService::releaseFont);
inline constexpr uint32_t OverlayServiceDrawStyledTextFieldEnd              = offsetof(OverlayService, drawStyledText) + sizeof(OverlayService::drawStyledText);
inline constexpr uint32_t OverlayServiceMeasureStyledTextFieldEnd           = offsetof(OverlayService, measureStyledText) + sizeof(OverlayService::measureStyledText);
inline constexpr uint32_t OverlayServiceGetProfileTextStyleFieldEnd         = offsetof(OverlayService, getProfileTextStyle) + sizeof(OverlayService::getProfileTextStyle);
inline constexpr uint32_t OverlayServiceGetViewInfoFieldEnd                 = offsetof(OverlayService, getViewInfo) + sizeof(OverlayService::getViewInfo);
inline constexpr uint32_t OverlayServiceRegisterViewChangedListenerFieldEnd = offsetof(OverlayService, registerViewChangedListener) + sizeof(OverlayService::registerViewChangedListener);
inline constexpr uint32_t OverlayServiceUnitToScreenFieldEnd                = offsetof(OverlayService, unitToScreen) + sizeof(OverlayService::unitToScreen);
inline constexpr uint32_t OverlayServiceWorldToScreenFieldEnd               = offsetof(OverlayService, worldToScreen) + sizeof(OverlayService::worldToScreen);
inline constexpr uint32_t OverlayServiceScreenToWorldFieldEnd               = offsetof(OverlayService, screenToWorld) + sizeof(OverlayService::screenToWorld);
inline constexpr uint32_t OverlayServiceGetAutomapInfoFieldEnd              = offsetof(OverlayService, getAutomapInfo) + sizeof(OverlayService::getAutomapInfo);
inline constexpr uint32_t OverlayServiceWorldToAutomapFieldEnd              = offsetof(OverlayService, worldToAutomap) + sizeof(OverlayService::worldToAutomap);

inline auto HasOverlayServiceField(const OverlayService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == OverlayService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<OverlayService> && std::is_trivially_copyable_v<OverlayService>);
static_assert(offsetof(OverlayService, registerFrameListener) == 88);
static_assert(offsetof(OverlayService, unregisterListener) == 96);
static_assert(offsetof(OverlayService, createImage) == 104);
static_assert(offsetof(OverlayService, loadImage) == 112);
static_assert(offsetof(OverlayService, updateImage) == 120);
static_assert(offsetof(OverlayService, releaseImage) == 128);
static_assert(offsetof(OverlayService, drawImage) == 136);
static_assert(offsetof(OverlayService, drawTriangles) == 144);
static_assert(offsetof(OverlayService, drawPolyline) == 152);
static_assert(offsetof(OverlayService, drawCircle) == 160);
static_assert(offsetof(OverlayService, drawFilledCircle) == 168);
static_assert(offsetof(OverlayService, createFont) == 176);
static_assert(offsetof(OverlayService, releaseFont) == 184);
static_assert(offsetof(OverlayService, drawStyledText) == 192);
static_assert(offsetof(OverlayService, measureStyledText) == 200);
static_assert(offsetof(OverlayService, getProfileTextStyle) == 208);
static_assert(offsetof(OverlayService, getViewInfo) == 216);
static_assert(offsetof(OverlayService, registerViewChangedListener) == 224);
static_assert(offsetof(OverlayService, unitToScreen) == 232);
static_assert(offsetof(OverlayService, worldToScreen) == 240);
static_assert(offsetof(OverlayService, screenToWorld) == 248);
static_assert(offsetof(OverlayService, getAutomapInfo) == 256);
static_assert(offsetof(OverlayService, worldToAutomap) == 264);

}
