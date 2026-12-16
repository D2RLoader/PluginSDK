#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/item.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace ItemInteractions {

/// Identifies a listener that D2RLoader registered for a plugin. Pass it to unregisterListener to remove the listener.
///
/// InvalidHandle does not identify a listener.
/// @origin d2rloader
/// @since 0.2.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

/// Reports the outcome of registering or removing a listener.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader registered or removed the listener.
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// The listener has nonzero flags or reserved fields, or requests an unsupported container.
	Unsupported     = 2,
	/// D2RLoader caught an exception while creating or storing the listener.
	Unavailable     = 3,
	/// No listener has the given handle.
	NotFound        = 4,
	/// A busy result. The listener service does not currently return this value.
	Busy            = 5,
	/// D2RLoader could not obtain access for the plugin in its current phase.
	OwnerInactive   = 6,
	/// The listener belongs to a different plugin.
	OwnerMismatch   = 7,
	/// D2RLoader caught a fault during registration, for example while reading the listener or writing the handle.
	CallbackFault   = 8,
};

/// Identifies the item action that D2RLoader sends to a listener.
/// @origin d2rloader
/// @since 0.2.0
enum class Action : uint32_t {
	/// The player activated an existing item through a supported control.
	Activate = 1,
};

/// Describes the input method that D2RLoader reads from the root UI panel.
/// @origin d2rloader
/// @since 0.2.0
enum class InputSource : uint32_t {
	/// The root UI panel is not available.
	Unknown       = 0,
	/// The root UI panel does not report controller input.
	KeyboardMouse = 1,
	/// The root UI panel reports controller input.
	Controller    = 2,
};

/// Gives the game bits for the modifier keys reported with an item activation.
/// @origin game
/// @since 0.2.0
enum class Modifier : uint32_t {
	/// The Shift key is down.
	Shift   = 1U << 0U,
	/// The Control key is down.
	Control = 1U << 1U,
	/// The Alt key is down.
	Alt     = 1U << 2U,
};

constexpr auto ModifierBit(Modifier modifier) noexcept -> uint32_t {
	return static_cast<uint32_t>(modifier);
}

inline constexpr uint32_t AllModifiers = ModifierBit(Modifier::Shift) | ModifierBit(Modifier::Control) | ModifierBit(Modifier::Alt);

// Existing listeners receive these containers. Add SharedStash or Belt to a
// listener's containerMask to opt in to those activation events.
inline constexpr uint32_t DefaultContainerMask   = Items::ContainerBit(Items::ItemContainer::Inventory) | Items::ContainerBit(Items::ItemContainer::Cube)
                                                 | Items::ContainerBit(Items::ItemContainer::PersonalStash) | Items::ContainerBit(Items::ItemContainer::CustomPage);
inline constexpr uint32_t SupportedContainerMask = DefaultContainerMask | Items::ContainerBit(Items::ItemContainer::SharedStash) | Items::ContainerBit(Items::ItemContainer::Belt);

/// Tells D2RLoader what to do after the plugin handles an item activation.
/// @origin d2rloader
/// @since 0.2.0
enum class Decision : uint32_t {
	/// Let later matching listeners run. Normal handling proceeds if none consume the event.
	Continue = 0,
	/// Stop later listeners and skip normal handling of this activation.
	Consume  = 1,
};

/// Describes an existing item activation. D2RLoader fills this structure before normal handling of the activation.
///
/// Events cover supported inventory, Cube, personal stash, custom page, shared stash, and belt controls.
/// D2RLoader sends shared stash and belt events only to listeners that request them.
/// Vendor, trade, corpse, ground, equipment, and cursor interactions do not produce these events.
///
/// The event pointer is valid only during the callback. The player and item handles belong to the receiving plugin.
/// @origin d2rloader
/// @since 0.2.0
struct ItemInteractionEvent {
	/// The size of this structure in bytes. D2RLoader sets it to ItemInteractionEventSize.
	uint32_t             structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t             flags;
	/// The handle of the player who activated the item. For shared stash, this is the local player.
	PlayerHandle         player;
	/// The handle of the existing item that the player activated.
	ItemHandle           item;
	/// The action that produced this event. D2RLoader currently sets it to Activate.
	Action               action;
	/// The input method reported by the root UI panel at dispatch.
	InputSource          inputSource;
	/// The game key state masked to the Shift, Control, and Alt bits. Zero means none of these keys is down.
	uint32_t             modifiers;
	/// The SDK container in which the item was activated.
	Items::ItemContainer container;
	/// The game's inventory page number for the item. For a belt event, D2RLoader sets it to the game's Belt page (5).
	int32_t              inventoryPage;
	/// The activated column in the inventory grid. For a belt event, this is the slot number modulo four.
	int32_t              cellX;
	/// The activated row in the inventory grid. For a belt event, this is the slot number divided by four, rounded down.
	int32_t              cellY;
};

