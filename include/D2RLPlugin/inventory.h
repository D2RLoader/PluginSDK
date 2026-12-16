#pragma once

#include <D2RLPlugin/handles.h>
#include <D2RLPlugin/item.h>
#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Inventory {

/// Identifies a custom player page registration. D2RLoader returns this handle from registerPlayerPage.
///
/// The handle belongs to the plugin and load generation that registered the page. Zero (InvalidHandle) identifies no page.
/// @origin d2rloader
/// @since 0.2.0
using PageRegistrationHandle = uint64_t;

inline constexpr uint64_t InvalidHandle                 = 0;
inline constexpr uint32_t MaxItemHandleRecordsPerPlugin = 16'384;

// Player and item handles belong to the plugin that received them. A new game
// session makes them stale. Item handles check the runtime ID and seed again and
// the item owner can change. Each plugin can hold MaxItemHandleRecordsPerPlugin
// item records per session. Resolving an existing handle does not use a record.

/// Reports the outcome of a call to the inventory service.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader completed the call. An enumeration can also end successfully when the callback returns Stop.
	Success              = 0,
	/// A required input is missing or an argument fails validation.
	InvalidArgument      = 1,
	/// The call requested a feature or value that D2RLoader does not support, such as a page dimension above 16 cells.
	Unsupported          = 2,
	/// D2RLoader could not access required game data, allocate a handle, or complete an internal operation.
	Unavailable          = 3,
	/// The request conflicts with an existing registration, a page limit, or an item placement constraint.
	Conflict             = 4,
	/// D2RLoader could not find the requested page or item.
	NotFound             = 5,
	/// The required state is not ready for the operation, or the call requires a different thread.
	Busy                 = 6,
	/// D2RLoader could not obtain access for the plugin in its current phase.
	OwnerInactive        = 7,
	/// The handle belongs to a different plugin or load generation.
	OwnerMismatch        = 8,
	/// A player or item handle no longer resolves, or a unit handle belongs to a game session that ended.
	StaleHandle          = 9,
	/// D2RLoader caught a fault during the call or received an invalid callback result.
	CallbackFault        = 10,
	/// The item policy did not allow the item to enter the page.
	PolicyRejected       = 11,
	/// The operation requires a local game or a game hosted by this process.
	/// @since 0.6.0
	NotAuthoritative     = 12,
	/// Kept so that the numbers match Items::Result. No InventoryService function returns it.
	/// @since 0.6.0
	BufferTooSmall       = 13,
	/// The call came from a thread that this function does not accept.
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

/// Tells D2RLoader whether to visit more items after an ItemCallback call. The plugin returns this value.
/// @origin d2rloader
/// @since 0.2.0
enum class IterationAction : uint32_t {
	/// Visit the next matching item, if there is one.
	Continue = 0,
	/// End this enumeration and return Success.
	Stop     = 1,
};

/// Holds geometry and free space for an item container. D2RLoader fills this snapshot.
/// @origin d2rloader
/// @since 0.6.0
struct ContainerInfo {
	/// The size in bytes. Set it to ContainerInfoSize before the call.
	uint32_t structSize;
	/// Snapshot flags. Set this field to zero.
	uint32_t flags;
	/// The grid width in cells.
	uint32_t width;
	/// The grid height in cells.
	uint32_t height;
	/// The number of unoccupied grid cells, including cells separated from one another.
	uint32_t freeCells;
	/// The number of slots given by the worn belt. Zero for other containers.
	uint32_t slotCount;
};

inline constexpr uint32_t WeaponStateTwoHanded  = 1U << 0U;
inline constexpr uint32_t WeaponStateTwoWeapons = 1U << 1U;

/// Holds the equipped weapons in both weapon sets. D2RLoader fills this snapshot.
/// @origin d2rloader
/// @since 0.6.0
struct WeaponState {
	/// The size in bytes. Set it to WeaponStateSize before the call.
	uint32_t   structSize;
	/// Snapshot flags. Set this field to zero.
	uint32_t   flags;
	/// The active set: 0 for primary, or 1 for secondary.
	uint32_t   activeSet;
	/// A mask of WeaponStateTwoHanded and WeaponStateTwoWeapons for the active set.
	uint32_t   stateFlags;
	/// The right-hand item of the primary set, or zero if empty.
	UnitHandle primaryRight;
	/// The left-hand item of the primary set, or zero if empty.
	UnitHandle primaryLeft;
	/// The right-hand item of the secondary set, or zero if empty.
	UnitHandle secondaryRight;
	/// The left-hand item of the secondary set, or zero if empty.
	UnitHandle secondaryLeft;
};

/// Holds the effective gold limits for a player. D2RLoader fills this snapshot.
/// @origin d2rloader
/// @since 0.6.0
struct GoldLimits {
	/// The size in bytes. Set it to GoldLimitsSize before the call.
	uint32_t structSize;
	/// Snapshot flags. Set this field to zero.
	uint32_t flags;
	/// The maximum gold the player can carry.
	uint32_t carried;
	/// The maximum gold the player can keep in the personal stash.
	uint32_t personalStash;
	/// The maximum gold the player can keep in one shared stash tab.
	uint32_t sharedStashTab;
	/// Reserved. Set this field to zero.
	uint32_t reserved;
};

inline constexpr uint32_t AdvancedStashTabAvailable   = 1U << 0U;
inline constexpr uint32_t AdvancedStashRemoveOnly     = 1U << 1U;
inline constexpr uint32_t AdvancedStashPreviousSeason = 1U << 2U;

/// Holds an Advanced Stash count for one item class. D2RLoader fills this snapshot.
/// @origin d2rloader
/// @since 0.6.0
struct AdvancedStashEntry {
	/// The size in bytes. Set it to AdvancedStashEntrySize before the call.
	uint32_t structSize;
	/// A mask of AdvancedStashTabAvailable, AdvancedStashRemoveOnly, and AdvancedStashPreviousSeason.
	uint32_t flags;
	/// The game's base item class that identifies this entry.
	uint32_t classId;
	/// The number of items stored for this class.
	uint32_t count;
	/// The maximum number of items that the entry can store.
	uint32_t capacity;
	/// Reserved. Set this field to zero.
	uint32_t reserved;
};

inline constexpr uint32_t ContainerInfoSize      = static_cast<uint32_t>(sizeof(ContainerInfo));
inline constexpr uint32_t WeaponStateSize        = static_cast<uint32_t>(sizeof(WeaponState));
inline constexpr uint32_t GoldLimitsSize         = static_cast<uint32_t>(sizeof(GoldLimits));
inline constexpr uint32_t AdvancedStashEntrySize = static_cast<uint32_t>(sizeof(AdvancedStashEntry));

static_assert(ContainerInfoSize == 24);
static_assert(offsetof(ContainerInfo, structSize) == 0);
static_assert(offsetof(ContainerInfo, flags) == 4);
static_assert(offsetof(ContainerInfo, width) == 8);
static_assert(offsetof(ContainerInfo, height) == 12);
static_assert(offsetof(ContainerInfo, freeCells) == 16);
static_assert(offsetof(ContainerInfo, slotCount) == 20);
static_assert(WeaponStateSize == 48);
static_assert(offsetof(WeaponState, structSize) == 0);
static_assert(offsetof(WeaponState, flags) == 4);
static_assert(offsetof(WeaponState, activeSet) == 8);
static_assert(offsetof(WeaponState, stateFlags) == 12);
static_assert(offsetof(WeaponState, primaryRight) == 16);
static_assert(offsetof(WeaponState, primaryLeft) == 24);
static_assert(offsetof(WeaponState, secondaryRight) == 32);
static_assert(offsetof(WeaponState, secondaryLeft) == 40);
static_assert(GoldLimitsSize == 24);
static_assert(offsetof(GoldLimits, structSize) == 0);
static_assert(offsetof(GoldLimits, flags) == 4);
static_assert(offsetof(GoldLimits, carried) == 8);
static_assert(offsetof(GoldLimits, personalStash) == 12);
static_assert(offsetof(GoldLimits, sharedStashTab) == 16);
static_assert(offsetof(GoldLimits, reserved) == 20);
static_assert(AdvancedStashEntrySize == 24);
static_assert(offsetof(AdvancedStashEntry, structSize) == 0);
static_assert(offsetof(AdvancedStashEntry, flags) == 4);
static_assert(offsetof(AdvancedStashEntry, classId) == 8);
static_assert(offsetof(AdvancedStashEntry, count) == 12);
static_assert(offsetof(AdvancedStashEntry, capacity) == 16);
static_assert(offsetof(AdvancedStashEntry, reserved) == 20);

/// Receives one Advanced Stash entry whose count is above zero.
/// @param context The plugin context from the call.
/// @param entry The entry snapshot. The pointer is valid only during this callback.
/// @param userData The pointer from the call, which can be null.
/// @retval Continue Visit the next entry if there is one.
/// @retval Stop End the enumeration and return Success.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.6.0
using AdvancedStashCallback = IterationAction(__cdecl*)(const PluginContext* context, const AdvancedStashEntry* entry, void* userData) noexcept;

/// Describes the state of a page registration, separate from whether its grid is configured.
/// @origin d2rloader
/// @since 0.2.0
enum class PageRegistrationState : uint32_t {
	/// No registration state is specified.
	Unknown = 0,
	/// The plugin registered the page during load. The registration waits for that load to commit.
	Staged  = 1,
	/// D2RLoader has activated the registration. The grid can still require configuration.
	Active  = 2,
	/// D2RLoader has begun to close the registration during plugin cleanup.
	Closing = 3,
};

/// Describes the state of the grid for a registered custom player page.
/// @origin d2rloader
/// @since 0.2.0
enum class PageConfigurationState : uint32_t {
	/// No grid state is specified.
	Unknown    = 0,
	/// D2RLoader reserved a slot, but the plugin has not set the grid dimensions.
	Reserved   = 1,
	/// D2RLoader accepted the grid dimensions.
	Configured = 2,
	/// D2RLoader has begun to close the page and no longer accepts changes to its dimensions.
	Closing    = 3,
	/// A move error made the grid unusable. D2RLoader no longer accepts moves or changes to its dimensions.
	Faulted    = 4,
};

/// Selects the direction of an item move between the cursor and a custom player page.
/// @origin d2rloader
/// @since 0.2.0
enum class LocalPlayerPageMoveKind : uint32_t {
	/// No direction is selected. executeLocalPlayerMove rejects this value.
	Unknown      = 0,
	/// Place the cursor item with its top-left corner at the requested cell.
	CursorToPage = 1,
	/// Pick up the item that occupies the requested cell. The cell need not be its top-left cell.
	PageToCursor = 2,
};

/// Identifies why D2RLoader checks the item policy for a custom player page.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemPlacementReason : uint32_t {
	/// No placement reason is specified. D2RLoader does not pass this value to the callback.
	Unknown          = 0,
	/// A new placement, including a client preview, a move into the page, or creation of an item in the page.
	LocalMove        = 1,
	/// Reserved for a check during saved item recovery. The current restore path does not call the policy.
	SavedItemRestore = 2,
};

