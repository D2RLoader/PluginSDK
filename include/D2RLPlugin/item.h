#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/native_types.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Inventory {

struct ItemTypeFourCC;

}

namespace Items {

inline constexpr uint32_t MaxProperties             = 64;
inline constexpr uint32_t MaxTransactionInputs      = 64;
inline constexpr uint32_t MaxTransactionOutputs     = 64;
inline constexpr uint32_t MaxExistingItemOperations = 4'096;
inline constexpr uint32_t DefaultValue              = std::numeric_limits<uint32_t>::max();
inline constexpr uint32_t RandomQualityRecord       = std::numeric_limits<uint32_t>::max();
inline constexpr uint32_t NoFailedOperation         = std::numeric_limits<uint32_t>::max();

/// Reports the outcome of an item service call. Each function lists the results it can return.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// The service completed the requested operation.
	Success              = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument      = 1,
	/// The service cannot perform this operation for the requested item, location, or options.
	Unsupported          = 2,
	/// The service could not obtain required game data, resources, or runtime state, or a native step failed.
	Unavailable          = 3,
	/// The requested operation conflicts with the current game state, such as an occupied cursor.
	Conflict             = 4,
	/// The item code or registration is unknown, or the item or location could not be found or reached.
	NotFound             = 5,
	/// The thread, game scope, page state or a pending operation prevents the call. After that operation ends,
	/// check the current items and places before trying again.
	Busy                 = 6,
	/// The plugin is not active or D2RLoader could not obtain access for it.
	OwnerInactive        = 7,
	/// The handle does not belong to the calling plugin or the required player.
	OwnerMismatch        = 8,
	/// The handle no longer identifies the same live player or item in the current session.
	StaleHandle          = 9,
	/// A fault occurred during the call or a callback, for example while reading input or writing output.
	CallbackFault        = 10,
	/// The custom page policy did not allow the item placement.
	PolicyRejected       = 11,
	/// The operation requires a local game or a game hosted by this process.
	NotAuthoritative     = 12,
	/// The tooltip buffer is absent or too small for the text and its null terminator.
	/// @since 0.4.0
	BufferTooSmall       = 13,
	/// The thread has neither host scope nor client scope.
	/// @since 0.6.0
	WrongThread          = 14,
	/// The item does not fit in the requested container or position.
	/// @since 0.6.0
	NoSpace              = 15,
	/// The operation would exceed a limit of the target.
	/// @since 0.6.0
	LimitReached         = 16,
	/// The source has less than the requested quantity.
	/// @since 0.6.0
	InsufficientQuantity = 17,
};

/// Identifies optional operations that D2RLoader advertises in ItemService::capabilities.
/// @origin d2rloader
/// @since 0.3.0
enum class ItemServiceCapability : uint64_t {
	/// The service supports creating items in shared stash tabs and moving items to or from those tabs.
	SharedStashWrite = 1ULL << 0U,
	/// The service supports adding an affix with augmentItemAffix.
	AffixAugment     = 1ULL << 1U,
	/// pickUpGroundItem accepts GroundPickupHostGold to collect only gold within the host's current reach.
	/// @since 0.6.0
	HostGoldPickup   = 1ULL << 2U,
};

constexpr auto ItemServiceCapabilityBit(ItemServiceCapability capability) noexcept -> uint64_t {
	return static_cast<uint64_t>(capability);
}

/// Identifies the game's item quality in a snapshot or selects a quality for creation or preview.
/// @origin game
/// @since 0.2.0
enum class Quality : uint32_t {
	/// No quality is specified. A creation or preview request cannot use this value.
	Unknown  = 0,
	/// Low quality, such as Cracked. A preview cannot use this quality.
	Inferior = 1,
	/// Standard quality, without a low or superior quality modifier.
	Normal   = 2,
	/// High base quality, distinct from Magic quality.
	Superior = 3,
	/// Magic quality, with room for at most one magic prefix and one magic suffix.
	Magic    = 4,
	/// An item from a SetItems row.
	Set      = 5,
	/// Rare quality, which can hold more magic affixes than Magic quality.
	Rare     = 6,
	/// An item from a UniqueItems row.
	Unique   = 7,
	/// The quality used for crafted items.
	Crafted  = 8,
};

/// Identifies an item's location as classified by D2RLoader or selects a destination for an item.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemContainer : uint32_t {
	/// D2RLoader could not classify the location, or there is no item to locate.
	Unknown       = 0,
	/// An equipped slot, such as a weapon or armor slot.
	Equipment     = 1,
	/// The item held on the player's cursor.
	Cursor        = 2,
	/// A slot in the player's belt.
	Belt          = 3,
	/// The player's main inventory grid.
	Inventory     = 4,
	/// The storage grid inside the Horadric Cube.
	Cube          = 5,
	/// The player's trade inventory page.
	Trade         = 6,
	/// The character's own stash grid.
	PersonalStash = 7,
	/// A stash tab shared between characters.
	SharedStash   = 8,
	/// A custom inventory page provided by D2RLoader.
	CustomPage    = 9,
	/// The item is on the ground in the game world.
	Ground        = 10,
	/// A socket in another item.
	/// @since 0.6.0
	Socket        = 11,
	/// The Advanced Stash, which stores a count for each item class.
	/// @since 0.6.0
	AdvancedStash = 12,
	/// A vendor's inventory.
	/// A gamble item is a vendor item while the trade with that vendor is open.
	/// On the host, the container is Unknown after the trade ends.
	/// @since 0.6.0
	Vendor        = 13,
};

/// Selects how D2RLoader chooses a position in an ItemDestination.
/// @origin d2rloader
/// @since 0.2.0
enum class Placement : uint32_t {
	/// Uses the first free grid position that fits, or the player's position for ground creation.
	Automatic = 0,
	/// Uses the supplied top-left grid cell or ground coordinates.
	Exact     = 1,
};

/// Identifies a place that can hold an item. The caller supplies a place for a request, or D2RLoader fills one as a result.
/// @origin d2rloader
/// @since 0.6.0
struct ItemPlace {
	/// The size of this structure in bytes. Set it to ItemPlaceSize.
	uint32_t      structSize;
	/// Request flags. Set this field to zero.
	uint32_t      flags;
	/// The unit that holds the item: a player, a unit with equipment, a socket parent, or a vendor.
	/// For Ground use zero. Otherwise zero selects the local player in client scope and is invalid in host scope.
	UnitHandle    owner;
	/// The kind of container, which determines the meaning of x and y.
	ItemContainer container;
	/// Automatic lets the game select the position. Exact uses the supplied position.
	Placement     placement;
	/// The page registration handle for CustomPage. It is unused for other containers.
	uint64_t      customPageHandle;
	/// The grid column, body location for Equipment, zero-based Belt slot or Socket index, or Ground subtile x.
	/// Unused for Cursor, AdvancedStash, and Vendor.
	uint32_t      x;
	/// The grid row or Ground subtile y. Unused for other containers.
	uint32_t      y;
	/// The zero-based SharedStash tab number. Unused for other containers.
	uint32_t      page;
	/// Reserved. Set this field to zero.
	uint32_t      reserved;
};

inline constexpr uint32_t ItemPlaceSize         = static_cast<uint32_t>(sizeof(ItemPlace));
inline constexpr uint32_t ItemPlaceRequiredSize = ItemPlaceSize;

static_assert(offsetof(ItemPlace, structSize) == 0);
static_assert(offsetof(ItemPlace, flags) == 4);
static_assert(offsetof(ItemPlace, owner) == 8);
static_assert(offsetof(ItemPlace, container) == 16);
static_assert(offsetof(ItemPlace, placement) == 20);
static_assert(offsetof(ItemPlace, customPageHandle) == 24);
static_assert(offsetof(ItemPlace, x) == 32);
static_assert(offsetof(ItemPlace, y) == 36);
static_assert(offsetof(ItemPlace, page) == 40);
static_assert(offsetof(ItemPlace, reserved) == 44);
static_assert(ItemPlaceSize == 48);

/// Selects where D2RLoader obtains the seeds for item creation.
/// @origin d2rloader
/// @since 0.2.0
enum class SeedMode : uint32_t {
	/// Uses game-generated seeds. Set both seed fields to zero.
	Random        = 0,
	/// Uses the supplied generationSeed and itemSeed. D2RLoader checks both values on the resulting item.
	Deterministic = 1,
};

/// Defines the optional bits that the plugin can set in ItemCreateSpec::flags.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemCreateFlag : uint32_t {
	/// Allows creation of a Unique item whose row was already generated in this game. Use only with Unique quality.
	AllowDuplicateUnique = 1U << 0U,
	/// Marks the item as a character start item, like an item from charstats.txt that a new character receives.
	/// @since 0.4.0
	StartItem            = 1U << 1U,
};

constexpr auto ItemCreateFlagBit(ItemCreateFlag flag) noexcept -> uint32_t {
	return static_cast<uint32_t>(flag);
}

inline constexpr uint32_t AllItemCreateFlags = ItemCreateFlagBit(ItemCreateFlag::AllowDuplicateUnique) | ItemCreateFlagBit(ItemCreateFlag::StartItem);

/// Selects what to do with items inserted into the sockets of an item that will be destroyed.
/// @origin d2rloader
/// @since 0.2.0
enum class SocketedItemPolicy : uint32_t {
	/// Refuses to destroy an item that contains any socketed item.
	RejectIfNotEmpty = 0,
	/// Permits destruction of the item and all items in its sockets.
	DestroyContents  = 1,
};

/// Defines the bits that select which fields a plugin requests to change in an item edit.
/// @origin d2rloader
/// @since 0.2.0
enum class EditField : uint32_t {
	/// Sets the stack quantity or amount of gold from ItemEdit::quantity.
	Quantity   = 1U << 0U,
	/// Sets the item's current durability, not its maximum durability.
	Durability = 1U << 1U,
	/// Sets or clears the identified state from the ItemStateIdentified bit in stateFlags.
	Identified = 1U << 2U,
	/// Sets the native item level, distinct from the level required to use the item.
	ItemLevel  = 1U << 3U,
	/// Uses ItemEdit::socketCount as the exact total number of sockets.
	Sockets    = 1U << 4U,
	/// Uses the ItemStateEthereal bit in stateFlags. An already ethereal item cannot be made non-ethereal.
	Ethereal   = 1U << 5U,
};

constexpr auto EditFieldBit(EditField field) noexcept -> uint32_t {
	return static_cast<uint32_t>(field);
}

inline constexpr uint32_t AllEditFields = EditFieldBit(EditField::Quantity) | EditFieldBit(EditField::Durability) | EditFieldBit(EditField::Identified) | EditFieldBit(EditField::ItemLevel)
                                        | EditFieldBit(EditField::Sockets) | EditFieldBit(EditField::Ethereal);

inline constexpr uint32_t ItemStateIdentified = 1U << 0U;
inline constexpr uint32_t ItemStateEthereal   = 1U << 1U;
inline constexpr uint32_t AllItemStates       = ItemStateIdentified | ItemStateEthereal;

constexpr auto ContainerBit(ItemContainer container) noexcept -> uint32_t {
	const uint32_t value = static_cast<uint32_t>(container);
	return value < 32 ? 1U << value : 0;
}

inline constexpr uint32_t AllItemContainers = 0xFFFFFFFFU;

// D2 item-table codes are four bytes and pad names shorter than four
// characters with ASCII spaces.
constexpr auto MakeItemCode(char first, char second = ' ', char third = ' ', char fourth = ' ') noexcept -> uint32_t {
	return static_cast<uint32_t>(static_cast<uint8_t>(first)) | (static_cast<uint32_t>(static_cast<uint8_t>(second)) << 8U) | (static_cast<uint32_t>(static_cast<uint8_t>(third)) << 16U)
	     | (static_cast<uint32_t>(static_cast<uint8_t>(fourth)) << 24U);
}

template <size_t Size>
constexpr auto MakeItemCode(const char (&value)[Size]) noexcept -> uint32_t {
	static_assert(Size >= 2 && Size <= 5, "Item code text must contain one through four characters.");
	return MakeItemCode(value[0], Size > 2 ? value[1] : ' ', Size > 3 ? value[2] : ' ', Size > 4 ? value[3] : ' ');
}

/// Describes one property that the plugin asks the game to apply during item creation.
///
/// A property uses one Properties.txt row, not an ItemStatCost.txt stat. The game applies it through
/// its Cube recipe engine, so one property can change several stats. Set minimum and maximum equal for an exact value.
/// @origin d2rloader
/// @since 0.2.0
struct PropertySpec {
	/// The numeric *Id of the Properties.txt row to apply.
	uint32_t propertyId;
	/// The parameter for that Properties.txt row. Many ordinary properties use zero.
	int32_t  parameter;
	/// The lower bound of the property's value. It cannot exceed maximum.
	int32_t  minimum;
	/// The upper bound of the property's value, in the units that the property uses.
	int32_t  maximum;
};

constexpr auto MakeExactProperty(uint32_t propertyId, int32_t value, int32_t parameter = 0) noexcept -> PropertySpec {
	return { propertyId, parameter, value, value };
}

/// Describes where to place an item. The plugin fills it for item creation or a move.
/// @origin d2rloader
/// @since 0.2.0
struct ItemDestination {
	/// The size of this structure in bytes. Set it to ItemDestinationSize.
	uint32_t      structSize;
	/// Destination flags. Set this field to zero.
	uint32_t      flags;
	/// The item location to use. Supported destinations depend on the operation.
	ItemContainer container;
	/// Finds the first free grid cell that fits or uses x and y. Automatic ground creation uses the player's position.
	Placement     placement;
	/// The page registration handle for a CustomPage destination. Set it to zero for other containers.
	uint64_t      customPageHandle;
	/// The horizontal coordinate of the top-left grid cell or ground position for Exact placement.
	uint32_t      x;
	/// The vertical coordinate of the top-left grid cell or ground position for Exact placement.
	uint32_t      y;
	/// The zero-based normal tab number for SharedStash. The destination and request sizes must include this field.
	/// @since 0.3.0
	uint32_t      sharedStashPage;
	/// Reserved. Set this field to zero.
	/// @since 0.3.0
	uint32_t      reserved;
};

