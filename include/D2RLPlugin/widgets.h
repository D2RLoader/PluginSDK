#pragma once

#include <D2RLPlugin/input.h>
#include <D2RLPlugin/item.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Widgets {

/// Identifies a widget path owned by the calling plugin. D2RLoader assigns the handle and resolves the path when a call
/// needs the widget. The handle survives closing and reopening the panel. InvalidHandle (zero) identifies no widget path.
///
/// Each distinct path uses one handle. A second lookup of the same path returns the same handle until the plugin releases
/// it. For example, a panel, a row in it, and a label in that row use three handles. A plugin can hold up to 16,384
/// handles at once. At the limit, findPanel and findWidget return Unavailable for a new path.
/// Call releaseHandle when the plugin no longer needs a handle. D2RLoader releases all handles of a plugin when it unloads.
/// @origin d2rloader
/// @since 0.2.0
using WidgetHandle = uint64_t;

inline constexpr WidgetHandle InvalidHandle = 0;

/// Reports the outcome of a WidgetService call. D2RLoader returns one of these values.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// The operation completed successfully.
	Success         = 0,
	/// An argument is missing, invalid, or outside the range accepted by the call.
	InvalidArgument = 1,
	/// The widget type, path depth, or requested options are not supported by the call.
	Unsupported     = 2,
	/// D2RLoader could not obtain required data or complete the operation, for example at the handle limit.
	Unavailable     = 3,
	/// D2RLoader could not find an object required by the operation, such as a widget or sprite.
	NotFound        = 4,
	/// The call did not come from the UI thread, or the current widget state prevents it.
	Busy            = 5,
	/// The plugin is not active or D2RLoader could not obtain access for it.
	OwnerInactive   = 6,
	/// The handle belongs to a different plugin instance.
	OwnerMismatch   = 7,
	/// The handle no longer has a table entry, or its path does not currently resolve to a widget.
	StaleHandle     = 8,
	/// D2RLoader caught a fault during the call, for example while reading or writing plugin memory.
	CallbackFault   = 9,
	/// The text output buffer is null or too small. The required byte count includes the trailing null byte.
	/// @since 0.3.0
	BufferTooSmall  = 10,
	/// The call did not come from the UI thread.
	/// @since 0.6.0
	WrongThread     = 11,
	/// The plugin reached a limit for this operation.
	/// @since 0.6.0
	LimitReached    = 12,
};

/// Holds a rectangle in coordinates local to the widget's parent. The plugin supplies a rectangle to set bounds or fit a
/// sprite. D2RLoader fills it when the plugin reads local widget bounds.
/// @origin d2rloader
/// @since 0.2.0
struct Rect {
	/// The horizontal position in the parent's local coordinates, before UI scaling.
	int32_t x;
	/// The vertical position in the parent's local coordinates, before UI scaling.
	int32_t y;
	/// The width before UI scaling. Use zero or greater for setWidgetRect, or 1 to 4,096 for setImageSprite.
	int32_t width;
	/// The height before UI scaling. Use zero or greater for setWidgetRect, or 1 to 4,096 for setImageSprite.
	int32_t height;
};

/// Holds the scaled bounds of a widget in native UI screen coordinates. D2RLoader fills this structure.
/// The coordinates include parent positions, anchors, and UI scaling.
/// @origin d2rloader
/// @since 0.4.0
struct ScreenRect {
	/// The horizontal position of the widget's left edge in native UI screen coordinates.
	float x;
	/// The vertical position of the widget's top edge in native UI screen coordinates.
	float y;
	/// The width after D2RLoader applies the widget's scale and the effective scale of its parent.
	float width;
	/// The height after D2RLoader applies the widget's scale and the effective scale of its parent.
	float height;
};

/// Holds the widget's own visibility, enabled state, and focus state. D2RLoader fills it in getWidgetState.
/// @origin d2rloader
/// @since 0.4.0
struct State {
	/// True if the native widget's visible flag is set. This does not check whether a parent is hidden.
	bool visible;
	/// True if the native widget's active flag is set. This does not check whether a parent is inactive.
	bool enabled;
	/// True if the widget itself is the active focus target of the root UI focus manager.
	bool focused;
};

/// Selects which native widget event message the plugin configures with setWidgetEventMessage.
/// @origin d2rloader
/// @since 0.4.0
enum class EventKind : uint32_t {
	/// Selects the click message of a ButtonWidget or a derived widget.
	Click           = 1,
	/// Selects the text update message of an InputTextBoxWidget or a derived widget.
	InputChanged    = 2,
	/// Selects the Return key message of an InputTextBoxWidget or a derived widget.
	InputReturn     = 3,
	/// Selects the selection update message of a DropdownListWidget or a derived widget.
	DropdownChanged = 4,
};

/// Describes a native UI message to broadcast. The plugin fills this structure, and D2RLoader copies its strings during
/// the call.
/// @origin d2rloader
/// @since 0.2.0
struct UiAction {
	/// The size of this structure in bytes. Set it to UiActionSize.
	uint32_t    structSize;
	/// Message options. Set this field to zero.
	uint32_t    flags;
	/// The message target. Supply a null-terminated name of 1 to 127 bytes.
	const char* target;
	/// The command for the target. Supply a null-terminated name of 1 to 127 bytes.
	const char* command;
	/// The optional text argument. Use null for no argument, or a null-terminated string of 0 to 4,095 bytes.
	const char* text;
};

inline constexpr uint32_t UiActionSize         = static_cast<uint32_t>(sizeof(UiAction));
inline constexpr uint32_t UiActionRequiredSize = UiActionSize;

inline constexpr uint32_t MaxFocusNameBytes = 128;
inline constexpr uint32_t FocusPresent      = 1U << 0;
inline constexpr uint32_t FocusItemSlot     = 1U << 1;

/// Holds one keyboard, controller, or pointer target. D2RLoader fills it for the calling plugin.
/// @origin d2rloader
/// @since 0.6.0
struct FocusEntry {
	/// The calling plugin's handle for the target path, or InvalidHandle if it has no handle for that path.
	WidgetHandle     widget;
	/// FocusPresent means the entry names a widget. FocusItemSlot means the widget is a grid, belt, or equipment slot.
	uint32_t         flags;
	uint32_t         reserved;
	/// The item in the cell or slot. InvalidUnitHandle if the cell is empty or the target is not an item slot.
	UnitHandle       item;
	/// The unit bound to the target grid or slot, or InvalidUnitHandle if there is no such owner.
	UnitHandle       owner;
	/// The panel name in UTF-8 with a terminating null byte.
	char             panelName[MaxFocusNameBytes];
	/// The path inside the panel in UTF-8 with a terminating null byte. A slash separates each name.
	char             widgetName[MaxFocusNameBytes];
	/// The place of the target cell or slot, even when it is empty. Unknown means no place is available.
	/// For a vendor grid the place names the vendor only, and item names the item or is InvalidUnitHandle for an empty cell.
	/// Use getContainerView for the vendor tab.
	/// For the trade partner's pane, the place names Trade and the player bound to the pane. Use item to identify the item.
	/// The pane has no addressable cell in ItemPlace. x and y are zero.
	/// A shared stash page that the item API cannot address has page set to UINT32_MAX.
	Items::ItemPlace place;
};

/// Holds the current focus and pointer target. D2RLoader fills it for the calling plugin.
/// @origin d2rloader
/// @since 0.6.0
struct UiFocus {
	/// Set this to the available size in bytes. D2RLoader replaces it with the size written.
	uint32_t   structSize;
	uint32_t   reserved;
	/// The keyboard or controller focus.
	FocusEntry focused;
	/// The control under the pointer.
	FocusEntry hovered;
};

inline constexpr uint32_t FocusChangedFocused = 1U << 0;
inline constexpr uint32_t FocusChangedHovered = 1U << 1;

/// Describes a focus change. D2RLoader fills it. The event and its focus copy are valid only during the callback.
/// @origin d2rloader
/// @since 0.6.0
struct UiFocusEvent {
	/// The number of bytes D2RLoader wrote.
	uint32_t       structSize;
	/// FocusChangedFocused and FocusChangedHovered identify the entries that changed.
	uint32_t       changed;
	/// The focus and pointer targets after the change.
	const UiFocus* focus;
};