/// Tells D2RLoader whether an item can enter a custom player page. The plugin returns this value.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemPolicyDecision : uint32_t {
	/// No decision. D2RLoader treats this return value as a callback fault.
	Unknown    = 0,
	/// Permit the placement to continue to the other checks.
	Allow      = 1,
	/// Deny the placement.
	Reject     = 2,
	/// Deny new placement. For saved item recovery, this value denotes keeping the item and permitting only removal.
	RemoveOnly = 3,
};

/// Selects which carried pages can activate charm bonuses. The plugin sets this value in the charm policy.
/// @origin d2rloader
/// @since 0.2.0
enum class PlayerPageCharmPolicy : uint32_t {
	/// No policy is selected. configurePlayerPageCharmPolicy rejects this value.
	Unknown                     = 0,
	/// Only the main inventory can activate charm bonuses. This is the default policy.
	StockInventoryOnly          = 1,
	/// Only the registered custom page can activate charm bonuses.
	PlayerPageOnly              = 2,
	/// Both the main inventory and the registered custom page can activate charm bonuses.
	StockInventoryAndPlayerPage = 3,
};

/// Selects one of D2R's native stored item tint colors for charms with inactive bonuses.
/// @origin d2rloader
/// @since 0.2.0
enum class PlayerPageInactiveCharmTint : uint32_t {
	/// Use D2RLoader's default tint, which is Yellow.
	Default = 0,
	/// Tint inactive charms red.
	Red     = 1,
	/// Apply the green stored item tint.
	Green   = 2,
	/// Show inactive charms with a blue tint.
	Blue    = 3,
	/// Use the yellow tint explicitly.
	Yellow  = 4,
	/// Apply the pale red tint instead of the red tint.
	PaleRed = 5,
};

inline constexpr uint32_t PlayerPageInactiveCharmTintMask = 0x00000007;

/// Holds a D2 item type code as four bytes. D2RLoader copies the code from ItemTypes for item policy callbacks.
///
/// Use MakeItemTypeFourCC to build a code to compare with a callback value.
/// @origin d2rloader
/// @since 0.2.0
struct ItemTypeFourCC {
	/// One to four ASCII characters from the ItemTypes code column. Short TXT codes have trailing zero bytes.
	char value[4];
};

constexpr auto MakeItemTypeFourCC(char first, char second = 0, char third = 0, char fourth = 0) noexcept -> ItemTypeFourCC {
	return {
		{ first, second, third, fourth }
	};
}

template <size_t Size>
constexpr auto MakeItemTypeFourCC(const char (&value)[Size]) noexcept -> ItemTypeFourCC {
	static_assert(Size >= 2 && Size <= 5, "Item type text must contain one through four characters.");
	ItemTypeFourCC itemType {};
	for (size_t index = 0; index + 1 < Size; ++index) {
		itemType.value[index] = value[index];
	}
	return itemType;
}

constexpr auto ItemTypeFourCCEquals(ItemTypeFourCC lhs, ItemTypeFourCC rhs) noexcept -> bool {
	return lhs.value[0] == rhs.value[0] && lhs.value[1] == rhs.value[1] && lhs.value[2] == rhs.value[2] && lhs.value[3] == rhs.value[3];
}

// D2RLoader restores supported saved items. For a missing page plugin, it copies
// the original offline save before it removes those items. Other restore errors
// stop the character load.
inline constexpr uint32_t PlayerPageConfigurationInfoFlagSaveLoadProtected = 1U << 0U;

/// Describes the custom player page to register. The plugin fills this structure before calling registerPlayerPage.
/// @origin d2rloader
/// @since 0.2.0
struct PlayerPageRegistration {
	/// The size of the registration description in bytes. Set it to PlayerPageRegistrationSize.
	uint32_t    structSize;
	/// Registration flags. Set this field to zero.
	uint32_t    flags;
	/// A null-terminated page ID of 1 to 63 ASCII characters. The first character must be a lowercase letter or digit.
	/// The remaining characters can also be hyphens, underscores, or periods. D2RLoader copies the ID before returning.
	const char* logicalId;
};

/// Holds the details that D2RLoader returns from getRegistrationInfo. The plugin supplies the output buffer.
/// @origin d2rloader
/// @since 0.2.0
struct PageRegistrationInfo {
	/// Set this field to the buffer size in bytes, at least PageRegistrationInfoRequiredSize.
	/// On success, D2RLoader replaces it with the number of bytes written.
	uint32_t               structSize;
	/// The flags from the page registration. D2RLoader currently accepts only zero.
	uint32_t               flags;
	/// The handle returned when the plugin registered this page.
	PageRegistrationHandle handle;
	/// The load generation of the plugin that owns the page.
	uint64_t               ownerGeneration;
	/// The state of the page registration, independent of the grid configuration.
	PageRegistrationState  state;
	/// Reserved for future use. D2RLoader writes zero if the buffer includes this field.
	uint32_t               reserved;
};

/// Sets the dimensions of a custom player page. The plugin fills this structure before calling configurePlayerPage.
///
/// D2S stores each item coordinate in four bits, so each dimension accepts 1 to 16 cells.
/// After the native grid has been used, a different size returns Busy. Restart the game before changing it.
/// @origin d2rloader
/// @since 0.2.0
struct PlayerPageConfiguration {
	/// The size of the grid configuration in bytes. Set it to PlayerPageConfigurationSize.
	uint32_t structSize;
	/// Grid configuration flags. Set this field to zero.
	uint32_t flags;
	/// The number of columns in the grid. Set it to 1 through 16 cells.
	uint32_t width;
	/// The number of rows in the grid. Set it to 1 through 16 cells.
	uint32_t height;
};

/// Holds the grid details that D2RLoader returns from getPlayerPageConfigurationInfo. The plugin supplies the buffer.
/// @origin d2rloader
/// @since 0.2.0
struct PlayerPageConfigurationInfo {
	/// Set this field to the buffer size in bytes, at least PlayerPageConfigurationInfoRequiredSize.
	/// D2RLoader writes the number of bytes it returned.
	uint32_t               structSize;
	/// PlayerPageConfigurationInfoFlagSaveLoadProtected when the state is Configured, or zero otherwise.
	uint32_t               flags;
	/// The handle of the page whose grid this structure describes.
	PageRegistrationHandle handle;
	/// Zero before the first configuration. D2RLoader sets it to one on the first configuration
	/// and increases it by one for each accepted size change.
	uint64_t               configurationRevision;
	/// The last configured number of columns, or zero if the plugin has not set the dimensions.
	uint32_t               width;
	/// The last configured number of rows, or zero before the first configuration.
	uint32_t               height;
	/// The current state of the grid, which can change without a change in dimensions.
	PageConfigurationState state;
	/// Reserved for future use. D2RLoader writes zero if the buffer includes this field.
	uint32_t               reserved;
};

/// Describes one move between the cursor and a custom player page. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.2.0
struct LocalPlayerPageMoveRequest {
	/// The size of the move request in bytes. Set it to LocalPlayerPageMoveRequestSize.
	uint32_t                structSize;
	/// Move flags. Set this field to zero.
	uint32_t                flags;
	/// The direction of the transfer. Set this field to CursorToPage or PageToCursor.
	LocalPlayerPageMoveKind kind;
	/// The zero-based column of the cell in the custom page grid. It must be less than the grid width.
	uint32_t                x;
	/// The zero-based row of the cell in the custom page grid. It must be less than the grid height.
	uint32_t                y;
};

/// Describes a placement to ItemPolicyCallback. D2RLoader supplies the request and its array as copied data.
///
/// Both are valid only until the synchronous callback returns.
/// @origin d2rloader
/// @since 0.2.0
struct ItemPolicyRequest {
	/// The request size in bytes. D2RLoader sets it to ItemPolicyRequestSize.
	uint32_t               structSize;
	/// Placement request flags. D2RLoader sets this field to zero.
	uint32_t               flags;
	/// The registration handle of the page that would receive the item.
	PageRegistrationHandle page;
	/// The reason D2RLoader is checking placement. The current callers use LocalMove.
	ItemPlacementReason    reason;
	/// The number of codes in matchingItemTypes. This count can be zero.
	uint32_t               matchingItemTypeCount;
	/// The item's exact type and the parent types that D2 considers it to match, in no guaranteed order.
	/// This pointer is null when matchingItemTypeCount is zero.
	const ItemTypeFourCC*  matchingItemTypes;
};

/// Decides whether a custom player page accepts an item.
///
/// D2RLoader calls this function synchronously during host placement or client preview.
/// An Unknown decision or any unrecognized value blocks placement as a callback fault.
/// @param context The context of the plugin that registered the page.
/// @param request The proposed placement and the item's matching type codes. This pointer cannot be null.
/// @param userData The pointer the plugin supplied in PlayerPageItemPolicy. It may be null.
/// @retval Allow Continue with the other placement checks.
/// @retval Reject Block the new placement.
/// @retval RemoveOnly Block the new placement, as for Reject. The current save restore path does not call this function.
/// @side shared
/// @thread ui-or-game
/// @origin d2rloader
/// @since 0.2.0
using ItemPolicyCallback = ItemPolicyDecision(__cdecl*)(const PluginContext* context, const ItemPolicyRequest* request, void* userData) noexcept;

/// Sets or clears the item admission policy for one registered page. The plugin fills this structure.
///
/// D2RLoader copies the callback and userData pointers before configurePlayerPageItemPolicy returns.
/// @origin d2rloader
/// @since 0.2.0
struct PlayerPageItemPolicy {
	/// The size of the policy description in bytes. Set it to PlayerPageItemPolicySize.
	uint32_t               structSize;
	/// Item policy flags. Set this field to zero.
	uint32_t               flags;
	/// The registration handle of the page whose policy to change. The page must belong to the calling plugin.
	PageRegistrationHandle page;
	/// Decides whether an item can enter. Set this pointer to null to restore the default policy, which allows all items.
	ItemPolicyCallback     callback;
	/// The pointer D2RLoader passes to callback. It may be null. D2RLoader ignores it if callback is null.
	void*                  userData;
};

/// Chooses which carried pages activate charm bonuses. The plugin fills this structure while the page is staged during load.
///
/// This policy is separate from item admission. A required item does not change the policy for stock charms,
/// access to the page, or which items it stores.
/// @origin d2rloader
/// @since 0.2.0
struct PlayerPageCharmPolicyConfiguration {
	/// The size of this structure in bytes. Set it to PlayerPageCharmPolicyConfigurationSize.
	uint32_t               structSize;
	/// The low three bits select a PlayerPageInactiveCharmTint. Zero selects Default. Leave every other bit zero.
	uint32_t               flags;
	/// The handle of the calling plugin's staged page.
	PageRegistrationHandle page;
	/// The pages that can activate charm bonuses. Unknown is invalid.
	/// Without configuration, only the main inventory can activate the bonuses.
	PlayerPageCharmPolicy  policy;
	/// Reserved for future use. Set this field to zero.
	/// @since 0.5.0
	uint32_t               reserved;
	/// An optional base item code from Items::MakeItemCode. Zero or an omitted field means no item is required.
	/// A nonzero code requires a policy that enables charms on the page.
	/// The player must have a matching item in the main inventory grid. If activation would cause a carry-one conflict,
	/// the custom page's charms stay inactive until the conflict clears.
	/// @since 0.5.0
	uint32_t               requiredInventoryItemCode;
};