/// Receives an item activation before normal handling. D2RLoader calls listeners from the highest priority to the
/// lowest, and listeners with the same priority in registration order.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The activation event. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied in ItemInteractionListener. It may be null.
/// @retval Continue D2RLoader tries later matching listeners and allows normal handling if none consume the event.
/// @retval Consume D2RLoader skips later listeners and normal handling of the activation.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.2.0
using ItemInteractionCallback = Decision(__cdecl*)(const PluginContext* context, const ItemInteractionEvent* event, void* userData) noexcept;

/// Holds the settings that a plugin supplies to registerListener.
///
/// D2RLoader copies the settings during registration. A listener registered during loading starts when the plugin is active.
/// D2RLoader removes the listener when the plugin unloads.
/// @origin d2rloader
/// @since 0.2.0
struct ItemInteractionListener {
	/// The size of this structure in bytes. Set it to ItemInteractionListenerSize. The minimum is 32 bytes.
	uint32_t                structSize;
	/// Registration flags. Set this field to zero.
	uint32_t                flags;
	/// The order for this listener. Higher numbers run first. Equal priorities run in registration order.
	int32_t                 priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                reserved;
	/// The function to call for matching item activations. It must not be null.
	ItemInteractionCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*                   userData;
	/// The containers to receive, as bits from Items::ContainerBit. Zero or omission selects DefaultContainerMask.
	/// Before requesting SharedStash or Belt, check that the service has supportedContainerMask and reports the bit.
	/// @since 0.3.0
	uint32_t                containerMask;
	/// Reserved for future use. Set this field to zero.
	/// @since 0.3.0
	uint32_t                reserved2;
};

using RegisterListenerFn   = Result(__cdecl*)(const PluginContext* context, const ItemInteractionListener* listener, ListenerHandle* handle) noexcept;
using UnregisterListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

inline constexpr uint32_t ItemInteractionEventSize                     = static_cast<uint32_t>(sizeof(ItemInteractionEvent));
inline constexpr uint32_t ItemInteractionEventRequiredSize             = ItemInteractionEventSize;
inline constexpr uint32_t ItemInteractionListenerSize                  = static_cast<uint32_t>(sizeof(ItemInteractionListener));
inline constexpr uint32_t ItemInteractionListenerRequiredSize          = 32;
inline constexpr uint32_t ItemInteractionListenerContainerMaskFieldEnd = static_cast<uint32_t>(offsetof(ItemInteractionListener, containerMask) + sizeof(uint32_t));

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(Action) == sizeof(uint32_t));
static_assert(sizeof(InputSource) == sizeof(uint32_t));
static_assert(sizeof(Modifier) == sizeof(uint32_t));
static_assert(sizeof(Decision) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ItemInteractionEvent> && std::is_trivially_copyable_v<ItemInteractionEvent>);
static_assert(std::is_standard_layout_v<ItemInteractionListener> && std::is_trivially_copyable_v<ItemInteractionListener>);
static_assert(offsetof(ItemInteractionEvent, player) == 8);
static_assert(offsetof(ItemInteractionEvent, item) == 16);
static_assert(ItemInteractionEventRequiredSize == 56);
static_assert(sizeof(ItemInteractionEvent) == 56);
static_assert(offsetof(ItemInteractionListener, callback) == 16);
static_assert(ItemInteractionListenerRequiredSize == 32);
static_assert(offsetof(ItemInteractionListener, containerMask) == 32);
static_assert(ItemInteractionListenerContainerMaskFieldEnd == 36);
static_assert(sizeof(ItemInteractionListener) == 40);

/// The answer of a plugin to a question of the game about an item. Several item events use it.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemDecision : uint32_t {
	/// Keep the game's own answer. This is the value when the event reaches the first listener.
	Native = 0,
	/// Say no, also when the game says yes.
	Deny   = 1,
	/// Say yes, also when the game says no.
	Allow  = 2,
};