/// Receives a focus or pointer change at a client UI update. A change of item cell or slot counts as a change.
/// @param context The context of the plugin that registered the listener.
/// @param event The change. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using UiFocusCallback = void(__cdecl*)(const PluginContext* context, const UiFocusEvent* event, void* userData) noexcept;

/// Describes a focus listener that the plugin registers. D2RLoader copies it before the call returns.
/// @origin d2rloader
/// @since 0.6.0
struct UiFocusListener {
	/// Set this to UiFocusListenerSize.
	uint32_t        structSize;
	/// Set this to zero.
	uint32_t        flags;
	/// Higher values run first. Equal values use plugin load order, then registration order.
	int32_t         priority;
	uint32_t        reserved;
	/// The function that receives a focus change.
	UiFocusCallback callback;
	/// The pointer to pass to the callback.
	void*           userData;
};

/// Identifies a registered focus listener. Zero identifies no registration.
/// @origin d2rloader
/// @since 0.6.0
using UiFocusListenerHandle = uint64_t;

inline constexpr uint32_t MaxWidgetTypeBytes = 64;
inline constexpr uint32_t MaxWidgetNameBytes = 128;

/// Identifies a widget and its parent. D2RLoader fills it for the calling plugin.
/// @origin d2rloader
/// @since 0.6.0
struct WidgetInfo {
	/// Set this to the available size in bytes for getWidgetInfo. D2RLoader replaces it with the size written.
	uint32_t     structSize;
	uint32_t     reserved;
	/// The handle of the widget. InvalidHandle for an unnamed widget.
	WidgetHandle widget;
	/// The handle of the parent. InvalidHandle for a panel of the root.
	WidgetHandle parent;
	/// The layout type name, for example ButtonWidget. An empty string if the type is unknown.
	char         typeName[MaxWidgetTypeBytes];
	/// The widget's own name. An empty string if it has no name.
	char         name[MaxWidgetNameBytes];
};

/// Tells D2RLoader whether to continue a child widget visit.
/// @origin d2rloader
/// @since 0.6.0
enum class Visit : uint32_t {
	/// Visits the next widget, if any.
	Continue = 0,
	/// Ends the visit successfully without visiting more widgets.
	Stop     = 1,
};

/// Receives one direct child of a widget or a panel of the root.
/// @param context The plugin context.
/// @param info Information about the widget. It is valid only during the call.
/// @param userData The pointer supplied to forEachChildWidget.
/// @retval Continue D2RLoader can visit the next widget.
/// @retval Stop D2RLoader ends the visit.
/// @side client
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using ChildWidgetCallback = Visit(__cdecl*)(const PluginContext* context, const WidgetInfo* info, void* userData) noexcept;

/// Holds the bounds that the game uses after it applies layout rules, including fit-to-parent. D2RLoader fills it.
/// @origin d2rloader
/// @since 0.6.0
struct LayoutRect {
	/// Set this to the available size in bytes. D2RLoader replaces it with the size written.
	uint32_t structSize;
	uint32_t reserved;
	/// The left edge in native UI screen coordinates.
	float    x;
	/// The top edge in native UI screen coordinates.
	float    y;
	/// The width in native UI screen coordinates.
	float    width;
	/// The height in native UI screen coordinates.
	float    height;
	/// The effective scale of the widget.
	float    scale;
	uint32_t reserved2;
};

/// Holds a position in native UI coordinates or overlay window pixels, as selected by the conversion function.
/// @origin d2rloader
/// @since 0.6.0
struct Point {
	/// The horizontal position.
	float x;
	/// The vertical position.
	float y;
};

inline constexpr uint32_t FocusEntrySize              = sizeof(FocusEntry);
inline constexpr uint32_t FocusEntryRequiredSize      = FocusEntrySize;
inline constexpr uint32_t UiFocusSize                 = sizeof(UiFocus);
inline constexpr uint32_t UiFocusRequiredSize         = UiFocusSize;
inline constexpr uint32_t UiFocusEventSize            = sizeof(UiFocusEvent);
inline constexpr uint32_t UiFocusEventRequiredSize    = UiFocusEventSize;
inline constexpr uint32_t UiFocusListenerSize         = sizeof(UiFocusListener);
inline constexpr uint32_t UiFocusListenerRequiredSize = UiFocusListenerSize;
inline constexpr uint32_t WidgetInfoSize              = sizeof(WidgetInfo);
inline constexpr uint32_t WidgetInfoRequiredSize      = WidgetInfoSize;
inline constexpr uint32_t LayoutRectSize              = sizeof(LayoutRect);
inline constexpr uint32_t LayoutRectRequiredSize      = LayoutRectSize;
inline constexpr uint32_t PointSize                   = sizeof(Point);
inline constexpr uint32_t PointRequiredSize           = PointSize;

static_assert(offsetof(FocusEntry, widget) == 0 && offsetof(FocusEntry, flags) == 8 && offsetof(FocusEntry, reserved) == 12);
static_assert(offsetof(FocusEntry, item) == 16 && offsetof(FocusEntry, owner) == 24);
static_assert(offsetof(FocusEntry, panelName) == 32 && offsetof(FocusEntry, widgetName) == 160);
static_assert(offsetof(FocusEntry, place) == 288 && sizeof(FocusEntry) == 336);
static_assert(offsetof(UiFocus, structSize) == 0 && offsetof(UiFocus, reserved) == 4);
static_assert(offsetof(UiFocus, focused) == 8 && offsetof(UiFocus, hovered) == 344 && sizeof(UiFocus) == 680);
static_assert(offsetof(UiFocusEvent, structSize) == 0 && offsetof(UiFocusEvent, changed) == 4);
static_assert(offsetof(UiFocusEvent, focus) == 8 && sizeof(UiFocusEvent) == 16);
static_assert(offsetof(UiFocusListener, structSize) == 0 && offsetof(UiFocusListener, flags) == 4 && offsetof(UiFocusListener, priority) == 8);
static_assert(offsetof(UiFocusListener, reserved) == 12 && offsetof(UiFocusListener, callback) == 16 && offsetof(UiFocusListener, userData) == 24 && sizeof(UiFocusListener) == 32);
static_assert(offsetof(WidgetInfo, structSize) == 0 && offsetof(WidgetInfo, reserved) == 4 && offsetof(WidgetInfo, widget) == 8);
static_assert(offsetof(WidgetInfo, parent) == 16 && offsetof(WidgetInfo, typeName) == 24 && offsetof(WidgetInfo, name) == 88 && sizeof(WidgetInfo) == 216);
static_assert(offsetof(LayoutRect, structSize) == 0 && offsetof(LayoutRect, reserved) == 4);
static_assert(offsetof(LayoutRect, x) == 8 && offsetof(LayoutRect, y) == 12 && offsetof(LayoutRect, width) == 16 && offsetof(LayoutRect, height) == 20);
static_assert(offsetof(LayoutRect, scale) == 24 && offsetof(LayoutRect, reserved2) == 28 && sizeof(LayoutRect) == 32);
static_assert(offsetof(Point, x) == 0 && offsetof(Point, y) == 4 && sizeof(Point) == 8);

/// Selects whether D2RLoader shows or removes an action prompt.
/// @origin d2rloader
/// @since 0.6.0
enum class ActionPromptFlag : uint32_t {
	/// Removes the prompt for the action.
	None = 0,
	/// Shows the prompt for the action when its controller binding is active.
	Show = 1,
};

/// Describes a prompt that the plugin adds to the controller button legend.
/// @origin d2rloader
/// @since 0.6.0
struct ActionPromptDescriptor {
	/// Set this to ActionPromptDescriptorSize.
	uint32_t    structSize;
	/// A mask of ActionPromptFlag bits.
	uint32_t    flags;
	/// The localized label key in the same format as NpcMenuEntryRegistration::labelKey. Required with Show.
	/// D2RLoader copies the key before the call returns.
	const char* labelKey;
	/// The width limit in layout pixels at the 1080p HD layout scale. Zero means no limit.
	/// D2RLoader shortens a longer label at a character boundary.
	uint32_t    maxWidth;
	/// Set this to zero.
	uint32_t    reserved;
};