/// Selects item containers to search. The plugin can supply this filter to forEachInventoryItem or forEachGroundItem.
///
/// A null filter includes all containers that the call searches.
/// @origin d2rloader
/// @since 0.2.0
struct ItemFilter {
	/// The size of the filter in bytes. Set it to ItemFilterSize.
	uint32_t structSize;
	/// Filter flags. Set this field to zero.
	uint32_t flags;
	/// The bit mask of containers to include. Use Items::ContainerBit for each selected container.
	/// A zero mask matches no containers. Ground items require the Ground bit.
	uint32_t containerMask;
	/// Reserved for future use. Set this field to zero.
	uint32_t reserved;
};

/// Receives one matching item during forEachInventoryItem or forEachGroundItem.
///
/// D2RLoader calls this function before the enumeration call returns. On the game thread it visits server items.
/// On the UI thread outside a game callback it visits client items.
/// Returning an invalid value ends the enumeration with CallbackFault.
/// @param context The context of the plugin that started the enumeration.
/// @param item A non-null pointer to a copy of the item information. The copy is valid only during this callback.
/// @param userData The pointer supplied to the enumeration call. It may be null.
/// @retval Continue Visit the next matching item, if any.
/// @retval Stop End the enumeration successfully.
/// @side shared
/// @thread caller
/// @origin d2rloader
/// @since 0.2.0
using ItemCallback = IterationAction(__cdecl*)(const PluginContext* context, const Items::ItemInfo* item, void* userData) noexcept;

inline constexpr uint32_t PlayerPageRegistrationSize                     = static_cast<uint32_t>(sizeof(PlayerPageRegistration));
inline constexpr uint32_t PlayerPageRegistrationRequiredSize             = static_cast<uint32_t>(offsetof(PlayerPageRegistration, logicalId) + sizeof(const char*));
inline constexpr uint32_t PageRegistrationInfoSize                       = static_cast<uint32_t>(sizeof(PageRegistrationInfo));
inline constexpr uint32_t PageRegistrationInfoRequiredSize               = static_cast<uint32_t>(offsetof(PageRegistrationInfo, reserved));
inline constexpr uint32_t PlayerPageConfigurationSize                    = static_cast<uint32_t>(sizeof(PlayerPageConfiguration));
inline constexpr uint32_t PlayerPageConfigurationRequiredSize            = static_cast<uint32_t>(offsetof(PlayerPageConfiguration, height) + sizeof(uint32_t));
inline constexpr uint32_t PlayerPageConfigurationInfoSize                = static_cast<uint32_t>(sizeof(PlayerPageConfigurationInfo));
inline constexpr uint32_t PlayerPageConfigurationInfoRequiredSize        = static_cast<uint32_t>(offsetof(PlayerPageConfigurationInfo, reserved));
inline constexpr uint32_t LocalPlayerPageMoveRequestSize                 = static_cast<uint32_t>(sizeof(LocalPlayerPageMoveRequest));
inline constexpr uint32_t LocalPlayerPageMoveRequestRequiredSize         = static_cast<uint32_t>(offsetof(LocalPlayerPageMoveRequest, y) + sizeof(uint32_t));
inline constexpr uint32_t ItemPolicyRequestSize                          = static_cast<uint32_t>(sizeof(ItemPolicyRequest));
inline constexpr uint32_t ItemPolicyRequestRequiredSize                  = static_cast<uint32_t>(offsetof(ItemPolicyRequest, matchingItemTypes) + sizeof(const ItemTypeFourCC*));
inline constexpr uint32_t PlayerPageItemPolicySize                       = static_cast<uint32_t>(sizeof(PlayerPageItemPolicy));
inline constexpr uint32_t PlayerPageItemPolicyRequiredSize               = static_cast<uint32_t>(offsetof(PlayerPageItemPolicy, userData) + sizeof(void*));
inline constexpr uint32_t PlayerPageCharmPolicyConfigurationSize         = static_cast<uint32_t>(sizeof(PlayerPageCharmPolicyConfiguration));
inline constexpr uint32_t PlayerPageCharmPolicyConfigurationRequiredSize = static_cast<uint32_t>(offsetof(PlayerPageCharmPolicyConfiguration, policy) + sizeof(PlayerPageCharmPolicy));
inline constexpr uint32_t PlayerPageCharmPolicyConfigurationItemCodeSize = static_cast<uint32_t>(offsetof(PlayerPageCharmPolicyConfiguration, requiredInventoryItemCode) + sizeof(uint32_t));
inline constexpr uint32_t ItemFilterSize                                 = static_cast<uint32_t>(sizeof(ItemFilter));
inline constexpr uint32_t ItemFilterRequiredSize                         = ItemFilterSize;

inline auto HasPlayerPageRegistrationField(const PlayerPageRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

inline auto HasPageRegistrationInfoField(const PageRegistrationInfo* info, uint32_t fieldEndOffset) noexcept -> bool {
	return info != nullptr && info->structSize >= fieldEndOffset;
}

inline auto HasPlayerPageConfigurationField(const PlayerPageConfiguration* configuration, uint32_t fieldEndOffset) noexcept -> bool {
	return configuration != nullptr && configuration->structSize >= fieldEndOffset;
}

inline auto HasPlayerPageConfigurationInfoField(const PlayerPageConfigurationInfo* info, uint32_t fieldEndOffset) noexcept -> bool {
	return info != nullptr && info->structSize >= fieldEndOffset;
}

inline auto HasLocalPlayerPageMoveRequestField(const LocalPlayerPageMoveRequest* request, uint32_t fieldEndOffset) noexcept -> bool {
	return request != nullptr && request->structSize >= fieldEndOffset;
}

inline auto HasItemPolicyRequestField(const ItemPolicyRequest* request, uint32_t fieldEndOffset) noexcept -> bool {
	return request != nullptr && request->structSize >= fieldEndOffset;
}

inline auto HasPlayerPageItemPolicyField(const PlayerPageItemPolicy* policy, uint32_t fieldEndOffset) noexcept -> bool {
	return policy != nullptr && policy->structSize >= fieldEndOffset;
}

inline auto HasPlayerPageCharmPolicyConfigurationField(const PlayerPageCharmPolicyConfiguration* configuration, uint32_t fieldEndOffset) noexcept -> bool {
	return configuration != nullptr && configuration->structSize >= fieldEndOffset;
}

inline auto HasItemFilterField(const ItemFilter* filter, uint32_t fieldEndOffset) noexcept -> bool {
	return filter != nullptr && filter->structSize >= fieldEndOffset;
}

inline auto ItemPolicyRequestMatchesType(const ItemPolicyRequest* request, ItemTypeFourCC itemType) noexcept -> bool {
	if (!HasItemPolicyRequestField(request, ItemPolicyRequestRequiredSize) || request->matchingItemTypes == nullptr) {
		return false;
	}

	for (uint32_t index = 0; index < request->matchingItemTypeCount; ++index) {
		if (ItemTypeFourCCEquals(request->matchingItemTypes[index], itemType)) {
			return true;
		}
	}

	return false;
}

using RegisterPlayerPageFn             = Result(__cdecl*)(const PluginContext* context, const PlayerPageRegistration* registration, PageRegistrationHandle* handle) noexcept;
using UnregisterPlayerPageFn           = Result(__cdecl*)(const PluginContext* context, PageRegistrationHandle handle) noexcept;
using GetPageRegistrationInfoFn        = Result(__cdecl*)(const PluginContext* context, PageRegistrationHandle handle, PageRegistrationInfo* info) noexcept;
using ConfigurePlayerPageFn            = Result(__cdecl*)(const PluginContext* context, PageRegistrationHandle handle, const PlayerPageConfiguration* configuration) noexcept;
using GetPlayerPageConfigurationInfoFn = Result(__cdecl*)(const PluginContext* context, PageRegistrationHandle handle, PlayerPageConfigurationInfo* info) noexcept;
// Moves one item between the cursor and the authoritative local player's page.
// It resolves that player on every call and never exposes native player, item,
// page, or grid pointers. Native item dimensions and several top-level items are
// supported.
// CursorToPage treats x/y as the new item's top-left cell. PageToCursor accepts
// any occupied cell and resolves the item's stored top-left cell internally.
// Call it synchronously from a D2RLoader game-thread callback. V1 does not
// support inventory mutation from a worker thread.
using ExecuteLocalPlayerMoveFn         = Result(__cdecl*)(const PluginContext* context, PageRegistrationHandle handle, const LocalPlayerPageMoveRequest* request) noexcept;
// Looks up a zero-padded code in the active RotW ItemTypes bank. Success writes
// true or false to known without exposing a row number or native table pointer.
using IsItemTypeCodeKnownFn            = Result(__cdecl*)(const PluginContext* context, ItemTypeFourCC itemType, bool* known) noexcept;
using ForEachItemOfUnitFn              = Result(__cdecl*)(const PluginContext* context, UnitHandle owner, uint32_t containerMask, ItemCallback callback, void* userData, uint32_t* count) noexcept;
using GetItemAtPlaceFn                 = Result(__cdecl*)(const PluginContext* context, const Items::ItemPlace* place, UnitHandle* item) noexcept;
using GetContainerInfoFn               = Result(__cdecl*)(const PluginContext* context, const Items::ItemPlace* place, ContainerInfo* info) noexcept;
using FindPlacementFn                  = Result(__cdecl*)(const PluginContext* context, UnitHandle item, const Items::ItemPlace* place, Items::ItemPlace* result) noexcept;
using GetWeaponStateFn                 = Result(__cdecl*)(const PluginContext* context, UnitHandle owner, WeaponState* state) noexcept;
using GetGoldLimitsFn                  = Result(__cdecl*)(const PluginContext* context, UnitHandle player, GoldLimits* limits) noexcept;
using GetAdvancedStashEntryFn          = Result(__cdecl*)(const PluginContext* context, UnitHandle player, uint32_t classId, AdvancedStashEntry* entry) noexcept;
using ForEachAdvancedStashEntryFn      = Result(__cdecl*)(const PluginContext* context, UnitHandle player, AdvancedStashCallback callback, void* userData, uint32_t* count) noexcept;
using GetAdvancedStashClassFn          = Result(__cdecl*)(const PluginContext* context, UnitHandle item, uint32_t* classId) noexcept;
using ConfigurePlayerPageItemPolicyFn  = Result(__cdecl*)(const PluginContext* context, const PlayerPageItemPolicy* policy) noexcept;
using ConfigurePlayerPageCharmPolicyFn = Result(__cdecl*)(const PluginContext* context, const PlayerPageCharmPolicyConfiguration* configuration) noexcept;
using GetLocalPlayerFn                 = Result(__cdecl*)(const PluginContext* context, PlayerHandle* player) noexcept;
using GetCursorItemFn                  = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, ItemHandle* item) noexcept;
using GetEquippedItemFn                = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, int32_t bodyLocation, ItemHandle* item) noexcept;
using ForEachInventoryItemFn           = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, const ItemFilter* filter, ItemCallback callback, void* userData) noexcept;
// Lists the items that lie on the ground in the rooms near player: the rooms
// that a stock pickup click searches. Each ItemInfo has the container Ground
// and its x and y are the ground position. A filter works as for
// forEachInventoryItem; a containerMask without Ground lists nothing. Use the
// game thread for server items or the UI thread for the items that the
// client sees. A listed item can be too far for pickUpGroundItem.
using ForEachGroundItemFn              = Result(__cdecl*)(const PluginContext* context, PlayerHandle player, const ItemFilter* filter, ItemCallback callback, void* userData) noexcept;
using ResendInventoryFn                = Result(__cdecl*)(const PluginContext* context, PlayerHandle player) noexcept;