/// Describes an item to create and where to place it. The plugin fills this structure.
///
/// Affix slots use one-based IDs in the game's combined MagicSuffix, MagicPrefix, and AutoMagic table.
/// For example, with 10 suffix rows, MagicPrefix table-local ID 1 has combined ID 11.
/// For a forced Unique, D2RLoader checks the game's record for rows 0 through 4095 unless you set AllowDuplicateUnique.
/// Do not rely on this check for higher rows.
/// @origin d2rloader
/// @since 0.2.0
struct ItemCreateSpec {
	/// The size of this structure in bytes. Set it to ItemCreateSpecSize.
	uint32_t            structSize;
	/// A mask of ItemCreateFlag bits. Zero keeps the default creation rules.
	uint32_t            flags;
	/// The game's four-byte base item code. Use MakeItemCode to encode it.
	uint32_t            code;
	/// The requested game quality. Select Inferior through Crafted.
	Quality             quality;
	/// The zero-based SetItems or UniqueItems row for forced creation. Use RandomQualityRecord to leave the row to the game.
	uint32_t            qualityRecordId;
	/// The requested native item level, from 1 to INT32_MAX. The game must be able to create the item at that level.
	uint32_t            itemLevel;
	/// Up to three forced prefixes. Each nonzero combined ID must refer to MagicPrefix. Zero leaves that slot unforced.
	uint32_t            prefixIds[3];
	/// Up to three forced suffixes. Each nonzero combined ID must refer to MagicSuffix. Zero leaves that slot unforced.
	uint32_t            suffixIds[3];
	/// Selects game-generated seeds or the supplied seed pair.
	SeedMode            seedMode;
	/// The native initialization seed to use in Deterministic mode. Set it to zero in Random mode.
	uint32_t            generationSeed;
	/// The native saved item seed to use in Deterministic mode. Set it to zero in Random mode.
	uint32_t            itemSeed;
	/// The requested positive stack quantity or gold amount, at most INT32_MAX and within the applicable stack limit.
	/// Use DefaultValue to keep the game's default quantity.
	uint32_t            quantity;
	/// The requested current durability, at most the item's maximum. Use DefaultValue to keep the game's default durability.
	uint32_t            durability;
	/// The exact number of empty sockets requested, from zero to six and subject to the item's limit.
	uint32_t            socketCount;
	/// A mask of ItemStateIdentified and ItemStateEthereal. Zero requests neither state.
	uint32_t            stateFlags;
	/// The number of entries in properties, at most MaxProperties.
	uint32_t            propertyCount;
	/// The array of properties to apply. It may be null if propertyCount is zero.
	const PropertySpec* properties;
	/// Where to place the new item, for example in an inventory grid, on the cursor, or on the ground.
	ItemDestination     destination;
};

inline constexpr uint32_t ItemTraitUsesDurability = 1U << 0U;
inline constexpr uint32_t ItemTraitStackable      = 1U << 1U;

inline constexpr uint32_t ItemFlagNone                  = 0x00000000;
inline constexpr uint32_t ItemFlagNewItem               = 0x00000001;
inline constexpr uint32_t ItemFlagTarget                = 0x00000002;
inline constexpr uint32_t ItemFlagTargeting             = 0x00000004;
inline constexpr uint32_t ItemFlagDeleted               = 0x00000008;
inline constexpr uint32_t ItemFlagIdentified            = 0x00000010;
inline constexpr uint32_t ItemFlagQuantity              = 0x00000020;
inline constexpr uint32_t ItemFlagSwitchIn              = 0x00000040;
inline constexpr uint32_t ItemFlagSwitchOut             = 0x00000080;
inline constexpr uint32_t ItemFlagBroken                = 0x00000100;
inline constexpr uint32_t ItemFlagRepaired              = 0x00000200;
inline constexpr uint32_t ItemFlagUnk1                  = 0x00000400;
inline constexpr uint32_t ItemFlagSocketed              = 0x00000800;
inline constexpr uint32_t ItemFlagNoSell                = 0x00001000;
inline constexpr uint32_t ItemFlagInStore               = 0x00002000;
inline constexpr uint32_t ItemFlagNoEquip               = 0x00004000;
inline constexpr uint32_t ItemFlagNamed                 = 0x00008000;
inline constexpr uint32_t ItemFlagIsEar                 = 0x00010000;
inline constexpr uint32_t ItemFlagStartItem             = 0x00020000;
inline constexpr uint32_t ItemFlagUnk2                  = 0x00040000;
inline constexpr uint32_t ItemFlagInit                  = 0x00080000;
inline constexpr uint32_t ItemFlagUnk3                  = 0x00100000;
inline constexpr uint32_t ItemFlagCompactSave           = 0x00200000;
inline constexpr uint32_t ItemFlagEthereal              = 0x00400000;
inline constexpr uint32_t ItemFlagJustSaved             = 0x00800000;
inline constexpr uint32_t ItemFlagPersonalized          = 0x01000000;
inline constexpr uint32_t ItemFlagLowQuality            = 0x02000000;
inline constexpr uint32_t ItemFlagRuneword              = 0x04000000;
inline constexpr uint32_t ItemFlagItem                  = 0x08000000;
inline constexpr uint32_t ItemFlagChronicleRangeMaximum = 0x10000000;
inline constexpr uint32_t ItemFlagTooltipRangePreview   = 0x40000000;
inline constexpr uint32_t ItemFlagChroniclePreview      = 0x80000000;

/// Holds a copy of an item's identity, location, and basic state. D2RLoader fills this snapshot.
///
/// The fields from unit to maximumQuantity are present when structSize is at least ItemInfoUnitFieldEnd.
/// @origin d2rloader
/// @since 0.2.0
struct ItemInfo {
	/// The size in bytes. Set it to ItemInfoSize for a read. D2RLoader writes the size of the snapshot it filled.
	uint32_t      structSize;
	/// Snapshot flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// The item handle that D2RLoader assigned to the calling plugin, or InvalidItemHandle for a read by UnitHandle.
	ItemHandle    handle;
	/// The game's four-byte base item code, or zero if the base item row is unavailable.
	uint32_t      code;
	/// The game's base item class ID, which identifies the item data row.
	uint32_t      classId;
	/// The game's runtime unit ID, distinct from the SDK item handle.
	uint32_t      runtimeId;
	/// The location that D2RLoader determined from the item's native mode and inventory page.
	ItemContainer container;
	/// The game's inventory page number, or -1 if the item has no page.
	int32_t       inventoryPage;
	/// The zero-based shared stash tab number, or UINT32_MAX if the tab is unknown or the item is elsewhere.
	uint32_t      sharedStashPage;
	/// The game's body location ID for the item's equipment slot.
	int32_t       bodyLocation;
	/// The horizontal position from the game's item location snapshot.
	int32_t       x;
	/// The vertical position from the game's item location snapshot.
	int32_t       y;
	/// The game's current quality number for the item.
	Quality       quality;
	/// The game's current item level, not the level required to use the item.
	uint32_t      itemLevel;
	/// The stack quantity or amount of gold. A non-stackable item other than gold has a quantity of one.
	int32_t       quantity;
	/// The item's current durability from the game's Durability stat.
	int32_t       durability;
	/// The maximum durability calculated by the game for this item.
	int32_t       maximumDurability;
	/// The zero-based row in LowQualityItems, SetItems, or UniqueItems for Inferior, Set, or Unique quality, respectively.
	/// Do not use this field for other qualities.
	int32_t       qualityRecordId;
	/// The game's item initialization seed.
	uint32_t      generationSeed;
	/// The game's saved starting seed for the item.
	uint32_t      itemSeed;
	/// A mask of ItemStateIdentified and ItemStateEthereal for the item's current state.
	uint32_t      stateFlags;
	/// The total number of sockets, including empty sockets.
	uint32_t      socketCount;
	/// The number of items inserted into the sockets.
	uint32_t      socketedItemCount;
	/// Three prefix slots in the same combined ID space as ItemCreateSpec. For a completed runeword,
	/// prefixIds[0] instead contains the game's name string ID for the runeword.
	uint32_t      prefixIds[3];
	/// Three suffix slots in the same combined ID space as ItemCreateSpec.
	uint32_t      suffixIds[3];
	/// The unit handle of the item.
	/// @since 0.6.0
	UnitHandle    unit;
	/// The unit whose inventory holds the item, or zero. For a socket child, this is the owner of the socket parent.
	/// @since 0.6.0
	UnitHandle    owner;
	/// The item that holds this item in a socket, or zero if it is not in a socket.
	/// @since 0.6.0
	UnitHandle    socketParent;
	/// The base item's primary row in ItemTypes.
	/// @since 0.6.0
	uint32_t      typeId;
	/// The base item's width in inventory cells.
	/// @since 0.6.0
	uint32_t      width;
	/// The base item's height in inventory cells.
	/// @since 0.6.0
	uint32_t      height;
	/// The game's inventory graphic index for this item's picture variant.
	/// @since 0.6.0
	uint32_t      graphic;
	/// The game's item format number as stored on the item.
	/// @since 0.6.0
	uint32_t      format;
	/// The full item flag word. Use the ItemFlag constants to test named bits.
	/// @since 0.6.0
	uint32_t      nativeFlags;
	/// A mask of ItemTraitUsesDurability and ItemTraitStackable.
	/// @since 0.6.0
	uint32_t      traits;
	/// The maximum stack quantity, or zero for an item that does not stack.
	/// @since 0.6.0
	uint32_t      maximumQuantity;
};

inline constexpr uint32_t RequirementLevel     = 1U << 0U;
inline constexpr uint32_t RequirementStrength  = 1U << 1U;
inline constexpr uint32_t RequirementDexterity = 1U << 2U;
inline constexpr uint32_t RequirementClass     = 1U << 3U;

/// Holds the requirements to use an item and the game's decision for one unit. D2RLoader fills this snapshot.
/// @origin d2rloader
/// @since 0.6.0
struct ItemRequirements {
	/// The size in bytes. Set it to ItemRequirementsSize before the call.
	uint32_t structSize;
	/// Snapshot flags. Set this field to zero.
	uint32_t flags;
	/// The required character level.
	uint32_t level;
	/// The required strength in displayed stat units.
	uint32_t strength;
	/// The required dexterity in displayed stat units.
	uint32_t dexterity;
	/// The required class ID, or UINT32_MAX if any class can use the item.
	uint32_t classId;
	/// A mask of the Requirement bits for the requirements the unit does not meet.
	uint32_t failedMask;
	/// The game's final decision for the unit: 1 if it can use the item, or 0 if it cannot.
	uint32_t usable;
};

inline constexpr uint32_t ItemRequirementsSize = static_cast<uint32_t>(sizeof(ItemRequirements));
static_assert(offsetof(ItemRequirements, structSize) == 0);
static_assert(offsetof(ItemRequirements, flags) == 4);
static_assert(offsetof(ItemRequirements, level) == 8);
static_assert(offsetof(ItemRequirements, strength) == 12);
static_assert(offsetof(ItemRequirements, dexterity) == 16);
static_assert(offsetof(ItemRequirements, classId) == 20);
static_assert(offsetof(ItemRequirements, failedMask) == 24);
static_assert(offsetof(ItemRequirements, usable) == 28);
static_assert(ItemRequirementsSize == 32);

/// Receives a copy of each socketed item during forEachSocketedItem.
/// @param context The plugin context from the call.
/// @param item The item snapshot. The pointer is valid only during this callback.
/// @param socketIndex The zero-based socket index.
/// @param userData The pointer from the call, which can be null.
/// @retval Continue Visit the next socketed item if there is one.
/// @retval Stop End the enumeration and return Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using SocketedItemCallback = Units::Visit(__cdecl*)(const PluginContext* context, const ItemInfo* item, uint32_t socketIndex, void* userData) noexcept;

inline constexpr uint32_t ItemDetailRuneword = 1U << 0U;

/// Holds one entry that D2RLoader copies from an item-owned magic stat list, not the item's final stat total.
/// Several entries can have the same statId and layer.
/// @origin d2rloader
/// @since 0.4.0
struct ItemStatValue {
	/// The game's stat ID from the list entry, as used by ItemStatCost.
	uint32_t statId;
	/// The game's layer value for this entry. Its meaning depends on the stat ID.
	uint32_t layer;
	/// The raw value in native stat units for this entry alone.
	int32_t  value;
	/// The native flags of the stat list that supplied this entry.
	uint32_t listFlags;
};

/// Holds an item's low quality or runeword details and its stat count. D2RLoader fills it for getItemDetails.
/// @origin d2rloader
/// @since 0.4.0
struct ItemDetails {
	/// The size of this structure in bytes. Set it to ItemDetailsSize before the call. D2RLoader also writes that size.
	uint32_t structSize;
	/// A mask that contains ItemDetailRuneword for a completed runeword and is zero otherwise.
	uint32_t flags;
	/// The zero-based LowQualityItems row for an Inferior item, or -1 if there is no valid row.
	int32_t  lowQualityRecordId;
	/// The zero-based Runes row, or -1 if the recipe and stored name ID do not identify a matching row.
	int32_t  runewordRecordId;
	/// The game's stored runeword name string ID, or zero if the item is not a completed runeword.
	uint32_t runewordNameId;
	/// The number of item-owned magic stat entries, including repeated IDs. The stats array must have room for this many.
	uint32_t statCount;
};