inline constexpr uint32_t ActionPromptDescriptorSize = sizeof(ActionPromptDescriptor);
static_assert(std::is_standard_layout_v<ActionPromptDescriptor> && std::is_trivially_copyable_v<ActionPromptDescriptor>);
static_assert(offsetof(ActionPromptDescriptor, structSize) == 0 && offsetof(ActionPromptDescriptor, flags) == 4);
static_assert(offsetof(ActionPromptDescriptor, labelKey) == 8 && offsetof(ActionPromptDescriptor, maxWidth) == 16);
static_assert(offsetof(ActionPromptDescriptor, reserved) == 20 && sizeof(ActionPromptDescriptor) == 24);

/// D2RLoader samples a health or mana orb at the time of the call. The numbers follow the orb text rules
/// even when the label is hidden. All fills are fractions from zero to one before pixel rounding.
/// @origin d2rloader
/// @since 0.6.0
struct AttributeBallState {
	/// Set this to AttributeBallStateSize. On success D2RLoader writes the size it supplied.
	uint32_t structSize;
	/// The current level of the moving liquid edge.
	float    animatedFill;
	/// The last target of the animation, relative to the current maximum.
	float    targetFill;
	/// The top of the potion preview, or zero when hasPreview is false.
	float    previewFill;
	/// The animated whole points. A living player has at least one displayed life point.
	int32_t  displayedCurrent;
	/// The maximum in whole points.
	int32_t  displayedMaximum;
	/// True when the potion would draw at least one pixel above the liquid.
	bool     hasPreview;
	/// True when the health orb selects its poison color. Always false for mana.
	bool     poisonTint;
	uint8_t  reserved[2];
};

/// The plugin supplies RGB multipliers and HSV offsets for an HD image. Use one for each tint channel and zero for
/// each offset to show the original layout color. All values must be finite.
///
/// RGB multiplies the saved layout tint. Zero HSV offsets preserve the layout transform. Otherwise the supplied
/// offsets replace that transform and apply to the full color range.
/// @origin d2rloader
/// @since 0.6.0
struct ImageColor {
	/// Set this to ImageColorSize.
	uint32_t structSize;
	/// Red tint from zero to one.
	float    red;
	/// Green tint from zero to one.
	float    green;
	/// Blue tint from zero to one.
	float    blue;
	/// Hue offset from -1 to 1 in turns.
	float    hue;
	/// Saturation offset from -1 to 1.
	float    saturation;
	/// Value (brightness) offset from -1 to 1.
	float    value;
};

inline constexpr uint32_t AttributeBallStateSize         = sizeof(AttributeBallState);
inline constexpr uint32_t AttributeBallStateRequiredSize = AttributeBallStateSize;
inline constexpr uint32_t ImageColorSize                 = sizeof(ImageColor);
inline constexpr uint32_t ImageColorRequiredSize         = ImageColorSize;
static_assert(std::is_standard_layout_v<AttributeBallState> && std::is_trivially_copyable_v<AttributeBallState>);
static_assert(offsetof(AttributeBallState, structSize) == 0 && offsetof(AttributeBallState, animatedFill) == 4);
static_assert(offsetof(AttributeBallState, targetFill) == 8 && offsetof(AttributeBallState, previewFill) == 12);
static_assert(offsetof(AttributeBallState, displayedCurrent) == 16 && offsetof(AttributeBallState, displayedMaximum) == 20);
static_assert(offsetof(AttributeBallState, hasPreview) == 24 && offsetof(AttributeBallState, poisonTint) == 25);
static_assert(offsetof(AttributeBallState, reserved) == 26 && sizeof(AttributeBallState) == 28);
static_assert(std::is_standard_layout_v<ImageColor> && std::is_trivially_copyable_v<ImageColor>);
static_assert(offsetof(ImageColor, structSize) == 0 && offsetof(ImageColor, red) == 4);
static_assert(offsetof(ImageColor, green) == 8 && offsetof(ImageColor, blue) == 12);
static_assert(offsetof(ImageColor, hue) == 16 && offsetof(ImageColor, saturation) == 20);
static_assert(offsetof(ImageColor, value) == 24 && sizeof(ImageColor) == 28);

using FindPanelFn                 = Result(__cdecl*)(const PluginContext* context, const char* name, WidgetHandle* handle) noexcept;
using FindWidgetFn                = Result(__cdecl*)(const PluginContext* context, WidgetHandle parent, const char* name, WidgetHandle* handle) noexcept;
using GetWidgetRectFn             = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, Rect* rect) noexcept;
using SetWidgetVisibleFn          = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, bool visible) noexcept;
using SetWidgetEnabledFn          = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, bool enabled) noexcept;
using DispatchUiActionFn          = Result(__cdecl*)(const PluginContext* context, const UiAction* action) noexcept;
using GetInputTextFn              = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using SetTextFn                   = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, const char* text) noexcept;
using SetTooltipTextFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, const char* text) noexcept;
using SetImageSpriteFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, const char* filename, const Rect* box) noexcept;
using GetDropdownSelectionFn      = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, uint32_t* index) noexcept;
using SetDropdownUpdateMessageFn  = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, const char* target, const char* command) noexcept;
using GetWidgetStateFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, State* state) noexcept;
using GetTextFn                   = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using SetInputTextFn              = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, const char* text) noexcept;
using ClearInputTextFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle) noexcept;
using FocusWidgetFn               = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle) noexcept;
using SetWidgetRectFn             = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, const Rect* rect) noexcept;
using SetDropdownSelectionFn      = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, uint32_t index) noexcept;
using GetToggleStateFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, bool* toggled) noexcept;
using SetToggleStateFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, bool toggled) noexcept;
using GetSliderValueFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, int32_t* value) noexcept;
using SetSliderValueFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, int32_t value) noexcept;
using SetWidgetEventMessageFn     = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, EventKind event, const char* target, const char* command) noexcept;
using GetWidgetScreenRectFn       = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, ScreenRect* rect) noexcept;
using ReleaseHandleFn             = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle) noexcept;
using GetUiFocusFn                = Result(__cdecl*)(const PluginContext* context, UiFocus* focus) noexcept;
using RegisterUiFocusListenerFn   = Result(__cdecl*)(const PluginContext* context, const UiFocusListener* listener, UiFocusListenerHandle* handle) noexcept;
using UnregisterUiFocusListenerFn = Result(__cdecl*)(const PluginContext* context, UiFocusListenerHandle handle) noexcept;
using GetWidgetInfoFn             = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, WidgetInfo* info) noexcept;
using ForEachChildWidgetFn        = Result(__cdecl*)(const PluginContext* context, WidgetHandle parent, ChildWidgetCallback callback, void* userData, uint32_t* count) noexcept;
using GetWidgetLayoutRectFn       = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, LayoutRect* rect) noexcept;
using UiToOverlayPointFn          = Result(__cdecl*)(const PluginContext* context, const Point* in, Point* out) noexcept;
using OverlayToUiPointFn          = Result(__cdecl*)(const PluginContext* context, const Point* in, Point* out) noexcept;
using SetButtonFrameFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, uint32_t frame) noexcept;
using GetTabSelectionFn           = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, uint32_t* index) noexcept;
using SetTabSelectionFn           = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, uint32_t index) noexcept;
using AddChildLayoutFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle parent, const char* layoutId, const char* name, WidgetHandle* child) noexcept;
using RemoveChildLayoutFn         = Result(__cdecl*)(const PluginContext* context, WidgetHandle child) noexcept;
using GetSliderRangeFn            = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, int32_t* minimum, int32_t* maximum) noexcept;
using GetDropdownItemCountFn      = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, uint32_t* count) noexcept;
using ClearFocusFn                = Result(__cdecl*)(const PluginContext* context) noexcept;
using GetGlyphTextFn              = Result(__cdecl*)(const PluginContext* context, Input::ControllerButton button, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using SetActionPromptFn           = Result(__cdecl*)(const PluginContext* context, Input::ActionHandle action, const ActionPromptDescriptor* descriptor) noexcept;
using GetAttributeBallStateFn     = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, AttributeBallState* state) noexcept;
using SetImageColorFn             = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle, const ImageColor* color) noexcept;
using ResetImageColorFn           = Result(__cdecl*)(const PluginContext* context, WidgetHandle handle) noexcept;