// Capture the local player on the UI thread. Use its handle for reads on that
// thread or in a scheduled game-thread callback. Enumeration is synchronous;
// every ItemInfo passed to the callback is a copy.
//
static_assert(sizeof(PageRegistrationHandle) == sizeof(uint64_t));
static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(PageRegistrationState) == sizeof(uint32_t));
static_assert(sizeof(PageConfigurationState) == sizeof(uint32_t));
static_assert(sizeof(LocalPlayerPageMoveKind) == sizeof(uint32_t));
static_assert(sizeof(ItemPlacementReason) == sizeof(uint32_t));
static_assert(sizeof(ItemPolicyDecision) == sizeof(uint32_t));
static_assert(sizeof(IterationAction) == sizeof(uint32_t));
static_assert(sizeof(PlayerPageCharmPolicy) == sizeof(uint32_t));
static_assert(sizeof(PlayerPageInactiveCharmTint) == sizeof(uint32_t));
static_assert(sizeof(ItemTypeFourCC) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ItemTypeFourCC>);
static_assert(std::is_trivially_copyable_v<ItemTypeFourCC>);
static_assert(ItemTypeFourCCEquals(MakeItemTypeFourCC("char"), MakeItemTypeFourCC('c', 'h', 'a', 'r')));
static_assert(ItemTypeFourCCEquals(MakeItemTypeFourCC("gem"), MakeItemTypeFourCC('g', 'e', 'm')));
static_assert(std::is_standard_layout_v<PlayerPageRegistration>);
static_assert(std::is_trivially_copyable_v<PlayerPageRegistration>);
static_assert(std::is_standard_layout_v<PageRegistrationInfo>);
static_assert(std::is_trivially_copyable_v<PageRegistrationInfo>);
static_assert(std::is_standard_layout_v<PlayerPageConfiguration>);
static_assert(std::is_trivially_copyable_v<PlayerPageConfiguration>);
static_assert(std::is_standard_layout_v<PlayerPageConfigurationInfo>);
static_assert(std::is_trivially_copyable_v<PlayerPageConfigurationInfo>);
static_assert(std::is_standard_layout_v<LocalPlayerPageMoveRequest>);
static_assert(std::is_trivially_copyable_v<LocalPlayerPageMoveRequest>);
static_assert(std::is_standard_layout_v<ItemPolicyRequest>);
static_assert(std::is_trivially_copyable_v<ItemPolicyRequest>);
static_assert(std::is_standard_layout_v<PlayerPageItemPolicy>);
static_assert(std::is_trivially_copyable_v<PlayerPageItemPolicy>);
static_assert(std::is_standard_layout_v<PlayerPageCharmPolicyConfiguration>);
static_assert(std::is_trivially_copyable_v<PlayerPageCharmPolicyConfiguration>);
static_assert(std::is_standard_layout_v<ItemFilter> && std::is_trivially_copyable_v<ItemFilter>);
static_assert(offsetof(PlayerPageRegistration, logicalId) == 8);
static_assert(sizeof(PlayerPageRegistration) == 16);
static_assert(offsetof(PageRegistrationInfo, handle) == 8);
static_assert(offsetof(PageRegistrationInfo, ownerGeneration) == 16);
static_assert(offsetof(PageRegistrationInfo, state) == 24);
static_assert(offsetof(PageRegistrationInfo, reserved) == 28);
static_assert(PageRegistrationInfoRequiredSize == 28);
static_assert(sizeof(PageRegistrationInfo) == 32);
static_assert(offsetof(PlayerPageConfiguration, width) == 8);
static_assert(offsetof(PlayerPageConfiguration, height) == 12);
static_assert(sizeof(PlayerPageConfiguration) == 16);
static_assert(offsetof(PlayerPageConfigurationInfo, handle) == 8);
static_assert(offsetof(PlayerPageConfigurationInfo, configurationRevision) == 16);
static_assert(offsetof(PlayerPageConfigurationInfo, width) == 24);
static_assert(offsetof(PlayerPageConfigurationInfo, height) == 28);
static_assert(offsetof(PlayerPageConfigurationInfo, state) == 32);
static_assert(offsetof(PlayerPageConfigurationInfo, reserved) == 36);
static_assert(PlayerPageConfigurationInfoRequiredSize == 36);
static_assert(sizeof(PlayerPageConfigurationInfo) == 40);
static_assert(offsetof(LocalPlayerPageMoveRequest, structSize) == 0);
static_assert(offsetof(LocalPlayerPageMoveRequest, flags) == 4);
static_assert(offsetof(LocalPlayerPageMoveRequest, kind) == 8);
static_assert(offsetof(LocalPlayerPageMoveRequest, x) == 12);
static_assert(offsetof(LocalPlayerPageMoveRequest, y) == 16);
static_assert(LocalPlayerPageMoveRequestRequiredSize == 20);
static_assert(sizeof(LocalPlayerPageMoveRequest) == 20);
static_assert(offsetof(ItemPolicyRequest, structSize) == 0);
static_assert(offsetof(ItemPolicyRequest, flags) == 4);
static_assert(offsetof(ItemPolicyRequest, page) == 8);
static_assert(offsetof(ItemPolicyRequest, reason) == 16);
static_assert(offsetof(ItemPolicyRequest, matchingItemTypeCount) == 20);
static_assert(offsetof(ItemPolicyRequest, matchingItemTypes) == 24);
static_assert(ItemPolicyRequestRequiredSize == 32);
static_assert(sizeof(ItemPolicyRequest) == 32);
static_assert(offsetof(PlayerPageItemPolicy, structSize) == 0);
static_assert(offsetof(PlayerPageItemPolicy, flags) == 4);
static_assert(offsetof(PlayerPageItemPolicy, page) == 8);
static_assert(offsetof(PlayerPageItemPolicy, callback) == 16);
static_assert(offsetof(PlayerPageItemPolicy, userData) == 24);
static_assert(PlayerPageItemPolicyRequiredSize == 32);
static_assert(sizeof(PlayerPageItemPolicy) == 32);
static_assert(offsetof(PlayerPageCharmPolicyConfiguration, structSize) == 0);
static_assert(offsetof(PlayerPageCharmPolicyConfiguration, flags) == 4);
static_assert(offsetof(PlayerPageCharmPolicyConfiguration, page) == 8);
static_assert(offsetof(PlayerPageCharmPolicyConfiguration, policy) == 16);
static_assert(PlayerPageCharmPolicyConfigurationRequiredSize == 20);
static_assert(offsetof(PlayerPageCharmPolicyConfiguration, requiredInventoryItemCode) == 24);
static_assert(PlayerPageCharmPolicyConfigurationItemCodeSize == 28);
static_assert(sizeof(PlayerPageCharmPolicyConfiguration) == 32);
static_assert(sizeof(ItemFilter) == 16);

/// The maximum number of open move requests per plugin, including requests that wait for a walk or a retry.
/// @since 0.6.0
inline constexpr uint32_t MaxPendingItemMovesPerPlugin = 64;
/// The initial time limit in milliseconds, measured from the start of dispatch, not from acceptance.
/// @since 0.6.0
inline constexpr uint32_t ItemMoveTimeoutMilliseconds  = 5'000;

/// The outcome that D2RLoader reports for an accepted move. See requestItemMove for the checks for each route.
/// @origin d2rloader
/// @since 0.6.0
enum class ItemMoveOutcome : uint32_t {
	/// D2RLoader confirmed the move from the host's reply and the matching item or count on the client.
	/// A Materials withdrawal can move less than the requested quantity.
	Applied   = 0,
	/// A check failed before sending, a command was not sent, or the host confirmed refusal of this request.
	/// For moves without receipts, the client can also fail to confirm the move after a reply.
	/// An earlier command of a two-command move may already have changed the item.
	Refused   = 1,
	/// The deadline passed before the required reply or before the client could confirm a positive receipt.
	/// The host may already have applied the move or may apply it later.
	TimedOut  = 2,
	/// D2RLoader detected a game change before it delivered the result, or lost access to the plugin during dispatch.
	Cancelled = 3,
};

/// The result that D2RLoader gives to an ItemMoveCallback.
/// @origin d2rloader
/// @since 0.6.0
struct ItemMoveResult {
	/// The size of this structure in bytes. D2RLoader sets it to ItemMoveResultSize.
	uint32_t        structSize;
	/// Result flags. D2RLoader sets this field to zero.
	uint32_t        flags;
	/// The request ID that requestItemMove returned.
	uint64_t        requestId;
	/// The final result of the request.
	ItemMoveOutcome outcome;
	/// Reserved. D2RLoader sets this field to zero.
	uint32_t        reserved;
	/// For an Applied purchase, the handle of the delivered item, which can be a copy of the stock item.
	/// For other results, the original handle if it still resolves. Cancelled, a missing or replaced item, or a
	/// failed handle lookup or creation gives InvalidItemHandle. This does not change the outcome.
	ItemHandle      item;
};

/// Receives one result for each accepted move while the same plugin stays active.
///
/// D2RLoader delivers results during UI updates. It does not call an unloaded plugin or pass its results to a new
/// load of the plugin. If the callback raises a fault, D2RLoader logs it and continues the game without a retry.
/// @param context The context of the plugin that made the request.
/// @param result The result. The pointer is valid only during this callback.
/// @param userData The pointer from the request. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using ItemMoveCallback = void(__cdecl*)(const PluginContext* context, const ItemMoveResult* result, void* userData) noexcept;

