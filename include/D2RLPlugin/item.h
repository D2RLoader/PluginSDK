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

enum class Result : uint32_t {
	Success          = 0,
	InvalidArgument  = 1,
	Unsupported      = 2,
	Unavailable      = 3,
	Conflict         = 4,
	NotFound         = 5,
	Busy             = 6,
	OwnerInactive    = 7,
	OwnerMismatch    = 8,
	StaleHandle      = 9,
	CallbackFault    = 10,
	PolicyRejected   = 11,
	NotAuthoritative = 12,
	BufferTooSmall   = 13,
};

enum class ItemServiceCapability : uint64_t {
	SharedStashWrite = 1ULL << 0U,
	AffixAugment     = 1ULL << 1U,
};

constexpr auto ItemServiceCapabilityBit(ItemServiceCapability capability) noexcept -> uint64_t {
	return static_cast<uint64_t>(capability);
}

enum class Quality : uint32_t {
	Unknown  = 0,
	Inferior = 1,
	Normal   = 2,
	Superior = 3,
	Magic    = 4,
	Set      = 5,
	Rare     = 6,
	Unique   = 7,
	Crafted  = 8,
};

enum class ItemContainer : uint32_t {
	Unknown       = 0,
	Equipment     = 1,
	Cursor        = 2,
	Belt          = 3,
	Inventory     = 4,
	Cube          = 5,
	Trade         = 6,
	PersonalStash = 7,
	SharedStash   = 8,
	CustomPage    = 9,
	Ground        = 10,
};

enum class Placement : uint32_t {
	Automatic = 0,
	Exact     = 1,
};

enum class SeedMode : uint32_t {
	Random        = 0,
	Deterministic = 1,
};

// StartItem marks the item as a character start item, like the charstats.txt
// items of a new character.
enum class ItemCreateFlag : uint32_t {
	AllowDuplicateUnique = 1U << 0U,
	StartItem            = 1U << 1U,
};

constexpr auto ItemCreateFlagBit(ItemCreateFlag flag) noexcept -> uint32_t {
	return static_cast<uint32_t>(flag);
}

inline constexpr uint32_t AllItemCreateFlags = ItemCreateFlagBit(ItemCreateFlag::AllowDuplicateUnique) | ItemCreateFlagBit(ItemCreateFlag::StartItem);

enum class SocketedItemPolicy : uint32_t {
	RejectIfNotEmpty = 0,
	DestroyContents  = 1,
};