// Use ThreadService::runOnUiThread for calls that require the UI thread.
// The comment on each WidgetService member
// describes that function. The reference pages are generated from those
// comments, see docs/generator/README.md.

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<Rect> && std::is_trivially_copyable_v<Rect>);
static_assert(std::is_standard_layout_v<State> && std::is_trivially_copyable_v<State>);
static_assert(std::is_standard_layout_v<UiAction> && std::is_trivially_copyable_v<UiAction>);
static_assert(sizeof(Rect) == 16);
static_assert(std::is_standard_layout_v<ScreenRect> && std::is_trivially_copyable_v<ScreenRect>);
static_assert(sizeof(ScreenRect) == 16);
static_assert(sizeof(State) == 3);
static_assert(sizeof(EventKind) == sizeof(uint32_t));
static_assert(sizeof(UiAction) == 32);

}

struct WidgetService {
	static constexpr ServiceId Id         = ServiceId::Widget;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Finds a panel by its name.
	/// @param context The plugin context.
	/// @param name The panel name.
	/// @param handle Receives the handle of the panel.
	/// @retval Success handle has the handle of the panel.
	/// @retval NotFound D2R has no panel with this name now.
	/// @retval InvalidArgument context, name, or handle is null, or name is empty or longer than 127 bytes.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable The plugin has the maximum number of handles, or D2RLoader could not save the handle.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Widgets::FindPanelFn findPanel;

	/// Finds a widget by its name. The search covers the widgets below the parent handle.
	/// @param context The plugin context.
	/// @param parent The handle of a panel or a widget to search below.
	/// @param name The widget name.
	/// @param handle Receives the handle of the widget.
	/// @retval Success handle has the handle of the widget.
	/// @retval NotFound The parent does not exist now, or no widget below it has this name.
	/// @retval Unsupported The parent is 32 levels below its panel. A handle cannot go deeper.
	/// @retval InvalidArgument context, name, or handle is null, parent is InvalidHandle, or name is empty or longer than
	/// 127 bytes.
	/// @retval StaleHandle The parent handle was released.
	/// @retval OwnerMismatch The parent handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable The plugin has the maximum number of handles, or D2RLoader could not save the handle.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Widgets::FindWidgetFn findWidget;

	/// Reads the bounds of a widget. The coordinates are local to the parent of the widget.
	/// @param context The plugin context.
	/// @param handle The widget.
	/// @param rect Receives the bounds.
	/// @retval Success rect has the bounds.
	/// @retval InvalidArgument context or rect is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Widgets::GetWidgetRectFn getWidgetRect;

	/// Shows or hides a widget.
	/// @param context The plugin context.
	/// @param handle The widget.
	/// @param visible True shows the widget.
	/// @retval Success The widget is shown or hidden.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable The widget has no native function for this change, or D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Widgets::SetWidgetVisibleFn setWidgetVisible;

	/// Enables or disables a widget.
	/// @param context The plugin context.
	/// @param handle The widget.
	/// @param enabled True enables the widget.
	/// @retval Success The widget is enabled or disabled.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable The widget has no native function for this change, or D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Widgets::SetWidgetEnabledFn setWidgetEnabled;

	/// Broadcasts a UI message. It has the same target, command, and text shape as a native panel message.
	/// @param context The plugin context.
	/// @param action The message. Set structSize to UiActionSize.
	/// @retval Success The message was sent.
	/// @retval Unsupported The flags of the action are not 0.
	/// @retval InvalidArgument context or action is null, structSize is too small, target or command is null, empty, or
	/// longer than 127 bytes, or text is longer than 4,095 bytes.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Widgets::DispatchUiActionFn dispatchUiAction;

	/// Copies the UTF-8 text of an InputTextBoxWidget or a derived widget, with the trailing null byte.
	///
	/// Pass a null or small buffer first to receive BufferTooSmall and the required byte count.
	/// @param context The plugin context.
	/// @param handle The input widget.
	/// @param output The buffer that receives the text.
	/// @param outputSize The size of the buffer in bytes.
	/// @param requiredSize Receives the required byte count. Can be null.
	/// @retval Success output has the text.
	/// @retval BufferTooSmall output is null, or outputSize is smaller than the required byte count. requiredSize has that
	/// count.
	/// @retval Unsupported The widget is not an InputTextBoxWidget or a derived widget.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read the text, for example because it is longer than 1,048,576 bytes, or
	/// D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.3.0
	Widgets::GetInputTextFn getInputText;

	/// Changes the label of a TextBoxWidget. It does not edit an input field.
	/// @param context The plugin context.
	/// @param handle The TextBoxWidget.
	/// @param text A null-terminated UTF-8 string of at most 4,095 bytes.
	/// @retval Success The label has the new text.
	/// @retval Unsupported The widget is not a TextBoxWidget, or it is an input box.
	/// @retval InvalidArgument context or text is null, handle is InvalidHandle, or text is longer than 4,095 bytes.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not change the label, or it could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetTextFn setText;

	/// Changes the hover text of a FocusableWidget, such as a button.
	///
	/// For a button, this sets both the enabled and the disabled hover text.
	/// @param context The plugin context.
	/// @param handle The FocusableWidget.
	/// @param text A null-terminated UTF-8 string of at most 16,383 bytes. Empty text clears the hover text.
	/// @retval Success The widget has the new hover text.
	/// @retval Unsupported The widget is not a FocusableWidget.
	/// @retval InvalidArgument context or text is null, handle is InvalidHandle, or text is longer than 16,383 bytes.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not change the hover text, or it could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetTooltipTextFn setTooltipText;

	/// Changes the sprite of an ImageWidget and fits it inside a box without a change of its proportions.
	/// @param context The plugin context.
	/// @param handle The ImageWidget.
	/// @param filename The sprite path without the .sprite suffix. An empty filename clears the image.
	/// @param box The box, in coordinates local to the parent of the image.
	/// @retval Success The image shows the sprite inside the box. With an empty filename, the image is clear.
	/// @retval NotFound D2R did not load the sprite, or the sprite has no size.
	/// @retval Unsupported The widget is not an ImageWidget.
	/// @retval InvalidArgument context, filename, or box is null, handle is InvalidHandle, filename is longer than 259
	/// bytes, the width or the height of the box is not in the range from 1 to 4,096, or the box does not fit in the 32-bit
	/// coordinate range.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not change the image, or it could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetImageSpriteFn setImageSprite;

	/// Reads the zero-based state index of a DropdownListWidget.
	///
	/// For the states ["All", "Unique"], a selection of "Unique" gives 1.
	/// @param context The plugin context.
	/// @param handle The DropdownListWidget.
	/// @param index Receives the state index.
	/// @retval Success index has the state index.
	/// @retval Unsupported The widget is not a DropdownListWidget.
	/// @retval InvalidArgument context or index is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable The dropdown has no valid states or no valid selection, or D2RLoader could not read its handle
	/// table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::GetDropdownSelectionFn getDropdownSelection;

	/// Connects a DropdownListWidget to a UI message listener.
	///
	/// Call it again after each open of the panel, and omit onUpdateMessage from the layout. The call accepts custom names
	/// without registering them with the layout parser. It does not change the selection or send a message.
	///
	/// The dropdown sends binary selection data, so UiMessageEvent::text is null. Read the selection with
	/// getDropdownSelection.
	/// @param context The plugin context.
	/// @param handle The DropdownListWidget.
	/// @param target The message target. A nonempty, null-terminated string of at most 127 bytes.
	/// @param command The message command. A nonempty, null-terminated string of at most 127 bytes.
	/// @retval Success The dropdown sends its update message to this target and command.
	/// @retval Unsupported The widget is not a DropdownListWidget.
	/// @retval InvalidArgument context, target, or command is null, handle is InvalidHandle, or target or command is empty
	/// or longer than 127 bytes.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetDropdownUpdateMessageFn setDropdownUpdateMessage;

