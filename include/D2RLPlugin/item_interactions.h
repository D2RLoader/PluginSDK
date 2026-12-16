#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/inventory.h>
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
	/// D2RLoader caught an exception while registering or removing the listener.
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
	/// Say no, also when the game says yes. This value is invalid for ItemUseEvent.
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
/// @thread ui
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

/// Identifies the side of the game that produced an item event.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemSide : uint32_t {
	/// The host game thread, which applies the game result.
	Host   = 0,
	/// The client thread, which handles the local view of the game.
	Client = 1,
};

/// Identifies the change that an item notice reports.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemChangeKind : uint32_t {
	/// The game or a plugin made a new item. The host reports this notice with the item's source.
	/// In D2RLoader 1.4.2 a plugin on a client gets no Created notice. If a client plugin needs to know about a new item,
	/// the host part of the plugin can send it a message with NetworkService::sendToClient.
	Created    = 0,
	/// The item was destroyed. Its unit is still valid during the callback.
	/// A plugin gets no Destroyed notice for the items of a game that ends.
	Destroyed  = 1,
	/// An item on the ground was picked up.
	PickedUp   = 2,
	/// An item was put on the ground.
	Dropped    = 3,
	/// An existing item changed position.
	Moved      = 4,
	/// The item entered an equipment slot.
	Equipped   = 5,
	/// The item left an equipment slot.
	Unequipped = 6,
	/// A stack merged into another stack. Both items are readable during the callback.
	Stacked    = 7,
	/// A stack was divided.
	Split      = 8,
	/// The item entered a socket of another item.
	Socketed   = 9,
	/// An item use took effect.
	Used       = 10,
	/// The item's properties were identified.
	Identified = 11,
	/// A player bought the item.
	Bought     = 12,
	/// A player sold the item.
	Sold       = 13,
	/// The item was put into storage.
	Deposited  = 14,
	/// The item was taken out of storage.
	Withdrawn  = 15,
};

/// Identifies the action that caused an item change.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemChangeOrigin : uint32_t {
	/// The game's own logic caused the change.
	Game          = 0,
	/// A command from the game client caused the change.
	ClientCommand = 1,
	/// A plugin action caused the change.
	Plugin        = 2,
	/// A D2RLoader action caused the change.
	D2RLoader     = 3,
};

/// Identifies the source of a newly generated item.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemSource : uint32_t {
	/// The event does not give a source.
	None    = 0,
	/// The item came from a monster. This includes Find Item, even on a quest monster.
	Monster = 1,
	/// The item came from an object, such as a chest.
	Object  = 2,
	/// The item came from a vendor outside of gambling.
	Vendor  = 3,
	/// The item came from gambling.
	Gamble  = 4,
	/// The Horadric Cube recipe made the item.
	Cube    = 5,
	/// The game used a known quest treasure class or quest object roll. Both generation and the host's
	/// Created notice report Quest for that roll. Other quest rewards may have a different source.
	Quest   = 6,
	/// A plugin asked to create the item.
	Plugin  = 7,
	/// The source is not one of the listed kinds.
	Other   = 8,
};

/// Describes one completed item change. D2RLoader fills this notice. The plugin cannot change the result.
///
/// The event and item are valid during the callback. For Destroyed and for the source of Stacked, the callback
/// runs before the game frees the unit. Items made when a character joins or an area becomes active send no notice.
/// @origin d2rloader
/// @since 0.6.0
struct ItemChangeEvent {
	/// The size in bytes. D2RLoader sets it to ItemChangeEventSize.
	uint32_t         structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t         flags;
	/// The side of the game that reports the change.
	ItemSide         side;
	/// The kind of change that completed.
	ItemChangeKind   kind;
	/// The item that changed. For Stacked, this is the source stack.
	UnitHandle       item;
	/// The game's four-byte base item code. Compare it with Items::MakeItemCode.
	uint32_t         code;
	/// The game's class ID for the base item.
	uint32_t         classId;
	/// The player whose action caused the change, or zero if no player caused it.
	UnitHandle       player;
	/// The place before the change, when the change has a starting place.
	Items::ItemPlace from;
	/// The place after the change, when the change has a destination.
	Items::ItemPlace to;
	/// The quantity involved in the change.
	uint32_t         quantity;
	/// The origin of the action that caused the change.
	ItemChangeOrigin origin;
	/// The related item, such as the stack target, socket parent, or target of a use.
	UnitHandle       otherItem;
	/// The source of a new item.
	ItemSource       source;
	uint32_t         reserved;
};

/// Identifies where a player tries to use an item.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemUseSource : uint32_t {
	/// The item is used from the inventory.
	Inventory = 0,
	/// The item is used from a belt slot.
	Belt      = 1,
	/// The player holds the item on the cursor.
	Cursor    = 2,
};

/// Identifies what an item use targets.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemUseTarget : uint32_t {
	/// The target is the player who uses the item.
	Self      = 0,
	/// The target is the player's mercenary.
	Mercenary = 1,
	/// The target is another item, for example an item to identify.
	Item      = 2,
};

/// Describes a use that the Uninterruptable state blocks. D2RLoader fills the event for a living player only.
/// @origin d2rloader
/// @since 0.6.0
struct ItemUseEvent {
	/// The size in bytes. D2RLoader sets it to ItemUseEventSize.
	uint32_t      structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// The side that is checking whether use can proceed.
	ItemSide      side;
	/// Where the player is using the item from.
	ItemUseSource source;
	/// The player who tries to use the item.
	UnitHandle    player;
	/// The item the player tries to use.
	UnitHandle    item;
	/// The game's four-byte base item code. Compare it with Items::MakeItemCode.
	uint32_t      code;
	/// The host reports the target of the final command. The client checks the item before sending and reports Self.
	ItemUseTarget target;
	/// Always one. The player has the Uninterruptable state (54).
	uint32_t      uninterruptable;
	/// Starts at Native, which keeps the block. Allow passes only the state check for this use. Deny is invalid.
	ItemDecision  decision;
};

