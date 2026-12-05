#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace D2RL {

struct PluginContext;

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
	Success          = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument  = 1,
	/// The service cannot perform this operation for the requested item, location, or options.
	Unsupported      = 2,
	/// The service could not obtain required game data, resources, or runtime state, or a native step failed.
	Unavailable      = 3,
	/// The requested operation conflicts with the current game state, such as an occupied cursor.
	Conflict         = 4,
	/// The item code or registration is unknown, or the item or location could not be found or reached.
	NotFound         = 5,
	/// The current thread, game scope, or page state prevents the call.
	Busy             = 6,
	/// The plugin is not active or D2RLoader could not obtain access for it.
	OwnerInactive    = 7,
	/// The handle does not belong to the calling plugin or the required player.
	OwnerMismatch    = 8,
	/// The handle no longer identifies the same live player or item in the current session.
	StaleHandle      = 9,
	/// A fault occurred during the call or a callback, for example while reading input or writing output.
	CallbackFault    = 10,
	/// The custom page policy did not allow the item placement.
	PolicyRejected   = 11,
	/// The operation requires a local game or a game hosted by this process.
	NotAuthoritative = 12,
	/// The tooltip buffer is absent or too small for the text and its null terminator.
	/// @since 0.4.0
	BufferTooSmall   = 13,
};