	/// Reports the current visibility, active state, and keyboard focus of a widget.
	/// @param context The plugin context.
	/// @param handle The widget.
	/// @param state Receives the state.
	/// @retval Success state has the state.
	/// @retval InvalidArgument context or state is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::GetWidgetStateFn getWidgetState;

	/// Reads the label of a TextBoxWidget. It does not read an input box.
	/// @param context The plugin context.
	/// @param handle The TextBoxWidget.
	/// @param output The buffer that receives the text.
	/// @param outputSize The size of the buffer in bytes.
	/// @param requiredSize Receives the required byte count. Can be null.
	/// @retval Success output has the text.
	/// @retval BufferTooSmall output is null, or outputSize is smaller than the required byte count. requiredSize has that
	/// count.
	/// @retval Unsupported The widget is not a TextBoxWidget, or it is an input box.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read the text, for example because it is longer than 1,048,576 bytes, or
	/// D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::GetTextFn getText;

	/// Changes the text of an InputTextBoxWidget and sends its update message.
	///
	/// The call checks the length limit of the widget. The byte limit is conservative for text with multibyte
	/// UTF-8 characters.
	/// @param context The plugin context.
	/// @param handle The InputTextBoxWidget.
	/// @param text UTF-8 text of at most 4,095 bytes.
	/// @retval Success The input has the new text.
	/// @retval Unsupported The widget is not an InputTextBoxWidget or a derived widget.
	/// @retval InvalidArgument context or text is null, handle is InvalidHandle, or text is longer than 4,095 bytes or than
	/// the length limit of the widget.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetInputTextFn setInputText;

	/// Clears the text of an input widget and its autocomplete.
	/// @param context The plugin context.
	/// @param handle The input widget.
	/// @retval Success The text and the autocomplete of the input are empty.
	/// @retval Unsupported The widget is not an InputTextBoxWidget or a derived widget.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::ClearInputTextFn clearInputText;

	/// Gives the keyboard focus to a widget.
	///
	/// The call needs an open, active panel and a visible, active focusable widget in that panel.
	/// @param context The plugin context.
	/// @param handle The focusable widget.
	/// @retval Success The widget has the keyboard focus.
	/// @retval Unsupported The widget is not a FocusableWidget.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, its widget does not exist now, or the widget is not below its panel any
	/// more.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread, the panel is not visible and active, or the widget or one of
	/// its parents is hidden or inactive.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2R has no focus manager now, or D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::FocusWidgetFn focusWidget;

	/// Changes the local bounds of a widget through the native layout setters of D2R.
	/// @param context The plugin context.
	/// @param handle The widget.
	/// @param rect The new bounds, local to the parent of the widget.
	/// @retval Success The widget has the new bounds.
	/// @retval InvalidArgument context or rect is null, handle is InvalidHandle, or the width or the height is negative.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetWidgetRectFn setWidgetRect;

	/// Selects a state of a DropdownListWidget. The call does not send a UI message.
	/// @param context The plugin context.
	/// @param handle The DropdownListWidget.
	/// @param index The zero-based state index.
	/// @retval Success The dropdown has the new selection.
	/// @retval Unsupported The widget is not a DropdownListWidget.
	/// @retval InvalidArgument context is null, handle is InvalidHandle, or index is not below the number of states.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable The dropdown has no valid states, or D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetDropdownSelectionFn setDropdownSelection;

	/// Reads the state of a toggle widget.
	/// @param context The plugin context.
	/// @param handle The toggle widget.
	/// @param toggled Receives the state.
	/// @retval Success toggled has the state.
	/// @retval Unsupported The widget is not a ToggleButtonWidget.
	/// @retval InvalidArgument context or toggled is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::GetToggleStateFn getToggleState;

	/// Sets the state of a toggle widget. The call does not send a UI message.
	/// @param context The plugin context.
	/// @param handle The toggle widget.
	/// @param toggled The new state.
	/// @retval Success The toggle has the new state.
	/// @retval Unsupported The widget is not a ToggleButtonWidget.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetToggleStateFn setToggleState;

	/// Reads the value of a slider widget.
	/// @param context The plugin context.
	/// @param handle The slider widget.
	/// @param value Receives the value.
	/// @retval Success value has the value of the slider.
	/// @retval Unsupported The widget is not a SettingsSliderWidget.
	/// @retval InvalidArgument context or value is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::GetSliderValueFn getSliderValue;

	/// Sets the value of a slider widget. The call does not send a UI message.
	/// @param context The plugin context.
	/// @param handle The slider widget.
	/// @param value The new value. It must be in the range from the minimum to the maximum of the slider.
	/// @retval Success The slider has the new value.
	/// @retval Unsupported The widget is not a SettingsSliderWidget.
	/// @retval InvalidArgument context is null, handle is InvalidHandle, or value is outside the range of the slider.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable The minimum of the slider is above its maximum, or D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetSliderValueFn setSliderValue;

	/// Sets the target and command for a button click, an input change, an input Enter, or a dropdown change.
	///
	/// This call sends no message. It only sets the route that the widget uses when the event occurs later.
	/// Call it after each open of the panel. For these events, omit the matching message field from the layout
	/// and read the UiMessageEvent that results.
	/// @param context The plugin context.
	/// @param handle The widget.
	/// @param event The event to send.
	/// @param target The message target. A nonempty name of at most 127 bytes.
	/// @param command The message command. A nonempty name of at most 127 bytes.
	/// @retval Success The widget now sends the event to this target and command when the event occurs.
	/// @retval Unsupported The widget does not have this event. Click needs a ButtonWidget, InputChanged and InputReturn
	/// need an InputTextBoxWidget, and DropdownChanged needs a DropdownListWidget.
	/// @retval InvalidArgument context, target, or command is null, handle is InvalidHandle, target or command is empty or
	/// longer than 127 bytes, or event is not a value of EventKind.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::SetWidgetEventMessageFn setWidgetEventMessage;

	/// Reads the scaled bounds of a widget in native UI screen coordinates.
	///
	/// Use it to compare two widgets, also a hidden widget. Do not mix these bounds with local Rect values or with overlay
	/// canvas coordinates. For example, show a wider left panel only when its right edge stays left of the left edge of
	/// the inventory, with space between the two frames.
	/// @param context The plugin context.
	/// @param handle The widget.
	/// @param rect Receives the bounds.
	/// @retval Success rect has the bounds.
	/// @retval InvalidArgument context or rect is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle was released, or its widget does not exist now.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not compute the bounds, or it could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::GetWidgetScreenRectFn getWidgetScreenRect;

	/// Gives one handle back. The call does not change the widget.
	///
	/// After the call, the handle returns StaleHandle, and its value is never used again. A later lookup of the
	/// same path gives a new handle. Handles that the plugin found through the released handle continue to work.
	///
	/// For example, release the handles of list rows that the plugin removed from a layout.
	/// @param context The plugin context.
	/// @param handle The handle to release.
	/// @retval Success The handle is released.
	/// @retval InvalidArgument context is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle is not known. For example, the plugin released it before.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin is not active. It still loads, or it unloads.
	/// @retval Unavailable D2RLoader could not read its handle table.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example from a pointer that is not valid.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Widgets::ReleaseHandleFn releaseHandle;

	/// Reads the keyboard or controller focus and the target under the pointer.
	/// @param context The plugin context.
	/// @param focus Receives the focus copy. Set structSize to UiFocusSize.
	/// @retval Success focus contains the current targets.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument focus is null or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Widgets::GetUiFocusFn getUiFocus;