/// Describes one item move for requestItemMove. The plugin fills this structure.
/// @origin d2rloader
/// @since 0.6.0
struct ItemMoveRequest {
	/// The size of this structure in bytes. Set it to ItemMoveRequestSize.
	uint32_t         structSize;
	/// Request flags. Set this field to zero.
	uint32_t         flags;
	/// The item to move. For a purchase, use UnitService::toItemHandle on the item in the open vendor's stock.
	ItemHandle       item;
	/// The destination. Set structSize to Items::ItemPlaceSize. For a sale, set owner to the open vendor's unit
	/// handle. For a socket, use the parent item's unit handle. For the ground, use zero.
	Items::ItemPlace target;
	/// Zero or the full count requests the whole stack. Only a Materials withdrawal accepts a smaller count.
	/// The game can withdraw less than requested. ItemMoveResult does not include the amount withdrawn.
	uint32_t         quantity;
	/// Reserved. Set this field to zero.
	uint32_t         reserved;
	/// Receives the final result. It cannot be null.
	ItemMoveCallback callback;
	/// D2RLoader passes this pointer to callback. It can be null. Keep its data valid until the callback returns
	/// or the plugin unloads.
	void*            userData;
};

inline constexpr uint32_t ItemMoveRequestSize = static_cast<uint32_t>(sizeof(ItemMoveRequest));
inline constexpr uint32_t ItemMoveResultSize  = static_cast<uint32_t>(sizeof(ItemMoveResult));

using RequestItemMoveFn = Result(__cdecl*)(const PluginContext* context, const ItemMoveRequest* request, uint64_t* requestId) noexcept;

static_assert(sizeof(ItemMoveOutcome) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<ItemMoveRequest> && std::is_trivially_copyable_v<ItemMoveRequest>);
static_assert(std::is_standard_layout_v<ItemMoveResult> && std::is_trivially_copyable_v<ItemMoveResult>);
static_assert(offsetof(ItemMoveRequest, structSize) == 0);
static_assert(offsetof(ItemMoveRequest, flags) == 4);
static_assert(offsetof(ItemMoveRequest, item) == 8);
static_assert(offsetof(ItemMoveRequest, target) == 16);
static_assert(offsetof(ItemMoveRequest, quantity) == 64);
static_assert(offsetof(ItemMoveRequest, reserved) == 68);
static_assert(offsetof(ItemMoveRequest, callback) == 72);
static_assert(offsetof(ItemMoveRequest, userData) == 80);
static_assert(ItemMoveRequestSize == 88);
static_assert(offsetof(ItemMoveResult, structSize) == 0);
static_assert(offsetof(ItemMoveResult, flags) == 4);
static_assert(offsetof(ItemMoveResult, requestId) == 8);
static_assert(offsetof(ItemMoveResult, outcome) == 16);
static_assert(offsetof(ItemMoveResult, reserved) == 20);
static_assert(offsetof(ItemMoveResult, item) == 24);
static_assert(ItemMoveResultSize == 32);

}

struct InventoryService {
	static constexpr ServiceId Id         = ServiceId::Inventory;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers a custom player page and reserves its slot. A page registered during plugin load becomes active on commit.
	///
	/// Retail saves allow one custom page and do not record its owner. Extended saves allow up to 247 custom pages and
	/// identify each page by plugin ID and logicalId. Keep both IDs stable between releases.
	/// @param context The plugin context.
	/// @param registration Non-null page description. Set structSize to PlayerPageRegistrationSize and flags to zero.
	/// logicalId is a null-terminated string of 1 to 63 ASCII bytes. Start with a lowercase letter or digit.
	/// After the first character, hyphens, underscores, and periods are also allowed.
	/// @param handle Non-null output for the page handle. The loader first writes InvalidHandle.
	/// @retval Success handle has the new page handle.
	/// @retval Conflict The page identity already exists, or the save format's page limit has been reached.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument registration or handle is null, structSize is too small, or logicalId is invalid.
	/// This also applies if the loader cannot copy the plugin ID or the load scope is not Mod or Global.
	/// @retval OwnerInactive The loader could not acquire access to the plugin in its current phase.
	/// @retval Unavailable The loader could not reserve, read, or activate the page, or an internal exception occurred.
	/// @retval CallbackFault The loader caught a fault, for example while reading registration or writing handle.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Inventory::RegisterPlayerPageFn registerPlayerPage;

	/// Removes a page registration and releases its slot. The plugin can call this during unload.
	/// @param context The plugin context.
	/// @param handle The page registration to remove.
	/// @retval Success The registration and its slot have been released.
	/// @retval Busy The page is still in use, for example by a save restore or item move.
	/// @retval NotFound The registration or its page slot no longer exists.
	/// @retval OwnerMismatch The registration belongs to a different plugin or load generation.
	/// @retval InvalidArgument handle is InvalidHandle.
	/// @retval OwnerInactive The loader could not acquire cleanup access to the plugin.
	/// @retval Unavailable An internal exception prevented the release.
	/// @retval CallbackFault The loader caught a structured exception during the call.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Inventory::UnregisterPlayerPageFn unregisterPlayerPage;

	/// Reads the state and owner generation of a page registration.
	/// @param context The plugin context.
	/// @param handle The page registration to read.
	/// @param info Non-null output. Set structSize to the buffer size in bytes, at least PageRegistrationInfoRequiredSize.
	/// @retval Success info has the registration data. Its structSize is the number of bytes written.
	/// @retval NotFound The registration does not exist.
	/// @retval OwnerMismatch The registration belongs to a different plugin or load generation.
	/// @retval InvalidArgument handle is InvalidHandle, info is null, or structSize is too small.
	/// @retval OwnerInactive The loader could not acquire cleanup access to the plugin.
	/// @retval Unavailable An internal exception prevented the read.
	/// @retval CallbackFault The loader caught a fault, for example while reading or writing info.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Inventory::GetPageRegistrationInfoFn getRegistrationInfo;

	/// Sets the dimensions of a custom player page. Each dimension is 1 to 16 cells.
	///
	/// After D2R uses the native grid, restart the game before you change the size.
	/// @param context The plugin context.
	/// @param handle The page registration to configure.
	/// @param configuration Non-null dimensions. Set structSize to PlayerPageConfigurationSize and flags to zero.
	/// @retval Success The page has the requested size. Repeating the same size does not change the revision.
	/// @retval Busy The page is closing or faulted, or it is in use or has a locked grid when its size would change.
	/// @retval Unsupported flags is not zero, or either dimension is outside 1 to 16 cells.
	/// @retval NotFound The registration or its page slot does not exist.
	/// @retval OwnerMismatch The registration belongs to a different plugin or load generation.
	/// @retval InvalidArgument handle is InvalidHandle, configuration is null, or structSize is too small.
	/// @retval OwnerInactive The loader could not acquire access to the plugin in its current phase.
	/// @retval Unavailable An internal exception prevented the configuration change.
	/// @retval CallbackFault The loader caught a fault, for example while reading configuration.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Inventory::ConfigurePlayerPageFn configurePlayerPage;

	/// Reads a custom page's dimensions, configuration revision, and state.
	///
	/// The loader sets PlayerPageConfigurationInfoFlagSaveLoadProtected when the configuration state is Configured.
	/// @param context The plugin context.
	/// @param handle The page registration to read.
	/// @param info Non-null output. Set structSize to the buffer size in bytes, at least
	/// PlayerPageConfigurationInfoRequiredSize. Width and height are in cells.
	/// @retval Success info has the configuration data. Its structSize is the number of bytes written.
	/// @retval NotFound The registration or its page slot does not exist.
	/// @retval OwnerMismatch The registration belongs to a different plugin or load generation.
	/// @retval InvalidArgument handle is InvalidHandle, info is null, or structSize is too small.
	/// @retval OwnerInactive The loader could not acquire cleanup access to the plugin.
	/// @retval Unavailable An internal exception prevented the read.
	/// @retval CallbackFault The loader caught a fault, for example while reading or writing info.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Inventory::GetPlayerPageConfigurationInfoFn getPlayerPageConfigurationInfo;

	/// Moves an item between the cursor and a custom page of the local player on the game host.
	///
	/// Call it synchronously from a game-thread callback in a local or hosted game. D2RLoader does not check the calling
	/// thread, and its lock does not protect the inventory from other game code. A TCP/IP client must use the panel
	/// binding to send the move to the host. The loader finds the player on each call and handles native item sizes
	/// without exposing pointers. CursorToPage can put one overlapping item on the cursor as part of the move.
	/// @param context The plugin context.
	/// @param handle The active, configured page registration.
	/// @param request Non-null move request. Set structSize to LocalPlayerPageMoveRequestSize and flags to zero.
	/// x and y are zero-based cell coordinates. For CursorToPage they give the item's new top-left cell.
	/// For PageToCursor they can name any occupied cell of the item.
	/// @retval Success The loader moved the item and updated the inventory.
	/// @retval PolicyRejected The page policy denied placement, or the item would violate a carry-one rule.
	/// @retval Conflict The cursor is occupied on a take, or the placement is blocked or cannot fit.
	/// A cursor state that does not permit placement can also cause this result.
	/// @retval NotFound The page registration or source item does not exist.
	/// @retval Busy The page is inactive or changed, another move holds the lock, or a pending operation needs
	/// the item, its place or the inventory storage that the move would change.
	/// @retval Unsupported The game is not local or hosted, flags is not zero, or the page, player, grid, or item state
	/// does not support this move.
	/// @retval InvalidArgument handle is InvalidHandle, request is null, structSize is too small, the move kind is invalid,
	/// the coordinates are outside the page, or the item used to evaluate the policy is invalid.
	/// @retval OwnerMismatch The registration belongs to a different plugin or load generation.
	/// @retval OwnerInactive The plugin is not active, or the loader could not acquire access for the call
	/// or its policy callback.
	/// @retval Unavailable The page configuration, player, inventory, item, or policy data is unavailable.
	/// A native operation, consistency check, or internal exception can also cause this result.
	/// @retval CallbackFault The loader caught a fault, or the page policy callback returned an invalid decision.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.2.0
	Inventory::ExecuteLocalPlayerMoveFn executeLocalPlayerMove;

	/// Tests whether the active RotW ItemTypes table contains an item type code.
	///
	/// D2RLoader does not check the calling thread. The call reads the table rows in place, and a table reload can free
	/// them while a different thread reads them.
	/// @param context The plugin context.
	/// @param itemType An item type code of 1 to 4 ASCII bytes, padded with zeros if shorter than 4 bytes.
	/// @param known Non-null output. The loader first writes false.
	/// @retval Success known is true for a matching row and false if there is no match.
	/// @retval Unavailable The table is missing or empty, or an internal exception prevented the lookup.
	/// @retval InvalidArgument context or known is null.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval CallbackFault The loader caught a fault, for example while writing known.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Inventory::IsItemTypeCodeKnownFn isItemTypeCodeKnown;