/// Identifies optional operations that D2RLoader advertises in ItemService::capabilities.
/// @origin d2rloader
/// @since 0.3.0
enum class ItemServiceCapability : uint64_t {
	/// The service supports creating items in shared stash tabs and moving items to or from those tabs.
	SharedStashWrite = 1ULL << 0U,
	/// The service supports adding an affix with augmentItemAffix.
	AffixAugment     = 1ULL << 1U,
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
/// The game's once-per-game rule for each Unique row applies unless the plugin sets AllowDuplicateUnique.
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

/// Holds a copy of an item's identity, location, and basic state. D2RLoader fills this snapshot.
/// @origin d2rloader
/// @since 0.2.0
struct ItemInfo {
	/// The size of this structure in bytes. Set it to ItemInfoSize before getItemInfo. D2RLoader also writes that size.
	uint32_t      structSize;
	/// Snapshot flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// The item handle that D2RLoader assigned to the calling plugin.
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
};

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
	Debit = 1,
	/// Uses edit to change reversible fields on the item.
	Edit  = 2,
	/// Uses move to place the same item in a storage grid.
	Move  = 3,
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
	/// The handle of the item to change. Each handle can appear only once in the transaction.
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

/// Selects where pickUpGroundItem puts the item. Both choices require an empty cursor.
/// @origin d2rloader
/// @since 0.5.0
enum class GroundPickupPlacement : uint32_t {
	/// Uses the game's normal click placement. A scroll tries a matching tome, then the belt,
	/// then the first free inventory cell.
	Automatic = 0,
	/// Puts the item on the player's empty cursor.
	Cursor    = 1,
};

/// Describes a ground item that the plugin wants the player to pick up as with a click. The line to the item must be clear.
/// @origin d2rloader
/// @since 0.5.0
struct GroundPickupRequest {
	/// The size of this structure in bytes. Set it to GroundPickupRequestSize.
	uint32_t              structSize;
	/// Pickup flags. Set this field to zero.
	uint32_t              flags;
	/// The handle of the player who picks up the item.
	PlayerHandle          player;
	/// The handle of the ground item. Use InventoryService::forEachGroundItem to find it.
	ItemHandle            item;
	/// Selects normal click placement or placement on the cursor.
	GroundPickupPlacement placement;
	/// The reach in subtiles. Zero uses the game's normal reach of 4. The maximum is 50.
	uint32_t              maxDistance;
};

/// Holds the result of a pickup. The plugin supplies the buffer and D2RLoader fills it for pickUpGroundItem.
/// @origin d2rloader
/// @since 0.5.0
struct GroundPickupResult {
	/// The size in bytes. Set it to GroundPickupResultSize before the call. D2RLoader also writes that size.
	uint32_t      structSize;
	/// Pickup result flags. D2RLoader sets this field to zero.
	uint32_t      flags;
	/// The surviving item's handle, usually the request handle because the unit ID stays the same.
	/// D2RLoader initializes it to InvalidItemHandle. It stays invalid if the item is gone or no handle is available.
	ItemHandle    item;
	/// Where the surviving item went: Belt, Inventory, or Cursor. D2RLoader initializes it to Unknown before pickup.
	/// It stays Unknown if no item survives, for example when a scroll goes into a tome or the player picks up gold.
	ItemContainer container;
	/// Reserved. D2RLoader writes zero.
	uint32_t      reserved;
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
/// @param context The non-null plugin context passed to editNativeItem.
/// @param nativeItem The non-null pointer to the native item unit. It is valid only during this call.
/// @param userData The pointer passed to editNativeItem. It may be null.
/// @side server
/// @thread caller
/// @origin d2rloader
/// @since 0.2.0
using NativeItemEditCallback = void(__cdecl*)(const PluginContext* context, void* nativeItem, void* userData) noexcept;

inline constexpr uint32_t PropertySpecSize                             = static_cast<uint32_t>(sizeof(PropertySpec));
inline constexpr uint32_t ItemDestinationSize                          = static_cast<uint32_t>(sizeof(ItemDestination));
inline constexpr uint32_t ItemDestinationRequiredSize                  = static_cast<uint32_t>(offsetof(ItemDestination, sharedStashPage));
inline constexpr uint32_t ItemDestinationSharedStashPageFieldEnd       = static_cast<uint32_t>(offsetof(ItemDestination, sharedStashPage) + sizeof(uint32_t));
inline constexpr uint32_t ItemCreateSpecSize                           = static_cast<uint32_t>(sizeof(ItemCreateSpec));
inline constexpr uint32_t ItemCreateSpecRequiredSize                   = static_cast<uint32_t>(offsetof(ItemCreateSpec, destination) + ItemDestinationRequiredSize);
inline constexpr uint32_t ItemCreateSpecSharedStashPageFieldEnd        = static_cast<uint32_t>(offsetof(ItemCreateSpec, destination) + ItemDestinationSharedStashPageFieldEnd);
inline constexpr uint32_t ItemInfoSize                                 = static_cast<uint32_t>(sizeof(ItemInfo));
inline constexpr uint32_t ItemInfoRequiredSize                         = ItemInfoSize;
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
inline constexpr uint32_t DefaultGroundPickupDistance                  = 4;
inline constexpr uint32_t MaxGroundPickupDistance                      = 50;
inline constexpr uint32_t AffixAugmentRequestSize                      = static_cast<uint32_t>(sizeof(AffixAugmentRequest));
inline constexpr uint32_t AffixAugmentRequestRequiredSize              = AffixAugmentRequestSize;
inline constexpr uint32_t AffixAugmentResultSize                       = static_cast<uint32_t>(sizeof(AffixAugmentResult));
inline constexpr uint32_t AffixAugmentResultRequiredSize               = AffixAugmentResultSize;

using GetItemInfoFn                    = Result(__cdecl*)(const PluginContext* context, ItemHandle item, ItemInfo* info) noexcept;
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
static_assert(sizeof(ItemInfo) == 120);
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
static_assert(sizeof(ExistingItemOperation) == 64);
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
static_assert(std::is_standard_layout_v<GroundPickupRequest> && std::is_trivially_copyable_v<GroundPickupRequest>);
static_assert(std::is_standard_layout_v<GroundPickupResult> && std::is_trivially_copyable_v<GroundPickupResult>);
static_assert(offsetof(GroundPickupRequest, item) == 16);
static_assert(offsetof(GroundPickupRequest, maxDistance) == 28);
static_assert(sizeof(GroundPickupRequest) == 32);
static_assert(offsetof(GroundPickupResult, container) == 16);
static_assert(sizeof(GroundPickupResult) == 24);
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
	/// RandomQualityRecord lets D2R choose a row. AllowDuplicateUnique opts out of the once-per-game rule for Uniques.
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
	/// @retval Busy The call is outside a game callback, or the custom-page policy registration is not active.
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
	/// @retval Busy The call did not come from a game callback.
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
	/// @retval Busy The call did not come from a game callback.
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
	/// @retval Busy The call is outside a game callback, or a custom-page policy registration is not active.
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
	/// @retval Busy The call did not come from a game callback.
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
	/// D2RLoader plans moves together, so items can swap cells. If a move or edit fails after changes begin, D2RLoader
	/// tries to restore the original items and locations.
	/// @param context The plugin context.
	/// @param transaction The batch. Pass 1 to 4,096 operations with the same structSize for every operation.
	/// Set structSize to ExistingItemTransactionSize.
	/// @param result Receives the committed count and the failing operation index, if known.
	/// Set structSize to ExistingItemTransactionResultSize. On a reported failure, the committed count is zero and
	/// failureIndex is NoFailedOperation if no operation could be identified.
	/// @retval Success Every operation committed. failureIndex is NoFailedOperation.
	/// @retval Conflict An item does not fit, or the operations use incompatible grids or custom pages.
	/// @retval Unsupported A debit would consume the whole item, or the batch uses an unsupported location or grid.
	/// @retval NotFound A shared-stash tab or custom-page policy registration was not found.
	/// @retval PolicyRejected The custom page does not allow the item.
	/// @retval InvalidArgument A required pointer, size, handle, flag, operation, or value is invalid. This also covers
	/// repeated handles.
	/// @retval Busy The call is outside a game callback, or the custom-page registration is not active or current.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin or the custom-page policy owner.
	/// @retval OwnerMismatch Another plugin owns a handle, or an item belongs to a different player.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare the batch, read required data, finish a change, or restore an item.
	/// @retval CallbackFault D2RLoader caught a fault or the page policy gave an invalid decision. The result write can
	/// fail after the batch commits.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Items::ExecuteExistingItemTransactionFn executeExistingItemTransaction;
	/// Moves part of a stored stack to an empty cursor. The source keeps its handle and saved identity.
	///
	/// The new stack has its own saved identity. Check ItemServiceSplitStackFieldEnd before calling this optional member.
	/// If the final checks fail, D2RLoader removes the copy and tries to restore the source quantity.
	/// @param context The plugin context.
	/// @param request The player, the source item, and a quantity that leaves at least one in the source stack.
	/// Set structSize to SplitStackRequestSize.
	/// @param result Receives the cursor handle and remaining quantity. Set structSize to SplitStackResultSize.
	/// @retval Success The new stack is on the cursor and the source quantity decreased.
	/// @retval Conflict The cursor is occupied.
	/// @retval Unsupported The item is not stored in the player's own inventory, is not a stack, is gold, or has contents
	/// in its sockets.
	/// @retval InvalidArgument A required pointer, size, handle, or flag is invalid, or the quantity is zero or too large.
	/// @retval Busy The call did not come from a game callback.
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
	/// Check ItemServiceAffixAugmentFieldEnd and the AffixAugment capability before calling this optional member.
	/// Both items must be stored in the player's own inventory or on the cursor. Shared stash is not supported.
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
	/// @retval Busy The call did not come from a game callback.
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
	/// Check ItemServiceDetailsFieldEnd before calling this optional member.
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
	/// Check ItemServiceTooltipFieldEnd before calling this optional member.
	/// @param context The plugin context.
	/// @param item The handle of the live item.
	/// @param output Receives null-terminated UTF-8 text. It can be null to query the required size.
	/// @param outputSize The buffer size in bytes, including space for the trailing null.
	/// @param requiredSize Receives the required byte count, including the trailing null. It can be null.
	/// @retval Success output contains the tooltip.
	/// @retval BufferTooSmall output is null or too small. If requiredSize is not null, it receives the required byte count.
	/// @retval OwnerMismatch Another plugin owns the handle, or the handle does not identify an item of the local player.
	/// @retval InvalidArgument item is InvalidItemHandle.
	/// @retval Busy The call is not on the UI thread, or the caller is also in a game callback and has no local player.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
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
	/// Check ItemServicePreviewTooltipFieldEnd before calling this optional member. The preview is destroyed before return.
	/// Unspecified rolls use example values. Affix IDs are one-based within MagicPrefix or MagicSuffix. Inferior quality
	/// is not accepted. Stat overrides set exact modifier totals in native units after the native properties are applied.
	/// ItemPreviewShowStatRanges requests ranges for an identified preview, where available. Ctrl, controller input,
	/// and the player's range setting do not select ranges for a preview.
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
	/// @retval Busy The call is not on the UI thread, or the caller is also in a game callback and has no local player.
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
	/// Check ItemServiceGroundPickupFieldEnd before calling this optional member. Get the item handle from
	/// InventoryService::forEachGroundItem. The cursor must be empty for both placement modes.
	/// Automatic uses normal pickup rules, such as placing a scroll in a tome or a potion in the belt.
	/// Cursor places the item on the cursor.
	/// @param context The plugin context.
	/// @param request The player, item, placement, and reach. Set structSize to GroundPickupRequestSize.
	/// Reach is in subtiles. Zero uses 4, and the maximum is 50.
	/// @param result Receives the handle and new container. Set structSize to GroundPickupResultSize.
	/// @retval Success D2R picked up the item. If it was absorbed, for example gold or a scroll added to a tome, the
	/// handle is invalid and the container is Unknown. A surviving item usually keeps its handle. The handle can also
	/// be invalid if D2RLoader could not register it.
	/// @retval NotFound The resolved item is not on the ground nearby, is not selectable, is out of reach, or is blocked.
	/// @retval Conflict The cursor is occupied, or D2R refused pickup, for example because the item does not fit.
	/// @retval InvalidArgument A required pointer, size, handle, flag, placement, or reach is invalid.
	/// @retval Busy The call did not come from a game callback.
	/// @retval OwnerInactive D2RLoader could not get an active lease for the plugin.
	/// @retval OwnerMismatch Another plugin owns the player or item handle.
	/// @retval StaleHandle A handle no longer identifies the same live player or item in this session.
	/// @retval NotAuthoritative The session is not a local game or a TCP/IP host.
	/// @retval Unavailable D2RLoader could not prepare the player, read a handle, or find the player's room.
	/// @retval CallbackFault D2RLoader caught a fault during the call. The result write can fail after pickup.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.5.0
	Items::PickUpGroundItemFn               pickUpGroundItem;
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
static_assert(sizeof(ItemService) == 120);

}
