#pragma once

#include <D2RLPlugin/inventory.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace SharedEvents {

using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unsupported     = 2,
	Unavailable     = 3,
	NotFound        = 4,
	Busy            = 5,
	OwnerInactive   = 6,
	OwnerMismatch   = 7,
	CallbackFault   = 8,
};

enum class UiMessageAction : uint32_t {
	Continue = 0,
	Consume  = 1,
};

enum class CharacterHardcoreMode : uint32_t {
	Unknown  = 0,
	Softcore = 1,
	Hardcore = 2,
};

enum class ItemTooltipRegion : uint32_t {
	Description  = 0,
	Attributes   = 1,
	ActionFooter = 2,
};

enum class ItemTooltipPosition : uint32_t {
	Top         = 0,
	Bottom      = 1,
	AboveAnchor = 2,
	BelowAnchor = 3,
};

enum class ItemTooltipAnchor : uint32_t {
	None              = 0,
	Defense           = 1,
	Damage            = 2,
	ChanceToBlock     = 3,
	Durability        = 4,
	Quantity          = 5,
	RequiredStrength  = 6,
	RequiredDexterity = 7,
	RequiredLevel     = 8,
	AttackSpeed       = 9,
	Sockets           = 10,
};

enum class ItemTooltipFallback : uint32_t {
	Omit         = 0,
	RegionTop    = 1,
	RegionBottom = 2,
};

// Runs on the UI thread when the final item tooltip is about to be shown. text
// starts empty and receives only this listener's contribution, written in normal
// visual top-to-bottom order. Item-text contributions begin in neutral white so
// they do not inherit a native requirement or property color; an inline D2R
// color marker in the contribution can override it. capacity includes the
// trailing null byte. After writing, set length and keep text[length] equal to
// '\0'.
struct ItemTooltipEvent {
	uint32_t   structSize;
	uint32_t   flags;
	ItemHandle item;
	char*      text;
	uint32_t   length;
	uint32_t   capacity;
};

struct UiMessageEvent {
	uint32_t              structSize;
	uint32_t              flags;
	uint64_t              targetHash;
	uint64_t              commandHash;
	const char*           target;
	const char*           command;
	const char*           text;
	CharacterHardcoreMode characterHardcoreMode;
	uint32_t              reserved;
};

// UI message strings are borrowed and remain valid only for the callback.
// CharacterCreate:Create reports the selected Hardcore/Softcore mode. Other
// messages report Unknown. Returning Consume stops lower-priority listeners
// and normal panel handling.

using ItemTooltipCallback = void(__cdecl*)(const PluginContext* context, ItemTooltipEvent* event, void* userData) noexcept;
using UiMessageCallback   = UiMessageAction(__cdecl*)(const PluginContext* context, const UiMessageEvent* event, void* userData) noexcept;

struct ItemTooltipListener {
	uint32_t            structSize;
	uint32_t            flags;
	int32_t             priority;
	int32_t             slot;
	ItemTooltipRegion   region;
	ItemTooltipPosition position;
	ItemTooltipAnchor   anchor;
	ItemTooltipFallback fallback;
	ItemTooltipCallback callback;
	void*               userData;
};

struct UiMessageListener {
	uint32_t          structSize;
	uint32_t          flags;
	int32_t           priority;
	uint32_t          reserved;
	UiMessageCallback callback;
	void*             userData;
};

// Runs on the UI thread before a ground label is measured. The localized text
// does not include the label's outer color marker. Lengths count UTF-8 bytes.
// Set replacementLength to a nonzero length to replace the text. Terminate the
// replacement at that length. Change palette independently (valid: 0 to 38).
// The buffers are valid only during the callback. Invalid edits are ignored.
// Higher priority runs first. Equal priorities run in registration order.
// Each listener sees the preceding valid edit. Unload removes the listeners.
struct GroundItemLabelEvent {
	uint32_t    structSize;
	uint32_t    quality; // The same item quality as ItemInfo::quality.
	ItemHandle  item;
	const char* text;
	uint32_t    length;
	uint32_t    socketCount;
	uint32_t    ethereal; // 0 or 1.
	uint32_t    palette;
	char*       replacement;
	uint32_t    replacementLength;
	uint32_t    replacementCapacity; // Includes the trailing null byte.
};