	/// Sets or clears the callback that decides which items can enter a custom page.
	///
	/// The callback can run for the client placement preview and for host placement. It receives a copy of the item's
	/// exact and matching parent type codes. Use ItemPolicyRequestMatchesType to check a code. The request and array are
	/// valid only during the callback, and the array has no fixed order. Only Allow permits a new placement. Reject,
	/// RemoveOnly, and an invalid decision block it.
	/// @param context The plugin context.
	/// @param policy Non-null policy. Set structSize to PlayerPageItemPolicySize and flags to zero. The loader copies
	/// callback and userData. A null callback clears the policy and restores the default allow-all behavior.
	/// @retval Success The loader set or cleared the callback.
	/// @retval Busy The page is closing.
	/// @retval Unsupported flags is not zero.
	/// @retval NotFound The registration does not exist.
	/// @retval OwnerMismatch The registration belongs to a different plugin or load generation.
	/// @retval InvalidArgument context or policy is null, structSize is too small, or page is InvalidHandle.
	/// @retval OwnerInactive The loader could not acquire access to the plugin in its current phase.
	/// @retval Unavailable An internal exception prevented the policy change.
	/// @retval CallbackFault The loader caught a fault while setting the policy, for example while reading policy.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Inventory::ConfigurePlayerPageItemPolicyFn configurePlayerPageItemPolicy;

	/// Chooses which carried pages grant charm bonuses. This does not affect which items can enter the custom page.
	///
	/// Configure the policy while the page is staged during plugin load. StockInventoryOnly is the default.
	/// PlayerPageOnly and StockInventoryAndPlayerPage can require a base item in the main inventory grid. The page stays
	/// inactive if activation would cause a carry-one conflict. This does not change page access or remove stored items.
	/// @param context The plugin context.
	/// @param configuration Non-null policy. Use PlayerPageCharmPolicyConfigurationSize for structSize to include
	/// requiredInventoryItemCode. Form that code with Items::MakeItemCode, or set it to zero for no item requirement.
	/// Only the low three bits of flags can specify a PlayerPageInactiveCharmTint. Set reserved to zero.
	/// @retval Success The loader stored the policy on the staged page.
	/// @retval Conflict Another page that is not closing already has a policy other than StockInventoryOnly.
	/// @retval Busy The page registration is not staged.
	/// @retval Unsupported flags has unsupported bits or a tint value that is not valid, or reserved is not zero.
	/// @retval InvalidArgument context or configuration is null, structSize is too small, page is InvalidHandle, or policy
	/// is not valid. This also applies if StockInventoryOnly specifies a nonzero item code.
	/// @retval NotFound The registration does not exist.
	/// @retval OwnerMismatch The registration belongs to a different plugin or load generation.
	/// @retval OwnerInactive The loader could not acquire access to the plugin in its current phase.
	/// @retval Unavailable An internal exception prevented the policy change.
	/// @retval CallbackFault The loader caught a fault, for example while reading configuration.
	/// @side shared
	/// @thread any
	/// @when load
	/// @since 0.2.0
	Inventory::ConfigurePlayerPageCharmPolicyFn configurePlayerPageCharmPolicy;

	/// Gets a handle for the local client player. The handle belongs to the plugin and becomes stale in a new session.
	///
	/// Use the handle for reads on the UI thread or in a game-thread callback.
	/// @param context The plugin context.
	/// @param player Non-null output for the player handle. The loader first writes InvalidPlayerHandle.
	/// @retval Success player has the local player handle.
	/// @retval Unavailable There is no local client player, or the loader could not create a handle.
	/// @retval InvalidArgument context or player is null.
	/// @retval Busy The call came from neither the UI thread nor the game thread, or a game callback has no local player.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval CallbackFault The loader caught a fault, for example while writing player.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Inventory::GetLocalPlayerFn getLocalPlayer;

	/// Gets the handle of the item on a player's cursor.
	///
	/// The game thread reads server units. The UI thread reads client units.
	/// @param context The plugin context.
	/// @param player The player handle owned by this plugin.
	/// @param item Non-null output for the item handle. The loader first writes InvalidItemHandle.
	/// @retval Success item has the cursor item handle.
	/// @retval NotFound The cursor is empty.
	/// @retval InvalidArgument context or item is null, or player is InvalidPlayerHandle.
	/// @retval StaleHandle The player handle is unknown, its session ended, or the player could not be resolved.
	/// @retval OwnerMismatch The player handle belongs to a different plugin or load generation.
	/// @retval Busy The call came from neither the UI thread nor the game thread.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval Unavailable The inventory is missing or invalid, or the loader could not read or create a handle.
	/// @retval CallbackFault The loader caught a fault, for example while writing item.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Inventory::GetCursorItemFn getCursorItem;

	/// Gets the handle of the item equipped at a player's body location.
	///
	/// The game thread reads server units. The UI thread reads client units.
	/// @param context The plugin context.
	/// @param player The player handle owned by this plugin.
	/// @param bodyLocation The native body location ID, from 0 to 255.
	/// @param item Non-null output for the item handle. The loader first writes InvalidItemHandle.
	/// @retval Success item has the equipped item handle.
	/// @retval NotFound No item is equipped at that body location.
	/// @retval InvalidArgument context or item is null, player is InvalidPlayerHandle, or bodyLocation is outside 0 to 255.
	/// @retval StaleHandle The player handle is unknown, its session ended, or the player could not be resolved.
	/// @retval OwnerMismatch The player handle belongs to a different plugin or load generation.
	/// @retval Busy The call came from neither the UI thread nor the game thread.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval Unavailable The inventory is missing or invalid, or the loader could not read or create a handle.
	/// @retval CallbackFault The loader caught a fault, for example while writing item.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Inventory::GetEquippedItemFn getEquippedItem;

	/// Lists items in a player's inventory and available shared stash. The inventory includes the cursor and equipment.
	///
	/// The game thread reads server units. The UI thread reads client units. The callback runs on the calling thread.
	/// During host item preparation, the list reflects the changes so far. Fully consumed items no longer appear.
	/// @param context The plugin context.
	/// @param player The player handle owned by this plugin.
	/// @param filter Null to include all containers in the search. Otherwise set structSize to ItemFilterSize and
	/// flags and reserved to zero. containerMask selects which containers to include.
	/// @param callback Non-null callback. It receives a copied ItemInfo valid until it returns. Return Continue or Stop.
	/// @param userData A value passed to callback unchanged. It can be null.
	/// @retval Success The search finished, including when there were no matches or the callback returned Stop.
	/// @retval Unsupported The filter's flags or reserved field is not zero.
	/// @retval InvalidArgument context or callback is null, player is InvalidPlayerHandle, the filter is too small,
	/// or an item is invalid when the loader builds its copy.
	/// @retval StaleHandle The player handle is unknown, its session ended, or the player could not be resolved.
	/// @retval OwnerMismatch The player handle belongs to a different plugin or load generation.
	/// @retval Busy The call came from neither the UI thread nor the game thread.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval Unavailable The loader could not read the inventory or stash, read or create a handle, or finish the search.
	/// @retval CallbackFault The loader caught a fault during the call, or the callback returned an invalid action.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.2.0
	Inventory::ForEachInventoryItemFn forEachInventoryItem;

	/// Lists ground items in the rooms near a player. It searches the same rooms as a stock pickup click.
	///
	/// The game thread reads server units. The UI thread reads client units. The callback runs on the calling thread.
	/// Each ItemInfo has container Ground and its x and y give the ground position. A listed item can be too far for
	/// pickUpGroundItem.
	/// A host callback can see a new pile of excess gold before it enters the game. On publication its handles
	/// still work. If discarded, its ItemHandle becomes stale and its UnitHandle gives NotFound in this game.
	/// @param context The plugin context.
	/// @param player The player handle owned by this plugin.
	/// @param filter Null to include Ground. Otherwise set structSize to ItemFilterSize and flags and reserved to zero.
	/// A containerMask without Ground lists nothing.
	/// @param callback Non-null callback. It receives a copied ItemInfo valid until it returns. Return Continue or Stop.
	/// @param userData A value passed to callback unchanged. It can be null.
	/// @retval Success The search finished, including when there were no matches or the callback returned Stop.
	/// @retval Unsupported The filter's flags or reserved field is not zero.
	/// @retval InvalidArgument context or callback is null, player is InvalidPlayerHandle, the filter is too small,
	/// or an item is invalid when the loader builds its copy.
	/// @retval StaleHandle The player handle is unknown, its session ended, or the player could not be resolved.
	/// @retval OwnerMismatch The player handle belongs to a different plugin or load generation.
	/// @retval Busy The call came from neither the UI thread nor the game thread.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval Unavailable The player has no room, or the loader could not read or create a handle or finish the search.
	/// @retval CallbackFault The loader caught a fault during the call, or the callback returned an invalid action.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.5.0
	Inventory::ForEachGroundItemFn forEachGroundItem;

	/// Sends the inventory state of one player to that player's client again.
	///
	/// Use it after a client command wrapper refused an item command. The client then leaves the state that it set
	/// while it waited for the answer of the host, for example an item on the cursor.
	///
	/// D2RLoader sends the items as the game sends them after a trade: the inventory, the stash and cube pages, the
	/// belt, and the cursor item to the player's client, and the equipped items to each client near the player. The
	/// client replaces its copy of each item. The game state does not change. The mercenary's items, the shared stash
	/// pages, and gold are not sent.
	/// @param context The plugin context.
	/// @param player The player handle owned by this plugin, for example ClientCommandRequest::player.
	/// @retval Success The native resend call of the game returned. This does not confirm that an item was sent or
	/// that the client changed its copy.
	/// @retval InvalidArgument context is null or player is InvalidPlayerHandle.
	/// @retval StaleHandle The player handle is unknown, its session ended, or the player could not be resolved.
	/// @retval OwnerMismatch The player handle belongs to a different plugin or load generation.
	/// @retval Unavailable The player is not in the game of this thread, or has no player data, no client, or no
	/// inventory.
	/// @retval Busy The call did not come from the game thread.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval CallbackFault The loader caught a fault during the call.
	/// @side server
	/// @thread game
	/// @when active
	/// @since 0.6.0
	Inventory::ResendInventoryFn resendInventory;

	/// Lists items directly in a unit's inventory, without allocating item handles.
	/// @param context The plugin context.
	/// @param owner The player, monster, or item whose inventory to list.
	/// @param containerMask A mask of ContainerBit values. AllItemContainers includes all containers. Zero lists nothing.
	/// @param callback Non-null callback. The snapshot is valid until it returns and has InvalidItemHandle.
	/// @param userData A pointer passed unchanged to the callback. It can be null.
	/// @param count Receives the number of callbacks, including one that returns Stop. It can be null.
	/// @retval Success The enumeration ended, including when there were no matches or the callback returned Stop.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval InvalidArgument context or callback is null, or owner is malformed.
	/// @retval Unsupported The owner is visible but cannot have an inventory, for example a missile.
	/// @retval StaleHandle The handle belongs to a different game session.
	/// @retval NotFound The owner is not present in the calling scope.
	/// This includes a missile or gold pile discarded during item preparation in this game.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval Unavailable The game session or inventory data is unavailable, or the enumeration could not finish.
	/// @retval CallbackFault The call faulted or the callback returned an invalid action.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::ForEachItemOfUnitFn forEachItemOfUnit;