/// Describes one exact stat total that the plugin requests across the preview item's magic stat lists.
/// @origin d2rloader
/// @since 0.4.0
struct ItemPreviewStat {
	/// The game's ItemStatCost stat ID. It must fit in 16 bits and refer to an existing row.
	uint32_t statId;
	/// The game's stat layer to override. Each stat ID and layer pair may appear only once in the request.
	uint32_t layer;
	/// The exact total in native stat units. For example, a MaxHp value of 5120 means +20 life.
	int32_t  value;
};

// Show the same stat ranges as holding Ctrl while hovering an identified item.
// This flag alone selects ranges. Ctrl, controller input, and the player's
// range setting do not change preview formatting. Without this flag, previews
// show item values.
inline constexpr uint32_t ItemPreviewShowStatRanges = 1U << 0U;

/// Describes a temporary display item for getItemPreviewTooltip. The plugin fills this structure.
///
/// The preview does not change gameplay items, unique-drop flags, or the player's inventory.
/// Unspecified rolls use the game's preview values. These examples do not predict the result of a purchase.
/// @origin d2rloader
/// @since 0.4.0
struct ItemPreviewSpec {
	/// The size of this structure in bytes. Set it to ItemPreviewSpecSize.
	uint32_t               structSize;
	/// Set ItemPreviewShowStatRanges to show ranges or zero to show values. Other bits are invalid.
	uint32_t               flags;
	/// The game's four-byte base item code. Use MakeItemCode to encode it.
	uint32_t               code;
	/// The requested game quality. Select Normal through Crafted. Inferior is not supported.
	Quality                quality;
	/// The zero-based SetItems or UniqueItems row for Set or Unique quality. Use UINT32_MAX for other qualities.
	uint32_t               qualityRecordId;
	/// The zero-based Runes row for a Normal or Superior item, or UINT32_MAX for no runeword.
	uint32_t               runewordRecordId;
	/// The native item level to use for the preview, from 1 to 99.
	uint32_t               itemLevel;
	/// A mask of ItemStateIdentified and ItemStateEthereal for the preview item. Zero sets neither state.
	uint32_t               stateFlags;
	/// The requested number of sockets, from zero to six. It must match the rune count if a runeword is specified.
	uint32_t               socketCount;
	/// One-based MagicPrefix IDs, not combined IDs. Zero omits the prefix. Magic quality can use only the first slot.
	/// Rare and Crafted quality can use all three slots. Other qualities must leave all slots zero.
	uint32_t               prefixIds[3];
	/// One-based MagicSuffix IDs, not combined IDs. Zero omits the suffix. Magic quality can use only the first slot.
	/// Rare and Crafted quality can use all three slots. Other qualities must leave all slots zero.
	uint32_t               suffixIds[3];
	/// The number of entries in stats, at most MaxItemPreviewStats.
	uint32_t               statCount;
	/// The stat overrides, or null if statCount is zero. They apply after the game's quality and affix properties.
	const ItemPreviewStat* stats;
};

inline constexpr uint32_t ItemPreviewSpecSize = static_cast<uint32_t>(sizeof(ItemPreviewSpec));
inline constexpr uint32_t MaxItemPreviewStats = 128;
static_assert(sizeof(ItemPreviewStat) == 12);
static_assert(offsetof(ItemPreviewSpec, stats) == 64);
static_assert(sizeof(ItemPreviewSpec) == 72);

/// Describes an edit that the plugin requests on an existing item. The item keeps its handle and native unit.
///
/// D2RLoader cannot safely reverse the game's 3/2 base stat adjustment for ethereal items.
/// An edit cannot turn the ethereal state off.
/// @origin d2rloader
/// @since 0.2.0
struct ItemEdit {
	/// The size of this structure in bytes. Set it to ItemEditSize.
	uint32_t structSize;
	/// Edit flags. Set this field to zero.
	uint32_t flags;
	/// A nonzero mask of EditField bits that selects the values to change.
	uint32_t fields;
	/// The requested ItemStateIdentified and ItemStateEthereal bits. Only the states selected by fields change.
	uint32_t stateFlags;
	/// The new positive stack quantity or gold amount, at most INT32_MAX and subject to the stack limit where applicable.
	uint32_t quantity;
	/// The new current durability, from zero to the maximum, for an item with durability.
	uint32_t durability;
	/// The new native item level, from 1 to INT32_MAX.
	uint32_t itemLevel;
	/// The new total socket count. It cannot exceed six or the item's limit, or be less than the occupied socket count.
	uint32_t socketCount;
};

/// Describes one item that the plugin wants to consume in an exchange.
/// @origin d2rloader
/// @since 0.2.0
struct TransactionInput {
	/// The handle of an item that belongs to the transaction's player. Use each handle only once in the transaction.
	ItemHandle         item;
	/// The positive logical quantity to consume. A non-stackable item other than gold counts as one.
	/// A partial debit updates the stack or gold in place. Committing a whole debit destroys the item.
	uint32_t           quantity;
	/// Whether a whole debit can destroy items inserted into the consumed item's sockets.
	SocketedItemPolicy socketedItemPolicy;
};

/// Describes an exchange of existing items for new items. The plugin fills it for executeTransaction.
///
/// D2RLoader does not commit if validation, creation, placement, or capacity checks fail.
/// It destroys staged outputs and attempts to restore any inputs that it detached before commit.
/// @origin d2rloader
/// @since 0.2.0
struct Transaction {
	/// The size of this structure in bytes. Set it to TransactionSize.
	uint32_t                structSize;
	/// Exchange flags. Set this field to zero.
	uint32_t                flags;
	/// The handle of the player associated with all inputs and outputs.
	PlayerHandle            player;
	/// The number of entries in inputs, from 1 to MaxTransactionInputs.
	uint32_t                inputCount;
	/// The number of entries in outputs, from zero to MaxTransactionOutputs.
	uint32_t                outputCount;
	/// The non-null array of inputs to consume.
	const TransactionInput* inputs;
	/// The array of creation specs, all with the same structSize, or null if outputCount is zero.
	const ItemCreateSpec*   outputs;
	/// The writable array for the output handles, or null if outputCount is zero. D2RLoader writes handles after commit.
	ItemHandle*             outputItems;
	/// The number of handles that outputItems can hold. It must be at least outputCount.
	uint32_t                outputCapacity;
	/// Reserved. Set this field to zero.
	uint32_t                reserved;
};

/// Holds the output count of an exchange. The plugin supplies the buffer and D2RLoader fills it for executeTransaction.
/// @origin d2rloader
/// @since 0.2.0
struct TransactionResult {
	/// The size in bytes. Set it to TransactionResultSize before the call. D2RLoader also writes that size.
	uint32_t structSize;
	/// Exchange result flags. D2RLoader sets this field to zero.
	uint32_t flags;
	/// The number of handles written to Transaction::outputItems after commit. D2RLoader initializes the count to zero.
	uint32_t outputCount;
	/// Reserved. D2RLoader writes zero.
	uint32_t reserved;
};

/// Selects the payload that the plugin supplies in an ExistingItemOperation.
/// @origin d2rloader
/// @since 0.2.0
enum class ExistingItemOperationKind : uint32_t {
	/// Uses debit to reduce the amount without consuming the whole item.
	Debit               = 1,
	/// Uses edit to change reversible fields on the item.
	Edit                = 2,
	/// Uses move to place the same item in a storage grid.
	Move                = 3,
	/// Uses place to move the same item to the specified destination.
	/// Socket inserts follow the other moves. Direct inserts run in request order, then at most one insert uses
	/// the game's socket command. D2RLoader selects that command in request order, using the original socket count.
	/// It selects an already flagged runeword or a matching, allowed recipe that fills the last socket and has no
	/// runeword stat list yet. Actual activation uses the socket count after the filler takes effect on either path.
	/// A direct insert can activate a runeword without a retry. Exact must name the next slot in execution order.
	/// Only a command whose first insert leaves the runeword flag set saves the players and retries the insert.
	/// Both passes belong to the same operation.
	/// @since 0.6.0
	Place               = 4,
	/// Uses stashChange to change a material count without an input item.
	/// @since 0.6.0
	AdvancedStashChange = 5,
};

/// Describes a partial debit that the plugin requests in an existing item transaction.
/// @origin d2rloader
/// @since 0.2.0
struct ExistingItemDebit {
	/// The positive amount to subtract from the logical quantity. At least one must remain.
	uint32_t quantity;
	/// Reserved. Set this field to zero.
	uint32_t reserved;
};

/// Describes reversible changes that the plugin requests in an existing item transaction. Use Debit to change quantity.
/// @origin d2rloader
/// @since 0.2.0
struct ExistingItemEdit {
	/// A nonzero mask of the Durability, Identified, and ItemLevel bits of EditField. Other bits are invalid.
	uint32_t fields;
	/// Set ItemStateIdentified to identify the item or zero to clear it. Set zero if fields does not select Identified.
	uint32_t stateFlags;
	/// The new current durability, from zero to the item's maximum, when fields selects Durability.
	uint32_t durability;
	/// The new native item level, from 1 to INT32_MAX, when fields selects ItemLevel.
	uint32_t itemLevel;
};

/// Describes a move that the plugin requests in an existing item transaction.
/// @origin d2rloader
/// @since 0.2.0
struct ExistingItemMove {
	/// The destination grid: inventory, Cube, personal stash, shared stash, or the current custom page.
	ItemDestination destination;
};

/// Describes a change to a material count in the transaction player's Advanced Stash.
/// @origin d2rloader
/// @since 0.6.0
struct ExistingItemStashChange {
	/// The base item class ID of the material.
	uint32_t classId;
	/// The signed number of items to add or subtract.
	int32_t  delta;
};

inline constexpr uint32_t AllExistingItemEditFields = EditFieldBit(EditField::Durability) | EditFieldBit(EditField::Identified) | EditFieldBit(EditField::ItemLevel);

/// Describes one operation that the plugin requests on an existing item. It keeps the item's handle and native identity.
///
/// Debit and Edit accept stored items or items on the cursor. Move accepts items in an inventory, Cube,
/// personal stash, shared stash, or the current custom page. It rejects moves involving equipment, the cursor,
/// the belt, trade, a corpse, or the ground before mutation. Shared stash moves require SharedStashWrite.
/// @origin d2rloader
/// @since 0.2.0
struct ExistingItemOperation {
	/// The size of this structure in bytes. Set it to ExistingItemOperationSize.
	uint32_t                  structSize;
	/// Operation flags. Set this field to zero.
	uint32_t                  flags;
	/// The operation to perform. This value selects the corresponding union field.
	ExistingItemOperationKind kind;
	/// Reserved. Set this field to zero.
	uint32_t                  reserved;
	/// The handle of the item to change. Each valid handle can appear only once in the transaction.
	/// Set it to InvalidItemHandle for AdvancedStashChange.
	ItemHandle                item;

	union {
		/// The amount to subtract when kind is Debit.
		ExistingItemDebit debit;
		/// The reversible field changes to apply when kind is Edit.
		ExistingItemEdit  edit;
		/// The destination to use when kind is Move.
		ExistingItemMove  move;
		/// Reserved storage for the union. No value of kind selects this field.
		uint8_t           reservedData[32];
	};

	// Place reads place. AdvancedStashChange reads stashChange. Other kinds ignore this union.
	union {
		/// The destination when kind is Place. The entry must include ExistingItemOperationPlaceFieldEnd.
		/// @since 0.6.0
		ItemPlace               place;
		/// The change to a material count when kind is AdvancedStashChange. The entry must include ExistingItemOperationStashChangeFieldEnd.
		/// @since 0.6.0
		ExistingItemStashChange stashChange;
	};
};

/// Describes a batch of changes to existing items. The plugin fills it for executeExistingItemTransaction.
/// @origin d2rloader
/// @since 0.2.0
struct ExistingItemTransaction {
	/// The size of this structure in bytes. Set it to ExistingItemTransactionSize.
	uint32_t                     structSize;
	/// Batch flags. Set this field to zero.
	uint32_t                     flags;
	/// The handle of the player whose items the batch changes.
	PlayerHandle                 player;
	/// The number of entries in operations, from 1 to MaxExistingItemOperations.
	uint32_t                     operationCount;
	/// Reserved. Set this field to zero.
	uint32_t                     reserved;
	/// The non-null array of operations. Every entry must have the same structSize.
	const ExistingItemOperation* operations;
};

/// Holds the batch outcome. The plugin supplies the buffer and D2RLoader fills it for executeExistingItemTransaction.
/// @origin d2rloader
/// @since 0.2.0
struct ExistingItemTransactionResult {
	/// The size in bytes. Set it to ExistingItemTransactionResultSize before the call. D2RLoader also writes that size.
	uint32_t structSize;
	/// Batch result flags. D2RLoader sets this field to zero.
	uint32_t flags;
	/// The number of operations committed. The failure result contains zero.
	uint32_t committedOperationCount;
	/// The zero-based index of the failed operation, or NoFailedOperation on success or if no operation was identified.
	uint32_t failureIndex;
};

/// Describes the plugin's request to split a stored stack onto an empty cursor. The source keeps its saved identity.
/// @origin d2rloader
/// @since 0.3.0
struct SplitStackRequest {
	/// The size of this structure in bytes. Set it to SplitStackRequestSize.
	uint32_t     structSize;
	/// Split flags. Set this field to zero.
	uint32_t     flags;
	/// The handle of the player who owns the stack and whose cursor receives the new stack.
	PlayerHandle player;
	/// The handle of the stored, stackable item to split. It cannot be gold or have filled sockets. It keeps this handle.
	ItemHandle   sourceItem;
	/// The positive number to move to the new stack. At least one must remain in the source stack.
	uint32_t     quantity;
	/// Reserved. Set this field to zero.
	uint32_t     reserved;
};