	/// Registers a listener for changes to the focus and pointer targets.
	/// The listener runs only on the UI thread.
	///
	/// Higher priorities run first. Equal priorities use plugin load order, then registration order within each plugin.
	/// D2RLoader removes the listener after three callback faults or when the plugin unloads.
	/// @param context The plugin context.
	/// @param listener The descriptor. Set structSize to UiFocusListenerSize and flags and reserved to zero.
	/// @param handle Receives the listener handle.
	/// @retval Success The listener is registered.
	/// @retval InvalidArgument An argument is missing, or the descriptor is invalid.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Widgets::RegisterUiFocusListenerFn registerUiFocusListener;

	/// Removes a focus listener that belongs to the calling plugin.
	/// A call from another thread than the UI thread waits until a running notice of the listener returns.
	/// @param context The plugin context.
	/// @param handle The listener handle.
	/// @retval Success The listener was removed.
	/// @retval InvalidArgument The handle is zero.
	/// @retval NotFound The listener no longer exists.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader caught an exception during removal or while waiting for a callback.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Widgets::UnregisterUiFocusListenerFn unregisterUiFocusListener;

	/// Reads a widget's name, layout type, and parent.
	/// @param context The plugin context.
	/// @param handle The widget handle.
	/// @param info Receives the widget information. Set structSize to WidgetInfoSize.
	/// @retval Success info contains the widget information.
	/// @retval Unsupported The parent cannot be addressed by an unambiguous named path.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument context or info is null, structSize is too small, or handle is InvalidHandle.
	/// @retval StaleHandle The handle no longer resolves to a widget.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader could not read the path or save the parent handle.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::GetWidgetInfoFn getWidgetInfo;

	/// Visits the direct children in their native order.
	/// @param context The plugin context.
	/// @param parent The widget handle, or InvalidHandle to visit the panels of the root.
	/// @param callback The function to call for each child.
	/// @param userData The pointer to pass to the callback.
	/// @param count Receives the number of children visited.
	/// @retval Success The visit ended, including a visit that returned Stop.
	/// @retval Unsupported A named path exceeds the path limits or does not identify one child.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument callback or count is null.
	/// @retval StaleHandle The parent handle no longer resolves to a widget.
	/// @retval OwnerMismatch The parent handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader could not prepare the visit.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::ForEachChildWidgetFn forEachChildWidget;

	/// Reads the widget bounds that the game uses, including fit-to-parent.
	/// @param context The plugin context.
	/// @param handle The widget handle.
	/// @param rect Receives the bounds and scale. Set structSize to LayoutRectSize.
	/// @retval Success rect contains the bounds and scale.
	/// @retval Unavailable D2RLoader could not resolve the handle or obtain usable widget bounds.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument context or rect is null, structSize is too small, or handle is InvalidHandle.
	/// @retval StaleHandle The handle no longer resolves to a widget.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::GetWidgetLayoutRectFn getWidgetLayoutRect;

	/// Converts a native UI point to overlay window pixels using the last UI update.
	/// @param context The plugin context.
	/// @param in The point in native UI screen coordinates.
	/// @param out Receives the point in overlay window pixels.
	/// @retval Success out contains the converted point.
	/// @retval InvalidArgument A point pointer is null or the input or result is not finite.
	/// @retval Unavailable No usable coordinate transform has been published.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Widgets::UiToOverlayPointFn uiToOverlayPoint;

	/// Converts an overlay point to native UI coordinates using the last UI update.
	/// @param context The plugin context.
	/// @param in The point in overlay window pixels.
	/// @param out Receives the point in native UI screen coordinates.
	/// @retval Success out contains the converted point.
	/// @retval InvalidArgument A point pointer is null or the input or result is not finite.
	/// @retval Unavailable No usable coordinate transform has been published.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Widgets::OverlayToUiPointFn overlayToUiPoint;

	/// Sets the normal sprite frame of a button and refreshes its appearance.
	/// @param context The plugin context.
	/// @param handle The button widget handle.
	/// @param frame The frame index, starting at zero. It must fit in a signed 32-bit integer.
	/// @retval Success The frame was set.
	/// @retval Unsupported The widget is not a button.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument context is null, the handle is invalid, or frame exceeds 2,147,483,647.
	/// @retval StaleHandle The handle no longer resolves to a widget.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not read the handle table.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::SetButtonFrameFn setButtonFrame;

	/// Reads the selection of a TabBarWidget.
	/// @param context The plugin context.
	/// @param handle The tab bar handle.
	/// @param index Receives the selected tab index, starting at zero.
	/// @retval Success index contains the current selection.
	/// @retval Unsupported The widget is not a tab bar.
	/// @retval Unavailable The selected index is outside the tab count or D2RLoader could not read the handle table.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument context or index is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle no longer resolves to a widget.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::GetTabSelectionFn getTabSelection;

	/// Selects a tab through the same game path as a click.
	/// @param context The plugin context.
	/// @param handle The tab bar handle.
	/// @param index The tab index, starting at zero.
	/// @retval Success The tab is selected.
	/// @retval Unsupported The widget is not a tab bar.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument context is null, the handle is invalid, or the tab index is invalid or unavailable.
	/// @retval StaleHandle The handle no longer resolves to a widget.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not read the handle table.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::SetTabSelectionFn setTabSelection;

	/// Loads a child widget tree and adds it to an open panel of the calling plugin.
	/// D2RLoader removes the child and its nested layouts when the panel closes or the plugin unloads.
	/// @param context The plugin context.
	/// @param parent A widget in an open panel of the calling plugin.
	/// @param layoutId The local layout ID. D2RLoader loads data/global/ui/layouts/<plugin-id>/<layoutId>hd.json.
	/// @param name The new root name. Use 1 to 64 ASCII letters, digits, hyphens, or underscores and no duplicate name.
	/// @param child Receives the new child handle.
	/// @retval Success child contains the handle of the attached widget.
	/// @retval LimitReached The plugin has 1,024 attached children.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument An argument is invalid, name is already in use under parent, or a widget with the same name
	/// comes earlier in the name search from the panel, so a handle could not find the child.
	/// @retval StaleHandle The parent handle no longer resolves to a widget.
	/// @retval OwnerMismatch The parent does not belong to an open panel of the calling plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader could not load or attach the child.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::AddChildLayoutFn addChildLayout;

	/// Removes a child that addChildLayout attached. Clears focus and the pointer target if they are inside the child.
	///
	/// The child is hidden and the handle is released at once. D2RLoader destroys the widgets at the next UI update,
	/// so a button of the child can remove the child from its own click message.
	/// @param context The plugin context.
	/// @param child The attached child handle.
	/// @retval Success The child was removed.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument child is InvalidHandle.
	/// @retval NotFound child does not identify an attached layout.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader could not read its records.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::RemoveChildLayoutFn removeChildLayout;

	/// Reads the inclusive limits of a slider.
	/// @param context The plugin context.
	/// @param handle The slider handle.
	/// @param minimum Receives the lowest value.
	/// @param maximum Receives the highest value.
	/// @retval Success minimum and maximum contain the range.
	/// @retval Unsupported The widget is not a slider.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument context or an output pointer is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle no longer resolves to a widget.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @retval Unavailable D2RLoader could not read the handle table.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::GetSliderRangeFn getSliderRange;

	/// Reads the number of items in a dropdown list.
	/// @param context The plugin context.
	/// @param handle The dropdown handle.
	/// @param count Receives the number of items.
	/// @retval Success count contains the number of items.
	/// @retval Unsupported The widget is not a dropdown list.
	/// @retval Unavailable The native count is out of range or D2RLoader could not read the handle table.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument context or count is null, or handle is InvalidHandle.
	/// @retval StaleHandle The handle no longer resolves to a widget.
	/// @retval OwnerMismatch The handle belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::GetDropdownItemCountFn getDropdownItemCount;

	/// Clears the keyboard or controller focus.
	/// @param context The plugin context.
	/// @retval Success There is no focused widget after the call.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval Unavailable The UI root has no focus manager or is not available.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::ClearFocusFn clearFocus;