/// The question that an auto pickup event asks.
/// @origin d2rloader
/// @since 0.6.0
enum class AutoPickupPhase : uint32_t {
	/// May the item enter the list of the auto pickup? The game asks this for each nearby item that is not gold,
	/// in each scan of the client, so the callback must return quickly. Allow lets the item enter the list as
	/// gold does, with the same range and delays. Native and Deny keep it out.
	Admit = 0,
	/// May the auto pickup take this item now? The game asks this for each item of the list whose delay is over,
	/// gold too, before it sends the pickup. Deny removes the item from the list without a pickup, and the next
	/// item in the list can be taken in the same pass. Native and Allow take the item.
	Take  = 1,
};

/// Describes one auto pickup question. D2RLoader fills it before each listener runs.
///
/// The event pointer is valid only during the callback. Each listener sees the decision of the listeners before it.
/// @origin d2rloader
/// @since 0.6.0
struct AutoPickupEvent {
	/// The size of this structure in bytes. D2RLoader sets it to AutoPickupEventSize.
	uint32_t        structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t        flags;
	/// The client unit of the player who picks up the item.
	UnitHandle      player;
	/// The client unit of the item on the ground.
	UnitHandle      item;
	/// The question of this event.
	AutoPickupPhase phase;
	/// The game's four-byte base item code. Compare it with Items::MakeItemCode.
	uint32_t        code;
	/// The game's quality of the item.
	Items::Quality  quality;
	/// The primary row of the base item in ItemTypes.
	uint32_t        typeId;
	/// One when the item is gold, zero for every other item. Admit events always have zero.
	uint32_t        isGold;
	/// The answer. Change it in the callback. It starts at Native.
	ItemDecision    decision;
};

/// Receives an auto pickup question.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The event. It cannot be null and is valid only during the call. Write the answer to decision.
/// @param userData The pointer supplied in AutoPickupListener. It may be null.
/// @side client
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using AutoPickupCallback = void(__cdecl*)(const PluginContext* context, AutoPickupEvent* event, void* userData) noexcept;

/// Holds the settings that a plugin supplies to registerAutoPickupListener.
///
/// D2RLoader copies the settings during registration. A listener registered during loading starts when the plugin is active.
/// D2RLoader removes the listener when the plugin unloads.
/// @origin d2rloader
/// @since 0.6.0
struct AutoPickupListener {
	/// The size of this structure in bytes. Set it to AutoPickupListenerSize.
	uint32_t           structSize;
	/// Registration flags. Set this field to zero.
	uint32_t           flags;
	/// The order for this listener. Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t            priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t           reserved;
	/// The function to call for each auto pickup question. It must not be null.
	AutoPickupCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*              userData;
};

using RegisterAutoPickupListenerFn = Result(__cdecl*)(const PluginContext* context, const AutoPickupListener* listener, ListenerHandle* handle) noexcept;

inline constexpr uint32_t AutoPickupEventSize    = static_cast<uint32_t>(sizeof(AutoPickupEvent));
inline constexpr uint32_t AutoPickupListenerSize = static_cast<uint32_t>(sizeof(AutoPickupListener));

static_assert(sizeof(ItemDecision) == sizeof(uint32_t));
static_assert(sizeof(AutoPickupPhase) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<AutoPickupEvent> && std::is_trivially_copyable_v<AutoPickupEvent>);
static_assert(std::is_standard_layout_v<AutoPickupListener> && std::is_trivially_copyable_v<AutoPickupListener>);
static_assert(offsetof(AutoPickupEvent, structSize) == 0);
static_assert(offsetof(AutoPickupEvent, flags) == 4);
static_assert(offsetof(AutoPickupEvent, player) == 8);
static_assert(offsetof(AutoPickupEvent, item) == 16);
static_assert(offsetof(AutoPickupEvent, phase) == 24);
static_assert(offsetof(AutoPickupEvent, code) == 28);
static_assert(offsetof(AutoPickupEvent, quality) == 32);
static_assert(offsetof(AutoPickupEvent, typeId) == 36);
static_assert(offsetof(AutoPickupEvent, isGold) == 40);
static_assert(offsetof(AutoPickupEvent, decision) == 44);
static_assert(sizeof(AutoPickupEvent) == 48);
static_assert(offsetof(AutoPickupListener, priority) == 8);
static_assert(offsetof(AutoPickupListener, callback) == 16);
static_assert(offsetof(AutoPickupListener, userData) == 24);
static_assert(sizeof(AutoPickupListener) == 32);

}