/// Holds the new stack and remaining quantity. The plugin supplies the buffer and D2RLoader fills it for splitStack.
/// @origin d2rloader
/// @since 0.3.0
struct SplitStackResult {
	/// The size of this structure in bytes. Set it to SplitStackResultSize before the call. D2RLoader also writes that size.
	uint32_t   structSize;
	/// Split result flags. D2RLoader sets this field to zero.
	uint32_t   flags;
	/// The handle of the new stack on the cursor. D2RLoader initializes it to InvalidItemHandle before the split.
	ItemHandle cursorItem;
	/// The quantity left in the source stack. D2RLoader initializes it to zero before the split.
	uint32_t   remainingQuantity;
	/// Reserved. D2RLoader writes zero.
	uint32_t   reserved;
};

/// Selects where pickUpGroundItem puts the item. Automatic and Cursor require an empty cursor.
/// @origin d2rloader
/// @since 0.5.0
enum class GroundPickupPlacement : uint32_t {
	/// Uses the game's normal click placement. A scroll tries a matching tome, then the belt,
	/// then the first free inventory cell.
	Automatic = 0,
	/// Puts the item on the player's empty cursor. Gold is collected as for Automatic.
	Cursor    = 1,
	/// Uses the request's place. The cursor can hold another item.
	/// @since 0.6.0
	Place     = 2,
};

/// Explains why a player could not pick up an item.
/// @origin d2rloader
/// @since 0.6.0
enum class GroundPickupRefusal : uint32_t {
	/// There was no pickup refusal.
	None           = 0,
	/// The item was beyond the requested reach.
	TooFar         = 1,
	/// The line between the player and the item was blocked.
	Blocked        = 2,
	/// The item did not fit in the destination.
	NoSpace        = 3,
	/// The selected placement required an empty cursor.
	CursorOccupied = 4,
	/// The game did not let the player take the item.
	NotAllowed     = 5,
	/// The item was gone or was no longer on the ground nearby.
	ItemGone       = 6,
};

inline constexpr uint32_t GroundPickupHostGold = 1U << 0U;

/// Describes a ground item that the plugin wants the player to pick up as with a click. The line to the item must be clear.
///
/// With the HostGoldPickup capability, set GroundPickupHostGold to collect a gold pile at the host's gold reach,
/// including during Whirlwind. Use Automatic, an empty cursor and maxDistance zero. The host uses 4 subtiles when
/// its gold setting is off. When it is on, the host uses the same range as for a gold pickup command.
/// @origin d2rloader
/// @since 0.5.0
struct GroundPickupRequest {
	/// The size of this structure in bytes. Set it to GroundPickupRequestSize.
	uint32_t              structSize;
	/// Zero for normal pickup, or GroundPickupHostGold for gold only.
	uint32_t              flags;
	/// The handle of the player who picks up the item.
	PlayerHandle          player;
	/// The handle of the ground item. Use InventoryService::forEachGroundItem to find it.
	ItemHandle            item;
	/// Selects normal click placement, the cursor, or a specific container.
	GroundPickupPlacement placement;
	/// For normal pickup, the reach in subtiles. Zero uses 4. The maximum is 50. For GroundPickupHostGold, use zero.
	uint32_t              maxDistance;
	/// The destination for Place: an automatic or exact place in the player's inventory, belt, or Cube.
	/// @since 0.6.0
	ItemPlace             place;
};

/// Holds the result of a pickup. The plugin supplies the buffer and D2RLoader fills it for pickUpGroundItem.
/// @origin d2rloader
/// @since 0.5.0
struct GroundPickupResult {
	/// The size in bytes. Set it to GroundPickupResultSize before the call. D2RLoader also writes that size.
	uint32_t            structSize;
	/// Pickup result flags. D2RLoader sets this field to zero.
	uint32_t            flags;
	/// The surviving item's handle, usually the request handle because the unit ID stays the same.
	/// D2RLoader initializes it to InvalidItemHandle. It stays invalid if the item is gone or no handle is available.
	ItemHandle          item;
	/// Where the surviving item went. D2RLoader initializes it to Unknown before pickup.
	/// It stays Unknown if no item survives, for example when a scroll goes into a tome or the player picks up gold.
	ItemContainer       container;
	/// Reserved. D2RLoader writes zero.
	uint32_t            reserved;
	/// The reason for a pickup refusal, or None. D2RLoader writes it if the buffer includes this field.
	/// @since 0.6.0
	GroundPickupRefusal refusal;
	uint32_t            reserved2;
};

/// Describes a withdrawal from the player's Advanced Stash. The plugin fills this request.
/// @origin d2rloader
/// @since 0.6.0
struct AdvancedStashWithdrawRequest {
	/// The size in bytes. Set it to AdvancedStashWithdrawRequestSize.
	uint32_t     structSize;
	/// Request flags. Set this field to zero.
	uint32_t     flags;
	/// The player whose material count to reduce.
	PlayerHandle player;
	/// The base item class ID of the material.
	uint32_t     classId;
	/// The positive number of items to withdraw.
	uint32_t     quantity;
	/// The destination of the item that the withdrawal creates.
	ItemPlace    place;
};

/// Holds the result of a withdrawal. The plugin supplies the buffer and D2RLoader fills it.
/// @origin d2rloader
/// @since 0.6.0
struct AdvancedStashWithdrawResult {
	/// The size in bytes. Set it to AdvancedStashWithdrawResultSize.
	uint32_t   structSize;
	/// Result flags. D2RLoader writes zero.
	uint32_t   flags;
	/// The handle of the item that the withdrawal created.
	ItemHandle item;
	/// The count left in the Advanced Stash after the withdrawal.
	uint32_t   remainingCount;
	uint32_t   reserved;
};

/// Selects whether the plugin requests a random affix or specifies its ID.
/// @origin d2rloader
/// @since 0.3.0
enum class AffixSelection : uint32_t {
	/// Rolls an eligible affix of the requested kind. Set affixId to zero.
	RandomEligible = 0,
	/// Requests one combined affix ID. The plugin must specify Prefix or Suffix.
	ExplicitId     = 1,
};

/// Identifies whether an affix is a prefix or suffix, or allows either when choosing a random affix.
/// @origin d2rloader
/// @since 0.3.0
enum class AffixKind : uint32_t {
	/// Lets D2RLoader choose between sides with room and an eligible affix. Use only with RandomEligible.
	Either = 0,
	/// Selects or identifies an affix from MagicPrefix.
	Prefix = 1,
	/// Selects or identifies an affix from MagicSuffix.
	Suffix = 2,
};

/// Gives a more specific reason for a failure from augmentItemAffix when D2RLoader can report one.
/// @origin d2rloader
/// @since 0.3.0
enum class AffixAugmentFailure : uint32_t {
	/// No specific failure is recorded. Use the service result to determine whether the operation succeeded.
	None              = 0,
	/// The request, calling conditions, or requested affix limits are invalid for this call.
	InvalidRequest    = 1,
	/// The target handle could not be resolved, or the target's location, quality, or state is not supported.
	InvalidItem       = 2,
	/// The item already has at least as many affixes as the effective total limit allows.
	AtCapacity        = 3,
	/// The requested prefix or suffix side has reached its effective limit.
	SideAtCapacity    = 4,
	/// The explicit ID does not identify a usable row in the game's combined affix table.
	UnknownAffix      = 5,
	/// The requested affix is on the wrong side or fails the item's eligibility rules.
	IneligibleAffix   = 6,
	/// The random selection did not find an eligible affix on a side with room.
	NoEligibleAffix   = 7,
	/// A native step failed, such as preparing the temporary copy or applying the requested affix.
	NativeApplyFailed = 8,
	/// The trial copy or the change failed a check of the expected item state or stat values.
	InvariantMismatch = 9,
	/// D2RLoader could not validate or stage the payment.
	PaymentFailed     = 10,
	/// D2RLoader cannot guarantee an unchanged state, or a previous failure of this kind blocked changes for this session.
	RollbackFailed    = 11,
};

/// Describes the plugin's request to add one eligible prefix or suffix to an existing Magic or Rare item.
///
/// The target and payment can be stored items in the player's inventory, Cube, personal stash, or a custom page,
/// or items on the cursor. Shared stash items are not supported. A lower maximum can enforce a plugin's crafting rule.
/// The requested maximums cannot exceed the game's limits for the item.
/// @origin d2rloader
/// @since 0.3.0
struct AffixAugmentRequest {
	/// The size of this structure in bytes. Set it to AffixAugmentRequestSize.
	uint32_t       structSize;
	/// Augmentation flags. Set this field to zero.
	uint32_t       flags;
	/// The handle of the player who owns the target and any payment item.
	PlayerHandle   player;
	/// The handle of the Magic or Rare item that receives the new affix.
	ItemHandle     item;
	/// The handle of a different item to consume as payment. Use InvalidItemHandle for a free operation.
	ItemHandle     paymentItem;
	/// The logical quantity to consume, or zero for a free operation. A whole payment cannot contain socketed items.
	/// The service can consume part of a stack or the whole payment item.
	uint32_t       paymentQuantity;
	/// Selects a random eligible affix or requests the exact affixId.
	AffixSelection selection;
	/// Selects Prefix or Suffix. RandomEligible can also use Either.
	AffixKind      kind;
	/// The one-based combined ID used by ItemInfo for ExplicitId. Use zero for RandomEligible.
	uint32_t       affixId;
	/// The allowed prefix count after the change. Zero uses the native side limit: one for Magic or three for Rare.
	uint32_t       maxPrefixes;
	/// The allowed suffix count after the change. Zero uses the native side limit: one for Magic or three for Rare.
	uint32_t       maxSuffixes;
	/// The allowed total after the change. Zero uses the native limit: two for Magic, four for Rare jewels,
	/// or six for other Rare items.
	uint32_t       maxAffixes;
	/// Reserved. Set this field to zero.
	uint32_t       reserved;
};

/// Holds the outcome that D2RLoader writes to the plugin's buffer for augmentItemAffix.
///
/// An ordinary failure leaves both items unchanged. RollbackFailed means D2RLoader cannot guarantee this.
/// D2RLoader then rejects further affix changes until the next game session. A result write can fail after a change commits.
/// @origin d2rloader
/// @since 0.3.0
struct AffixAugmentResult {
	/// The size in bytes. Set it to AffixAugmentResultSize before the call. D2RLoader also writes that size.
	uint32_t            structSize;
	/// Augmentation result flags. D2RLoader sets this field to zero.
	uint32_t            flags;
	/// The reason D2RLoader recorded for a failed change, or None if it recorded no specific reason.
	AffixAugmentFailure failure;
	/// The side of the affix that D2RLoader added: Prefix or Suffix on success.
	AffixKind           appliedKind;
	/// The added affix's one-based combined ID on success.
	uint32_t            appliedAffixId;
	/// The added affix's zero-based position, from 0 to 2, among prefixes or suffixes on success.
	uint32_t            appliedSlot;
	/// The total prefix and suffix count that D2RLoader read before the change, once it validates the item state.
	uint32_t            affixesBefore;
	/// The total prefix and suffix count after a successful change.
	uint32_t            affixesAfter;
	/// The amount of payment consumed on success. It is zero for a free change.
	uint32_t            paymentConsumed;
	/// Reserved. D2RLoader writes zero.
	uint32_t            reserved;
};

/// Gives the plugin temporary access to the game's server item unit during editNativeItem.
///
/// The call runs synchronously on the game thread and requires PluginFlags::NativeHooks.
/// D2RLoader does not validate or publish changes that the callback makes to the unit.
/// When you rebuild a plugin, change the nativeItem parameter from void* to Native::Unit*.
/// The binary interface is unchanged. If you use your own unit type, cast the pointer inside the callback.
/// @param context The non-null plugin context passed to editNativeItem.
/// @param nativeItem The non-null pointer to the native item unit. It is valid only during this call.
/// @param userData The pointer passed to editNativeItem. It may be null.
/// @side server
/// @thread caller
/// @origin d2rloader
/// @since 0.2.0
using NativeItemEditCallback = void(__cdecl*)(const PluginContext* context, Native::Unit* nativeItem, void* userData) noexcept;