/// Describes a check of whether a unit can use an item. D2RLoader fills the event before the game uses the result.
///
/// The plugin can edit decision during the callback. failedMask still describes the game's original checks.
/// @origin d2rloader
/// @since 0.6.0
struct ItemRequirementEvent {
	/// The size in bytes. D2RLoader sets it to ItemRequirementEventSize.
	uint32_t     structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t     flags;
	/// The side of the game that is checking the requirements.
	ItemSide     side;
	uint32_t     reserved;
	/// The item the unit wants to use.
	UnitHandle   item;
	/// The unit whose ability to use the item is being checked.
	UnitHandle   user;
	/// The required character level.
	uint32_t     level;
	/// The required strength in displayed stat units.
	uint32_t     strength;
	/// The required dexterity in displayed stat units.
	uint32_t     dexterity;
	/// The required class ID, or UINT32_MAX if any class can use the item.
	uint32_t     classId;
	/// A mask of the Items::Requirement bits for the requirements the unit does not meet.
	uint32_t     failedMask;
	/// The primary row of the base item in ItemTypes.
	uint32_t     typeId;
	/// Starts at Native, which keeps the game's result. Allow passes the check. Deny fails it.
	ItemDecision decision;
	uint32_t     reserved2;
};

/// Describes an item the host is about to generate. D2RLoader fills the event before the quality and affix rolls.
/// The plugin can edit itemLevel, quality, ethereal, and identified during the callback.
/// @origin d2rloader
/// @since 0.6.0
struct ItemGenerationEvent {
	/// The size in bytes. D2RLoader sets it to ItemGenerationEventSize.
	uint32_t       structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t       flags;
	/// The source of the new item.
	ItemSource     source;
	/// The game's class ID for the base item.
	uint32_t       classId;
	/// The unit that produces the item, or InvalidUnitHandle if there is none. For a quest roll this is
	/// the monster or object that supplied the treasure, even if another roll starts during the callback.
	UnitHandle     sourceUnit;
	/// The player credited for the roll or creation, or InvalidUnitHandle if unknown. For example, when
	/// a player's pet makes the kill, the game can credit its owner.
	UnitHandle     player;
	/// The item level used to generate the item. The plugin can change it before the roll.
	uint32_t       itemLevel;
	/// Leave the game's quality unchanged, or select a value from Inferior to Crafted before the roll.
	Items::Quality quality;
	/// Native keeps the game's roll. Allow makes the item ethereal. Deny makes it not ethereal.
	ItemDecision   ethereal;
	/// Native keeps the game's roll. Allow makes the item identified. Deny makes it not identified.
	ItemDecision   identified;
	/// The game's four-byte base item code. Compare it with Items::MakeItemCode.
	uint32_t       code;
	uint32_t       reserved;
};

/// Identifies which value the host is about to reduce because of item use.
/// @origin d2rloader
/// @since 0.6.0
enum class DurabilityLossKind : uint32_t {
	/// Reduce the item's durability.
	Durability = 0,
	/// Reduce the number of items left in a stack.
	Quantity   = 1,
};

/// Describes a loss from item use. D2RLoader fills the event before the host applies the loss.
/// @origin d2rloader
/// @since 0.6.0
struct DurabilityLossEvent {
	/// The size in bytes. D2RLoader sets it to DurabilityLossEventSize.
	uint32_t           structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t           flags;
	/// The item that would lose durability or quantity.
	UnitHandle         item;
	/// The unit that owns the item.
	UnitHandle         owner;
	/// Whether the game is reducing durability or stack quantity.
	DurabilityLossKind kind;
	/// The amount to subtract. The plugin can change it. Zero stops the loss.
	uint32_t           amount;
	/// Durability or quantity, according to kind, before the loss.
	uint32_t           current;
	uint32_t           reserved;
};

/// Tells the host what to do with a Horadric Cube transmute command.
/// @origin d2rloader
/// @since 0.6.0
enum class CubeAction : uint32_t {
	/// Let the game look for and apply its own recipe. This is the initial value.
	Native  = 0,
	/// The plugin made its own exchange. The game's recipe does not run.
	Handled = 1,
	/// Refuse the transmute. The game's recipe does not run.
	Reject  = 2,
};

/// Describes a transmute command. D2RLoader fills the event before the host looks for a recipe.
/// @origin d2rloader
/// @since 0.6.0
struct CubeEvent {
	/// The size in bytes. D2RLoader sets it to CubeEventSize.
	uint32_t   structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t   flags;
	/// The player who sent the transmute command.
	UnitHandle player;
	/// The number of items in the Cube before recipe lookup.
	uint32_t   itemCount;
	/// What the host should do with the command. The plugin can change this field.
	CubeAction action;
	/// The Horadric Cube associated with the command.
	UnitHandle cube;
	uint32_t   reserved;
	uint32_t   reserved2;
};

/// Reports the outputs after the host completes a stock Horadric Cube recipe. D2RLoader fills the notice.
/// @origin d2rloader
/// @since 0.6.0
struct CubeOutputEvent {
	/// The size in bytes. D2RLoader sets it to CubeOutputEventSize.
	uint32_t          structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t          flags;
	/// The player who sent the transmute command.
	UnitHandle        player;
	/// The row of the recipe that the game applied.
	uint32_t          recipeRow;
	/// The number of handles in outputs.
	uint32_t          outputCount;
	/// The new items from the recipe. The array is valid only during the callback.
	const UnitHandle* outputs;
	/// The Horadric Cube associated with the command.
	UnitHandle        cube;
	uint8_t           reserved[16];
};

/// Identifies the vendor operation for which the game needs a price.
/// @origin d2rloader
/// @since 0.6.0
enum class VendorPriceKind : uint32_t {
	/// The amount a player pays to buy an item.
	Buy    = 0,
	/// The amount a player gets for selling an item.
	Sell   = 1,
	/// The amount a player pays to repair an item.
	Repair = 2,
	/// The amount a player pays to gamble for an item.
	Gamble = 3,
};