	/// Gets the item at a grid cell, body location, belt slot, cursor, or socket.
	///
	/// Use any cell that the item covers. For equipment, the owner can be a player or monster. For a socket,
	/// use the parent item as the owner and the zero-based socket index as x. Other places need a player.
	/// @param context The plugin context. It cannot be null.
	/// @param place The place to read. It cannot be null. Set structSize to Items::ItemPlaceSize.
	/// @param item Receives the item's unit handle on Success. It cannot be null. A resolved empty place writes
	/// InvalidUnitHandle. If the owner, page or socket inventory is missing, the call can return before writing it.
	/// @retval Success D2RLoader found the item and wrote its unit handle.
	/// @retval NotFound The place is empty, the socket has no child, or the owner, shared tab or custom page is missing.
	/// @retval Unsupported The owner kind does not match the place, or the place is Ground, Vendor, AdvancedStash
	/// or a grid without a usable width.
	/// @retval InvalidArgument A required pointer is null, a place field is invalid, or a cell, body location or
	/// belt slot is outside its range. A zero owner is valid only in client scope.
	/// @retval StaleHandle The owner handle belongs to a different game session.
	/// @retval Unavailable The session, local player or required inventory data is unavailable or inconsistent.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the place or game data or writing the handle.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::GetItemAtPlaceFn getItemAtPlace;

	/// Reads grid dimensions and the number of free cells, or the number of belt slots.
	///
	/// Grids are Inventory, Cube, PersonalStash, SharedStash, Trade and CustomPage. A grid with no cells allocated
	/// yet counts as empty. Without a worn belt, the game supplies the base slot count.
	/// @param context The plugin context. It cannot be null.
	/// @param place Identifies the player's grid or belt. It cannot be null. Set structSize to Items::ItemPlaceSize.
	/// @param info Receives the snapshot. It cannot be null. Set structSize to ContainerInfoSize.
	/// @retval Success D2RLoader wrote the grid or belt information.
	/// @retval NotFound The player, shared tab or custom page is missing.
	/// @retval Unsupported The owner is not a player, the container is not a grid or belt, or a grid dimension is zero.
	/// @retval InvalidArgument A required pointer is null, a place field is invalid, or the output size is too small.
	/// @retval StaleHandle The owner handle belongs to a different game session.
	/// @retval Unavailable The session, player or inventory data is unavailable or inconsistent, or D2RLoader
	/// could not determine the belt capacity.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the arguments or game data or writing the snapshot.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::GetContainerInfoFn getContainerInfo;

	/// Finds or checks a grid cell or belt slot for an item without moving it or reserving the place.
	///
	/// Automatic uses the game's grid or belt search. For a custom page it searches each row from the top left.
	/// Exact tests the full item at the specified top-left cell or belt slot. The item can overlap its own cells.
	/// Only items that fit in one cell and can go on a belt qualify for a belt slot. A fit does not guarantee
	/// that the host will allow a move.
	/// @param context The plugin context. It cannot be null.
	/// @param item The unit handle of the item to fit.
	/// @param place The player's grid or belt and placement mode. It cannot be null. Set structSize to Items::ItemPlaceSize.
	/// @param result Receives the Exact place on Success. It cannot be null. Set structSize to Items::ItemPlaceSize.
	/// @retval Success D2RLoader wrote the chosen or verified cell or slot.
	/// @retval NoSpace The item has no usable size, the position is out of range or occupied by another item,
	/// the belt cannot take the item, or the search could not find a fit or allocate its temporary grid.
	/// @retval NotFound The item, player, shared tab or custom page is missing.
	/// @retval Unsupported The unit is not an item, the owner is not a player, the container is not a grid or belt,
	/// or the grid width is zero.
	/// @retval InvalidArgument A required pointer is null, a handle or place field is invalid, or a size is too small.
	/// @retval StaleHandle The item or owner handle belongs to a different game session.
	/// @retval Unavailable The session, item, player or inventory data is unavailable or inconsistent.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the arguments or game data or writing the result.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::FindPlacementFn findPlacement;

	/// Reads the active weapon set and the items equipped in both sets.
	///
	/// Monsters and Classic players use the primary set. For other players the host reads the player's client
	/// state. In client scope, only the local player's active set is available outside Classic.
	/// @param context The plugin context. It cannot be null.
	/// @param owner The unit handle of a player or monster with an inventory.
	/// @param state Receives the weapon state. It cannot be null. Set structSize to WeaponStateSize.
	/// @retval Success D2RLoader wrote the state. Empty hands have zero handles.
	/// @retval NotFound The owner is not present in the calling scope.
	/// @retval Unsupported The owner is neither a player nor a monster.
	/// @retval InvalidArgument A required pointer is null, the handle is malformed, or the output size is too small.
	/// @retval StaleHandle The owner handle belongs to a different game session.
	/// @retval Unavailable The session, inventory, equipment grid or active set could not be read reliably.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the arguments or game data or writing the state.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::GetWeaponStateFn getWeaponState;

	/// Reads the effective carried gold and stash gold limits for a player.
	/// @param context The plugin context. It cannot be null.
	/// @param player The unit handle of the player.
	/// @param limits Receives the gold limits. It cannot be null. Set structSize to GoldLimitsSize.
	/// @retval Success D2RLoader wrote the limits for carried gold, the personal stash and one shared stash tab.
	/// @retval NotFound The player is not present in the calling scope.
	/// @retval Unsupported The unit is not a player.
	/// @retval InvalidArgument A required pointer is null, the handle is malformed, or the output size is too small.
	/// @retval StaleHandle The player handle belongs to a different game session.
	/// @retval Unavailable The game session is unavailable.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the arguments or game data or writing the limits.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::GetGoldLimitsFn getGoldLimits;

	/// Reads the Advanced Stash count, capacity and tab flags for one item class.
	///
	/// D2RLoader uses the current Materials tab first, even if its entry has a zero count. It checks the previous
	/// season's remove-only tab only when the current tab has no entry for this class. It does not add the counts.
	/// @param context The plugin context. It cannot be null.
	/// @param player The unit handle of the player.
	/// @param classId The game's base item class to look up.
	/// @param entry Receives the entry. It cannot be null. Set structSize to AdvancedStashEntrySize.
	/// @retval Success D2RLoader wrote the entry for the selected tab.
	/// @retval NotFound The player is not present in the calling scope or the base item row does not exist.
	/// @retval Unsupported The unit is not a player or the item class does not stack in the Advanced Stash.
	/// @retval Unavailable Neither tab has this entry, or required session, player or tab data is unavailable.
	/// @retval InvalidArgument A required pointer is null, the handle is malformed, or the output size is too small.
	/// @retval StaleHandle The player handle belongs to a different game session.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading the arguments or game data or writing the entry.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::GetAdvancedStashEntryFn getAdvancedStashEntry;

	/// Lists Advanced Stash entries whose count is above zero.
	///
	/// D2RLoader copies both Materials tabs before the first callback. It visits the current tab first, then the
	/// previous season's remove-only tab. The same class can appear once on each tab.
	/// @param context The plugin context. It cannot be null.
	/// @param player The unit handle of the player.
	/// @param callback Non-null function to call for each matching entry.
	/// @param userData A pointer passed unchanged to callback. It can be null.
	/// @param count Receives the number of callbacks on Success, including one that returns Stop. It can be null.
	/// @retval Success The enumeration ended, including when neither tab had entries or the callback returned Stop.
	/// @retval NotFound The player is not present in the calling scope.
	/// @retval Unsupported The unit is not a player.
	/// @retval Unavailable Required session, player or tab data is unavailable or inconsistent, or D2RLoader
	/// could not collect the entries.
	/// @retval InvalidArgument The context or callback is null or the handle is malformed.
	/// @retval StaleHandle The player handle belongs to a different game session.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault A read, count write or callback raised a fault, or the callback returned an invalid action.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::ForEachAdvancedStashEntryFn forEachAdvancedStashEntry;

	/// Checks whether the Advanced Stash accepts an item and reads its base class ID.
	///
	/// This check does not require a player's Materials tab or check its remaining capacity.
	/// @param context The plugin context. It cannot be null.
	/// @param item The unit handle of the item.
	/// @param classId Receives the base item class ID. It cannot be null.
	/// @retval Success D2RLoader wrote the item's class ID.
	/// @retval NotFound The item is not present in the calling scope.
	/// @retval Unsupported The unit is not an item or the Advanced Stash cannot store it.
	/// @retval Unavailable The game session, item data or base item row is unavailable.
	/// @retval InvalidArgument A required argument is null or the handle is malformed.
	/// @retval StaleHandle The item handle belongs to a different game session.
	/// @retval WrongThread The thread has neither host scope nor client scope.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault while reading game data or writing the class ID.
	/// @side shared
	/// @thread ui-or-game
	/// @when active
	/// @since 0.6.0
	Inventory::GetAdvancedStashClassFn getAdvancedStashClass;