inline constexpr uint32_t PropertySpecSize                             = static_cast<uint32_t>(sizeof(PropertySpec));
inline constexpr uint32_t ItemDestinationSize                          = static_cast<uint32_t>(sizeof(ItemDestination));
inline constexpr uint32_t ItemDestinationRequiredSize                  = static_cast<uint32_t>(offsetof(ItemDestination, sharedStashPage));
inline constexpr uint32_t ItemDestinationSharedStashPageFieldEnd       = static_cast<uint32_t>(offsetof(ItemDestination, sharedStashPage) + sizeof(uint32_t));
inline constexpr uint32_t ItemCreateSpecSize                           = static_cast<uint32_t>(sizeof(ItemCreateSpec));
inline constexpr uint32_t ItemCreateSpecRequiredSize                   = static_cast<uint32_t>(offsetof(ItemCreateSpec, destination) + ItemDestinationRequiredSize);
inline constexpr uint32_t ItemCreateSpecSharedStashPageFieldEnd        = static_cast<uint32_t>(offsetof(ItemCreateSpec, destination) + ItemDestinationSharedStashPageFieldEnd);
inline constexpr uint32_t ItemInfoSize                                 = static_cast<uint32_t>(sizeof(ItemInfo));
inline constexpr uint32_t ItemInfoRequiredSize                         = static_cast<uint32_t>(offsetof(ItemInfo, unit));
inline constexpr uint32_t ItemInfoUnitFieldEnd                         = static_cast<uint32_t>(offsetof(ItemInfo, maximumQuantity) + sizeof(uint32_t));
inline constexpr uint32_t ItemStatValueSize                            = static_cast<uint32_t>(sizeof(ItemStatValue));
inline constexpr uint32_t ItemDetailsSize                              = static_cast<uint32_t>(sizeof(ItemDetails));
inline constexpr uint32_t ItemDetailsRequiredSize                      = ItemDetailsSize;
inline constexpr uint32_t ItemEditSize                                 = static_cast<uint32_t>(sizeof(ItemEdit));
inline constexpr uint32_t ItemEditRequiredSize                         = ItemEditSize;
inline constexpr uint32_t TransactionSize                              = static_cast<uint32_t>(sizeof(Transaction));
inline constexpr uint32_t TransactionRequiredSize                      = TransactionSize;
inline constexpr uint32_t TransactionResultSize                        = static_cast<uint32_t>(sizeof(TransactionResult));
inline constexpr uint32_t TransactionResultRequiredSize                = TransactionResultSize;
inline constexpr uint32_t ExistingItemOperationSize                    = static_cast<uint32_t>(sizeof(ExistingItemOperation));
inline constexpr uint32_t ExistingItemOperationRequiredSize            = static_cast<uint32_t>(offsetof(ExistingItemOperation, move) + ItemDestinationRequiredSize);
inline constexpr uint32_t ExistingItemOperationSharedStashPageFieldEnd = static_cast<uint32_t>(offsetof(ExistingItemOperation, move) + ItemDestinationSharedStashPageFieldEnd);
inline constexpr uint32_t ExistingItemOperationPlaceFieldEnd           = static_cast<uint32_t>(offsetof(ExistingItemOperation, place) + sizeof(ItemPlace));
inline constexpr uint32_t ExistingItemOperationStashChangeFieldEnd     = static_cast<uint32_t>(offsetof(ExistingItemOperation, stashChange) + sizeof(ExistingItemStashChange));
inline constexpr uint32_t ExistingItemTransactionSize                  = static_cast<uint32_t>(sizeof(ExistingItemTransaction));
inline constexpr uint32_t ExistingItemTransactionRequiredSize          = ExistingItemTransactionSize;
inline constexpr uint32_t ExistingItemTransactionResultSize            = static_cast<uint32_t>(sizeof(ExistingItemTransactionResult));
inline constexpr uint32_t ExistingItemTransactionResultRequiredSize    = ExistingItemTransactionResultSize;
inline constexpr uint32_t SplitStackRequestSize                        = static_cast<uint32_t>(sizeof(SplitStackRequest));
inline constexpr uint32_t SplitStackRequestRequiredSize                = SplitStackRequestSize;
inline constexpr uint32_t SplitStackResultSize                         = static_cast<uint32_t>(sizeof(SplitStackResult));
inline constexpr uint32_t SplitStackResultRequiredSize                 = SplitStackResultSize;
inline constexpr uint32_t GroundPickupRequestSize                      = static_cast<uint32_t>(sizeof(GroundPickupRequest));
inline constexpr uint32_t GroundPickupResultSize                       = static_cast<uint32_t>(sizeof(GroundPickupResult));
inline constexpr uint32_t GroundPickupRequestPlaceFieldEnd             = static_cast<uint32_t>(offsetof(GroundPickupRequest, place) + sizeof(ItemPlace));
inline constexpr uint32_t GroundPickupRequestRequiredSize              = static_cast<uint32_t>(offsetof(GroundPickupRequest, place));
inline constexpr uint32_t GroundPickupResultRequiredSize               = static_cast<uint32_t>(offsetof(GroundPickupResult, refusal));
inline constexpr uint32_t GroundPickupResultRefusalFieldEnd            = static_cast<uint32_t>(offsetof(GroundPickupResult, refusal) + sizeof(GroundPickupRefusal));
inline constexpr uint32_t AdvancedStashWithdrawRequestSize             = static_cast<uint32_t>(sizeof(AdvancedStashWithdrawRequest));
inline constexpr uint32_t AdvancedStashWithdrawResultSize              = static_cast<uint32_t>(sizeof(AdvancedStashWithdrawResult));
inline constexpr uint32_t DefaultGroundPickupDistance                  = 4;
inline constexpr uint32_t MaxGroundPickupDistance                      = 50;
inline constexpr uint32_t AffixAugmentRequestSize                      = static_cast<uint32_t>(sizeof(AffixAugmentRequest));
inline constexpr uint32_t AffixAugmentRequestRequiredSize              = AffixAugmentRequestSize;
inline constexpr uint32_t AffixAugmentResultSize                       = static_cast<uint32_t>(sizeof(AffixAugmentResult));
inline constexpr uint32_t AffixAugmentResultRequiredSize               = AffixAugmentResultSize;

using GetItemInfoFn                    = Result(__cdecl*)(const PluginContext* context, ItemHandle item, ItemInfo* info) noexcept;
using GetItemInfoForUnitFn             = Result(__cdecl*)(const PluginContext* context, UnitHandle item, ItemInfo* info) noexcept;
using IsItemOfTypeFn                   = Result(__cdecl*)(const PluginContext* context, UnitHandle item, Inventory::ItemTypeFourCC type, bool* result) noexcept;
using IsItemClassOfTypeFn              = Result(__cdecl*)(const PluginContext* context, uint32_t classId, Inventory::ItemTypeFourCC type, bool* result) noexcept;
using GetItemNameFn                    = Result(__cdecl*)(const PluginContext* context, UnitHandle item, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
using GetItemTooltipForUnitFn          = GetItemNameFn;
using ForEachSocketedItemFn            = Result(__cdecl*)(const PluginContext* context, UnitHandle item, SocketedItemCallback callback, void* userData, uint32_t* count) noexcept;
using GetItemRequirementsFn            = Result(__cdecl*)(const PluginContext* context, UnitHandle item, UnitHandle user, ItemRequirements* requirements) noexcept;
using GetAllowedBodyLocationsFn        = Result(__cdecl*)(const PluginContext* context, UnitHandle item, UnitHandle user, uint64_t* mask) noexcept;
// Pass a null stats pointer and zero capacity to read statCount first. A later
// call with enough capacity copies every entry. If capacity is too small, the
// call returns InvalidArgument and still writes the required statCount. Both
// calls must use a UI or game callback. An item can change between calls.
using GetItemDetailsFn                 = Result(__cdecl*)(const PluginContext* context, ItemHandle item, ItemDetails* details, ItemStatValue* stats, uint32_t capacity) noexcept;
// Builds the game's current item tooltip on the UI thread. This is read-only.
// Pass a null or small buffer first to get BufferTooSmall and requiredSize.
// The byte count includes the trailing null. The item handle must still refer
// to a live item owned by the local player or its stash.
// Shows item values. Ctrl and controller input do not change this snapshot.
using GetItemTooltipFn                 = Result(__cdecl*)(const PluginContext* context, ItemHandle item, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
// UI thread only. Uses the same UTF-8 buffer contract as getItemTooltip.
// The preview is destroyed before return. No ItemHandle is created.
using GetItemPreviewTooltipFn          = Result(__cdecl*)(const PluginContext* context, const ItemPreviewSpec* spec, char* output, uint32_t outputSize, uint32_t* requiredSize) noexcept;
// Mutations require the authoritative game thread. Queue them with
// ThreadService::runOnGameThread. Local games and TCP/IP hosts are
// authoritative; remote clients receive NotAuthoritative. Normal operations do
// not require PluginFlags::NativeHooks.
using CreateItemFn                     = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, const ItemCreateSpec* spec, ItemHandle* item) noexcept;
using EditItemFn                       = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, ItemHandle item, const ItemEdit* edit) noexcept;
using DestroyItemFn                    = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, ItemHandle item, SocketedItemPolicy socketedItemPolicy) noexcept;
using ExecuteTransactionFn             = Result(__cdecl*)(const PluginContext* context, const Transaction* transaction, TransactionResult* result) noexcept;
using ExecuteExistingItemTransactionFn = Result(__cdecl*)(const PluginContext* context, const ExistingItemTransaction* transaction, ExistingItemTransactionResult* result) noexcept;
using SplitStackFn                     = Result(__cdecl*)(const PluginContext* context, const SplitStackRequest* request, SplitStackResult* result) noexcept;
using AugmentItemAffixFn               = Result(__cdecl*)(const PluginContext* context, const AffixAugmentRequest* request, AffixAugmentResult* result) noexcept;
// Host only, game thread. NotFound: the item is not on the ground near the
// player, or it is out of reach or behind a wall. Conflict: the player holds
// a cursor item, or the item has no room. On a failure the item stays on the
// ground.
using PickUpGroundItemFn               = Result(__cdecl*)(const PluginContext* context, const GroundPickupRequest* request, GroundPickupResult* result) noexcept;
using WithdrawAdvancedStashItemFn      = Result(__cdecl*)(const PluginContext* context, const AdvancedStashWithdrawRequest* request, AdvancedStashWithdrawResult* result) noexcept;
using RefreshVendorStockFn             = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, UnitHandle vendor) noexcept;
// Raw-pointer escape hatch. This requires PluginFlags::NativeHooks and the game
// thread. The pointer expires when the synchronous callback returns. D2RLoader
// does not validate or publish changes made through it.
using EditNativeItemFn                 = Result(__cdecl*)(const PluginContext* context, ItemHandle item, NativeItemEditCallback callback, void* userData) noexcept;