/// Describes a price before the game uses it. D2RLoader fills the event and the plugin can edit price.
/// @origin d2rloader
/// @since 0.6.0
struct VendorPriceEvent {
	/// The size in bytes. D2RLoader sets it to VendorPriceEventSize.
	uint32_t        structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t        flags;
	/// Whether the host or the client is computing the price.
	ItemSide        side;
	/// The operation that needs a price.
	VendorPriceKind kind;
	/// The player buying, selling, repairing, or gambling.
	UnitHandle      player;
	/// The item for which the game is computing a price.
	UnitHandle      item;
	/// The active vendor on this side, or InvalidUnitHandle if the game cannot identify a matching NPC.
	/// A price calculation can run without an open shop. Sometimes only one side has a valid handle.
	UnitHandle      vendor;
	/// The price in gold. It starts at nativePrice. A plugin can set it to zero or a positive price.
	int32_t         price;
	/// The game's price in gold before any listener changes it.
	int32_t         nativePrice;
};

/// Receives a completed item change on the host game thread or on the client thread.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The notice. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied in ItemChangeListener. It may be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using ItemChangeCallback = void(__cdecl*)(const PluginContext* context, const ItemChangeEvent* event, void* userData) noexcept;

/// Receives an item use attempt on the host game thread or on the client thread.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The event. It cannot be null and is valid only during the call. Write the answer to decision.
/// @param userData The pointer supplied in ItemUseListener. It may be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using ItemUseCallback = void(__cdecl*)(const PluginContext* context, ItemUseEvent* event, void* userData) noexcept;

/// Receives an item requirement check on the host game thread or on the client thread.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The event. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied in ItemRequirementListener. It may be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using ItemRequirementCallback = void(__cdecl*)(const PluginContext* context, ItemRequirementEvent* event, void* userData) noexcept;

/// Receives an item generation event before the host rolls the quality and affixes.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The event. It cannot be null and is valid only during the call.
/// @param userData The pointer supplied in ItemGenerationListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using ItemGenerationCallback = void(__cdecl*)(const PluginContext* context, ItemGenerationEvent* event, void* userData) noexcept;

/// Receives a loss of durability or stack quantity before the host applies it.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The event. It cannot be null and is valid only during the call. Change the loss in amount.
/// @param userData The pointer supplied in DurabilityLossListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using DurabilityLossCallback = void(__cdecl*)(const PluginContext* context, DurabilityLossEvent* event, void* userData) noexcept;

/// Receives a Horadric Cube transmute command before the host looks for a recipe.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The event. It cannot be null and is valid only during the call. Write the answer to action.
/// @param userData The pointer supplied in CubeListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using CubeCallback = void(__cdecl*)(const PluginContext* context, CubeEvent* event, void* userData) noexcept;

/// Receives the output items after the host completes a stock Horadric Cube transmute.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The notice. It cannot be null. The event and its outputs array are valid only during the call.
/// @param userData The pointer supplied in CubeOutputListener. It may be null.
/// @side server
/// @thread game
/// @origin d2rloader
/// @since 0.6.0
using CubeOutputCallback = void(__cdecl*)(const PluginContext* context, const CubeOutputEvent* event, void* userData) noexcept;

/// Receives a price calculation on the host game thread or on the client thread.
/// @param context The context of the plugin that registered the listener. It cannot be null.
/// @param event The event. It cannot be null and is valid only during the call. Change the result in price.
/// @param userData The pointer supplied in VendorPriceListener. It may be null.
/// @side shared
/// @thread owner
/// @origin d2rloader
/// @since 0.6.0
using VendorPriceCallback = void(__cdecl*)(const PluginContext* context, VendorPriceEvent* event, void* userData) noexcept;

/// Holds the settings that a plugin supplies to registerItemChangeListener.
///
/// D2RLoader copies the settings during registration. A listener registered during loading starts when the plugin is active.
/// D2RLoader removes the listener when the plugin unloads. These rules also apply to item decision and Cube output listeners.
/// @origin d2rloader
/// @since 0.6.0
struct ItemChangeListener {
	/// The size in bytes. Set it to ItemChangeListenerSize.
	uint32_t           structSize;
	/// Registration flags. Set this field to zero.
	uint32_t           flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t            priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t           reserved;
	/// The function to call for each matching change. It must not be null.
	ItemChangeCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*              userData;
	/// One bit per ItemChangeKind. Shift 1U left by the numeric kind value. Zero selects all kinds.
	uint32_t           kindMask;
	/// One bit per ItemSide. Shift 1U left by the numeric side value. Zero selects both sides.
	uint32_t           sideMask;
	/// Reserved for future use. Set this field to zero.
	uint32_t           reserved2;
	/// Reserved for future use. Set this field to zero.
	uint32_t           reserved3;
};

/// Holds the settings that a plugin supplies to registerItemUseListener.
/// @origin d2rloader
/// @since 0.6.0
struct ItemUseListener {
	/// The size in bytes. Set it to ItemUseListenerSize.
	uint32_t        structSize;
	/// Registration flags. Set this field to zero.
	uint32_t        flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t         priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t        reserved;
	/// The function to call for each use attempt. It must not be null.
	ItemUseCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*           userData;
};

/// Holds the settings and item type filter that a plugin supplies to registerItemRequirementListener.
/// @origin d2rloader
/// @since 0.6.0
struct ItemRequirementListener {
	/// The size in bytes. Set it to ItemRequirementListenerSize.
	uint32_t                  structSize;
	/// Registration flags. Set this field to zero.
	uint32_t                  flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t                   priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                  reserved;
	/// The function to call for each matching requirement check. It must not be null.
	ItemRequirementCallback   callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*                     userData;
	/// An ItemTypes code. Use Inventory::MakeItemTypeFourCC to set it. All zero bytes select all item types.
	Inventory::ItemTypeFourCC itemType;
	/// Reserved for future use. Set this field to zero.
	uint32_t                  reserved2;
};