	/// Writes UTF-8 text that game fonts draw as a controller button picture. The text stays the same when the device changes.
	/// @param context The plugin context.
	/// @param button One known controller button bit.
	/// @param output The buffer for the null-terminated text. Null queries the size only.
	/// @param outputSize The buffer size in bytes.
	/// @param requiredSize Receives the byte count including the null terminator on Success and BufferTooSmall. Can be null.
	/// @retval Success D2RLoader wrote the glyph text and its terminator.
	/// @retval Unsupported Classic graphics are active and draw no button picture.
	/// @retval NotFound The button has no glyph.
	/// @retval BufferTooSmall output is null or too small.
	/// @retval InvalidArgument button is not one known bit.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive context is null, or D2RLoader could not obtain access for the active plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	/// @origin d2rloader
	Widgets::GetGlyphTextFn getGlyphText;

	/// Adds, replaces, or removes the prompt for a plugin action in the controller button legend.
	///
	/// The legend shows the label and current controller binding while the controller and action context are active and
	/// the action has a controller binding. Binding changes appear on the next frame. Prompts also work in classic graphics.
	/// D2RLoader adds prompts after the stock entries, up to eight entries in the legend. A stock entry with the same
	/// button chord takes priority. D2RLoader skips an entry with the same glyph and text.
	/// The prompt goes away when the action is unregistered or the plugin unloads.
	/// @param context The plugin context.
	/// @param action The plugin's registered action.
	/// @param descriptor The prompt settings. Without Show, D2RLoader removes the prompt.
	/// @retval Success D2RLoader added, replaced, or removed the prompt. Removing an absent prompt also succeeds.
	/// @retval NotFound action does not identify a registered action.
	/// @retval OwnerMismatch The action belongs to a different plugin.
	/// @retval LimitReached The plugin has eight prompts or all plugins have 32 prompts in total.
	/// @retval InvalidArgument descriptor is null, structSize is too small, flags has unknown bits, reserved is not zero,
	/// or Show is set and labelKey is null or invalid.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive context is null, or D2RLoader could not obtain access for the active plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the call, for example while it read descriptor.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	/// @origin d2rloader
	Widgets::SetActionPromptFn setActionPrompt;

	/// Reads the health or mana orb without advancing its animation. This samples the current draw inputs,
	/// which can differ from the last frame on screen.
	/// @param context The plugin context.
	/// @param handle An AttributeBallWidget, for example HealthBall under HUDPanel.
	/// @param state Set structSize to AttributeBallStateSize. Receives the sample on success.
	/// @retval Success D2RLoader wrote the orb state.
	/// @retval Unsupported The widget is not a health or mana AttributeBallWidget.
	/// @retval Unavailable The player, animation, maximum or height is not ready, or the handle lookup failed.
	/// @retval InvalidArgument context or state is null, handle is zero, or structSize is too small.
	/// @retval StaleHandle The handle was released, is unknown or has no current widget.
	/// @retval OwnerMismatch The handle belongs to another plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for the active plugin.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval CallbackFault D2RLoader caught a fault reading the widget or accessing plugin memory.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::GetAttributeBallStateFn getAttributeBallState;

	/// Sets the tint and HSV offsets on an HD ImageWidget. This preserves the sprite, frame, size, alpha and transparency.
	///
	/// The first call saves the current layout color. Each adjustment starts from that color. Neutral settings
	/// keep the handle in control until resetImageColor or release. D2RLoader does not reapply the adjustment
	/// if the game changes the color or rebuilds the widget.
	/// @param context The plugin context.
	/// @param handle A plain ImageWidget outside the orb's own images.
	/// @param color The new color. D2RLoader copies it during the call.
	/// @retval Success The image now uses the supplied color.
	/// @retval Unsupported The renderer is not HD, the widget is not a supported image or another color mode takes priority.
	/// @retval Busy Another handle controls this image.
	/// @retval InvalidArgument context or color is null, handle is zero, structSize is too small or a channel is invalid.
	/// @retval StaleHandle The handle was released, is unknown or has no current widget.
	/// @retval OwnerMismatch The handle belongs to another plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for the active plugin.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval Unavailable D2RLoader could not look up the handle or save the original color.
	/// @retval CallbackFault D2RLoader caught a fault accessing the widget or plugin memory.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::SetImageColorFn setImageColor;

	/// Restores the layout color saved before the first setImageColor call, even after a switch to legacy graphics.
	/// Releasing the handle or unloading the plugin also requests restoration on the UI thread.
	/// @param context The plugin context.
	/// @param handle The same ImageWidget handle that set the color.
	/// @retval Success The image has its original color again.
	/// @retval NotFound This handle has no adjustment on the current image, or the game changed its color.
	/// @retval Unsupported The widget is not a supported ImageWidget.
	/// @retval InvalidArgument context is null or handle is zero.
	/// @retval StaleHandle The handle was released, is unknown or has no current widget.
	/// @retval OwnerMismatch The handle belongs to another plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for the active plugin.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval Unavailable D2RLoader could not look up the handle.
	/// @retval CallbackFault D2RLoader caught a fault accessing the widget.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Widgets::ResetImageColorFn resetImageColor;
};