using GroundItemLabelCallback = void(__cdecl*)(const PluginContext* context, GroundItemLabelEvent* event, void* userData) noexcept;

struct GroundItemLabelListener {
	uint32_t                structSize;
	uint32_t                flags; // Set to zero.
	int32_t                 priority;
	uint32_t                reserved; // Set to zero.
	GroundItemLabelCallback callback;
	void*                   userData;
};

enum class ItemTooltipEditPart : uint32_t {
	Body         = 0,
	Stat         = 1,
	Defense      = 2,
	WeaponDamage = 3,
};

// Body runs after body additions and excludes the action footer. The other
// parts run during formatting, before body additions. Both use native text
// order. A stat's value uses the source item's stored units. Defense and
// weapon damage use display units; damage uses both value and secondValue.
// hasBounds is 1 only when the current stat or defense line has verified
// bounds. Minimum and maximum can be equal. Otherwise both fields are zero.
// Write a UTF-8 replacement and set its byte length, excluding the trailing
// null byte. Zero length keeps existing text. Pointers are valid only during
// the callback. Invalid edits and callback faults keep the preceding text.
struct ItemTooltipEditEvent {
	uint32_t            structSize;
	ItemTooltipEditPart part;
	ItemHandle          item;
	const char*         text;
	uint32_t            length;
	uint32_t            statId;
	uint32_t            statParameter;
	int32_t             value;
	int32_t             secondValue;
	uint32_t            hasBounds;
	int32_t             minimum;
	int32_t             maximum;
	char*               replacement;
	uint32_t            replacementLength;
	uint32_t            replacementCapacity;
};

using ItemTooltipEditCallback = void(__cdecl*)(const PluginContext* context, ItemTooltipEditEvent* event, void* userData) noexcept;

struct ItemTooltipEditListener {
	uint32_t                structSize;
	uint32_t                flags; // Set to zero.
	int32_t                 priority;
	uint32_t                reserved; // Set to zero.
	ItemTooltipEditCallback callback;
	void*                   userData;
};

// Top and Bottom require anchor None. AboveAnchor and BelowAnchor require a
// named anchor and are not supported for ActionFooter. If that native field is
// absent, fallback selects the region edge or omits the contribution. Lower
// slots appear first visually at the same resolved position; priority and then
// registration order break ties. Higher priorities also run first. D2RLoader
// unregisters every listener when its owner plugin unloads. A listener may
// unregister itself from its callback.

inline constexpr uint32_t ItemTooltipEventSize            = static_cast<uint32_t>(sizeof(ItemTooltipEvent));
inline constexpr uint32_t ItemTooltipEventRequiredSize    = ItemTooltipEventSize;
inline constexpr uint32_t UiMessageEventSize              = static_cast<uint32_t>(sizeof(UiMessageEvent));
inline constexpr uint32_t UiMessageEventRequiredSize      = UiMessageEventSize;
inline constexpr uint32_t ItemTooltipListenerSize         = static_cast<uint32_t>(sizeof(ItemTooltipListener));
inline constexpr uint32_t ItemTooltipListenerRequiredSize = ItemTooltipListenerSize;
inline constexpr uint32_t UiMessageListenerSize           = static_cast<uint32_t>(sizeof(UiMessageListener));
inline constexpr uint32_t UiMessageListenerRequiredSize   = UiMessageListenerSize;
inline constexpr uint32_t GroundItemLabelEventSize        = static_cast<uint32_t>(sizeof(GroundItemLabelEvent));
inline constexpr uint32_t GroundItemLabelListenerSize     = static_cast<uint32_t>(sizeof(GroundItemLabelListener));
inline constexpr uint32_t ItemTooltipEditEventSize        = static_cast<uint32_t>(sizeof(ItemTooltipEditEvent));
inline constexpr uint32_t ItemTooltipEditListenerSize     = static_cast<uint32_t>(sizeof(ItemTooltipEditListener));