enum class EditField : uint32_t {
	Quantity   = 1U << 0U,
	Durability = 1U << 1U,
	Identified = 1U << 2U,
	ItemLevel  = 1U << 3U,
	Sockets    = 1U << 4U,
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

// A property means one Properties.txt row, not one ItemStatCost.txt stat.
// propertyId is that row's numeric *Id. parameter follows the Properties row
// and is zero for many ordinary properties. D2R applies it through the cube
// recipe engine, so one property may change several stats. Use equal minimum
// and maximum values for an exact result.
struct PropertySpec {
	uint32_t propertyId;
	int32_t  parameter;
	int32_t  minimum;
	int32_t  maximum;
};

constexpr auto MakeExactProperty(uint32_t propertyId, int32_t value, int32_t parameter = 0) noexcept -> PropertySpec {
	return { propertyId, parameter, value, value };
}

// Automatic finds the first free cell. Exact uses x/y as a top-left inventory
// cell or a ground coordinate. customPageHandle is required only for CustomPage.
// sharedStashPage is a zero-based normal tab number. It is used only when the
// destination is SharedStash and structSize includes that field.
struct ItemDestination {
	uint32_t      structSize;
	uint32_t      flags;
	ItemContainer container;
	Placement     placement;
	uint64_t      customPageHandle;
	uint32_t      x;
	uint32_t      y;
	uint32_t      sharedStashPage;
	uint32_t      reserved;
};

// qualityRecordId is a zero-based SetItems or UniqueItems row for forced Set or
// Unique creation. RandomQualityRecord lets D2R select a compatible row. D2R's
// once-per-game rule for each Unique row remains active by default. Set the
// AllowDuplicateUnique flag only when the plugin intentionally permits a
// previously generated Unique row to be selected again.
// prefixIds and suffixIds are one-based IDs in D2R's combined MagicSuffix,
// MagicPrefix, and AutoMagic table. Zero leaves that slot unforced. A prefix ID
// must point to MagicPrefix, and a suffix ID must point to MagicSuffix. For
// example, with 10 suffix rows, MagicPrefix table-local ID 1 has combined ID 11.
// quantity and durability use DefaultValue to keep the native default.
// socketCount is the exact number of empty sockets requested.
struct ItemCreateSpec {
	uint32_t            structSize;
	uint32_t            flags;
	uint32_t            code;
	Quality             quality;
	uint32_t            qualityRecordId;
	uint32_t            itemLevel;
	uint32_t            prefixIds[3];
	uint32_t            suffixIds[3];
	SeedMode            seedMode;
	uint32_t            generationSeed;
	uint32_t            itemSeed;
	uint32_t            quantity;
	uint32_t            durability;
	uint32_t            socketCount;
	uint32_t            stateFlags;
	uint32_t            propertyCount;
	const PropertySpec* properties;
	ItemDestination     destination;
};

// This is a copy. quantity is one for a non-stackable item. For Inferior, Set,
// and Unique items, qualityRecordId is a zero-based row in LowQualityItems,
// SetItems, and UniqueItems, respectively. Do not use it for other qualities.
// prefixIds and suffixIds use the same combined IDs as ItemCreateSpec. For a
// completed runeword, prefixIds[0] instead holds its name string ID.
// sharedStashPage is UINT32_MAX when the tab is not known.
struct ItemInfo {
	uint32_t      structSize;
	uint32_t      flags;
	ItemHandle    handle;
	uint32_t      code;
	uint32_t      classId;
	uint32_t      runtimeId;
	ItemContainer container;
	int32_t       inventoryPage;
	uint32_t      sharedStashPage;
	int32_t       bodyLocation;
	int32_t       x;
	int32_t       y;
	Quality       quality;
	uint32_t      itemLevel;
	int32_t       quantity;
	int32_t       durability;
	int32_t       maximumDurability;
	int32_t       qualityRecordId;
	uint32_t      generationSeed;
	uint32_t      itemSeed;
	uint32_t      stateFlags;
	uint32_t      socketCount;
	uint32_t      socketedItemCount;
	uint32_t      prefixIds[3];
	uint32_t      suffixIds[3];
};

inline constexpr uint32_t ItemDetailRuneword = 1U << 0U;

// This is one entry from an item-owned magic stat list. It is not the item's
// final stat total. Several entries can have the same statId and layer.
struct ItemStatValue {
	uint32_t statId;
	uint32_t layer;
	int32_t  value;
	uint32_t listFlags;
};

// Read this with getItemDetails. For Inferior items, lowQualityRecordId is a
// zero-based LowQualityItems row. For other qualities it is -1. A completed
// runeword has ItemDetailRuneword set. runewordRecordId is a zero-based Runes
// row, or -1 if its recipe and stored name ID do not select one row. statCount is the
// number of item-owned magic stat entries, including repeated stat IDs.
struct ItemDetails {
	uint32_t structSize;
	uint32_t flags;
	int32_t  lowQualityRecordId;
	int32_t  runewordRecordId;
	uint32_t runewordNameId;
	uint32_t statCount;
};

// One exact total across the preview's item-owned magic stat lists.
// Values use native units. For example, MaxHp 5120 means +20 life.
struct ItemPreviewStat {
	uint32_t statId;
	uint32_t layer;
	int32_t  value;
};

// Show the same stat ranges as holding Ctrl while hovering an identified item.
// This flag alone selects ranges. Ctrl, controller input, and the player's
// range setting do not change preview formatting. Without this flag, previews
// show item values.
inline constexpr uint32_t ItemPreviewShowStatRanges = 1U << 0U;

// Builds a disposable display item, not an inventory item. It does not change
// gameplay items, unique-drop flags, or player inventory. Unlisted rolls use native
// preview values and are examples, not a promise of a purchase result.
// qualityRecordId is a SetItems or UniqueItems row. Use UINT32_MAX otherwise.
// runewordRecordId is a Runes row, or UINT32_MAX for no runeword.
// Affixes use one-based IDs within MagicPrefix or MagicSuffix. Zero means none.
// These differ from ItemCreateSpec's combined IDs. Inferior is unsupported.
// The stats array overrides modifier totals after native quality and affix properties.
// flags accepts zero or ItemPreviewShowStatRanges. Other bits are invalid.
struct ItemPreviewSpec {
	uint32_t               structSize;
	uint32_t               flags;
	uint32_t               code;
	Quality                quality;
	uint32_t               qualityRecordId;
	uint32_t               runewordRecordId;
	uint32_t               itemLevel;
	uint32_t               stateFlags;
	uint32_t               socketCount;
	uint32_t               prefixIds[3];
	uint32_t               suffixIds[3];
	uint32_t               statCount;
	const ItemPreviewStat* stats;
};

inline constexpr uint32_t ItemPreviewSpecSize = static_cast<uint32_t>(sizeof(ItemPreviewSpec));
inline constexpr uint32_t MaxItemPreviewStats = 128;
static_assert(sizeof(ItemPreviewStat) == 12);
static_assert(offsetof(ItemPreviewSpec, stats) == 64);
static_assert(sizeof(ItemPreviewSpec) == 72);

// fields chooses what changes. The public handle and native item stay intact.
// Turning ethereal off is unsupported because D2R's native 3/2 base-stat
// conversion cannot be safely reversed.
struct ItemEdit {
	uint32_t structSize;
	uint32_t flags;
	uint32_t fields;
	uint32_t stateFlags;
	uint32_t quantity;
	uint32_t durability;
	uint32_t itemLevel;
	uint32_t socketCount;
};

// quantity is the logical amount consumed. Non-stackable items have a logical
// quantity of one. Consuming less than a stack updates it in place; consuming
// the whole logical quantity destroys it after the transaction commits.
struct TransactionInput {
	ItemHandle         item;
	uint32_t           quantity;
	SocketedItemPolicy socketedItemPolicy;
};

// Every input and output belongs to player. D2RLoader writes output handles only
// after the whole exchange commits. outputCapacity must cover outputCount. If
// validation, creation, placement, or capacity fails, nothing commits and every
// staged native item is rolled back.
struct Transaction {
	uint32_t                structSize;
	uint32_t                flags;
	PlayerHandle            player;
	uint32_t                inputCount;
	uint32_t                outputCount;
	const TransactionInput* inputs;
	const ItemCreateSpec*   outputs;
	ItemHandle*             outputItems;
	uint32_t                outputCapacity;
	uint32_t                reserved;
};

struct TransactionResult {
	uint32_t structSize;
	uint32_t flags;
	uint32_t outputCount;
	uint32_t reserved;
};

enum class ExistingItemOperationKind : uint32_t {
	Debit = 1,
	Edit  = 2,
	Move  = 3,
};

struct ExistingItemDebit {
	uint32_t quantity;
	uint32_t reserved;
};

// Only reversible fields are accepted here. Quantity uses Debit instead.
struct ExistingItemEdit {
	uint32_t fields;
	uint32_t stateFlags;
	uint32_t durability;
	uint32_t itemLevel;
};

struct ExistingItemMove {
	ItemDestination destination;
};

inline constexpr uint32_t AllExistingItemEditFields = EditFieldBit(EditField::Durability) | EditFieldBit(EditField::Identified) | EditFieldBit(EditField::ItemLevel);

// Each item handle may appear only once. Debit must leave the item with a
// positive logical quantity, so every operation preserves its handle and native
// identity. Debit and Edit accept stored or cursor items. Move accepts stored
// inventory, Cube, personal stash, shared stash, and the current custom page.
// Equipment, cursor, belt, trade, corpse, and ground moves are rejected before
// mutation. Shared-stash moves require ItemServiceCapability::SharedStashWrite.
struct ExistingItemOperation {
	uint32_t                  structSize;
	uint32_t                  flags;
	ExistingItemOperationKind kind;
	uint32_t                  reserved;
	ItemHandle                item;