static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(ItemServiceCapability) == sizeof(uint64_t));
static_assert(sizeof(Quality) == sizeof(uint32_t));
static_assert(sizeof(ItemContainer) == sizeof(uint32_t));
static_assert(sizeof(Placement) == sizeof(uint32_t));
static_assert(sizeof(SeedMode) == sizeof(uint32_t));
static_assert(sizeof(ItemCreateFlag) == sizeof(uint32_t));
static_assert(sizeof(SocketedItemPolicy) == sizeof(uint32_t));
static_assert(sizeof(EditField) == sizeof(uint32_t));
static_assert(sizeof(ExistingItemOperationKind) == sizeof(uint32_t));
static_assert(sizeof(AffixSelection) == sizeof(uint32_t));
static_assert(sizeof(AffixKind) == sizeof(uint32_t));
static_assert(sizeof(AffixAugmentFailure) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<PropertySpec> && std::is_trivially_copyable_v<PropertySpec>);
static_assert(std::is_standard_layout_v<ItemDestination> && std::is_trivially_copyable_v<ItemDestination>);
static_assert(std::is_standard_layout_v<ItemCreateSpec> && std::is_trivially_copyable_v<ItemCreateSpec>);
static_assert(std::is_standard_layout_v<ItemInfo> && std::is_trivially_copyable_v<ItemInfo>);
static_assert(std::is_standard_layout_v<ItemStatValue> && std::is_trivially_copyable_v<ItemStatValue>);
static_assert(std::is_standard_layout_v<ItemDetails> && std::is_trivially_copyable_v<ItemDetails>);
static_assert(std::is_standard_layout_v<ItemEdit> && std::is_trivially_copyable_v<ItemEdit>);
static_assert(std::is_standard_layout_v<TransactionInput> && std::is_trivially_copyable_v<TransactionInput>);
static_assert(std::is_standard_layout_v<Transaction> && std::is_trivially_copyable_v<Transaction>);
static_assert(std::is_standard_layout_v<TransactionResult> && std::is_trivially_copyable_v<TransactionResult>);
static_assert(std::is_standard_layout_v<ExistingItemDebit> && std::is_trivially_copyable_v<ExistingItemDebit>);
static_assert(std::is_standard_layout_v<ExistingItemEdit> && std::is_trivially_copyable_v<ExistingItemEdit>);
static_assert(std::is_standard_layout_v<ExistingItemMove> && std::is_trivially_copyable_v<ExistingItemMove>);
static_assert(std::is_standard_layout_v<ExistingItemOperation> && std::is_trivially_copyable_v<ExistingItemOperation>);
static_assert(std::is_standard_layout_v<ExistingItemTransaction> && std::is_trivially_copyable_v<ExistingItemTransaction>);
static_assert(std::is_standard_layout_v<ExistingItemTransactionResult> && std::is_trivially_copyable_v<ExistingItemTransactionResult>);
static_assert(std::is_standard_layout_v<SplitStackRequest> && std::is_trivially_copyable_v<SplitStackRequest>);
static_assert(std::is_standard_layout_v<SplitStackResult> && std::is_trivially_copyable_v<SplitStackResult>);
static_assert(std::is_standard_layout_v<AffixAugmentRequest> && std::is_trivially_copyable_v<AffixAugmentRequest>);
static_assert(std::is_standard_layout_v<AffixAugmentResult> && std::is_trivially_copyable_v<AffixAugmentResult>);
static_assert(sizeof(PropertySpec) == 16);
static_assert(ItemDestinationRequiredSize == 32);
static_assert(ItemDestinationSharedStashPageFieldEnd == 36);
static_assert(sizeof(ItemDestination) == 40);
static_assert(ItemCreateSpecRequiredSize == 120);
static_assert(ItemCreateSpecSharedStashPageFieldEnd == 124);
static_assert(sizeof(ItemCreateSpec) == 128);
static_assert(ItemInfoRequiredSize == 120);
static_assert(offsetof(ItemInfo, unit) == 120);
static_assert(offsetof(ItemInfo, owner) == 128);
static_assert(offsetof(ItemInfo, socketParent) == 136);
static_assert(offsetof(ItemInfo, typeId) == 144);
static_assert(offsetof(ItemInfo, width) == 148);
static_assert(offsetof(ItemInfo, height) == 152);
static_assert(offsetof(ItemInfo, graphic) == 156);
static_assert(offsetof(ItemInfo, format) == 160);
static_assert(offsetof(ItemInfo, nativeFlags) == 164);
static_assert(offsetof(ItemInfo, traits) == 168);
static_assert(offsetof(ItemInfo, maximumQuantity) == 172);
static_assert(ItemInfoUnitFieldEnd == 176);
static_assert(sizeof(ItemInfo) == 176);
static_assert(sizeof(ItemStatValue) == 16);
static_assert(sizeof(ItemDetails) == 24);
static_assert(sizeof(ItemEdit) == 32);
static_assert(sizeof(TransactionInput) == 16);
static_assert(offsetof(Transaction, inputs) == 24);
static_assert(offsetof(Transaction, outputItems) == 40);
static_assert(TransactionRequiredSize == 56);
static_assert(sizeof(Transaction) == 56);
static_assert(TransactionResultRequiredSize == 16);
static_assert(sizeof(TransactionResult) == 16);
static_assert(sizeof(ExistingItemDebit) == 8);
static_assert(sizeof(ExistingItemEdit) == 16);
static_assert(sizeof(ExistingItemMove) == 40);
static_assert(offsetof(ExistingItemOperation, item) == 16);
static_assert(ExistingItemOperationRequiredSize == 56);
static_assert(ExistingItemOperationSharedStashPageFieldEnd == 60);
static_assert(offsetof(ExistingItemStashChange, classId) == 0);
static_assert(offsetof(ExistingItemStashChange, delta) == 4);
static_assert(sizeof(ExistingItemStashChange) == 8);
static_assert(offsetof(ExistingItemOperation, stashChange) == 64);
static_assert(ExistingItemOperationStashChangeFieldEnd == 72);
static_assert(offsetof(ExistingItemOperation, place) == 64);
static_assert(ExistingItemOperationPlaceFieldEnd == 112);
static_assert(sizeof(ExistingItemOperation) == 112);
static_assert(offsetof(ExistingItemTransaction, operations) == 24);
static_assert(ExistingItemTransactionRequiredSize == 32);
static_assert(sizeof(ExistingItemTransaction) == 32);
static_assert(ExistingItemTransactionResultRequiredSize == 16);
static_assert(sizeof(ExistingItemTransactionResult) == 16);
static_assert(offsetof(SplitStackRequest, player) == 8);
static_assert(offsetof(SplitStackRequest, sourceItem) == 16);
static_assert(SplitStackRequestRequiredSize == 32);
static_assert(sizeof(SplitStackRequest) == 32);
static_assert(offsetof(SplitStackResult, cursorItem) == 8);
static_assert(SplitStackResultRequiredSize == 24);
static_assert(sizeof(SplitStackResult) == 24);
static_assert(sizeof(GroundPickupPlacement) == sizeof(uint32_t));
static_assert(GroundPickupHostGold == 1U);
static_assert(ItemServiceCapabilityBit(ItemServiceCapability::HostGoldPickup) == 4U);
static_assert(offsetof(GroundPickupRequest, flags) == 4);
static_assert(std::is_standard_layout_v<GroundPickupRequest> && std::is_trivially_copyable_v<GroundPickupRequest>);
static_assert(std::is_standard_layout_v<GroundPickupResult> && std::is_trivially_copyable_v<GroundPickupResult>);
static_assert(offsetof(GroundPickupRequest, item) == 16);
static_assert(offsetof(GroundPickupRequest, maxDistance) == 28);
static_assert(offsetof(GroundPickupRequest, place) == 32);
static_assert(GroundPickupRequestPlaceFieldEnd == 80);
static_assert(sizeof(GroundPickupRequest) == 80);
static_assert(offsetof(GroundPickupResult, container) == 16);
static_assert(sizeof(GroundPickupRefusal) == sizeof(uint32_t));
static_assert(offsetof(GroundPickupResult, refusal) == 24);
static_assert(offsetof(GroundPickupResult, reserved2) == 28);
static_assert(GroundPickupResultRefusalFieldEnd == 28);
static_assert(sizeof(GroundPickupResult) == 32);
static_assert(std::is_standard_layout_v<AdvancedStashWithdrawRequest> && std::is_trivially_copyable_v<AdvancedStashWithdrawRequest>);
static_assert(offsetof(AdvancedStashWithdrawRequest, structSize) == 0);
static_assert(offsetof(AdvancedStashWithdrawRequest, flags) == 4);
static_assert(offsetof(AdvancedStashWithdrawRequest, player) == 8);
static_assert(offsetof(AdvancedStashWithdrawRequest, classId) == 16);
static_assert(offsetof(AdvancedStashWithdrawRequest, quantity) == 20);
static_assert(offsetof(AdvancedStashWithdrawRequest, place) == 24);
static_assert(sizeof(AdvancedStashWithdrawRequest) == 72);
static_assert(std::is_standard_layout_v<AdvancedStashWithdrawResult> && std::is_trivially_copyable_v<AdvancedStashWithdrawResult>);
static_assert(offsetof(AdvancedStashWithdrawResult, structSize) == 0);
static_assert(offsetof(AdvancedStashWithdrawResult, flags) == 4);
static_assert(offsetof(AdvancedStashWithdrawResult, item) == 8);
static_assert(offsetof(AdvancedStashWithdrawResult, remainingCount) == 16);
static_assert(offsetof(AdvancedStashWithdrawResult, reserved) == 20);
static_assert(sizeof(AdvancedStashWithdrawResult) == 24);
static_assert(sizeof(AffixAugmentRequest) == 64);
static_assert(sizeof(AffixAugmentResult) == 40);
static_assert(MakeItemCode("r01") == MakeItemCode('r', '0', '1', ' '));

}