struct ItemInteractionService {
	static constexpr ServiceId Id         = ServiceId::ItemInteraction;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                       serviceSize;
	uint32_t                                       serviceVersion;
	/// Registers a listener that runs on the UI thread before D2R handles an existing item activation.
	///
	/// Higher priorities run first, and listeners with the same priority run in registration order. The callback
	/// returns Continue to let the action proceed, or Consume to stop later listeners and the normal D2R action.
	///
	/// A zero or omitted containerMask selects inventory, Cube, personal stash, and custom pages. A nonzero mask
	/// selects only the containers in that mask. Before requesting shared stash or belt, check that the service
	/// table contains supportedContainerMask and that it reports the requested bits. Vendor, trade, corpse, ground,
	/// equipment, and cursor interactions do not produce these events.
	///
	/// The event gives the receiving plugin its own player and item handles. A listener registered during loading
	/// starts when the plugin becomes active. D2RLoader removes the listener when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. The pointer must not be null. Set structSize to at least 32 bytes.
	/// @param handle Receives the listener handle. The pointer must not be null.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero, or containerMask contains an unsupported bit.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than 32 bytes.
	/// @retval OwnerInactive context is null, or D2RLoader could not acquire access to a loading or active plugin
	/// for this context.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault during registration, for example while reading or writing a pointer.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.2.0
	ItemInteractions::RegisterListenerFn           registerListener;
	/// Removes a listener. If its callback is running, waits for it to finish unless that callback makes this call.
	/// @param context The context of the plugin that owns the listener. It must not be null.
	/// @param handle The listener handle from registerListener. It must not be InvalidHandle.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound No listener has this handle.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not acquire access to a loading, active, faulted, or closing plugin for
	/// this context.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	ItemInteractions::UnregisterListenerFn         unregisterListener;
	uint32_t                                       supportedContainerMask;
	uint32_t                                       reserved;
	/// Registers a listener for the auto pickup of the client (the "Auto Gold" option of the game).
	///
	/// The listener answers two questions. Admit: may an item that is not gold enter the pickup list? Take: may the
	/// auto pickup take an item of the list now? Higher priorities run first. Each listener sees the decision of the
	/// listeners before it, and the last decision applies.
	///
	/// The auto pickup takes an admitted item with a direct pickup that puts the item into the inventory, the belt,
	/// or a tome, also when the inventory panel is open. If the item does not fit, it stays on the ground and the
	/// auto pickup tries it again after its delay. Gold keeps the game's own pickup.
	///
	/// When the carried gold is full, the game stops the whole auto pickup. While at least one listener is
	/// registered, only gold waits, and admitted items are still taken.
	///
	/// The Admit question runs for each nearby item in each scan, so the callback must return quickly. The event
	/// gives unit handles, which hold no record. The callback runs on the client thread. D2RLoader catches a fault
	/// in the callback, writes a log line, and keeps the decision of the listeners before it. With no listener,
	/// the auto pickup behaves as in the game.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. The pointer must not be null. Set structSize to AutoPickupListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than AutoPickupListenerSize.
	/// @retval OwnerInactive context is null, or D2RLoader could not acquire access to a loading or active plugin for this context.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterAutoPickupListenerFn registerAutoPickupListener;
};

inline constexpr uint32_t ItemInteractionServiceSize                           = static_cast<uint32_t>(sizeof(ItemInteractionService));
inline constexpr uint32_t ItemInteractionServiceRequiredSize                   = 24;
inline constexpr uint32_t ItemInteractionServiceSupportedContainerMaskFieldEnd = static_cast<uint32_t>(offsetof(ItemInteractionService, supportedContainerMask) + sizeof(uint32_t));
inline constexpr uint32_t ItemInteractionServiceAutoPickupFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerAutoPickupListener) + sizeof(ItemInteractions::RegisterAutoPickupListenerFn));

inline auto HasItemInteractionServiceField(const ItemInteractionService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ItemInteractionService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<ItemInteractionService> && std::is_trivially_copyable_v<ItemInteractionService>);
static_assert(offsetof(ItemInteractionService, registerListener) == 8);
static_assert(ItemInteractionServiceRequiredSize == 24);
static_assert(offsetof(ItemInteractionService, supportedContainerMask) == 24);
static_assert(ItemInteractionServiceSupportedContainerMaskFieldEnd == 28);
static_assert(offsetof(ItemInteractionService, registerAutoPickupListener) == 32);
static_assert(ItemInteractionServiceAutoPickupFieldEnd == 40);
static_assert(sizeof(ItemInteractionService) == 40);

}