/// Holds the settings that a plugin supplies to registerItemGenerationListener.
/// @origin d2rloader
/// @since 0.6.0
struct ItemGenerationListener {
	/// The size in bytes. Set it to ItemGenerationListenerSize.
	uint32_t               structSize;
	/// Registration flags. Set this field to zero.
	uint32_t               flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t                priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t               reserved;
	/// The function to call for each generation event. It must not be null.
	ItemGenerationCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*                  userData;
};

/// Holds the settings that a plugin supplies to registerDurabilityLossListener.
/// @origin d2rloader
/// @since 0.6.0
struct DurabilityLossListener {
	/// The size in bytes. Set it to DurabilityLossListenerSize.
	uint32_t               structSize;
	/// Registration flags. Set this field to zero.
	uint32_t               flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t                priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t               reserved;
	/// The function to call before the game applies each loss. It must not be null.
	DurabilityLossCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*                  userData;
};

/// Holds the settings that a plugin supplies to registerCubeListener.
/// @origin d2rloader
/// @since 0.6.0
struct CubeListener {
	/// The size in bytes. Set it to CubeListenerSize.
	uint32_t     structSize;
	/// Registration flags. Set this field to zero.
	uint32_t     flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t      priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t     reserved;
	/// The function to call for each transmute command. It must not be null.
	CubeCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*        userData;
};

/// Holds the settings that a plugin supplies to registerCubeOutputListener.
/// @origin d2rloader
/// @since 0.6.0
struct CubeOutputListener {
	/// The size in bytes. Set it to CubeOutputListenerSize.
	uint32_t           structSize;
	/// Registration flags. Set this field to zero.
	uint32_t           flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t            priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t           reserved;
	/// The function to call after each stock transmute completes. It must not be null.
	CubeOutputCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*              userData;
};

/// Holds the settings that a plugin supplies to registerVendorPriceListener.
/// @origin d2rloader
/// @since 0.6.0
struct VendorPriceListener {
	/// The size in bytes. Set it to VendorPriceListenerSize.
	uint32_t            structSize;
	/// Registration flags. Set this field to zero.
	uint32_t            flags;
	/// Higher numbers run first. Equal priorities run in plugin load order, then in registration order.
	int32_t             priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t            reserved;
	/// The function to call for each price calculation. It must not be null.
	VendorPriceCallback callback;
	/// The pointer D2RLoader passes unchanged to the callback. It may be null.
	void*               userData;
};

using RegisterItemChangeListenerFn      = Result(__cdecl*)(const PluginContext* context, const ItemChangeListener* listener, ListenerHandle* handle) noexcept;
using RegisterItemUseListenerFn         = Result(__cdecl*)(const PluginContext* context, const ItemUseListener* listener, ListenerHandle* handle) noexcept;
using RegisterItemRequirementListenerFn = Result(__cdecl*)(const PluginContext* context, const ItemRequirementListener* listener, ListenerHandle* handle) noexcept;
using RegisterItemGenerationListenerFn  = Result(__cdecl*)(const PluginContext* context, const ItemGenerationListener* listener, ListenerHandle* handle) noexcept;
using RegisterDurabilityLossListenerFn  = Result(__cdecl*)(const PluginContext* context, const DurabilityLossListener* listener, ListenerHandle* handle) noexcept;
using RegisterCubeListenerFn            = Result(__cdecl*)(const PluginContext* context, const CubeListener* listener, ListenerHandle* handle) noexcept;
using RegisterCubeOutputListenerFn      = Result(__cdecl*)(const PluginContext* context, const CubeOutputListener* listener, ListenerHandle* handle) noexcept;
using RegisterVendorPriceListenerFn     = Result(__cdecl*)(const PluginContext* context, const VendorPriceListener* listener, ListenerHandle* handle) noexcept;

inline constexpr uint32_t ItemChangeEventSize      = static_cast<uint32_t>(sizeof(ItemChangeEvent));
inline constexpr uint32_t ItemUseEventSize         = static_cast<uint32_t>(sizeof(ItemUseEvent));
inline constexpr uint32_t ItemRequirementEventSize = static_cast<uint32_t>(sizeof(ItemRequirementEvent));
inline constexpr uint32_t ItemGenerationEventSize  = static_cast<uint32_t>(sizeof(ItemGenerationEvent));
inline constexpr uint32_t DurabilityLossEventSize  = static_cast<uint32_t>(sizeof(DurabilityLossEvent));
inline constexpr uint32_t CubeEventSize            = static_cast<uint32_t>(sizeof(CubeEvent));
inline constexpr uint32_t CubeOutputEventSize      = static_cast<uint32_t>(sizeof(CubeOutputEvent));
inline constexpr uint32_t VendorPriceEventSize     = static_cast<uint32_t>(sizeof(VendorPriceEvent));

inline constexpr uint32_t ItemChangeListenerSize      = static_cast<uint32_t>(sizeof(ItemChangeListener));
inline constexpr uint32_t ItemUseListenerSize         = static_cast<uint32_t>(sizeof(ItemUseListener));
inline constexpr uint32_t ItemRequirementListenerSize = static_cast<uint32_t>(sizeof(ItemRequirementListener));
inline constexpr uint32_t ItemGenerationListenerSize  = static_cast<uint32_t>(sizeof(ItemGenerationListener));
inline constexpr uint32_t DurabilityLossListenerSize  = static_cast<uint32_t>(sizeof(DurabilityLossListener));
inline constexpr uint32_t CubeListenerSize            = static_cast<uint32_t>(sizeof(CubeListener));
inline constexpr uint32_t CubeOutputListenerSize      = static_cast<uint32_t>(sizeof(CubeOutputListener));
inline constexpr uint32_t VendorPriceListenerSize     = static_cast<uint32_t>(sizeof(VendorPriceListener));