struct ItemService {
	static constexpr ServiceId Id         = ServiceId::Item;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                serviceSize;
	uint32_t                                serviceVersion;
	/// Copies the current identity, location, and basic properties of a live item.
	///
	/// A game callback reads server items. Outside a game callback, the UI thread reads client items.
	/// @param context The plugin context.
	/// @param item The handle of the item to read.
	/// @param info Receives the copy. Set structSize to ItemInfoSize.
	/// @retval Success info contains the current item information.
	/// @retval InvalidArgument context or info is null, item is InvalidItemHandle, or info is too small.
	/// @retval Busy The call did not come from the UI thread or a game callback.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns the handle.
	/// @retval NotFound The item is hidden during preparation, or the tracked gold pile is absent from this copy.
	/// @retval StaleHandle The handle no longer identifies the same live item in this session.
	/// @retval Unavailable D2RLoader could not read or store the item handle.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading or writing info.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Items::GetItemInfoFn                    getItemInfo;
	/// Creates an item for a player and places it at the requested destination.
	///
	/// Queue the call with ThreadService::runOnGameThread. It does not require Native Hooks.
	/// Destinations include inventory, Cube, personal stash, shared stash, the current custom page, cursor, and ground.
	/// Check SharedStashWrite before using an active normal shared-stash tab. Tab numbers start at zero.
	/// Use the current sizes for both spec and its destination when writing to a shared-stash tab.
	///
	/// Forced affix IDs are one-based in the combined table. Set and Unique row numbers start at zero.
	/// RandomQualityRecord lets D2R choose a row. AllowDuplicateUnique skips the duplicate check for a forced Unique.
	/// The game has one bit per row for rows 0 through 4095 only.
	/// Both seeds must be zero in Random mode. Deterministic mode checks that D2R kept both requested seeds.
	/// Extra properties use numeric Properties.txt IDs and roll ranges, as in cube recipes.
	/// @param context The plugin context.
	/// @param player The player who receives the item.
	/// @param spec The item and destination. Set structSize to ItemCreateSpecSize and destination.structSize to
	/// ItemDestinationSize. Pass at most 64 extra properties. properties can be null when propertyCount is zero.
	/// @param item Receives the new handle. It must not be null.
	/// @retval Success D2R placed the item and item contains its handle.
	/// @retval Conflict The destination has no room, the cursor is occupied, D2R refused placement, or the forced Unique
	/// already appeared in this game.
	/// @retval NotFound D2R could not find the item code, shared-stash tab, or custom-page policy registration.
	/// @retval Unsupported The destination or its grid is unsupported, or D2R did not produce the requested item.
	/// @retval PolicyRejected The custom page does not allow the item.
	/// @retval InvalidArgument A required pointer is null, the player handle is invalid, or a size or spec value is invalid.
	/// @retval Busy The call is outside a game callback or inside another item transaction, the custom page is
	/// inactive or changed, or a pending operation blocks creation, placement or growth of the destination grid.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin or the custom-page policy owner.
	/// @retval OwnerMismatch Another plugin owns the player handle.
	/// @retval StaleHandle The player handle no longer identifies a live player in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare the player, read required data, or create, place, or register
	/// the item.
	/// @retval CallbackFault D2RLoader caught a fault or the page policy gave an invalid decision. A final write can fail
	/// after the item was placed.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Items::CreateItemFn                     createItem;
	/// Changes selected fields of a stored item or cursor item. Its handle, runtime ID, and socket contents stay intact.
	///
	/// You can change quantity, durability, identified state, item level, or socket count, or turn ethereal on.
	/// You cannot turn ethereal off. Shared-stash items are not supported.
	/// @param context The plugin context.
	/// @param player The player who owns the item.
	/// @param item The handle of the item to change.
	/// @param edit The fields and values to change. Set structSize to ItemEditSize.
	/// @retval Success D2R applied the edit.
	/// @retval Unsupported The item is not stored or on the cursor, or it cannot take the requested stack, socket, or
	/// ethereal change. If socket application fails, an earlier ethereal change can remain.
	/// @retval InvalidArgument context or edit is null, a handle is invalid, or a size, flag, field, or value is invalid.
	/// @retval Busy The call is outside a game callback or inside another item transaction, or a pending change
	/// blocks the edit.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns a handle, or the item belongs to a different player.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare the player, read a handle, or read a valid current quantity.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading edit.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Items::EditItemFn                       editItem;
	/// Destroys a whole item associated with the player. It accepts stored items, cursor items, and ground items.
	///
	/// For a ground item, use a handle associated with the player, such as one returned by createItem for that player.
	/// @param context The plugin context.
	/// @param player The player associated with the item handle.
	/// @param item The handle of the item to destroy.
	/// @param socketedItemPolicy Use RejectIfNotEmpty to protect socketed items. DestroyContents also deletes the contents.
	/// @retval Success D2R destroyed the item.
	/// @retval Conflict The item has socket contents and the policy is RejectIfNotEmpty.
	/// @retval Unsupported The item is in another inventory, such as shared stash, or its location cannot be detached.
	/// @retval InvalidArgument context is null, a handle is invalid, or socketedItemPolicy is not recognized.
	/// @retval Busy The call is outside a game callback or inside another item transaction, or a pending change
	/// needs the item, its contents or its place.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns a handle, or the item belongs to a different player.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare the player, read a handle, or detach the item.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Items::DestroyItemFn                    destroyItem;
	/// Consumes items or part of a stack and creates new items for the same player in one exchange.
	///
	/// A non-stackable item has a logical quantity of one. Whole inputs must be stored or on the cursor.
	/// RejectIfNotEmpty protects socket contents when the whole item is consumed. DestroyContents deletes them.
	/// Outputs use the same destinations as createItem. The output buffer must hold every requested handle.
	/// If staging fails, D2RLoader removes staged outputs and tries to restore detached inputs.
	/// D2RLoader writes the output handles only after the exchange commits.
	/// @param context The plugin context.
	/// @param transaction The exchange. Pass 1 to 64 inputs and 0 to 64 outputs. All output specs use the same structSize.
	/// Set structSize to TransactionSize. outputs and outputItems can be null when outputCount is zero.
	/// @param result Receives the output count. Set structSize to TransactionResultSize.
	/// @retval Success D2R committed the exchange. transaction.outputItems contains the new handles.
	/// @retval Conflict An input has protected socket contents, a forced Unique already appeared, or an output cannot
	/// be placed.
	/// @retval NotFound D2R could not find an output item code, shared-stash tab, or custom-page policy registration.
	/// @retval Unsupported An input cannot be consumed as requested, or an output item or destination is unsupported.
	/// @retval PolicyRejected A custom page does not allow an output item.
	/// @retval InvalidArgument A pointer, size, handle, flag, quantity, or output spec is invalid. An input handle is
	/// repeated, or the output buffer has too few slots.
	/// @retval Busy The call is outside a game callback or inside another item transaction, a custom page is
	/// inactive or changed, or a pending operation blocks an input change, creation or placement.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin or a custom-page policy owner.
	/// @retval OwnerMismatch Another plugin owns a handle, or an input belongs to a different player.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not stage the exchange, read required data, or create, place, or register
	/// an output.
	/// @retval CallbackFault D2RLoader caught a fault or a page policy gave an invalid decision. An output write can fail
	/// after the exchange commits.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Items::ExecuteTransactionFn             executeTransaction;
	/// Gives a synchronous callback a native pointer to an existing item on the game thread.
	///
	/// The plugin must declare PluginFlags::NativeHooks. The pointer expires when the callback returns.
	/// D2RLoader does not validate or publish the changes that the callback makes.
	/// @param context The plugin context.
	/// @param item The handle of the item to access.
	/// @param callback The function that receives the native pointer. It must not be null.
	/// @param userData The pointer to pass to callback. It can be null.
	/// @retval Success The callback returned.
	/// @retval Unsupported The plugin did not declare Native Hooks, or D2RLoader could not find its plugin record.
	/// @retval InvalidArgument context or callback is null, or item is InvalidItemHandle.
	/// @retval Busy The call is outside a game callback, or a pending operation protects the item or its inventory
	/// links. D2RLoader did not call the edit callback.
	/// @retval NotFound The item is hidden or the pile is not yet available for a native edit.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns the handle.
	/// @retval StaleHandle The handle no longer identifies the same live server item in this session.
	/// @retval Unavailable D2RLoader could not read the item handle.
	/// @retval CallbackFault D2RLoader caught a fault in the callback or elsewhere during the call.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Items::EditNativeItemFn                 editNativeItem;
	/// Debits, edits, or moves items in one batch while keeping their handles and native identities.
	///
	/// Each handle can occur once. Debit must leave a positive quantity. Edit supports durability, identified state,
	/// and item level. Debit and Edit accept stored items and cursor items outside shared stash.
	/// Move accepts inventory, Cube, personal stash, active normal shared-stash tabs, and the current custom page.
	/// Check SharedStashWrite for moves that use shared stash. Tab numbers start at zero.
	///
	/// A batch with Place or AdvancedStashChange plans moves in request order. See Place for socket insert order.
	/// A batch with only Debit, Edit, or Move still plans moves together, so items can swap cells.
	/// In a socket batch, callbacks can read the changes prepared so far. Decisions and stat rules run then.
	/// If preparation fails, D2RLoader discards the batch. Otherwise it applies the changes and sends notices in
	/// order. A notice can follow a later decision. D2RLoader does not repeat that decision or undo plugin actions.
	/// For a batch without socket inserts, D2RLoader tries to restore the items if a move or edit fails.
	/// A failure index refers to the original request, even for a socket retry.
	/// @param context The plugin context.
	/// @param transaction The batch. Pass 1 to 4,096 operations with the same structSize for every operation.
	/// Set structSize to ExistingItemTransactionSize.
	/// @param result Receives the committed count and the failing operation index, if known.
	/// Set structSize to ExistingItemTransactionResultSize. On a reported failure, the committed count is zero and
	/// failureIndex is NoFailedOperation if no operation could be identified.
	/// @retval Success Every operation committed. failureIndex is NoFailedOperation.
	/// @retval Conflict A Move does not fit, grids or custom pages conflict, or another entry changes a socket parent.
	/// @retval NoSpace A Place does not fit, the material count would exceed capacity, the socket index is wrong,
	/// or the socket command needs the cursor and it holds a different item after the other moves.
	/// @retval InsufficientQuantity The material count is smaller than the requested debit.
	/// @retval Unsupported A debit would consume the whole item, or the batch uses an unsupported location or grid.
	/// A second socket command, a command parent neither equipped nor on pages 0 to 4, or a disallowed filler also
	/// gives this result. Do not mix a restricted filler on an equipped parent with an equipment move.
	/// @retval NotFound A shared-stash tab or custom-page policy registration was not found.
	/// @retval PolicyRejected The custom page does not allow the item.
	/// @retval InvalidArgument A required pointer, size, handle, flag, operation, or value is invalid. This also covers
	/// repeated handles.
	/// @retval Busy The call is outside a game callback or inside another item transaction, a custom page is inactive
	/// or changed, or a pending operation blocks a required change. This can happen after decisions have run.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin or the custom-page policy owner.
	/// @retval OwnerMismatch Another plugin owns a handle, or an item belongs to a different player.
	/// @retval StaleHandle A unit no longer matches, or a required seed or creation ID changed during preparation.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable The batch could not be prepared, verified, applied or restored, or a socket command
	/// reached a dead, dying or uninterruptable player.
	/// @retval CallbackFault D2RLoader caught a fault or the page policy gave an invalid decision. The result write can
	/// fail after the batch commits.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Items::ExecuteExistingItemTransactionFn executeExistingItemTransaction;
	/// Moves part of a stored stack to an empty cursor. The source keeps its handle and saved identity.
	///
	/// The new stack has its own saved identity. If the final checks fail, D2RLoader removes the copy and tries to
	/// restore the source quantity.
	/// @param context The plugin context.
	/// @param request The player, the source item, and a quantity that leaves at least one in the source stack.
	/// Set structSize to SplitStackRequestSize.
	/// @param result Receives the cursor handle and remaining quantity. Set structSize to SplitStackResultSize.
	/// @retval Success The new stack is on the cursor and the source quantity decreased.
	/// @retval Conflict The cursor is occupied.
	/// @retval Unsupported The item is not stored in the player's own inventory, is not a stack, is gold, or has contents
	/// in its sockets.
	/// @retval InvalidArgument A required pointer, size, handle, or flag is invalid, or the quantity is zero or too large.
	/// @retval Busy The call is outside a game callback or inside another item transaction, or a pending change
	/// blocks the split or reserves the cursor.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns a handle, or the source belongs to a different player.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare the player, read the stack, or create, verify, place, or register
	/// the copy.
	/// @retval CallbackFault D2RLoader caught a fault during the call. The result write can fail after the split commits.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.3.0
	Items::SplitStackFn                     splitStack;
	// This field is optional. HasItemServiceCapability checks its size and bit.
	uint64_t                                capabilities;
	/// Adds one eligible prefix or suffix to a Magic or Rare item without changing its handle, saved identity, or seeds.
	/// It can also consume all or part of a separate payment item.
	///
	/// Check the AffixAugment capability before the call. Both items must be stored in the player's own inventory
	/// or on the cursor. Shared stash is not supported.
	/// Leave the payment handle invalid and the payment quantity zero for a free operation.
	/// Use zero limits for D2R's limits, or lower limits for a custom rule. RandomEligible requires affixId zero.
	/// ExplicitId requires a nonzero combined affix ID and the exact side.
	///
	/// Check result.failure for the reason. RollbackFailed means the state may have changed and D2RLoader blocks more
	/// affix changes until the next game session.
	/// @param context The plugin context.
	/// @param request The target, affix selection, limits, and optional payment. Set structSize to AffixAugmentRequestSize.
	/// @param result Receives the applied affix and consumed quantity or the failure. Set structSize to
	/// AffixAugmentResultSize.
	/// @retval Success D2R applied the affix and consumed any requested payment.
	/// @retval Conflict An affix limit was reached, no requested affix is eligible, or a whole payment item has
	/// socket contents.
	/// @retval Unsupported The target cannot be augmented, or the target or payment is in an unsupported location.
	/// @retval InvalidArgument A required pointer, size, flag, handle, affix selection, ID, limit, or payment is invalid.
	/// @retval Busy The call is outside a game callback or inside another item transaction, or a pending change
	/// blocks the affix change or its payment.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns a handle, or the target or payment belongs to a different player.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare, apply, verify, publish, or safely restore the change, or affix
	/// changes are blocked for this session.
	/// @retval CallbackFault D2RLoader caught a fault during the call. The result write can fail after the change commits.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.3.0
	Items::AugmentItemAffixFn               augmentItemAffix;
	/// Copies an item's low-quality and runeword information and the entries in its own magic stat lists.
	/// Entries can repeat a stat ID and layer. They are not the item's final stat totals.
	///
	/// Pass null stats and zero capacity to read statCount first. The item can change before the next call.
	/// @param context The plugin context.
	/// @param item The handle of the item to read.
	/// @param details Receives the item details and statCount. Set structSize to ItemDetailsSize.
	/// @param stats Receives the stat entries. It can be null when capacity is zero.
	/// @param capacity The number of ItemStatValue entries that stats can hold. Zero requests only the details.
	/// @retval Success details contains the snapshot. If capacity is nonzero, stats contains every entry.
	/// @retval InvalidArgument context or details is null, item is invalid, details is too small, or stats is null with
	/// nonzero capacity. If a nonzero capacity is too small, details still receives the required statCount.
	/// @retval Busy The call did not come from the UI thread or a game callback.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns the handle.
	/// @retval NotFound The item is hidden during preparation, or the tracked gold pile is absent from this copy.
	/// @retval StaleHandle The handle no longer identifies the same live item in this session.
	/// @retval Unavailable D2RLoader could not read the handle, item data, stat entries, or required game tables.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading or writing details or writing stats.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.4.0
	Items::GetItemDetailsFn                 getItemDetails;
	/// Builds a read-only tooltip snapshot for a live item of the local player or its stash.
	/// It shows item values regardless of Ctrl or controller input.
	///
	/// @param context The plugin context.
	/// @param item The handle of the live item.
	/// @param output Receives null-terminated UTF-8 text. It can be null to query the required size.
	/// @param outputSize The buffer size in bytes, including space for the trailing null.
	/// @param requiredSize Receives the required byte count, including the trailing null. It can be null.
	/// @retval Success output contains the tooltip.
	/// @retval BufferTooSmall output is null or too small. If requiredSize is not null, it receives the required byte count.
	/// @retval OwnerMismatch Another plugin owns the handle, or the handle does not identify an item of the local player.
	/// @retval InvalidArgument item is InvalidItemHandle. The thread, plugin, and local player checks run first.
	/// @retval Busy The call is not on the UI thread, or the caller is also in a game callback and has no local player.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval NotFound The item is hidden, or the tracked gold pile is not available in the current game copy.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval Unavailable D2RLoader could not resolve the local player, read a handle, or build the tooltip, or the text
	/// exceeds 16,382 bytes before the trailing null.
	/// @retval CallbackFault D2RLoader caught a fault, for example while writing the buffer or required size.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Items::GetItemTooltipFn                 getItemTooltip;
	/// Builds a tooltip from a temporary display item. It does not create an item handle or change gameplay items,
	/// unique-drop flags, or player inventory.
	///
	/// D2RLoader destroys the preview before it returns. Unspecified rolls use example values. Affix IDs are
	/// one-based within MagicPrefix or MagicSuffix. Inferior quality is not accepted. Stat overrides set exact
	/// modifier totals in native units after the native properties are applied.
	/// ItemPreviewShowStatRanges requests ranges for an identified preview, where available. Ctrl, controller input,
	/// and the player's range setting do not select ranges for a preview.
	/// Item tooltip editors that set ItemTooltipEditIncludePreviews can change the text on each call, including a size
	/// query. Use the returned requiredSize if the edited text grows between calls.
	/// @param context The plugin context.
	/// @param spec The preview. Set structSize to ItemPreviewSpecSize. Use item levels 1 to 99, at most 6 sockets,
	/// and at most 128 stat overrides. stats can be null when statCount is zero.
	/// @param output Receives null-terminated UTF-8 text. It can be null to query the required size.
	/// @param outputSize The buffer size in bytes, including space for the trailing null.
	/// @param requiredSize Receives the required byte count, including the trailing null. It can be null.
	/// @retval Success output contains the preview tooltip.
	/// @retval BufferTooSmall output is null or too small. If requiredSize is not null, it receives the required byte count.
	/// @retval NotFound The item code was not found.
	/// @retval InvalidArgument spec is null, too small, or contains an invalid value, ID, or stat array.
	/// @retval Busy The call is nested inside another preview on this thread, is off the UI thread, or runs in a game
	/// callback without a local player.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval StaleHandle The local player handle no longer identifies a live player in this session.
	/// @retval Unavailable D2RLoader could not get the local player or required game tables, or could not build the preview
	/// or its tooltip. Text longer than 16,382 bytes before the trailing null also gives this result.
	/// @retval CallbackFault D2RLoader caught a fault while reading spec, writing the outputs, or elsewhere in the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.4.0
	Items::GetItemPreviewTooltipFn          getItemPreviewTooltip;
	/// Picks up one ground item for a player. D2R moves it and sends the same item packets as for a click.
	///
	/// Get the item handle from InventoryService::forEachGroundItem. Automatic and Cursor require an empty cursor.
	/// Automatic uses normal pickup rules, such as placing a scroll in a tome or a potion in the belt.
	/// Cursor places the item on the cursor. Both modes collect gold and can leave excess gold in new piles.
	/// For gold only, check HasItemServiceCapability for HostGoldPickup and use the GroundPickupHostGold flag.
	/// This picks up gold directly on the host, without a client command. See GroundPickupRequest for the rules.
	/// Place uses the specified inventory, belt or Cube of the player. It allows an occupied cursor but not gold.
	/// An automatic pickup can fill existing stacks before the rest fails to fit. Conflict with refusal NoSpace
	/// leaves the remainder on the ground. Check both quantities before trying again.
	/// A fault after pickup does not undo it. The result describes the original item, not a new pile.
	/// Check the return value first. A refusal of None does not mean the pickup succeeded.
	/// @param context The plugin context.
	/// @param request The player, item, placement, and reach. Set structSize to GroundPickupRequestSize.
	/// Normal reach is in subtiles. Zero uses 4, and the maximum is 50. GroundPickupHostGold uses the host's reach.
	/// @param result Receives the handle, new container, and reason for refusal. Set structSize to GroundPickupResultSize.
	/// @retval Success D2R picked up the item. If it was absorbed, for example gold or a scroll added to a tome, the
	/// handle is invalid and the container is Unknown. A surviving item usually keeps its handle. The handle can also
	/// be invalid if D2RLoader could not register it.
	/// @retval NotFound The resolved item is not on the ground nearby, is not selectable, is out of reach, or is blocked.
	/// @retval Conflict The cursor is occupied, or D2R refused pickup, for example because the item does not fit.
	/// @retval NoSpace The item does not fit at the requested place.
	/// @retval Unsupported Place does not support the requested container or item kind, or GroundPickupHostGold
	/// selected an item other than gold. The latter sets refusal to NotAllowed.
	/// @retval InvalidArgument A required pointer, size, handle, flag, placement, or reach is invalid. This includes
	/// GroundPickupHostGold with a placement other than Automatic or a nonzero maxDistance.
	/// @retval Busy The call is outside a game callback or inside another item transaction, or a pending operation
	/// blocks the pickup, a stack change, placement or the creation of an excess gold pile.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns the player or item handle.
	/// @retval StaleHandle A handle no longer resolves, or a unit or creation ID changed during preparation.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare or verify the pickup, read a handle, or find the player's room.
	/// This includes an excess gold roll that needs to read or set the missing duplicate bit for Unique row 4096.
	/// A larger table alone does not cause this failure.
	/// @retval CallbackFault D2RLoader caught a fault during the call. The result write can fail after pickup.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.5.0
	Items::PickUpGroundItemFn               pickUpGroundItem;