	union {
		ExistingItemDebit debit;
		ExistingItemEdit  edit;
		ExistingItemMove  move;
		uint8_t           reservedData[32];
	};
};

struct ExistingItemTransaction {
	uint32_t                     structSize;
	uint32_t                     flags;
	PlayerHandle                 player;
	uint32_t                     operationCount;
	uint32_t                     reserved;
	const ExistingItemOperation* operations;
};

// failureIndex is NoFailedOperation on success or when failure happened before
// an operation could be selected. committedOperationCount is zero on failure.
struct ExistingItemTransactionResult {
	uint32_t structSize;
	uint32_t flags;
	uint32_t committedOperationCount;
	uint32_t failureIndex;
};

// Splits quantity from one stored stack and puts the new stack on the cursor.
// The source keeps its handle and saved identity. The cursor must be empty,
// and quantity must leave at least one item in the source stack.
struct SplitStackRequest {
	uint32_t     structSize;
	uint32_t     flags;
	PlayerHandle player;
	ItemHandle   sourceItem;
	uint32_t     quantity;
	uint32_t     reserved;
};

// cursorItem is the new stack. remainingQuantity is the source stack's new
// quantity. Both values are cleared when the split fails.
struct SplitStackResult {
	uint32_t   structSize;
	uint32_t   flags;
	ItemHandle cursorItem;
	uint32_t   remainingQuantity;
	uint32_t   reserved;
};

// Where pickUpGroundItem puts the item. Automatic uses the rules of a stock
// click: a scroll goes into a matching tome, then the belt, then the first
// free inventory cell. Cursor puts the item on the empty cursor.
enum class GroundPickupPlacement : uint32_t {
	Automatic = 0,
	Cursor    = 1,
};

// Picks up one ground item for player, as a click on the item does. item
// comes from InventoryService::forEachGroundItem. maxDistance is the reach in
// subtiles: zero uses the stock reach of 4, and the maximum is 50. The line
// from the player to the item must be free. Set flags and reserved to zero.
struct GroundPickupRequest {
	uint32_t              structSize;
	uint32_t              flags;
	PlayerHandle          player;
	ItemHandle            item;
	GroundPickupPlacement placement;
	uint32_t              maxDistance;
};

// item is the picked-up item. It keeps its unit id, so it is usually the
// same handle as the request. container tells where it went: Belt,
// Inventory, or Cursor. When the item does not exist after the pickup, for
// example a scroll that went into a tome, item is invalid and container is
// Unknown. Both values are cleared when the pickup fails.
struct GroundPickupResult {
	uint32_t      structSize;
	uint32_t      flags;
	ItemHandle    item;
	ItemContainer container;
	uint32_t      reserved;
};

enum class AffixSelection : uint32_t {
	RandomEligible = 0,
	ExplicitId     = 1,
};

enum class AffixKind : uint32_t {
	Either = 0,
	Prefix = 1,
	Suffix = 2,
};

enum class AffixAugmentFailure : uint32_t {
	None              = 0,
	InvalidRequest    = 1,
	InvalidItem       = 2,
	AtCapacity        = 3,
	SideAtCapacity    = 4,
	UnknownAffix      = 5,
	IneligibleAffix   = 6,
	NoEligibleAffix   = 7,
	NativeApplyFailed = 8,
	InvariantMismatch = 9,
	PaymentFailed     = 10,
	RollbackFailed    = 11,
};

// Adds one eligible prefix or suffix to an existing Magic or Rare item. RandomEligible
// requires affixId 0 and accepts Either, Prefix, or Suffix. ExplicitId requires
// a combined, one-based affix ID and an exact side. These IDs match ItemInfo.
// A zero maximum uses the native limit. A smaller maximum lets a plugin apply
// its own crafting rule. Magic items allow one prefix and one suffix. Rare
// jewels have a native total limit of four; other Rare items have a limit of six.
//
// Leave paymentItem invalid and paymentQuantity zero for a free operation.
// Otherwise, the payment must be a different item owned by the same player.
// The target and payment must be in an inventory, Cube, personal stash, current
// custom page, or on the cursor. Shared-stash items are not supported. The
// service can consume part of a stack or the whole payment item.
struct AffixAugmentRequest {
	uint32_t       structSize;
	uint32_t       flags;
	PlayerHandle   player;
	ItemHandle     item;
	ItemHandle     paymentItem;
	uint32_t       paymentQuantity;
	AffixSelection selection;
	AffixKind      kind;
	uint32_t       affixId;
	uint32_t       maxPrefixes;
	uint32_t       maxSuffixes;
	uint32_t       maxAffixes;
	uint32_t       reserved;
};

// On success, appliedSlot is 0..2 and paymentConsumed is the amount removed.
// On an ordinary failure, both items are unchanged. RollbackFailed means an
// unexpected native error prevented that guarantee. D2RLoader then rejects
// more affix changes until the next game session.
struct AffixAugmentResult {
	uint32_t            structSize;
	uint32_t            flags;
	AffixAugmentFailure failure;
	AffixKind           appliedKind;
	uint32_t            appliedAffixId;
	uint32_t            appliedSlot;
	uint32_t            affixesBefore;
	uint32_t            affixesAfter;
	uint32_t            paymentConsumed;
	uint32_t            reserved;
};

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