static_assert(sizeof(ItemSide) == 4);
static_assert(sizeof(ItemChangeKind) == 4);
static_assert(sizeof(ItemChangeOrigin) == 4);
static_assert(sizeof(ItemSource) == 4);
static_assert(sizeof(ItemUseSource) == 4);
static_assert(sizeof(ItemUseTarget) == 4);
static_assert(sizeof(DurabilityLossKind) == 4);
static_assert(sizeof(CubeAction) == 4);
static_assert(sizeof(VendorPriceKind) == 4);

static_assert(offsetof(ItemChangeEvent, structSize) == 0);
static_assert(offsetof(ItemChangeEvent, flags) == 4);
static_assert(offsetof(ItemChangeEvent, side) == 8);
static_assert(offsetof(ItemChangeEvent, kind) == 12);
static_assert(offsetof(ItemChangeEvent, item) == 16);
static_assert(offsetof(ItemChangeEvent, code) == 24);
static_assert(offsetof(ItemChangeEvent, classId) == 28);
static_assert(offsetof(ItemChangeEvent, player) == 32);
static_assert(offsetof(ItemChangeEvent, from) == 40);
static_assert(offsetof(ItemChangeEvent, to) == 88);
static_assert(offsetof(ItemChangeEvent, quantity) == 136);
static_assert(offsetof(ItemChangeEvent, origin) == 140);
static_assert(offsetof(ItemChangeEvent, otherItem) == 144);
static_assert(offsetof(ItemChangeEvent, source) == 152);
static_assert(offsetof(ItemChangeEvent, reserved) == 156);
static_assert(ItemChangeEventSize == 160);

static_assert(offsetof(ItemUseEvent, structSize) == 0);
static_assert(offsetof(ItemUseEvent, flags) == 4);
static_assert(offsetof(ItemUseEvent, side) == 8);
static_assert(offsetof(ItemUseEvent, source) == 12);
static_assert(offsetof(ItemUseEvent, player) == 16);
static_assert(offsetof(ItemUseEvent, item) == 24);
static_assert(offsetof(ItemUseEvent, code) == 32);
static_assert(offsetof(ItemUseEvent, target) == 36);
static_assert(offsetof(ItemUseEvent, uninterruptable) == 40);
static_assert(offsetof(ItemUseEvent, decision) == 44);
static_assert(ItemUseEventSize == 48);

static_assert(offsetof(ItemRequirementEvent, structSize) == 0);
static_assert(offsetof(ItemRequirementEvent, flags) == 4);
static_assert(offsetof(ItemRequirementEvent, side) == 8);
static_assert(offsetof(ItemRequirementEvent, reserved) == 12);
static_assert(offsetof(ItemRequirementEvent, item) == 16);
static_assert(offsetof(ItemRequirementEvent, user) == 24);
static_assert(offsetof(ItemRequirementEvent, level) == 32);
static_assert(offsetof(ItemRequirementEvent, strength) == 36);
static_assert(offsetof(ItemRequirementEvent, dexterity) == 40);
static_assert(offsetof(ItemRequirementEvent, classId) == 44);
static_assert(offsetof(ItemRequirementEvent, failedMask) == 48);
static_assert(offsetof(ItemRequirementEvent, typeId) == 52);
static_assert(offsetof(ItemRequirementEvent, decision) == 56);
static_assert(offsetof(ItemRequirementEvent, reserved2) == 60);
static_assert(ItemRequirementEventSize == 64);

static_assert(offsetof(ItemGenerationEvent, structSize) == 0);
static_assert(offsetof(ItemGenerationEvent, flags) == 4);
static_assert(offsetof(ItemGenerationEvent, source) == 8);
static_assert(offsetof(ItemGenerationEvent, classId) == 12);
static_assert(offsetof(ItemGenerationEvent, sourceUnit) == 16);
static_assert(offsetof(ItemGenerationEvent, player) == 24);
static_assert(offsetof(ItemGenerationEvent, itemLevel) == 32);
static_assert(offsetof(ItemGenerationEvent, quality) == 36);
static_assert(offsetof(ItemGenerationEvent, ethereal) == 40);
static_assert(offsetof(ItemGenerationEvent, identified) == 44);
static_assert(offsetof(ItemGenerationEvent, code) == 48);
static_assert(offsetof(ItemGenerationEvent, reserved) == 52);
static_assert(ItemGenerationEventSize == 56);

static_assert(offsetof(DurabilityLossEvent, structSize) == 0);
static_assert(offsetof(DurabilityLossEvent, flags) == 4);
static_assert(offsetof(DurabilityLossEvent, item) == 8);
static_assert(offsetof(DurabilityLossEvent, owner) == 16);
static_assert(offsetof(DurabilityLossEvent, kind) == 24);
static_assert(offsetof(DurabilityLossEvent, amount) == 28);
static_assert(offsetof(DurabilityLossEvent, current) == 32);
static_assert(offsetof(DurabilityLossEvent, reserved) == 36);
static_assert(DurabilityLossEventSize == 40);

static_assert(offsetof(CubeEvent, structSize) == 0);
static_assert(offsetof(CubeEvent, flags) == 4);
static_assert(offsetof(CubeEvent, player) == 8);
static_assert(offsetof(CubeEvent, itemCount) == 16);
static_assert(offsetof(CubeEvent, action) == 20);
static_assert(offsetof(CubeEvent, cube) == 24);
static_assert(offsetof(CubeEvent, reserved) == 32);
static_assert(offsetof(CubeEvent, reserved2) == 36);
static_assert(CubeEventSize == 40);

