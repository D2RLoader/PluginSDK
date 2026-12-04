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
	SharedEvents::RegisterItemTooltipListenerFn   registerItemTooltipListener;
	SharedEvents::UnregisterItemTooltipListenerFn unregisterItemTooltipListener;
	SharedEvents::RegisterUiMessageListenerFn     registerUiMessageListener;
	SharedEvents::UnregisterUiMessageListenerFn   unregisterUiMessageListener;
	SharedEvents::RegisterGroundItemLabelListenerFn   registerGroundItemLabelListener;
	SharedEvents::UnregisterGroundItemLabelListenerFn unregisterGroundItemLabelListener;
	SharedEvents::RegisterItemTooltipEditListenerFn   registerItemTooltipEditListener;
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