inline constexpr uint32_t WidgetServiceSize                              = static_cast<uint32_t>(sizeof(WidgetService));
inline constexpr uint32_t WidgetServiceRequiredSize                      = static_cast<uint32_t>(offsetof(WidgetService, getInputText) + sizeof(Widgets::GetInputTextFn));
inline constexpr uint32_t WidgetServiceSetTextFieldEnd                   = static_cast<uint32_t>(offsetof(WidgetService, setText) + sizeof(Widgets::SetTextFn));
inline constexpr uint32_t WidgetServiceSetTooltipTextFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, setTooltipText) + sizeof(Widgets::SetTooltipTextFn));
inline constexpr uint32_t WidgetServiceSetImageSpriteFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, setImageSprite) + sizeof(Widgets::SetImageSpriteFn));
inline constexpr uint32_t WidgetServiceDropdownSelectionFieldEnd         = static_cast<uint32_t>(offsetof(WidgetService, getDropdownSelection) + sizeof(Widgets::GetDropdownSelectionFn));
inline constexpr uint32_t WidgetServiceSetDropdownUpdateMessageFieldEnd  = static_cast<uint32_t>(offsetof(WidgetService, setDropdownUpdateMessage) + sizeof(Widgets::SetDropdownUpdateMessageFn));
inline constexpr uint32_t WidgetServiceGetWidgetStateFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, getWidgetState) + sizeof(Widgets::GetWidgetStateFn));
inline constexpr uint32_t WidgetServiceGetTextFieldEnd                   = static_cast<uint32_t>(offsetof(WidgetService, getText) + sizeof(Widgets::GetTextFn));
inline constexpr uint32_t WidgetServiceSetInputTextFieldEnd              = static_cast<uint32_t>(offsetof(WidgetService, setInputText) + sizeof(Widgets::SetInputTextFn));
inline constexpr uint32_t WidgetServiceClearInputTextFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, clearInputText) + sizeof(Widgets::ClearInputTextFn));
inline constexpr uint32_t WidgetServiceFocusWidgetFieldEnd               = static_cast<uint32_t>(offsetof(WidgetService, focusWidget) + sizeof(Widgets::FocusWidgetFn));
inline constexpr uint32_t WidgetServiceSetWidgetRectFieldEnd             = static_cast<uint32_t>(offsetof(WidgetService, setWidgetRect) + sizeof(Widgets::SetWidgetRectFn));
inline constexpr uint32_t WidgetServiceSetDropdownSelectionFieldEnd      = static_cast<uint32_t>(offsetof(WidgetService, setDropdownSelection) + sizeof(Widgets::SetDropdownSelectionFn));
inline constexpr uint32_t WidgetServiceGetToggleStateFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, getToggleState) + sizeof(Widgets::GetToggleStateFn));
inline constexpr uint32_t WidgetServiceSetToggleStateFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, setToggleState) + sizeof(Widgets::SetToggleStateFn));
inline constexpr uint32_t WidgetServiceGetSliderValueFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, getSliderValue) + sizeof(Widgets::GetSliderValueFn));
inline constexpr uint32_t WidgetServiceSetSliderValueFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, setSliderValue) + sizeof(Widgets::SetSliderValueFn));
inline constexpr uint32_t WidgetServiceSetWidgetEventMessageFieldEnd     = static_cast<uint32_t>(offsetof(WidgetService, setWidgetEventMessage) + sizeof(Widgets::SetWidgetEventMessageFn));
inline constexpr uint32_t WidgetServiceGetWidgetScreenRectFieldEnd       = static_cast<uint32_t>(offsetof(WidgetService, getWidgetScreenRect) + sizeof(Widgets::GetWidgetScreenRectFn));
inline constexpr uint32_t WidgetServiceReleaseHandleFieldEnd             = static_cast<uint32_t>(offsetof(WidgetService, releaseHandle) + sizeof(Widgets::ReleaseHandleFn));
inline constexpr uint32_t WidgetServiceGetUiFocusFieldEnd                = static_cast<uint32_t>(offsetof(WidgetService, getUiFocus) + sizeof(Widgets::GetUiFocusFn));
inline constexpr uint32_t WidgetServiceRegisterUiFocusListenerFieldEnd   = static_cast<uint32_t>(offsetof(WidgetService, registerUiFocusListener) + sizeof(Widgets::RegisterUiFocusListenerFn));
inline constexpr uint32_t WidgetServiceUnregisterUiFocusListenerFieldEnd = static_cast<uint32_t>(offsetof(WidgetService, unregisterUiFocusListener) + sizeof(Widgets::UnregisterUiFocusListenerFn));
inline constexpr uint32_t WidgetServiceGetWidgetInfoFieldEnd             = static_cast<uint32_t>(offsetof(WidgetService, getWidgetInfo) + sizeof(Widgets::GetWidgetInfoFn));
inline constexpr uint32_t WidgetServiceForEachChildWidgetFieldEnd        = static_cast<uint32_t>(offsetof(WidgetService, forEachChildWidget) + sizeof(Widgets::ForEachChildWidgetFn));
inline constexpr uint32_t WidgetServiceGetWidgetLayoutRectFieldEnd       = static_cast<uint32_t>(offsetof(WidgetService, getWidgetLayoutRect) + sizeof(Widgets::GetWidgetLayoutRectFn));
inline constexpr uint32_t WidgetServiceUiToOverlayPointFieldEnd          = static_cast<uint32_t>(offsetof(WidgetService, uiToOverlayPoint) + sizeof(Widgets::UiToOverlayPointFn));
inline constexpr uint32_t WidgetServiceOverlayToUiPointFieldEnd          = static_cast<uint32_t>(offsetof(WidgetService, overlayToUiPoint) + sizeof(Widgets::OverlayToUiPointFn));
inline constexpr uint32_t WidgetServiceSetButtonFrameFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, setButtonFrame) + sizeof(Widgets::SetButtonFrameFn));
inline constexpr uint32_t WidgetServiceGetTabSelectionFieldEnd           = static_cast<uint32_t>(offsetof(WidgetService, getTabSelection) + sizeof(Widgets::GetTabSelectionFn));
inline constexpr uint32_t WidgetServiceSetTabSelectionFieldEnd           = static_cast<uint32_t>(offsetof(WidgetService, setTabSelection) + sizeof(Widgets::SetTabSelectionFn));
inline constexpr uint32_t WidgetServiceAddChildLayoutFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, addChildLayout) + sizeof(Widgets::AddChildLayoutFn));
inline constexpr uint32_t WidgetServiceRemoveChildLayoutFieldEnd         = static_cast<uint32_t>(offsetof(WidgetService, removeChildLayout) + sizeof(Widgets::RemoveChildLayoutFn));
inline constexpr uint32_t WidgetServiceGetSliderRangeFieldEnd            = static_cast<uint32_t>(offsetof(WidgetService, getSliderRange) + sizeof(Widgets::GetSliderRangeFn));
inline constexpr uint32_t WidgetServiceGetDropdownItemCountFieldEnd      = static_cast<uint32_t>(offsetof(WidgetService, getDropdownItemCount) + sizeof(Widgets::GetDropdownItemCountFn));
inline constexpr uint32_t WidgetServiceClearFocusFieldEnd                = static_cast<uint32_t>(offsetof(WidgetService, clearFocus) + sizeof(Widgets::ClearFocusFn));
inline constexpr uint32_t WidgetServiceGetGlyphTextFieldEnd              = static_cast<uint32_t>(offsetof(WidgetService, getGlyphText) + sizeof(Widgets::GetGlyphTextFn));
inline constexpr uint32_t WidgetServiceSetActionPromptFieldEnd           = static_cast<uint32_t>(offsetof(WidgetService, setActionPrompt) + sizeof(Widgets::SetActionPromptFn));
inline constexpr uint32_t WidgetServiceGetAttributeBallStateFieldEnd     = static_cast<uint32_t>(offsetof(WidgetService, getAttributeBallState) + sizeof(Widgets::GetAttributeBallStateFn));
inline constexpr uint32_t WidgetServiceSetImageColorFieldEnd             = static_cast<uint32_t>(offsetof(WidgetService, setImageColor) + sizeof(Widgets::SetImageColorFn));
inline constexpr uint32_t WidgetServiceResetImageColorFieldEnd           = static_cast<uint32_t>(offsetof(WidgetService, resetImageColor) + sizeof(Widgets::ResetImageColorFn));

inline auto HasWidgetServiceField(const WidgetService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == WidgetService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<WidgetService> && std::is_trivially_copyable_v<WidgetService>);
static_assert(offsetof(WidgetService, getInputText) == 56);
static_assert(offsetof(WidgetService, setText) == 64);
static_assert(offsetof(WidgetService, setTooltipText) == 72);
static_assert(offsetof(WidgetService, setImageSprite) == 80);
static_assert(offsetof(WidgetService, getDropdownSelection) == 88);
static_assert(offsetof(WidgetService, setDropdownUpdateMessage) == 96);
static_assert(offsetof(WidgetService, getWidgetScreenRect) == 200);
static_assert(offsetof(WidgetService, releaseHandle) == 208);
static_assert(WidgetServiceGetUiFocusFieldEnd == 224);
static_assert(WidgetServiceRegisterUiFocusListenerFieldEnd == 232);
static_assert(WidgetServiceUnregisterUiFocusListenerFieldEnd == 240);
static_assert(WidgetServiceGetWidgetInfoFieldEnd == 248);
static_assert(WidgetServiceForEachChildWidgetFieldEnd == 256);
static_assert(WidgetServiceGetWidgetLayoutRectFieldEnd == 264);
static_assert(WidgetServiceUiToOverlayPointFieldEnd == 272);
static_assert(WidgetServiceOverlayToUiPointFieldEnd == 280);
static_assert(WidgetServiceSetButtonFrameFieldEnd == 288);
static_assert(WidgetServiceGetTabSelectionFieldEnd == 296);
static_assert(WidgetServiceSetTabSelectionFieldEnd == 304);
static_assert(WidgetServiceAddChildLayoutFieldEnd == 312);
static_assert(WidgetServiceRemoveChildLayoutFieldEnd == 320);
static_assert(WidgetServiceGetSliderRangeFieldEnd == 328);
static_assert(WidgetServiceGetDropdownItemCountFieldEnd == 336);
static_assert(WidgetServiceClearFocusFieldEnd == 344);
static_assert(offsetof(WidgetService, getGlyphText) == 344 && WidgetServiceGetGlyphTextFieldEnd == 352);
static_assert(offsetof(WidgetService, setActionPrompt) == 352 && WidgetServiceSetActionPromptFieldEnd == 360);
static_assert(offsetof(WidgetService, getAttributeBallState) == 360 && WidgetServiceGetAttributeBallStateFieldEnd == 368);
static_assert(offsetof(WidgetService, setImageColor) == 368 && WidgetServiceSetImageColorFieldEnd == 376);
static_assert(offsetof(WidgetService, resetImageColor) == 376 && WidgetServiceResetImageColorFieldEnd == 384);
static_assert(sizeof(WidgetService) == 384);

}