static_assert(offsetof(CubeOutputEvent, structSize) == 0);
static_assert(offsetof(CubeOutputEvent, flags) == 4);
static_assert(offsetof(CubeOutputEvent, player) == 8);
static_assert(offsetof(CubeOutputEvent, recipeRow) == 16);
static_assert(offsetof(CubeOutputEvent, outputCount) == 20);
static_assert(offsetof(CubeOutputEvent, outputs) == 24);
static_assert(offsetof(CubeOutputEvent, cube) == 32);
static_assert(offsetof(CubeOutputEvent, reserved) == 40);
static_assert(sizeof(CubeOutputEvent::reserved) == 16);
static_assert(CubeOutputEventSize == 56);

static_assert(offsetof(VendorPriceEvent, structSize) == 0);
static_assert(offsetof(VendorPriceEvent, flags) == 4);
static_assert(offsetof(VendorPriceEvent, side) == 8);
static_assert(offsetof(VendorPriceEvent, kind) == 12);
static_assert(offsetof(VendorPriceEvent, player) == 16);
static_assert(offsetof(VendorPriceEvent, item) == 24);
static_assert(offsetof(VendorPriceEvent, vendor) == 32);
static_assert(offsetof(VendorPriceEvent, price) == 40);
static_assert(offsetof(VendorPriceEvent, nativePrice) == 44);
static_assert(VendorPriceEventSize == 48);

static_assert(offsetof(ItemChangeListener, structSize) == 0);
static_assert(offsetof(ItemChangeListener, flags) == 4);
static_assert(offsetof(ItemChangeListener, priority) == 8);
static_assert(offsetof(ItemChangeListener, reserved) == 12);
static_assert(offsetof(ItemChangeListener, callback) == 16);
static_assert(offsetof(ItemChangeListener, userData) == 24);
static_assert(offsetof(ItemChangeListener, kindMask) == 32);
static_assert(offsetof(ItemChangeListener, sideMask) == 36);
static_assert(offsetof(ItemChangeListener, reserved2) == 40);
static_assert(offsetof(ItemChangeListener, reserved3) == 44);
static_assert(ItemChangeListenerSize == 48);

static_assert(offsetof(ItemUseListener, structSize) == 0);
static_assert(offsetof(ItemUseListener, flags) == 4);
static_assert(offsetof(ItemUseListener, priority) == 8);
static_assert(offsetof(ItemUseListener, reserved) == 12);
static_assert(offsetof(ItemUseListener, callback) == 16);
static_assert(offsetof(ItemUseListener, userData) == 24);
static_assert(ItemUseListenerSize == 32);

static_assert(offsetof(ItemRequirementListener, structSize) == 0);
static_assert(offsetof(ItemRequirementListener, flags) == 4);
static_assert(offsetof(ItemRequirementListener, priority) == 8);
static_assert(offsetof(ItemRequirementListener, reserved) == 12);
static_assert(offsetof(ItemRequirementListener, callback) == 16);
static_assert(offsetof(ItemRequirementListener, userData) == 24);
static_assert(offsetof(ItemRequirementListener, itemType) == 32);
static_assert(offsetof(ItemRequirementListener, reserved2) == 36);
static_assert(ItemRequirementListenerSize == 40);

static_assert(offsetof(ItemGenerationListener, structSize) == 0);
static_assert(offsetof(ItemGenerationListener, flags) == 4);
static_assert(offsetof(ItemGenerationListener, priority) == 8);
static_assert(offsetof(ItemGenerationListener, reserved) == 12);
static_assert(offsetof(ItemGenerationListener, callback) == 16);
static_assert(offsetof(ItemGenerationListener, userData) == 24);
static_assert(ItemGenerationListenerSize == 32);

static_assert(offsetof(DurabilityLossListener, structSize) == 0);
static_assert(offsetof(DurabilityLossListener, flags) == 4);
static_assert(offsetof(DurabilityLossListener, priority) == 8);
static_assert(offsetof(DurabilityLossListener, reserved) == 12);
static_assert(offsetof(DurabilityLossListener, callback) == 16);
static_assert(offsetof(DurabilityLossListener, userData) == 24);
static_assert(DurabilityLossListenerSize == 32);

static_assert(offsetof(CubeListener, structSize) == 0);
static_assert(offsetof(CubeListener, flags) == 4);
static_assert(offsetof(CubeListener, priority) == 8);
static_assert(offsetof(CubeListener, reserved) == 12);
static_assert(offsetof(CubeListener, callback) == 16);
static_assert(offsetof(CubeListener, userData) == 24);
static_assert(CubeListenerSize == 32);

static_assert(offsetof(CubeOutputListener, structSize) == 0);
static_assert(offsetof(CubeOutputListener, flags) == 4);
static_assert(offsetof(CubeOutputListener, priority) == 8);
static_assert(offsetof(CubeOutputListener, reserved) == 12);
static_assert(offsetof(CubeOutputListener, callback) == 16);
static_assert(offsetof(CubeOutputListener, userData) == 24);
static_assert(CubeOutputListenerSize == 32);

static_assert(offsetof(VendorPriceListener, structSize) == 0);
static_assert(offsetof(VendorPriceListener, flags) == 4);
static_assert(offsetof(VendorPriceListener, priority) == 8);
static_assert(offsetof(VendorPriceListener, reserved) == 12);
static_assert(offsetof(VendorPriceListener, callback) == 16);
static_assert(offsetof(VendorPriceListener, userData) == 24);
static_assert(VendorPriceListenerSize == 32);

}

