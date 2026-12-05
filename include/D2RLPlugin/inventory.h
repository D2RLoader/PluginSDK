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

using PageRegistrationHandle = uint64_t;

inline constexpr uint64_t InvalidHandle = 0;

// Player and item handles belong to the plugin that received them. They are not
// game pointers. A new game session makes them stale, and every item call checks
// the runtime unit id and item seed again.

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unsupported     = 2,
	Unavailable     = 3,
	Conflict        = 4,
	NotFound        = 5,
	Busy            = 6,
	OwnerInactive   = 7,
	OwnerMismatch   = 8,
	StaleHandle     = 9,
	CallbackFault   = 10,
	PolicyRejected  = 11,
};

enum class IterationAction : uint32_t {
	Continue = 0,
	Stop     = 1,
};

enum class PageRegistrationState : uint32_t {
	Unknown = 0,
	Staged  = 1,
	Active  = 2,
	Closing = 3,
};

enum class PageConfigurationState : uint32_t {
	Unknown    = 0,
	Reserved   = 1,
	Configured = 2,
	Closing    = 3,
	Faulted    = 4,
};

enum class LocalPlayerPageMoveKind : uint32_t {
	Unknown      = 0,
	CursorToPage = 1,
	PageToCursor = 2,
};

enum class ItemPlacementReason : uint32_t {
	Unknown          = 0,
	LocalMove        = 1,
	SavedItemRestore = 2,
};

enum class ItemPolicyDecision : uint32_t {
	Unknown    = 0,
	Allow      = 1,
	Reject     = 2,
	RemoveOnly = 3,
};

enum class PlayerPageCharmPolicy : uint32_t {
	Unknown                     = 0,
	StockInventoryOnly          = 1,
	PlayerPageOnly              = 2,
	StockInventoryAndPlayerPage = 3,
};

// Selects one of D2R's native stored-item tint colors for charms whose bonuses
// are inactive. Default uses the loader's configured default, currently Yellow.
enum class PlayerPageInactiveCharmTint : uint32_t {
	Default = 0,
	Red     = 1,
	Green   = 2,
	Blue    = 3,
	Yellow  = 4,
	PaleRed = 5,
};

inline constexpr uint32_t PlayerPageInactiveCharmTintMask = 0x00000007;

// A D2 item-type code contains one through four ASCII characters. Short TXT
// codes are zero-padded to four bytes. Use MakeItemTypeFourCC when comparing
// one with a callback value.
struct ItemTypeFourCC {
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

struct PlayerPageRegistration {
	uint32_t    structSize;
	uint32_t    flags;
	const char* logicalId;
};

struct PageRegistrationInfo {
	uint32_t               structSize;
	uint32_t               flags;
	PageRegistrationHandle handle;
	uint64_t               ownerGeneration;
	PageRegistrationState  state;
	uint32_t               reserved;
};

struct PlayerPageConfiguration {
	uint32_t structSize;
	uint32_t flags;
	// D2S stores each item coordinate in four bits, so v1 accepts dimensions
	// from 1 through 16. Once the native grid has been used, a different size
	// returns Busy. Restart before changing it.
	uint32_t width;
	uint32_t height;
};

struct PlayerPageConfigurationInfo {
	uint32_t               structSize;
	uint32_t               flags;
	PageRegistrationHandle handle;
	uint64_t               configurationRevision;
	uint32_t               width;
	uint32_t               height;
	PageConfigurationState state;
	uint32_t               reserved;
};

struct LocalPlayerPageMoveRequest {
	uint32_t                structSize;
	uint32_t                flags;
	LocalPlayerPageMoveKind kind;
	uint32_t                x;
	uint32_t                y;
};

// The loader owns this request and its matchingItemTypes array. Both contain
// copied data and are valid until the synchronous callback returns. The array
// includes the item's exact type and the parent types that D2 considers it to
// match. Its order is not part of the ABI.
struct ItemPolicyRequest {
	uint32_t               structSize;
	uint32_t               flags;
	PageRegistrationHandle page;
	ItemPlacementReason    reason;
	uint32_t               matchingItemTypeCount;
	const ItemTypeFourCC*  matchingItemTypes;
};

using ItemPolicyCallback = ItemPolicyDecision(__cdecl*)(const PluginContext* context, const ItemPolicyRequest* request, void* userData) noexcept;

// Configure one registered page. D2RLoader copies callback and userData before
// returning. Pass a null callback to clear the policy and restore the default
// allow-all behavior. flags is zero in v1.
//
// LocalMove continues only for Allow. Reject and RemoveOnly both block a new
// item. SavedItemRestore uses RemoveOnly for recovery: keep an invalid saved
// item, but only let the player remove it. Unknown and invalid results fail
// closed.
struct PlayerPageItemPolicy {
	uint32_t               structSize;
	uint32_t               flags;
	PageRegistrationHandle page;
	ItemPolicyCallback     callback;
	void*                  userData;
};

// Choose which carried pages activate charm bonuses. Configure this while the
// page is still staged during plugin load. It is separate from item admission.
// The default is StockInventoryOnly; Unknown is invalid. The low three flags
// bits may hold a PlayerPageInactiveCharmTint. Leave every other bit zero.
// Since D2RLoader 1.4.1, requiredInventoryItemCode can name a base item using
// Items::MakeItemCode. Zero keeps the page unconditional. A nonzero code is
// valid only for a policy that enables charms on this page. The player must
// have a matching item in the main inventory grid. If activating the page
// would cause a carry-one conflict, the page stays inactive until it clears.
// This does not change stock charm rules, page access, or stored items.
// Set reserved to zero.
struct PlayerPageCharmPolicyConfiguration {
	uint32_t               structSize;
	uint32_t               flags;
	PageRegistrationHandle page;
	PlayerPageCharmPolicy  policy;
	uint32_t               reserved;
	uint32_t               requiredInventoryItemCode;
};

struct ItemFilter {
	uint32_t structSize;
	uint32_t flags;
	uint32_t containerMask;
	uint32_t reserved;
};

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

}