using RegisterItemTooltipListenerFn   = Result(__cdecl*)(const PluginContext* context, const ItemTooltipListener* listener, ListenerHandle* handle) noexcept;
using UnregisterItemTooltipListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterUiMessageListenerFn     = Result(__cdecl*)(const PluginContext* context, const UiMessageListener* listener, ListenerHandle* handle) noexcept;
using UnregisterUiMessageListenerFn   = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterGroundItemLabelListenerFn   = Result(__cdecl*)(const PluginContext* context, const GroundItemLabelListener* listener, ListenerHandle* handle) noexcept;
using UnregisterGroundItemLabelListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterItemTooltipEditListenerFn   = Result(__cdecl*)(const PluginContext* context, const ItemTooltipEditListener* listener, ListenerHandle* handle) noexcept;
using UnregisterItemTooltipEditListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(UiMessageAction) == sizeof(uint32_t));
static_assert(sizeof(CharacterHardcoreMode) == sizeof(uint32_t));
static_assert(sizeof(ItemTooltipRegion) == sizeof(uint32_t));
static_assert(sizeof(ItemTooltipPosition) == sizeof(uint32_t));
static_assert(sizeof(ItemTooltipAnchor) == sizeof(uint32_t));
static_assert(sizeof(ItemTooltipFallback) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ItemTooltipEvent> && std::is_trivially_copyable_v<ItemTooltipEvent>);
static_assert(std::is_standard_layout_v<UiMessageEvent> && std::is_trivially_copyable_v<UiMessageEvent>);
static_assert(std::is_standard_layout_v<ItemTooltipListener> && std::is_trivially_copyable_v<ItemTooltipListener>);
static_assert(std::is_standard_layout_v<UiMessageListener> && std::is_trivially_copyable_v<UiMessageListener>);
static_assert(sizeof(ItemTooltipEvent) == 32);
static_assert(sizeof(UiMessageEvent) == 56);
static_assert(sizeof(ItemTooltipListener) == 48);
static_assert(sizeof(UiMessageListener) == 32);
static_assert(std::is_standard_layout_v<GroundItemLabelEvent> && std::is_trivially_copyable_v<GroundItemLabelEvent>);
static_assert(std::is_standard_layout_v<GroundItemLabelListener> && std::is_trivially_copyable_v<GroundItemLabelListener>);
static_assert(sizeof(GroundItemLabelEvent) == 56);
static_assert(offsetof(GroundItemLabelEvent, replacement) == 40);
static_assert(sizeof(GroundItemLabelListener) == 32);
static_assert(std::is_standard_layout_v<ItemTooltipEditEvent> && std::is_trivially_copyable_v<ItemTooltipEditEvent>);
static_assert(std::is_standard_layout_v<ItemTooltipEditListener> && std::is_trivially_copyable_v<ItemTooltipEditListener>);
static_assert(sizeof(ItemTooltipEditEvent) == 72);
static_assert(offsetof(ItemTooltipEditEvent, replacement) == 56);
static_assert(sizeof(ItemTooltipEditListener) == 32);

}