	/// Reads an item snapshot without allocating an item handle.
	/// @param context The plugin context.
	/// @param item The unit handle of the item.
	/// @param info Receives the snapshot with InvalidItemHandle. Set structSize to ItemInfoSize.
	/// @retval Success info contains the snapshot.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval InvalidArgument context or info is null, the handle is malformed, or structSize is too small.
	/// @retval Unsupported The unit is not an item.
	/// @retval StaleHandle The handle belongs to a different game session.
	/// @retval NotFound The item is not present in the calling scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval Unavailable The game session or item data is unavailable.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Items::GetItemInfoForUnitFn getItemInfoForUnit;

	/// Tests whether the item has the given item type or inherits from it.
	/// @param context The plugin context.
	/// @param item The unit handle of the item.
	/// @param type The four-byte ItemTypes code to test.
	/// @param result Receives true for a match, or false for no match, including an unknown type code.
	/// @retval Success result contains the answer.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval InvalidArgument context or result is null, or the handle is malformed.
	/// @retval Unsupported The unit is not an item.
	/// @retval StaleHandle The handle belongs to a different game session.
	/// @retval NotFound The item is not present in the calling scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval Unavailable The game session, item data, or ItemTypes table is unavailable.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Items::IsItemOfTypeFn isItemOfType;

	/// Tests whether a base item class has the given item type or inherits from it.
	/// @param context The plugin context.
	/// @param classId The game's base item class ID in the current game version.
	/// @param type The four-byte ItemTypes code to test.
	/// @param result Receives true for a match, or false for no match, including an unknown type code.
	/// @retval Success result contains the answer.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval InvalidArgument context or result is null.
	/// @retval NotFound The base item class was not found.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval Unavailable The game session or ItemTypes table is unavailable, or the client has no local player.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Items::IsItemClassOfTypeFn isItemClassOfType;

	/// Reads the game's displayed item name with color codes removed.
	/// @param context The plugin context.
	/// @param item The unit handle of an item in the client copy.
	/// @param output Receives null-terminated UTF-8 text. It can be null to query the required size.
	/// @param outputSize The buffer size in bytes, including space for the trailing null.
	/// @param requiredSize Receives the required byte count, including the trailing null. It can be null.
	/// @retval Success output contains the item name.
	/// @retval BufferTooSmall output is null or too small. If requiredSize is not null, it receives the required size.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval Unsupported The call is in host scope or the unit is not an item.
	/// @retval InvalidArgument context is null or the handle is malformed.
	/// @retval StaleHandle The handle belongs to a different game session.
	/// @retval NotFound The item is not present in the client copy.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval Unavailable The game session, item data, or complete name is unavailable.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Items::GetItemNameFn getItemName;

	/// Builds a tooltip snapshot for a live item in the client copy, without allocating an item handle.
	/// @param context The plugin context.
	/// @param item The unit handle of the item. It does not have to belong to the local player.
	/// @param output Receives null-terminated UTF-8 text. It can be null to query the required size.
	/// @param outputSize The buffer size in bytes, including space for the trailing null.
	/// @param requiredSize Receives the required byte count, including the trailing null. It can be null.
	/// @retval Success output contains the tooltip.
	/// @retval BufferTooSmall output is null or too small. If requiredSize is not null, it receives the required size.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval Unsupported The call is in host scope or the unit is not an item.
	/// @retval InvalidArgument context is null or the handle is malformed.
	/// @retval StaleHandle The handle belongs to a different game session.
	/// @retval NotFound The item is not present in the client copy.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval Unavailable D2RLoader could not get the session, item data, or local player, or build the complete text.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Items::GetItemTooltipForUnitFn getItemTooltipForUnit;

	/// Lists the items held in an item's sockets, without allocating item handles.
	/// @param context The plugin context.
	/// @param item The unit handle of the socket parent.
	/// @param callback Non-null function to call with each socket item and its zero-based socket index.
	/// @param userData A pointer passed unchanged to callback. It can be null.
	/// @param count Receives the number of callbacks, including one that returns Stop. It can be null.
	/// @retval Success The enumeration ended, including when there were no socket items or callback returned Stop.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval InvalidArgument context or callback is null, or the handle is malformed.
	/// @retval Unsupported The unit is not an item.
	/// @retval StaleHandle The handle belongs to a different game session.
	/// @retval NotFound The item is not present in the calling scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval Unavailable The game session, item data, or socket inventory data is unavailable.
	/// @retval CallbackFault The call faulted or the callback returned an invalid action.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Items::ForEachSocketedItemFn forEachSocketedItem;

	/// Reads the requirements to use an item and checks them for a player or mercenary.
	/// @param context The plugin context.
	/// @param item The unit handle of the item.
	/// @param user The unit handle of the unit that would use the item.
	/// @param requirements Receives the snapshot. Set structSize to ItemRequirementsSize.
	/// @retval Success D2RLoader wrote the snapshot. Check usable to see if the user can use the item.
	/// @retval Unsupported The item handle identifies a different kind of unit, or the user is not a player or mercenary.
	/// @retval StaleHandle A handle belongs to a different game session.
	/// @retval NotFound The item or user is not present in the calling scope.
	/// @retval Unavailable The game session, item data, or base item record is unavailable.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval InvalidArgument A required argument is null, a handle is malformed, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the read or while writing the snapshot.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Items::GetItemRequirementsFn getItemRequirements;

	/// Reads the body locations where a user can wear an item now, without checking if the slot is empty.
	/// @param context The plugin context.
	/// @param item The unit handle of the item.
	/// @param user The unit handle of the unit that would wear the item.
	/// @param mask Receives 1ULL shifted by each permitted native body location ID, combined as one mask.
	/// @retval Success D2RLoader wrote the mask. It can be zero, even when the item type or base item record is missing.
	/// @retval Unsupported The item handle identifies a different kind of unit, or the user is not a player or mercenary.
	/// @retval StaleHandle A handle belongs to a different game session.
	/// @retval NotFound The item or user is not present in the calling scope.
	/// @retval Unavailable The game session or item data is unavailable.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval InvalidArgument A required argument is null or a handle is malformed.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault during the read or while writing the mask.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Items::GetAllowedBodyLocationsFn   getAllowedBodyLocations;
	/// Reduces an Advanced Stash count and creates the withdrawn item at a place of the player.
	/// @param context The plugin context.
	/// @param request The material, quantity, and destination.
	/// @param result Receives the item handle and remaining count.
	/// @retval Success The item was placed and the count changed.
	/// @retval InsufficientQuantity The count is smaller than the requested amount.
	/// @retval NoSpace The item does not fit at the destination.
	/// @retval LimitReached D2RLoader could not keep a handle for the withdrawn item.
	/// @retval Unsupported The place or item cannot represent the requested withdrawal.
	/// @retval NotFound The material class or destination could not be found.
	/// @retval Busy The call is outside a game callback or inside another item transaction, or a pending operation
	/// blocks the material debit, the new item or its destination.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns the player handle.
	/// @retval StaleHandle A handle no longer identifies a unit in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval CallbackFault D2RLoader caught a fault during the call. A result write can fail after the withdrawal.
	/// @retval InvalidArgument A required pointer, size, flag, or argument is invalid.
	/// @retval Unavailable The player has no Advanced Stash tab, or D2RLoader could not prepare the withdrawal.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Items::WithdrawAdvancedStashItemFn withdrawAdvancedStashItem;
	/// Makes new stock for the vendor using the player's level. An open trade panel receives the new stock.
	/// @param context The plugin context.
	/// @param player The handle of the player who requests the stock.
	/// @param vendor The unit handle of the vendor.
	/// @retval Success The game built new stock.
	/// @retval Busy The call is outside a game callback, another player uses the stock, or a pending change blocks
	/// the refresh. If it holds the game's random seed or next item ID, the refresh stops before changing stock
	/// unless D2RLoader can rule out an attempt to create an item.
	/// @retval InvalidArgument A required handle is invalid.
	/// @retval NotFound The vendor is no longer in the game.
	/// @retval Unsupported The unit is not a trade vendor.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns the player handle.
	/// @retval StaleHandle A handle no longer identifies a unit in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare the player or the vendor stock.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Items::RefreshVendorStockFn        refreshVendorStock;
};

inline constexpr uint32_t ItemServiceSize                   = static_cast<uint32_t>(sizeof(ItemService));
inline constexpr uint32_t ItemServiceRequiredSize           = static_cast<uint32_t>(offsetof(ItemService, executeExistingItemTransaction) + sizeof(Items::ExecuteExistingItemTransactionFn));
inline constexpr uint32_t ItemServiceSplitStackFieldEnd     = static_cast<uint32_t>(offsetof(ItemService, splitStack) + sizeof(Items::SplitStackFn));
inline constexpr uint32_t ItemServiceCapabilitiesFieldEnd   = static_cast<uint32_t>(offsetof(ItemService, capabilities) + sizeof(uint64_t));
inline constexpr uint32_t ItemServiceAffixAugmentFieldEnd   = static_cast<uint32_t>(offsetof(ItemService, augmentItemAffix) + sizeof(Items::AugmentItemAffixFn));
inline constexpr uint32_t ItemServiceDetailsFieldEnd        = static_cast<uint32_t>(offsetof(ItemService, getItemDetails) + sizeof(Items::GetItemDetailsFn));
inline constexpr uint32_t ItemServiceTooltipFieldEnd        = static_cast<uint32_t>(offsetof(ItemService, getItemTooltip) + sizeof(Items::GetItemTooltipFn));
inline constexpr uint32_t ItemServicePreviewTooltipFieldEnd = static_cast<uint32_t>(offsetof(ItemService, getItemPreviewTooltip) + sizeof(Items::GetItemPreviewTooltipFn));
inline constexpr uint32_t ItemServiceGroundPickupFieldEnd   = static_cast<uint32_t>(offsetof(ItemService, pickUpGroundItem) + sizeof(Items::PickUpGroundItemFn));
inline constexpr uint32_t ItemServiceUnitReadsFieldEnd      = static_cast<uint32_t>(offsetof(ItemService, forEachSocketedItem) + sizeof(Items::ForEachSocketedItemFn));
inline constexpr uint32_t ItemServiceRequirementsFieldEnd   = static_cast<uint32_t>(offsetof(ItemService, getAllowedBodyLocations) + sizeof(Items::GetAllowedBodyLocationsFn));
inline constexpr uint32_t ItemServiceHostActionsFieldEnd    = static_cast<uint32_t>(offsetof(ItemService, refreshVendorStock) + sizeof(Items::RefreshVendorStockFn));

inline constexpr auto HasItemServiceField(const ItemService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ItemService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

inline constexpr auto HasItemServiceCapability(const ItemService* service, Items::ItemServiceCapability capability) noexcept -> bool {
	return HasItemServiceField(service, ItemServiceCapabilitiesFieldEnd) && (service->capabilities & Items::ItemServiceCapabilityBit(capability)) != 0;
}

static_assert(std::is_standard_layout_v<ItemService>);
static_assert(std::is_trivially_copyable_v<ItemService>);
static_assert(offsetof(ItemService, getItemInfo) == 8);
static_assert(offsetof(ItemService, createItem) == 16);
static_assert(offsetof(ItemService, editItem) == 24);
static_assert(offsetof(ItemService, destroyItem) == 32);
static_assert(offsetof(ItemService, executeTransaction) == 40);
static_assert(offsetof(ItemService, editNativeItem) == 48);
static_assert(offsetof(ItemService, executeExistingItemTransaction) == 56);
static_assert(offsetof(ItemService, splitStack) == 64);
static_assert(offsetof(ItemService, capabilities) == 72);
static_assert(offsetof(ItemService, augmentItemAffix) == 80);
static_assert(offsetof(ItemService, getItemDetails) == 88);
static_assert(offsetof(ItemService, getItemTooltip) == 96);
static_assert(ItemServiceRequiredSize == 64);
static_assert(ItemServiceSplitStackFieldEnd == 72);
static_assert(ItemServiceCapabilitiesFieldEnd == 80);
static_assert(ItemServiceAffixAugmentFieldEnd == 88);
static_assert(ItemServiceDetailsFieldEnd == 96);
static_assert(ItemServiceTooltipFieldEnd == 104);
static_assert(offsetof(ItemService, getItemPreviewTooltip) == 104);
static_assert(offsetof(ItemService, pickUpGroundItem) == 112);
static_assert(ItemServiceGroundPickupFieldEnd == 120);
static_assert(offsetof(ItemService, getItemInfoForUnit) == 120);
static_assert(offsetof(ItemService, isItemOfType) == 128);
static_assert(offsetof(ItemService, isItemClassOfType) == 136);
static_assert(offsetof(ItemService, getItemName) == 144);
static_assert(offsetof(ItemService, getItemTooltipForUnit) == 152);
static_assert(offsetof(ItemService, forEachSocketedItem) == 160);
static_assert(offsetof(ItemService, getItemRequirements) == 168);
static_assert(offsetof(ItemService, getAllowedBodyLocations) == 176);
static_assert(ItemServiceUnitReadsFieldEnd == 168);
static_assert(ItemServiceRequirementsFieldEnd == 184);
static_assert(offsetof(ItemService, withdrawAdvancedStashItem) == 184);
static_assert(offsetof(ItemService, refreshVendorStock) == 192);
static_assert(ItemServiceHostActionsFieldEnd == 200);
static_assert(sizeof(ItemService) == 200);

}