struct InventoryService {
	static constexpr ServiceId Id         = ServiceId::Inventory;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                    serviceSize;
	uint32_t                                    serviceVersion;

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
	Inventory::RegisterPlayerPageFn             registerPlayerPage;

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
	Inventory::UnregisterPlayerPageFn           unregisterPlayerPage;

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
	Inventory::GetPageRegistrationInfoFn        getRegistrationInfo;

	/// Sets the dimensions of a custom player page. Each dimension is 1 to 16 cells.
	///
	/// Once D2R has used the native grid, changing its size returns Busy. Restart before changing it.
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
	Inventory::ConfigurePlayerPageFn            configurePlayerPage;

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
	/// Call synchronously from a game-thread callback in a local or hosted game. D2RLoader does not check the calling thread,
	/// and its lock does not protect the inventory from other game code. A TCP/IP client must use the panel binding
	/// to send the move to the host. The loader finds the player on each call and handles native item sizes without exposing
	/// pointers. CursorToPage can put one overlapping item on the cursor as part of the move.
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
	/// @retval Busy The registration is not active, another move holds the transaction lock, or the page changed
	/// before the move.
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
	Inventory::ExecuteLocalPlayerMoveFn         executeLocalPlayerMove;

	/// Tests whether the active RotW ItemTypes table contains an item type code.
	///
	/// Call on the UI thread or the game thread. D2RLoader does not check the calling thread. The call reads the table
	/// rows in place, and a table reload can free them while a different thread reads them.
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
	Inventory::IsItemTypeCodeKnownFn            isItemTypeCodeKnown;

	/// Sets or clears the callback that decides which items can enter a custom page.
	///
	/// The callback can run for the client placement preview and for host placement. It receives a copy of the item's
	/// exact and matching parent type codes. Use ItemPolicyRequestMatchesType to check a code. The request and array are
	/// valid only during the callback. Array order is unspecified. Only Allow permits a new placement. Reject and
	/// RemoveOnly block it. Invalid decisions fail the check.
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
	Inventory::ConfigurePlayerPageItemPolicyFn  configurePlayerPageItemPolicy;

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
	/// Capture the handle on the UI thread. Use it for reads on that thread or in a game-thread callback.
	/// @param context The plugin context.
	/// @param player Non-null output for the player handle. The loader first writes InvalidPlayerHandle.
	/// @retval Success player has the local player handle.
	/// @retval Unavailable There is no local client player, or the loader could not create a handle.
	/// @retval InvalidArgument context or player is null.
	/// @retval Busy The call did not come from the UI thread.
	/// @retval OwnerInactive The loader could not acquire access to an active plugin.
	/// @retval CallbackFault The loader caught a fault, for example while writing player.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Inventory::GetLocalPlayerFn                 getLocalPlayer;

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
	Inventory::GetCursorItemFn                  getCursorItem;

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
	Inventory::GetEquippedItemFn                getEquippedItem;

	/// Lists items in a player's inventory and available shared stash. The inventory includes the cursor and equipment.
	///
	/// The game thread reads server units. The UI thread reads client units. The callback runs on the calling thread.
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
	Inventory::ForEachInventoryItemFn           forEachInventoryItem;

	/// Lists ground items in the rooms near a player. It searches the same rooms as a stock pickup click.
	///
	/// The game thread reads server units. The UI thread reads client units. The callback runs on the calling thread.
	/// Each ItemInfo has container Ground and its x and y give the ground position. A listed item can be too far for
	/// pickUpGroundItem. This field is optional. Check InventoryServiceGroundItemsFieldEnd before calling it.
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
	Inventory::ForEachGroundItemFn              forEachGroundItem;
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
static_assert(sizeof(InventoryService) == 120);

}