struct SharedEventService {
	static constexpr ServiceId Id         = ServiceId::SharedEvent;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                      serviceSize;
	uint32_t                                      serviceVersion;
	/// Registers a listener that adds text to a displayed item tooltip.
	///
	/// Choose Description, Attributes, or ActionFooter. Top and Bottom require anchor None and fallback Omit.
	/// AboveAnchor and BelowAnchor require a named anchor and work in Description and Attributes.
	/// If the named field is missing, fallback selects the top or bottom of the region or omits the text.
	///
	/// On the UI thread, the callback receives an empty buffer for its own text. Write UTF-8 in visual order.
	/// The buffer holds at most 65,535 bytes of text plus the final null byte. Set length to the byte count
	/// before that null byte. Leave length at zero to add nothing. The buffer is valid only during the callback.
	/// Item text starts in neutral white. An inline D2R color marker can change it.
	///
	/// Higher priorities run first. Equal priorities run in registration order. At the same display position,
	/// lower slots appear first. Priority and then registration order break ties. D2RLoader removes the listener
	/// when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least ItemTooltipListenerSize.
	/// @param handle Receives the listener handle. It must not be null.
	/// @retval Success The listener is registered and handle contains its handle.
	/// @retval Unsupported flags is not zero, or the tooltip placement is unsupported.
	/// @retval InvalidArgument context, listener, handle, or callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable D2RLoader could not allocate or save the registration.
	/// @retval CallbackFault D2RLoader caught a fault during registration, such as a read or write to invalid memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.2.0
	SharedEvents::RegisterItemTooltipListenerFn   registerItemTooltipListener;
	/// Removes a listener that adds text to item tooltips.
	///
	/// A listener can remove itself. Otherwise this call waits for any running callback of that listener to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerItemTooltipListener.
	/// @retval Success The listener is removed.
	/// @retval NotFound No item tooltip addition listener has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for context.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	SharedEvents::UnregisterItemTooltipListenerFn unregisterItemTooltipListener;
	/// Registers a listener for UI messages before normal panel handling.
	///
	/// On the UI thread, the callback receives copies of target, command, and any available text. If no text
	/// is available, text is null. The strings are valid only during the callback. CharacterCreate:Create
	/// reports Hardcore or Softcore if D2RLoader can read the selection. Other messages report Unknown.
	///
	/// The listener can receive messages for plugin targets before D2R discards an unknown target. Returning
	/// Consume stops the remaining listeners and normal panel handling. Higher priorities run first. Equal
	/// priorities run in registration order. D2RLoader removes the listener when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least UiMessageListenerSize.
	/// @param handle Receives the listener handle. It must not be null.
	/// @retval Success The listener is registered and handle contains its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument context, listener, handle, or callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable D2RLoader could not allocate or save the registration.
	/// @retval CallbackFault D2RLoader caught a fault during registration, such as a read or write to invalid memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.2.0
	SharedEvents::RegisterUiMessageListenerFn     registerUiMessageListener;
	/// Removes a listener for UI messages.
	///
	/// A listener can remove itself. Otherwise this call waits for any running callback of that listener to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerUiMessageListener.
	/// @retval Success The listener is removed.
	/// @retval NotFound No UI message listener has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for context.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	SharedEvents::UnregisterUiMessageListenerFn   unregisterUiMessageListener;
	/// Registers a listener that edits the name or color on a ground item label.
	///
	/// Check HasSharedEventServiceField with SharedEventServiceGroundItemLabelFieldEnd before calling.
	/// On the UI thread, before D2R measures the label, the callback receives the localized name without its outer
	/// color marker, the quality, the ethereal flag, the actual socket count, and the palette index. The item
	/// handle belongs to the receiving plugin. The edit does not change loot filtering or inventory names.
	///
	/// Write null-terminated UTF-8 to replacement. Set replacementLength to the byte count before the final
	/// null byte. replacementCapacity includes that byte. Leave replacementLength at zero to keep the name.
	/// To change only the color, set palette to a value from 0 to 38. The retained name must be valid UTF-8 and
	/// fit, including its final null byte. The text and replacement pointers are valid only during the callback.
	///
	/// Higher priorities run first. Equal priorities run in registration order. Each listener sees the preceding
	/// valid edit. A fault or invalid edit keeps the preceding text and color. D2RLoader removes the listener
	/// when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least GroundItemLabelListenerSize.
	/// @param handle Receives the listener handle. It must not be null.
	/// @retval Success The listener is registered and handle contains its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument context, listener, handle, or callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable D2RLoader could not allocate or save the registration.
	/// @retval CallbackFault D2RLoader could not read listener or write to handle because of a fault.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	SharedEvents::RegisterGroundItemLabelListenerFn   registerGroundItemLabelListener;
	/// Removes a listener that edits ground item labels.
	///
	/// A listener can remove itself. Otherwise this call waits for any running callback of that listener to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerGroundItemLabelListener.
	/// @retval Success The listener is removed.
	/// @retval NotFound No ground item label listener has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for context.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	SharedEvents::UnregisterGroundItemLabelListenerFn unregisterGroundItemLabelListener;
	/// Registers a listener that edits existing item tooltip text.
	///
	/// Check HasSharedEventServiceField with SharedEventServiceItemTooltipEditFieldEnd before calling.
	/// The callback runs on the UI thread for the displayed item and the item in its equipped comparison.
	/// The item handle belongs to the receiving plugin. The edit does not change the item or an SDK tooltip preview.
	///
	/// Stat gives the stat ID, full parameter, and actual stored value. Defense uses display units. If hasBounds
	/// is 1, minimum and maximum give verified bounds for Stat or Defense, even if the tooltip hides ranges. The
	/// bounds can be equal. Crafted items and items with socketed jewels do not have verified bounds.
	/// WeaponDamage gives the displayed endpoints in value and secondValue. For a single damage value they are equal.
	///
	/// Body gives the complete item text after typed edits and text additions. Use it to edit grouped lines.
	/// Body excludes the action footer. The callback uses native text order, which D2R displays from bottom to top.
	///
	/// Write null-terminated UTF-8 to replacement. Set replacementLength to the byte count before the final
	/// null byte. replacementCapacity includes that byte. Leave replacementLength at zero to keep the text.
	/// The text and replacement pointers are valid only during the callback.
	///
	/// Higher priorities run first. Equal priorities run in registration order. Each listener sees the preceding
	/// valid edit. A fault or invalid edit keeps the preceding text. D2RLoader removes the listener on unload.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least ItemTooltipEditListenerSize.
	/// @param handle Receives the listener handle. It must not be null.
	/// @retval Success The listener is registered and handle contains its handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument context, listener, handle, or callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable D2RLoader could not allocate or save the registration.
	/// @retval CallbackFault D2RLoader could not read listener or write to handle because of a fault.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	SharedEvents::RegisterItemTooltipEditListenerFn   registerItemTooltipEditListener;
	/// Removes a listener that edits existing item tooltip text.
	///
	/// A listener can remove itself. Otherwise this call waits for any running callback of that listener to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerItemTooltipEditListener.
	/// @retval Success The listener is removed.
	/// @retval NotFound No item tooltip editor has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for context.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.4.0
	SharedEvents::UnregisterItemTooltipEditListenerFn unregisterItemTooltipEditListener;
};

inline constexpr uint32_t SharedEventServiceSize         = static_cast<uint32_t>(sizeof(SharedEventService));
inline constexpr uint32_t SharedEventServiceRequiredSize = 40;
inline constexpr uint32_t SharedEventServiceGroundItemLabelFieldEnd = static_cast<uint32_t>(offsetof(SharedEventService, unregisterGroundItemLabelListener) + sizeof(SharedEvents::UnregisterGroundItemLabelListenerFn));
inline constexpr uint32_t SharedEventServiceItemTooltipEditFieldEnd = static_cast<uint32_t>(offsetof(SharedEventService, unregisterItemTooltipEditListener) + sizeof(SharedEvents::UnregisterItemTooltipEditListenerFn));

inline auto HasSharedEventServiceField(const SharedEventService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == SharedEventService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<SharedEventService> && std::is_trivially_copyable_v<SharedEventService>);
static_assert(sizeof(SharedEventService) == 72);

}