struct ItemInteractionService {
	static constexpr ServiceId Id         = ServiceId::ItemInteraction;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                            serviceSize;
	uint32_t                                            serviceVersion;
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
	/// If D2RLoader cannot create a handle, it skips the callback without counting a fault.
	///
	/// D2RLoader logs a callback fault or an invalid answer and treats it as Continue. It removes this listener
	/// on the third fault. A fault in D2RLoader or the game below the callback does not count against the listener.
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
	ItemInteractions::RegisterListenerFn                registerListener;
	/// Removes a listener and waits for its running calls on other threads to finish.
	///
	/// An item decision can remove a listener that called it on the same thread. That call resumes after the
	/// nested callback returns. Keep its user data valid until it finishes.
	/// @param context The context of the plugin that owns the listener. It must not be null.
	/// @param handle A listener handle from this service. It must not be InvalidHandle.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound No listener has this handle.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not acquire access to a loading, active, faulted, or closing plugin for
	/// this context.
	/// @retval Unavailable D2RLoader caught an exception while removing an auto pickup, item change or decision listener.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	ItemInteractions::UnregisterListenerFn              unregisterListener;
	uint32_t                                            supportedContainerMask;
	uint32_t                                            reserved;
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
	/// gives unit handles, which hold no record. With no listener the auto pickup behaves as in the game.
	///
	/// D2RLoader logs a callback fault or an invalid decision and restores Native before the next listener runs.
	/// It removes this listener on the third fault. A fault in D2RLoader or the game does not count against it.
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
	ItemInteractions::RegisterAutoPickupListenerFn      registerAutoPickupListener;
	/// Registers a notice after an item change completes. The notice cannot change the result.
	///
	/// The host game thread reports changes to player and ground items. Only the host reports Created in D2RLoader 1.4.2.
	/// Each stock action sends one notice for the change. A plugin action sends the same notice with origin Plugin.
	/// For a prepared item change, the host sends notices only as it applies the changes. A later decision can
	/// run before an earlier notice. Picking up gold does not send a separate Created notice for excess gold.
	/// The client thread reports changes it learns about. If an update can also give the client its first copy of an item,
	/// the client reports it only if it knew the item before the update or still tracks its removal from the old place.
	/// A new ground item or an item made directly in the inventory gives no client notice when it first arrives.
	/// Removing an item without placing it again gives no client Moved notice.
	/// The client can lose a starting place if another item update arrives first or a large transaction removes too many items before placing them.
	/// A socket insert or runeword insert can send no client notice if the socketed item's starting place is lost.
	/// Depositing into an existing Advanced Stash counter sends no client Deposited notice. A deposit that makes a new counter can report no starting place.
	/// A drop can report no starting place. If the client has lost that place and no longer knows the item, the drop can send no client notice.
	/// An item already on the ground sends no notice when it comes into view.
	/// See ItemChangeEvent for when an item is still readable and when the game sends no notice.
	///
	/// D2RLoader logs a callback fault with the plugin name and the game continues. It removes the listener after its
	/// third fault. A fault in D2RLoader or the game below the callback does not count against the listener.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to ItemChangeListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags, reserved, reserved2, or reserved3 is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than ItemChangeListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterItemChangeListenerFn      registerItemChangeListener;
	/// Registers a decision when the Uninterruptable state (54) blocks an item use.
	///
	/// Dead or dying players send no event. The host checks the final command after command wrappers have had
	/// a chance to change it. If a wrapper stops the command, there is no host event. On the client the event
	/// covers inventory and belt use only. A transient item state still blocks the use without an event.
	///
	/// Native keeps the block. Allow passes only the state check for this use. All other game checks still run.
	/// Deny is invalid. To refuse a use, wrap the client command with NetworkService.wrapClientCommand.
	///
	/// Each listener sees the decision of the listeners before it. Give the same answer on the host and client.
	/// In single player the plugin gets both calls when both checks run.
	///
	/// D2RLoader logs a callback fault or an invalid answer and restores Native before the next listener runs.
	/// It removes this listener on the third fault. A fault in D2RLoader or the game does not count against it.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to ItemUseListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than ItemUseListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterItemUseListenerFn         registerItemUseListener;
	/// Registers a decision before the game uses the result of an item requirement check.
	///
	/// The host game thread and the client thread call the listener with the required values and the checks that failed.
	/// Each listener sees the decision of the listeners before it. Native keeps the game's result. Allow makes the
	/// requirement check pass and Deny makes it fail. getItemRequirements reports usable after these decisions.
	/// Give the same answer on the host and client so that the client shows the result that the host applies. In single
	/// player one plugin can receive both calls. The game can check many items in one frame, so return quickly.
	///
	/// D2RLoader logs a callback fault or an invalid answer and restores Native before the next listener runs.
	/// It removes this listener on the third fault. A fault in D2RLoader or the game does not count against it.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to ItemRequirementListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags, reserved, or reserved2 is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than ItemRequirementListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterItemRequirementListenerFn registerItemRequirementListener;
	/// Registers a decision before the host rolls the quality and affixes of a new item.
	///
	/// On the host game thread, the plugin can change the item level, quality, and whether the item is ethereal or
	/// identified. Each listener sees earlier edits. A decision does not guarantee that the item will appear.
	/// For example, during gold pickup the host can ask about a new pile and then discard it. The game always
	/// identifies an excess pile that it places, even if a listener asked to leave it unidentified.
	///
	/// D2RLoader logs a callback fault or an invalid edit and restores the game's inputs before the next listener runs.
	/// It removes this listener on the third fault. A fault in D2RLoader or the game does not count against it.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to ItemGenerationListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than ItemGenerationListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterItemGenerationListenerFn  registerItemGenerationListener;
	/// Registers a decision before the host subtracts durability or quantity because of item use.
	///
	/// On the host game thread, the plugin can change the amount to subtract. Each listener sees the amount set by the
	/// listeners before it. Zero stops the loss. It does not undo the use of the item.
	///
	/// D2RLoader logs a callback fault with the plugin name and uses the native result. It removes the listener after its
	/// third fault. A fault in D2RLoader or the game below the callback does not count against the listener.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to DurabilityLossListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than DurabilityLossListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterDurabilityLossListenerFn  registerDurabilityLossListener;
	/// Registers a decision after the host receives a Horadric Cube transmute command and before it looks for a recipe.
	///
	/// On the host game thread, each listener sees the action set by the listeners before it. Native lets the game look
	/// for its recipe. Set Handled if the plugin made its own exchange, or Reject to refuse the command. Neither runs
	/// the game's recipe or undoes an exchange that the plugin already made.
	///
	/// D2RLoader logs a callback fault or an invalid action and restores Native before the next listener runs.
	/// It removes this listener on the third fault. A fault in D2RLoader or the game does not count against it.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to CubeListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than CubeListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterCubeListenerFn            registerCubeListener;
	/// Registers a notice after a stock Horadric Cube transmute completes on the host game thread.
	///
	/// The notice gives the recipe row and the new items. The plugin cannot change the result with this notice.
	///
	/// D2RLoader logs a callback fault with the plugin name and the game continues. It removes the listener after its
	/// third fault. A fault in D2RLoader or the game below the callback does not count against the listener.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to CubeOutputListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than CubeOutputListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side server
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterCubeOutputListenerFn      registerCubeOutputListener;
	/// Registers a decision before the game uses a price for a purchase, sale, repair, or gamble.
	///
	/// The host game thread and the client thread call the listener. Each listener sees the price set by the listeners
	/// before it. Give the same price on the host and client so that the client shows the price that the host applies.
	/// Use inputs that agree on both sides. For example, for Buy, set price to nativePrice / 2 on both sides.
	/// If you apply a discount only when vendor is valid, the price shown can differ from the price charged.
	/// In single player one plugin can receive both calls. The game can price many items in one frame, so return quickly.
	/// A price check does not confirm a trade. For a queued trade, use the ItemMoveResult. The client can calculate
	/// the price again at dispatch, and the host can refuse a different price.
	///
	/// D2RLoader logs a callback fault or a negative price and restores the game's price before the next listener runs.
	/// It removes this listener on the third fault. A fault in D2RLoader or the game does not count against it.
	/// @param context The plugin context. It must not be null.
	/// @param listener The listener settings. Set structSize to VendorPriceListenerSize.
	/// @param handle Receives the listener handle. Remove the listener with unregisterListener.
	/// @retval Success handle has the new listener handle.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval InvalidArgument listener, its callback, or handle is null, or structSize is less than VendorPriceListenerSize.
	/// @retval OwnerInactive context is null or D2RLoader could not obtain access to a loading or active plugin.
	/// @retval Unavailable D2RLoader caught an exception while it created or saved the registration.
	/// @retval CallbackFault D2RLoader caught a fault while it read the listener or wrote the handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	ItemInteractions::RegisterVendorPriceListenerFn     registerVendorPriceListener;
};