	/// Queues an item move for the local player. The return value tells you whether D2RLoader accepted the request.
	///
	/// Only an accepted request gets a later ItemMoveResult. All plugins share one queue in arrival order and
	/// one dispatch slot. D2RLoader releases the item ID when it removes the request, before the callback.
	/// Before sending, D2RLoader checks the item handle and seed, source place, stack count, route, destination,
	/// cursor and vendor again. It can select a new automatic cell. A failed check gives Refused without sending.
	///
	/// The cursor can take an item from a grid, equipment or the belt. Grids are the inventory, Cube, personal
	/// stash and shared stash tabs. The cursor can put an item in those places, in the Advanced Stash, on the
	/// ground or in a socket. From a grid or player equipment, a move to another grid, equipment, the belt or
	/// the Advanced Stash uses two commands through an empty cursor. A belt item can also go to equipment this way.
	/// Outgoing command wrappers can stop each command separately. Stopping the second before the send gives
	/// Refused and does not undo the first.
	///
	/// A mercenary can exchange equipment with the cursor or send an item to the first free inventory cell.
	/// A belt potion can go to the ground or the first free cell of a grid. A ground pickup puts the item on
	/// the cursor or lets the host choose the inventory or belt. Drops use Automatic. A socket insert needs an
	/// equipped parent or one in the inventory, Cube or personal stash. Exact can name only the next empty socket.
	///
	/// Only purchases, sales and Materials withdrawals use a host receipt that identifies the request. Local
	/// games support receipts. In TCP/IP games both peers must support full Character data transfer to join.
	/// An older host can meet that requirement without supporting receipts.
	///
	/// For these requests, Applied requires both a positive receipt and the matching change on the client, in
	/// either order. A receipt that confirms refusal gives Refused. A stock vendor reply alone decides neither.
	/// Without a receipt or with only part of the required confirmation, the result is TimedOut at the deadline.
	/// D2RLoader rejects changes to the transaction by a command wrapper, including a different item, vendor,
	/// price, quantity or destination.
	///
	/// Keep the same vendor and trade mode open until the result. D2RLoader calculates the price at dispatch,
	/// not when it accepts the request. The host checks the price.
	///
	/// For a purchase, the client must see the delivered item at the exact destination selected for dispatch.
	/// The item can be a new copy. Use the inventory, player equipment or belt for a confirmed purchase. You can
	/// request the cursor, but the client cannot confirm a purchase there. Outside gambling, the host refuses a
	/// scroll purchase to the cursor instead of adding the scroll to a tome.
	///
	/// For a sale, the client must see the original item leave the player's cursor or inventory. The vendor can
	/// keep the item in stock or the game can destroy it.
	///
	/// A Materials withdrawal uses the first free inventory or Cube cell. The client must confirm each decrease
	/// by one on the original stack and tab, in order, starting with the first. Applied can mean a partial
	/// withdrawal if the host confirms exactly that amount. Seeing only part of a larger withdrawal is not enough.
	///
	/// For other moves, D2RLoader checks the client state after the host replies. It checks the same item, holder,
	/// shared tab and requested position, including the parent and index for an exact socket. A deposit must
	/// increase the Materials count and consume the item or move it to that tab.
	///
	/// Waiting in the queue has no time limit. Dispatch starts when D2RLoader selects the request for its final
	/// checks. The client must receive the first matching reply before ItemMoveTimeoutMilliseconds (5 seconds)
	/// elapse from that point. For a positive receipt, it must also confirm the matching change before that same
	/// deadline. The callback can arrive later.
	/// Only a walk to a ground item or a cursor-to-socket retry can give Pending. The first timely Pending frees the
	/// slot for the next request. The final reply must arrive before 30 seconds elapse from that first Pending
	/// reply. Further Pending replies do not extend the deadline.
	///
	/// TimedOut does not cancel a command or prove that the item, gold or Materials count stayed the same.
	/// D2RLoader does not resubmit the request. A late update can still change the game without a second callback.
	/// Do not repeat a trade or withdrawal on the assumption that it failed.
	///
	/// When D2RLoader detects a game change, it marks all open requests Cancelled, even if a reply arrived.
	/// It delivers these results during the UI update. It skips unsent work and callbacks for a plugin that is
	/// no longer active. Unloading removes that plugin's requests but does not undo commands already sent.
	/// See ItemMoveResult.item for the handle available when D2RLoader delivers the result.
	/// @param context The plugin context. It cannot be null.
	/// @param request The move to copy. It cannot be null. Set structSize to ItemMoveRequestSize.
	/// @param requestId Receives the request ID on Success. It cannot be null.
	/// @retval Success D2RLoader copied the request into the queue and wrote its ID. The move has not run yet.
	/// @retval Unsupported The route, owner, position, quantity or item is not supported. This includes an exact
	/// drop, an exact cell or slot for a pickup or first-free route, and a trade without the requested vendor open.
	/// A purchase, sale or Materials withdrawal also gives Unsupported before sending if either peer lacks receipts.
	/// @retval Conflict The cursor does not match the move, the game UI awaits a vendor reply for a trade, or an
	/// open request from any plugin already reserves the item ID.
	/// @retval LimitReached This plugin has MaxPendingItemMovesPerPlugin open requests.
	/// @retval NoSpace The item does not fit in the grid or belt position that D2RLoader checked.
	/// @retval StaleHandle The item handle no longer resolves or a unit handle belongs to another game.
	/// @retval OwnerMismatch The item handle belongs to another plugin or a previous load of this plugin.
	/// @retval NotFound The source item is hidden, or D2RLoader could not find a unit needed to resolve the
	/// destination or check placement.
	/// @retval Unavailable Required player, inventory, stash or item data is unavailable, or D2RLoader could not
	/// prepare or store the request, verify the plugin again or allocate another request ID.
	/// @retval InvalidArgument A required pointer or the callback is null, a size is too small, a flag or reserved
	/// field is not zero, or a handle or destination field is invalid.
	/// @retval WrongThread The caller is not on the UI thread.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin.
	/// @retval CallbackFault D2RLoader caught a fault reading the request, resolving a unit, checking placement or
	/// writing the request ID.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Inventory::RequestItemMoveFn requestItemMove;
};

inline constexpr uint32_t InventoryServiceSize                        = static_cast<uint32_t>(sizeof(InventoryService));
inline constexpr uint32_t InventoryServiceRequiredSize                = static_cast<uint32_t>(offsetof(InventoryService, forEachInventoryItem) + sizeof(Inventory::ForEachInventoryItemFn));
inline constexpr uint32_t InventoryServiceGroundItemsFieldEnd         = static_cast<uint32_t>(offsetof(InventoryService, forEachGroundItem) + sizeof(Inventory::ForEachGroundItemFn));
inline constexpr uint32_t InventoryServiceConfigurePlayerPageFieldEnd = static_cast<uint32_t>(offsetof(InventoryService, configurePlayerPage) + sizeof(Inventory::ConfigurePlayerPageFn));
inline constexpr uint32_t InventoryServiceGetPlayerPageConfigurationInfoFieldEnd
    = static_cast<uint32_t>(offsetof(InventoryService, getPlayerPageConfigurationInfo) + sizeof(Inventory::GetPlayerPageConfigurationInfoFn));
inline constexpr uint32_t InventoryServiceExecuteLocalPlayerMoveFieldEnd = static_cast<uint32_t>(offsetof(InventoryService, executeLocalPlayerMove) + sizeof(Inventory::ExecuteLocalPlayerMoveFn));
inline constexpr uint32_t InventoryServiceIsItemTypeCodeKnownFieldEnd    = static_cast<uint32_t>(offsetof(InventoryService, isItemTypeCodeKnown) + sizeof(Inventory::IsItemTypeCodeKnownFn));
inline constexpr uint32_t InventoryServiceConfigurePlayerPageItemPolicyFieldEnd
    = static_cast<uint32_t>(offsetof(InventoryService, configurePlayerPageItemPolicy) + sizeof(Inventory::ConfigurePlayerPageItemPolicyFn));
inline constexpr uint32_t InventoryServiceConfigurePlayerPageCharmPolicyFieldEnd
    = static_cast<uint32_t>(offsetof(InventoryService, configurePlayerPageCharmPolicy) + sizeof(Inventory::ConfigurePlayerPageCharmPolicyFn));
inline constexpr uint32_t InventoryServiceResendInventoryFieldEnd = static_cast<uint32_t>(offsetof(InventoryService, resendInventory) + sizeof(Inventory::ResendInventoryFn));
inline constexpr uint32_t InventoryServiceUnitItemsFieldEnd       = static_cast<uint32_t>(offsetof(InventoryService, forEachItemOfUnit) + sizeof(Inventory::ForEachItemOfUnitFn));
inline constexpr uint32_t InventoryServicePlacesFieldEnd          = static_cast<uint32_t>(offsetof(InventoryService, getGoldLimits) + sizeof(Inventory::GetGoldLimitsFn));
inline constexpr uint32_t InventoryServiceAdvancedStashFieldEnd   = static_cast<uint32_t>(offsetof(InventoryService, getAdvancedStashClass) + sizeof(Inventory::GetAdvancedStashClassFn));
inline constexpr uint32_t InventoryServiceItemMoveFieldEnd        = static_cast<uint32_t>(offsetof(InventoryService, requestItemMove) + sizeof(Inventory::RequestItemMoveFn));

inline auto HasInventoryServiceField(const InventoryService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == InventoryService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<InventoryService>);
static_assert(std::is_trivially_copyable_v<InventoryService>);
static_assert(offsetof(InventoryService, registerPlayerPage) == 8);
static_assert(offsetof(InventoryService, unregisterPlayerPage) == 16);
static_assert(offsetof(InventoryService, getRegistrationInfo) == 24);
static_assert(offsetof(InventoryService, configurePlayerPage) == 32);
static_assert(offsetof(InventoryService, getPlayerPageConfigurationInfo) == 40);
static_assert(offsetof(InventoryService, executeLocalPlayerMove) == 48);
static_assert(offsetof(InventoryService, isItemTypeCodeKnown) == 56);
static_assert(offsetof(InventoryService, configurePlayerPageItemPolicy) == 64);
static_assert(offsetof(InventoryService, configurePlayerPageCharmPolicy) == 72);
static_assert(offsetof(InventoryService, getLocalPlayer) == 80);
static_assert(offsetof(InventoryService, getCursorItem) == 88);
static_assert(offsetof(InventoryService, getEquippedItem) == 96);
static_assert(offsetof(InventoryService, forEachInventoryItem) == 104);
static_assert(InventoryServiceRequiredSize == 112);
static_assert(InventoryServiceConfigurePlayerPageFieldEnd == 40);
static_assert(InventoryServiceGetPlayerPageConfigurationInfoFieldEnd == 48);
static_assert(InventoryServiceExecuteLocalPlayerMoveFieldEnd == 56);
static_assert(InventoryServiceIsItemTypeCodeKnownFieldEnd == 64);
static_assert(InventoryServiceConfigurePlayerPageItemPolicyFieldEnd == 72);
static_assert(InventoryServiceConfigurePlayerPageCharmPolicyFieldEnd == 80);
static_assert(offsetof(InventoryService, forEachGroundItem) == 112);
static_assert(InventoryServiceGroundItemsFieldEnd == 120);
static_assert(offsetof(InventoryService, resendInventory) == 120);
static_assert(InventoryServiceResendInventoryFieldEnd == 128);
static_assert(offsetof(InventoryService, forEachItemOfUnit) == 128);
static_assert(offsetof(InventoryService, getItemAtPlace) == 136);
static_assert(offsetof(InventoryService, getContainerInfo) == 144);
static_assert(offsetof(InventoryService, findPlacement) == 152);
static_assert(offsetof(InventoryService, getWeaponState) == 160);
static_assert(offsetof(InventoryService, getGoldLimits) == 168);
static_assert(offsetof(InventoryService, getAdvancedStashEntry) == 176);
static_assert(offsetof(InventoryService, forEachAdvancedStashEntry) == 184);
static_assert(offsetof(InventoryService, getAdvancedStashClass) == 192);
static_assert(InventoryServiceUnitItemsFieldEnd == 136);
static_assert(InventoryServicePlacesFieldEnd == 176);
static_assert(InventoryServiceAdvancedStashFieldEnd == 200);
static_assert(offsetof(InventoryService, requestItemMove) == 200);
static_assert(InventoryServiceItemMoveFieldEnd == 208);
static_assert(sizeof(InventoryService) == 208);

}