inline constexpr uint32_t ItemInteractionServiceSize                           = static_cast<uint32_t>(sizeof(ItemInteractionService));
inline constexpr uint32_t ItemInteractionServiceRequiredSize                   = 24;
inline constexpr uint32_t ItemInteractionServiceSupportedContainerMaskFieldEnd = static_cast<uint32_t>(offsetof(ItemInteractionService, supportedContainerMask) + sizeof(uint32_t));
inline constexpr uint32_t ItemInteractionServiceAutoPickupFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerAutoPickupListener) + sizeof(ItemInteractions::RegisterAutoPickupListenerFn));
inline constexpr uint32_t ItemInteractionServiceItemChangeFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerItemChangeListener) + sizeof(ItemInteractions::RegisterItemChangeListenerFn));
inline constexpr uint32_t ItemInteractionServiceItemUseFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerItemUseListener) + sizeof(ItemInteractions::RegisterItemUseListenerFn));
inline constexpr uint32_t ItemInteractionServiceItemRequirementFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerItemRequirementListener) + sizeof(ItemInteractions::RegisterItemRequirementListenerFn));
inline constexpr uint32_t ItemInteractionServiceItemGenerationFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerItemGenerationListener) + sizeof(ItemInteractions::RegisterItemGenerationListenerFn));
inline constexpr uint32_t ItemInteractionServiceDurabilityLossFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerDurabilityLossListener) + sizeof(ItemInteractions::RegisterDurabilityLossListenerFn));
inline constexpr uint32_t ItemInteractionServiceCubeFieldEnd = static_cast<uint32_t>(offsetof(ItemInteractionService, registerCubeListener) + sizeof(ItemInteractions::RegisterCubeListenerFn));
inline constexpr uint32_t ItemInteractionServiceCubeOutputFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerCubeOutputListener) + sizeof(ItemInteractions::RegisterCubeOutputListenerFn));
inline constexpr uint32_t ItemInteractionServiceVendorPriceFieldEnd
    = static_cast<uint32_t>(offsetof(ItemInteractionService, registerVendorPriceListener) + sizeof(ItemInteractions::RegisterVendorPriceListenerFn));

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
static_assert(offsetof(ItemInteractionService, registerItemChangeListener) == 40);
static_assert(ItemInteractionServiceItemChangeFieldEnd == 48);
static_assert(offsetof(ItemInteractionService, registerItemUseListener) == 48);
static_assert(ItemInteractionServiceItemUseFieldEnd == 56);
static_assert(offsetof(ItemInteractionService, registerItemRequirementListener) == 56);
static_assert(ItemInteractionServiceItemRequirementFieldEnd == 64);
static_assert(offsetof(ItemInteractionService, registerItemGenerationListener) == 64);
static_assert(ItemInteractionServiceItemGenerationFieldEnd == 72);
static_assert(offsetof(ItemInteractionService, registerDurabilityLossListener) == 72);
static_assert(ItemInteractionServiceDurabilityLossFieldEnd == 80);
static_assert(offsetof(ItemInteractionService, registerCubeListener) == 80);
static_assert(ItemInteractionServiceCubeFieldEnd == 88);
static_assert(offsetof(ItemInteractionService, registerCubeOutputListener) == 88);
static_assert(ItemInteractionServiceCubeOutputFieldEnd == 96);
static_assert(offsetof(ItemInteractionService, registerVendorPriceListener) == 96);
static_assert(ItemInteractionServiceVendorPriceFieldEnd == 104);
static_assert(sizeof(ItemInteractionService) == 104);

}
