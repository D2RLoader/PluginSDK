#pragma once

#include <D2RLPlugin/inventory.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Panels {

/// Identifies a panel registration that D2RLoader owns. The plugin receives it from registerPanel.
/// InvalidHandle (zero) identifies no panel registration.
/// @origin d2rloader
/// @since 0.2.0
using RegistrationHandle    = uint64_t;
/// Identifies a registered child layout. The plugin receives it from registerChildLayout and uses it to remove the layout.
/// InvalidChildLayoutHandle (zero) identifies no child layout registration.
/// @origin d2rloader
/// @since 0.2.0
using ChildLayoutHandle     = uint64_t;
/// Identifies a registered controller route. The plugin receives it from registerControllerRoute
/// and uses it to remove the route.
/// InvalidControllerRouteHandle (zero) identifies no controller route registration.
/// @origin d2rloader
/// @since 0.2.0
using ControllerRouteHandle = uint64_t;

inline constexpr RegistrationHandle    InvalidHandle                = 0;
inline constexpr ChildLayoutHandle     InvalidChildLayoutHandle     = 0;
inline constexpr ControllerRouteHandle InvalidControllerRouteHandle = 0;

/// Reports the outcome of a PanelService call. D2RLoader returns one of these values.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// The operation completed successfully.
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// The descriptor requests an unsupported option, or the player page cannot use the requested grid binding.
	Unsupported     = 2,
	/// A registration limit, missing runtime state, or internal error prevented the operation.
	Unavailable     = 3,
	/// An existing registration, binding, or dependency prevents the requested operation.
	Conflict        = 4,
	/// D2RLoader could not find the requested registration, panel widget, or grid child.
	NotFound        = 5,
	/// The calling thread, registration state, or current UI state prevents the operation.
	Busy            = 6,
	/// D2RLoader could not obtain access for the plugin, or the operation requires an active owner.
	OwnerInactive   = 7,
	/// The panel, child layout, controller route, or page belongs to a different plugin instance.
	OwnerMismatch   = 8,
	/// A registration or grid binding changed or disappeared during the operation.
	StaleHandle     = 9,
	/// D2RLoader caught a fault during the call, for example while reading or writing plugin memory.
	CallbackFault   = 10,
	/// The call did not come from the UI thread.
	/// @since 0.6.0
	WrongThread     = 11,
	/// The game refused the operation in its current state.
	/// @since 0.6.0
	Refused         = 12,
	/// The plugin reached a limit for this operation.
	/// @since 0.6.0
	LimitReached    = 13,
};

/// Describes the lifetime of a registration. D2RLoader reports the panel's state in PanelInfo.
/// @origin d2rloader
/// @since 0.2.0
enum class RegistrationState : uint32_t {
	/// No registration state is specified. A successful getPanelInfo does not report this value.
	Unknown = 0,
	/// The plugin registered the panel during load. D2RLoader has not yet made the registration active.
	Staged  = 1,
	/// D2RLoader made the registration active after plugin load. The panel can still be closed.
	Active  = 2,
	/// D2RLoader is removing the registration or closing its owner.
	Closing = 3,
};

/// Describes whether a panel is open. D2RLoader derives this state from the native widget and reports it in PanelInfo.
/// @origin d2rloader
/// @since 0.2.0
enum class PresentationState : uint32_t {
	/// The native widget is visible but inactive, or active but hidden.
	Unknown = 0,
	/// The panel is staged, has no cached widget, or has a widget that is both hidden and inactive.
	Closed  = 1,
	/// The native widget is both visible and active.
	Open    = 2,
};

/// Selects optional panel behavior. The plugin sets these bits in PanelRegistration.
/// @origin d2rloader
/// @since 0.2.0
enum class PanelFlags : uint32_t {
	/// Uses no optional panel behavior.
	None             = 0,
	/// Lets an unhandled Escape key press close an open panel.
	CloseOnEscape    = 0x00000001U,
	/// Puts the plugin panel on the left and the stock player inventory on the right during gameplay.
	/// Opening the panel closes incompatible stock compositions as the native UI switcher does.
	/// When the panel closes, D2RLoader closes the inventory if it opened it for the panel.
	/// Otherwise the inventory stays open.
	GameplayLeftSlot = 0x00000002U,
	/// Suppresses plugin actions and D2R hotkeys while an input text box in this open panel has focus.
	/// @since 0.4.0
	TextEntry        = 0x00000004U,
};

/// Selects the input layouts that can include a child layout. The plugin sets these bits in ChildLayoutRegistration.
/// Do not combine KeyboardMouseOnly and ControllerOnly.
/// @origin d2rloader
/// @since 0.2.0
enum class ChildLayoutFlags : uint32_t {
	/// Allows the child in both keyboard and mouse layouts and controller layouts.
	None              = 0,
	/// Allows the child only in layouts for keyboard and mouse.
	KeyboardMouseOnly = 0x00000001U,
	/// Allows the child only in controller layouts.
	ControllerOnly    = 0x00000002U,
};

/// Identifies a stock panel. These values are independent of native panel IDs.
/// @origin d2rloader
/// @since 0.2.0
enum class StockPanel : uint32_t {
	/// Selects no stock panel. registerChildLayout rejects this value.
	Unknown           = 0,
	/// Selects the stock player inventory as the parent of the child layout.
	PlayerInventory   = 1,
	/// The character sheet.
	/// @since 0.6.0
	CharacterSheet    = 2,
	/// The skill tree.
	/// @since 0.6.0
	SkillTree         = 3,
	/// The stash.
	/// @since 0.6.0
	Stash             = 4,
	/// The hireling inventory.
	/// @since 0.6.0
	HirelingInventory = 5,
	/// The vendor inventory.
	/// @since 0.6.0
	Vendor            = 6,
	/// The quest log.
	/// @since 0.6.0
	QuestLog          = 7,
	/// The waypoint list.
	/// @since 0.6.0
	Waypoints         = 8,
	/// The party panel.
	/// @since 0.6.0
	Party             = 9,
	/// The player trade panel.
	/// @since 0.6.0
	Trade             = 10,
	/// The Horadric Cube.
	/// @since 0.6.0
	HoradricCube      = 11,
	/// The automap. It does not accept a child layout.
	/// @since 0.6.0
	Automap           = 12,
	/// The item imbue panel.
	/// @since 0.6.0
	Imbue             = 13,
	/// The Scroll of Inifuss panel.
	/// @since 0.6.0
	ScrollOfInifuss   = 14,
	/// The pause menu.
	/// @since 0.6.0
	PauseMenu         = 15,
};

/// Identifies the part of the client UI that is running.
/// @origin d2rloader
/// @since 0.6.0
enum class UiMode : uint32_t {
	/// No mode has been identified.
	Unknown = 0,
	/// The client is in the menus.
	Menus   = 1,
	/// The client is in a game.
	Game    = 2,
};

inline constexpr uint32_t UiChatOpen           = 1U << 0;
inline constexpr uint32_t UiTextEntryActive    = 1U << 1;
inline constexpr uint32_t UiNpcDialogOpen      = 1U << 2;
inline constexpr uint32_t UiPauseMenuOpen      = 1U << 3;
inline constexpr uint32_t UiBlocksWorldActions = 1U << 4;
inline constexpr uint32_t UiControllerInput    = 1U << 5;

/// Holds a copy of the client UI state. D2RLoader fills it at each UI update.
/// @origin d2rloader
/// @since 0.6.0
struct UiState {
	/// Set this to the available size in bytes. D2RLoader replaces it with the size written.
	uint32_t structSize;
	/// UiChatOpen means the chat input box is open.
	/// UiTextEntryActive: A text box of the game takes the keys, for example the in-game chat box or a focused text box.
	/// A plugin must not treat a key as a hotkey while this flag is set.
	/// UiNpcDialogOpen means the NPC dialog panel is open, also while it shows a confirmation such as a repair.
	/// UiPauseMenuOpen means the pause menu is open. UiBlocksWorldActions is the game's own check that stops world actions
	/// such as clicks or skills (in the stock game: the pause menu or the loot filter options are open). A pointer over a
	/// panel does not set it. UiControllerInput means the controller is the active input method.
	uint32_t flags;
	/// The current UI mode.
	UiMode   mode;
	uint32_t reserved;
	/// Bit 1 shifted left by the corresponding StockPanel value for each open stock panel.
	uint64_t openStockPanels;
	/// Increases by one each time D2RLoader publishes a different UI state.
	uint64_t sequence;
};

/// Identifies the stash or vendor view that D2RLoader reports.
/// @origin d2rloader
/// @since 0.6.0
enum class ContainerKind : uint32_t {
	/// No stash or vendor is open.
	None          = 0,
	/// The personal stash is selected.
	PersonalStash = 1,
	/// A shared stash tab is selected.
	SharedStash   = 2,
	/// Advanced Stash is selected.
	AdvancedStash = 3,
	/// The vendor inventory is open.
	Vendor        = 4,
};

/// Holds the selected stash or vendor view. D2RLoader fills it.
/// @origin d2rloader
/// @since 0.6.0
struct ContainerView {
	/// Set this to the available size in bytes. D2RLoader replaces it with the size written.
	uint32_t      structSize;
	/// The kind of container selected, or None.
	ContainerKind kind;
	/// The selected stash or vendor tab index, starting at zero.
	uint32_t      tab;
	/// The selected stash page index, starting at zero. Zero if the view has no pages.
	uint32_t      page;
	/// The Advanced Stash category index, starting at zero. Zero in other views.
	uint32_t      category;
	uint32_t      reserved;
	/// The vendor unit for Vendor. Otherwise, InvalidUnitHandle.
	UnitHandle    vendor;
};

/// Identifies the change that caused a UI state notice.
/// @origin d2rloader
/// @since 0.6.0
enum class UiChange : uint32_t {
	/// A stock or plugin panel opened.
	PanelOpened      = 1,
	/// A stock or plugin panel closed.
	PanelClosed      = 2,
	/// The stash or vendor view changed.
	ContainerChanged = 3,
};

/// Describes one UI change. D2RLoader fills it. The event and its pointers are valid only during the callback.
/// @origin d2rloader
/// @since 0.6.0
struct UiStateEvent {
	/// The number of bytes D2RLoader wrote.
	uint32_t             structSize;
	/// The change that caused this notice.
	UiChange             change;
	/// The stock panel that changed. Unknown for a plugin panel or a container change.
	StockPanel           stockPanel;
	uint32_t             reserved;
	/// The full name of a plugin panel, in the form <plugin-id>/<localId>. Null for other changes.
	const char*          pluginPanelName;
	/// The published UI state after the change.
	const UiState*       state;
	/// The container view after the change.
	const ContainerView* container;
};

/// Receives a panel or container change at the client UI update.
/// @param context The context of the plugin that registered the listener.
/// @param event The change. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using UiStateCallback = void(__cdecl*)(const PluginContext* context, const UiStateEvent* event, void* userData) noexcept;

/// Describes a UI state listener that the plugin registers. D2RLoader copies it before the call returns.
/// @origin d2rloader
/// @since 0.6.0
struct UiStateListener {
	/// Set this to UiStateListenerSize.
	uint32_t        structSize;
	/// Set this to zero.
	uint32_t        flags;
	/// Higher values run first. Equal values use plugin load order, then registration order.
	int32_t         priority;
	uint32_t        reserved;
	/// The function that receives each change.
	UiStateCallback callback;
	/// The pointer to pass to the callback.
	void*           userData;
};

/// Identifies a registered UI state listener. Zero identifies no registration.
/// @origin d2rloader
/// @since 0.6.0
using UiStateListenerHandle = uint64_t;

inline constexpr uint32_t AnyNpc = 0xFFFFFFFFU;

/// Identifies the NPC whose menu entry the player selected. D2RLoader fills it for the callback.
/// @origin d2rloader
/// @since 0.6.0
struct NpcMenuEvent {
	/// The number of bytes D2RLoader wrote.
	uint32_t   structSize;
	/// The MonStats row of the NPC.
	uint32_t   npcClassId;
	/// The handle of the NPC.
	UnitHandle npc;
};

/// Receives a selection of the plugin's NPC menu entry by mouse or controller.
/// @param context The context of the plugin that registered the entry.
/// @param event The selection. It is valid only during the call.
/// @param userData The pointer supplied at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using NpcMenuCallback = void(__cdecl*)(const PluginContext* context, const NpcMenuEvent* event, void* userData) noexcept;

/// Describes a menu entry that the plugin registers. The NPC menu has at most ten rows: the NPC name, the stock entries,
/// the plugin entries, and the cancel entry last.
/// @origin d2rloader
/// @since 0.6.0
struct NpcMenuEntryRegistration {
	/// Set this to NpcMenuEntryRegistrationSize.
	uint32_t        structSize;
	/// Set this to zero.
	uint32_t        flags;
	/// Higher values appear first. Equal values use plugin load order, then registration order.
	int32_t         priority;
	uint32_t        reserved;
	/// The MonStats row of the NPC, or AnyNpc to match any NPC.
	uint32_t        npcClassId;
	uint32_t        reserved2;
	/// The localized label. Use the same key format as ControllerRouteRegistration::localizedLabelKey.
	/// D2RLoader copies the key before registration returns.
	const char*     labelKey;
	/// The function to call when the player selects the entry.
	NpcMenuCallback callback;
	/// The pointer to pass to the callback.
	void*           userData;
};

/// Identifies a registered NPC menu entry. Zero identifies no registration.
/// @origin d2rloader
/// @since 0.6.0
using NpcMenuEntryHandle = uint64_t;

inline constexpr uint32_t UiStateSize                          = sizeof(UiState);
inline constexpr uint32_t UiStateRequiredSize                  = UiStateSize;
inline constexpr uint32_t ContainerViewSize                    = sizeof(ContainerView);
inline constexpr uint32_t ContainerViewRequiredSize            = ContainerViewSize;
inline constexpr uint32_t UiStateEventSize                     = sizeof(UiStateEvent);
inline constexpr uint32_t UiStateEventRequiredSize             = UiStateEventSize;
inline constexpr uint32_t UiStateListenerSize                  = sizeof(UiStateListener);
inline constexpr uint32_t UiStateListenerRequiredSize          = UiStateListenerSize;
inline constexpr uint32_t NpcMenuEventSize                     = sizeof(NpcMenuEvent);
inline constexpr uint32_t NpcMenuEventRequiredSize             = NpcMenuEventSize;
inline constexpr uint32_t NpcMenuEntryRegistrationSize         = sizeof(NpcMenuEntryRegistration);
inline constexpr uint32_t NpcMenuEntryRegistrationRequiredSize = NpcMenuEntryRegistrationSize;

static_assert(offsetof(UiState, structSize) == 0 && offsetof(UiState, flags) == 4 && offsetof(UiState, mode) == 8);
static_assert(offsetof(UiState, reserved) == 12 && offsetof(UiState, openStockPanels) == 16 && offsetof(UiState, sequence) == 24 && sizeof(UiState) == 32);
static_assert(offsetof(ContainerView, structSize) == 0 && offsetof(ContainerView, kind) == 4 && offsetof(ContainerView, tab) == 8);
static_assert(offsetof(ContainerView, page) == 12 && offsetof(ContainerView, category) == 16 && offsetof(ContainerView, reserved) == 20);
static_assert(offsetof(ContainerView, vendor) == 24 && sizeof(ContainerView) == 32);
static_assert(offsetof(UiStateEvent, structSize) == 0 && offsetof(UiStateEvent, change) == 4 && offsetof(UiStateEvent, stockPanel) == 8);
static_assert(offsetof(UiStateEvent, reserved) == 12 && offsetof(UiStateEvent, pluginPanelName) == 16);
static_assert(offsetof(UiStateEvent, state) == 24 && offsetof(UiStateEvent, container) == 32 && sizeof(UiStateEvent) == 40);
static_assert(offsetof(UiStateListener, structSize) == 0 && offsetof(UiStateListener, flags) == 4 && offsetof(UiStateListener, priority) == 8);
static_assert(offsetof(UiStateListener, reserved) == 12 && offsetof(UiStateListener, callback) == 16 && offsetof(UiStateListener, userData) == 24 && sizeof(UiStateListener) == 32);
static_assert(offsetof(NpcMenuEvent, structSize) == 0 && offsetof(NpcMenuEvent, npcClassId) == 4 && offsetof(NpcMenuEvent, npc) == 8 && sizeof(NpcMenuEvent) == 16);
static_assert(offsetof(NpcMenuEntryRegistration, structSize) == 0 && offsetof(NpcMenuEntryRegistration, flags) == 4 && offsetof(NpcMenuEntryRegistration, priority) == 8);
static_assert(offsetof(NpcMenuEntryRegistration, reserved) == 12 && offsetof(NpcMenuEntryRegistration, npcClassId) == 16 && offsetof(NpcMenuEntryRegistration, reserved2) == 20);
static_assert(offsetof(NpcMenuEntryRegistration, labelKey) == 24 && offsetof(NpcMenuEntryRegistration, callback) == 32);
static_assert(offsetof(NpcMenuEntryRegistration, userData) == 40 && sizeof(NpcMenuEntryRegistration) == 48);

/// Selects how a controller route presents its panel. The plugin sets these bits in ControllerRouteRegistration.
/// @origin d2rloader
/// @since 0.2.0
enum class ControllerRouteFlags : uint32_t {
	/// Opens and focuses only the plugin panel. The panel cannot use GameplayLeftSlot.
	None                    = 0,
	/// Uses the two-panel controller display. Set GameplayLeftSlot on the registered panel to put it on the left
	/// and open stock player inventory as its separate companion on the right.
	/// D2RLoader closes that companion when the route closes, as it does for the stock hireling inventory tab.
	PairWithPlayerInventory = 0x00000001U,
};

/// Selects the stock controller tab that a route tab follows. The plugin supplies this value in ControllerRouteRegistration.
/// Routes do not change the stock tab order. Pause stays the last stock tab in the stock layout.
/// @origin d2rloader
/// @since 0.2.0
enum class ControllerRoutePlacement : uint32_t {
	/// Selects no stock tab. registerControllerRoute rejects this value.
	Unknown                = 0,
	/// Inserts the route tab after the player inventory tab.
	AfterPlayerInventory   = 1,
	/// Inserts the route tab after the party tab.
	/// @since 0.5.0
	AfterParty             = 2,
	/// Inserts the route tab after the quest log tab.
	/// @since 0.5.0
	AfterQuestLog          = 3,
	/// Inserts the route tab after the character tab.
	/// @since 0.5.0
	AfterCharacter         = 4,
	/// Inserts the route tab after the skill tree tab.
	/// @since 0.5.0
	AfterSkillTree         = 5,
	/// Inserts the route tab after the hireling inventory tab.
	/// @since 0.5.0
	AfterHirelingInventory = 6,
};

constexpr auto FlagsValue(PanelFlags flags) noexcept -> uint32_t {
	return static_cast<uint32_t>(flags);
}

constexpr auto operator |(PanelFlags lhs, PanelFlags rhs) noexcept -> PanelFlags {
	return static_cast<PanelFlags>(FlagsValue(lhs) | FlagsValue(rhs));
}

constexpr auto operator &(PanelFlags lhs, PanelFlags rhs) noexcept -> PanelFlags {
	return static_cast<PanelFlags>(FlagsValue(lhs) & FlagsValue(rhs));
}

constexpr auto HasFlag(PanelFlags flags, PanelFlags flag) noexcept -> bool {
	return FlagsValue(flags & flag) != 0;
}

constexpr auto FlagsValue(ChildLayoutFlags flags) noexcept -> uint32_t {
	return static_cast<uint32_t>(flags);
}

constexpr auto operator |(ChildLayoutFlags lhs, ChildLayoutFlags rhs) noexcept -> ChildLayoutFlags {
	return static_cast<ChildLayoutFlags>(FlagsValue(lhs) | FlagsValue(rhs));
}

constexpr auto operator &(ChildLayoutFlags lhs, ChildLayoutFlags rhs) noexcept -> ChildLayoutFlags {
	return static_cast<ChildLayoutFlags>(FlagsValue(lhs) & FlagsValue(rhs));
}

constexpr auto HasFlag(ChildLayoutFlags flags, ChildLayoutFlags flag) noexcept -> bool {
	return FlagsValue(flags & flag) != 0;
}

constexpr auto FlagsValue(ControllerRouteFlags flags) noexcept -> uint32_t {
	return static_cast<uint32_t>(flags);
}

constexpr auto operator |(ControllerRouteFlags lhs, ControllerRouteFlags rhs) noexcept -> ControllerRouteFlags {
	return static_cast<ControllerRouteFlags>(FlagsValue(lhs) | FlagsValue(rhs));
}

constexpr auto operator &(ControllerRouteFlags lhs, ControllerRouteFlags rhs) noexcept -> ControllerRouteFlags {
	return static_cast<ControllerRouteFlags>(FlagsValue(lhs) & FlagsValue(rhs));
}

constexpr auto HasFlag(ControllerRouteFlags flags, ControllerRouteFlags flag) noexcept -> bool {
	return FlagsValue(flags & flag) != 0;
}

/// Describes a panel that the plugin registers from D2RLoaderLoadPlugin.
///
/// The layout root must be a Panel or a derived panel type. Its name must be exactly <plugin-id>/<localId>.
/// A generic Widget root is valid in a layout resource, but D2RLoader cannot open it as a panel.
/// @origin d2rloader
/// @since 0.2.0
struct PanelRegistration {
	/// The size of this structure in bytes. Set it to PanelRegistrationSize.
	uint32_t    structSize;
	/// The PanelFlags bits that control how the panel opens, closes, and handles text entry. Use None for no options.
	PanelFlags  flags;
	/// The plugin-local ID, as a null-terminated string of 1 to 64 ASCII letters, digits, hyphens, or underscores.
	/// Do not include a slash. D2RLoader copies the ID before registerPanel returns.
	const char* localId;
};

/// Holds information about a panel registration. The plugin supplies the size and D2RLoader fills the structure.
/// The panel and its handle remain owned by D2RLoader.
/// @origin d2rloader
/// @since 0.2.0
struct PanelInfo {
	/// The available size in bytes. Set it to PanelInfoSize. D2RLoader reports the number of bytes it wrote here.
	uint32_t           structSize;
	/// The PanelFlags bits from the panel registration.
	PanelFlags         flags;
	/// The handle that D2RLoader assigned to this panel registration.
	RegistrationHandle handle;
	/// The generation number of the plugin instance that owns this registration.
	uint64_t           ownerGeneration;
	/// The stage of the registration's lifetime, separate from whether the panel is open.
	RegistrationState  registrationState;
	/// The state of the panel widget. D2RLoader reports Closed for a staged panel.
	PresentationState  presentationState;
	/// Reserved. D2RLoader writes zero if this field fits in the output.
	uint32_t           reserved;
};

/// Describes a binding from an InventoryGridWidget child to a registered player page.
/// The plugin fills this structure during load, while both registrations are staged.
///
/// D2RLoader applies the binding whenever the panel opens. D2RLoader still owns the panel, page, and native widget.
/// @origin d2rloader
/// @since 0.2.0
struct PlayerPageGridBinding {
	/// The size of this structure in bytes. Set it to PlayerPageGridBindingSize.
	uint32_t                          structSize;
	/// Binding options. Set this field to zero.
	uint32_t                          flags;
	/// The handle of the panel that contains the grid. It must belong to the calling plugin.
	RegistrationHandle                panel;
	/// The handle of the player page to show in the grid. It must belong to the calling plugin.
	Inventory::PageRegistrationHandle page;
	/// The exact name of a direct InventoryGridWidget child, as a null-terminated string of 1 to 64 printable
	/// ASCII characters. D2RLoader copies the name before bindPlayerPageGrid returns.
	const char*                       childName;
};

/// Describes a widget layout that the plugin registers during load.
/// D2RLoader adds it as a child of the selected stock panel.
/// @origin d2rloader
/// @since 0.2.0
struct ChildLayoutRegistration {
	/// The size of this structure in bytes. Set it to ChildLayoutRegistrationSize.
	uint32_t         structSize;
	/// The input layouts that can include the child. Use None for both or select only one input layout.
	ChildLayoutFlags flags;
	/// The parent stock panel. See registerChildLayout for the supported panels.
	StockPanel       stockPanel;
	/// Reserved. Set this field to zero.
	uint32_t         reserved;
	/// The layout ID, with the same naming rules as PanelRegistration::localId. Do not reuse a panel or child layout ID.
	/// The child layout's root name must be <plugin-id>/<localId>.
	/// D2RLoader copies the ID before registerChildLayout returns.
	const char*      localId;
};

/// Describes a controller UI switcher tab that the plugin registers during load.
///
/// Each plugin can register up to eight routes. All plugins together can register up to 64 routes.
/// @origin d2rloader
/// @since 0.2.0
struct ControllerRouteRegistration {
	/// The size of this structure in bytes. Set it to ControllerRouteRegistrationSize.
	uint32_t                 structSize;
	/// The controller panel display to use. Select None for a standalone panel
	/// or PairWithPlayerInventory for the paired display.
	ControllerRouteFlags     flags;
	/// The handle of the panel to open. It must belong to the calling plugin and still be staged.
	RegistrationHandle       panel;
	/// The stock tab that this route follows. Routes at the same placement keep their registration order during plugin load.
	/// If a mod layout omits that stock tab, the route has no tab.
	ControllerRoutePlacement placement;
	/// Reserved. Set this field to zero.
	uint32_t                 reserved;
	/// The null-terminated localization key used for the label. Start with an at sign and include at least
	/// one character after it. Use at most 255 printable ASCII characters, including the at sign, with no spaces.
	/// D2RLoader copies the key during the call.
	/// A key without a namespace uses the namespace of the calling plugin.
	const char*              localizedLabelKey;
};

inline constexpr uint32_t PanelRegistrationSize                   = static_cast<uint32_t>(sizeof(PanelRegistration));
inline constexpr uint32_t PanelRegistrationLocalIdFieldEnd        = static_cast<uint32_t>(offsetof(PanelRegistration, localId) + sizeof(const char*));
inline constexpr uint32_t PanelRegistrationRequiredSize           = PanelRegistrationLocalIdFieldEnd;
inline constexpr uint32_t PanelInfoSize                           = static_cast<uint32_t>(sizeof(PanelInfo));
inline constexpr uint32_t PanelInfoHandleFieldEnd                 = static_cast<uint32_t>(offsetof(PanelInfo, handle) + sizeof(RegistrationHandle));
inline constexpr uint32_t PanelInfoOwnerGenerationFieldEnd        = static_cast<uint32_t>(offsetof(PanelInfo, ownerGeneration) + sizeof(uint64_t));
inline constexpr uint32_t PanelInfoRegistrationStateFieldEnd      = static_cast<uint32_t>(offsetof(PanelInfo, registrationState) + sizeof(RegistrationState));
inline constexpr uint32_t PanelInfoPresentationStateFieldEnd      = static_cast<uint32_t>(offsetof(PanelInfo, presentationState) + sizeof(PresentationState));
inline constexpr uint32_t PanelInfoRequiredSize                   = PanelInfoPresentationStateFieldEnd;
inline constexpr uint32_t PlayerPageGridBindingSize               = static_cast<uint32_t>(sizeof(PlayerPageGridBinding));
inline constexpr uint32_t PlayerPageGridBindingRequiredSize       = static_cast<uint32_t>(offsetof(PlayerPageGridBinding, childName) + sizeof(const char*));
inline constexpr uint32_t ChildLayoutRegistrationSize             = static_cast<uint32_t>(sizeof(ChildLayoutRegistration));
inline constexpr uint32_t ChildLayoutRegistrationRequiredSize     = static_cast<uint32_t>(offsetof(ChildLayoutRegistration, localId) + sizeof(const char*));
inline constexpr uint32_t ControllerRouteRegistrationSize         = static_cast<uint32_t>(sizeof(ControllerRouteRegistration));
inline constexpr uint32_t ControllerRouteRegistrationRequiredSize = static_cast<uint32_t>(offsetof(ControllerRouteRegistration, localizedLabelKey) + sizeof(const char*));

inline auto HasPanelRegistrationField(const PanelRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

inline auto HasPanelInfoField(const PanelInfo* info, uint32_t fieldEndOffset) noexcept -> bool {
	return info != nullptr && info->structSize >= fieldEndOffset;
}

inline auto HasPlayerPageGridBindingField(const PlayerPageGridBinding* binding, uint32_t fieldEndOffset) noexcept -> bool {
	return binding != nullptr && binding->structSize >= fieldEndOffset;
}

inline auto HasChildLayoutRegistrationField(const ChildLayoutRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

inline auto HasControllerRouteRegistrationField(const ControllerRouteRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

using RegisterPanelFn             = Result(__cdecl*)(const PluginContext* context, const PanelRegistration* registration, RegistrationHandle* handle) noexcept;
// Unregister closes the panel and removes its registration. D2R may keep the
// widget in its internal cache. Registering again is not a layout hot reload;
// restart the game before testing changed panel JSON.
using UnregisterPanelFn           = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle) noexcept;
using GetPanelInfoFn              = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle, PanelInfo* info) noexcept;
using OpenPanelFn                 = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle) noexcept;
using ClosePanelFn                = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle) noexcept;
using TogglePanelFn               = Result(__cdecl*)(const PluginContext* context, RegistrationHandle handle) noexcept;
using BindPlayerPageGridFn        = Result(__cdecl*)(const PluginContext* context, const PlayerPageGridBinding* binding) noexcept;
using RegisterChildLayoutFn       = Result(__cdecl*)(const PluginContext* context, const ChildLayoutRegistration* registration, ChildLayoutHandle* handle) noexcept;
using UnregisterChildLayoutFn     = Result(__cdecl*)(const PluginContext* context, ChildLayoutHandle handle) noexcept;
using RegisterControllerRouteFn   = Result(__cdecl*)(const PluginContext* context, const ControllerRouteRegistration* registration, ControllerRouteHandle* handle) noexcept;
using UnregisterControllerRouteFn = Result(__cdecl*)(const PluginContext* context, ControllerRouteHandle handle) noexcept;
using GetUiStateFn                = Result(__cdecl*)(const PluginContext* context, UiState* state) noexcept;
using GetContainerViewFn          = Result(__cdecl*)(const PluginContext* context, ContainerView* view) noexcept;
using RegisterUiStateListenerFn   = Result(__cdecl*)(const PluginContext* context, const UiStateListener* listener, UiStateListenerHandle* handle) noexcept;
using UnregisterUiStateListenerFn = Result(__cdecl*)(const PluginContext* context, UiStateListenerHandle handle) noexcept;
using OpenStockPanelFn            = Result(__cdecl*)(const PluginContext* context, StockPanel panel) noexcept;
using CloseStockPanelFn           = Result(__cdecl*)(const PluginContext* context, StockPanel panel) noexcept;
using RegisterNpcMenuEntryFn      = Result(__cdecl*)(const PluginContext* context, const NpcMenuEntryRegistration* registration, NpcMenuEntryHandle* handle) noexcept;
using UnregisterNpcMenuEntryFn    = Result(__cdecl*)(const PluginContext* context, NpcMenuEntryHandle handle) noexcept;

// Active operations run on the captured panel/UI thread. Busy means the caller
// is on the wrong thread, the registration is staged or closing, or D2R did not
// reach the requested visible and active state. Unavailable means the root UI
// is absent, native UI access or allocation failed, or the plugin reached the
// 64-panel limit. Open and toggle return NotFound when the JSON is missing,
// invalid, not rooted at a Panel, named incorrectly, or otherwise cannot load.

static_assert(sizeof(RegistrationHandle) == sizeof(uint64_t));
static_assert(sizeof(ChildLayoutHandle) == sizeof(uint64_t));
static_assert(sizeof(ControllerRouteHandle) == sizeof(uint64_t));
static_assert(sizeof(Result) == sizeof(uint32_t));
static_assert(sizeof(RegistrationState) == sizeof(uint32_t));
static_assert(sizeof(PresentationState) == sizeof(uint32_t));
static_assert(sizeof(PanelFlags) == sizeof(uint32_t));
static_assert(sizeof(ChildLayoutFlags) == sizeof(uint32_t));
static_assert(sizeof(StockPanel) == sizeof(uint32_t));
static_assert(sizeof(ControllerRouteFlags) == sizeof(uint32_t));
static_assert(sizeof(ControllerRoutePlacement) == sizeof(uint32_t));
static_assert(std::is_standard_layout_v<PanelRegistration>);
static_assert(std::is_trivially_copyable_v<PanelRegistration>);
static_assert(std::is_standard_layout_v<PanelInfo>);
static_assert(std::is_trivially_copyable_v<PanelInfo>);
static_assert(std::is_standard_layout_v<PlayerPageGridBinding>);
static_assert(std::is_trivially_copyable_v<PlayerPageGridBinding>);
static_assert(std::is_standard_layout_v<ChildLayoutRegistration>);
static_assert(std::is_trivially_copyable_v<ChildLayoutRegistration>);
static_assert(std::is_standard_layout_v<ControllerRouteRegistration>);
static_assert(std::is_trivially_copyable_v<ControllerRouteRegistration>);
static_assert(offsetof(PanelRegistration, structSize) == 0);
static_assert(offsetof(PanelRegistration, flags) == 4);
static_assert(offsetof(PanelRegistration, localId) == 8);
static_assert(PanelRegistrationLocalIdFieldEnd == 16);
static_assert(PanelRegistrationRequiredSize == 16);
static_assert(sizeof(PanelRegistration) == 16);
static_assert(offsetof(PanelInfo, structSize) == 0);
static_assert(offsetof(PanelInfo, flags) == 4);
static_assert(offsetof(PanelInfo, handle) == 8);
static_assert(offsetof(PanelInfo, ownerGeneration) == 16);
static_assert(offsetof(PanelInfo, registrationState) == 24);
static_assert(offsetof(PanelInfo, presentationState) == 28);
static_assert(offsetof(PanelInfo, reserved) == 32);
static_assert(PanelInfoHandleFieldEnd == 16);
static_assert(PanelInfoOwnerGenerationFieldEnd == 24);
static_assert(PanelInfoRegistrationStateFieldEnd == 28);
static_assert(PanelInfoPresentationStateFieldEnd == 32);
static_assert(PanelInfoRequiredSize == 32);
static_assert(sizeof(PanelInfo) == 40);
static_assert(offsetof(PlayerPageGridBinding, structSize) == 0);
static_assert(offsetof(PlayerPageGridBinding, flags) == 4);
static_assert(offsetof(PlayerPageGridBinding, panel) == 8);
static_assert(offsetof(PlayerPageGridBinding, page) == 16);
static_assert(offsetof(PlayerPageGridBinding, childName) == 24);
static_assert(PlayerPageGridBindingRequiredSize == 32);
static_assert(sizeof(PlayerPageGridBinding) == 32);
static_assert(offsetof(ChildLayoutRegistration, structSize) == 0);
static_assert(offsetof(ChildLayoutRegistration, flags) == 4);
static_assert(offsetof(ChildLayoutRegistration, stockPanel) == 8);
static_assert(offsetof(ChildLayoutRegistration, reserved) == 12);
static_assert(offsetof(ChildLayoutRegistration, localId) == 16);
static_assert(ChildLayoutRegistrationRequiredSize == 24);
static_assert(sizeof(ChildLayoutRegistration) == 24);
static_assert(offsetof(ControllerRouteRegistration, structSize) == 0);
static_assert(offsetof(ControllerRouteRegistration, flags) == 4);
static_assert(offsetof(ControllerRouteRegistration, panel) == 8);
static_assert(offsetof(ControllerRouteRegistration, placement) == 16);
static_assert(offsetof(ControllerRouteRegistration, reserved) == 20);
static_assert(offsetof(ControllerRouteRegistration, localizedLabelKey) == 24);
static_assert(ControllerRouteRegistrationRequiredSize == 32);
static_assert(sizeof(ControllerRouteRegistration) == 32);

}

struct PanelService {
	static constexpr ServiceId Id         = ServiceId::Panel;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t serviceSize;
	uint32_t serviceVersion;

	/// Registers a panel by its plugin-local name and writes its handle. This call does not open the panel.
	///
	/// Use the same thread for all panel and child layout registrations of this plugin. If the service has already
	/// recorded a panel thread, use that thread.
	///
	/// D2RLoader copies localId and joins the plugin ID and localId with a slash to form the logical name.
	/// For plugin charm-inv and local ID CharmInvPanel, use data/global/ui/layouts/charm-inv/CharmInvPanelhd.json.
	/// The root must be a Panel or a derived panel type. Its name must match the logical name exactly.
	/// CloseOnEscape lets Escape close the panel. GameplayLeftSlot puts the panel beside player inventory
	/// and closes incompatible panels. If D2RLoader opened the inventory, it closes it with the panel.
	/// TextEntry suppresses plugin actions and D2R hotkeys while an input text box in the panel has focus.
	/// @param context The plugin context.
	/// @param registration The descriptor. Set structSize to PanelRegistrationSize. localId is a null-terminated string
	/// of 1 to 64 ASCII letters, digits, hyphens, or underscores.
	/// @param handle Receives the handle. D2RLoader first sets it to InvalidHandle.
	/// @retval Success handle contains the staged panel registration.
	/// @retval Conflict This plugin already uses localId for a panel or child layout.
	/// @retval Unsupported flags contains unsupported bits.
	/// @retval InvalidArgument registration or handle is null, structSize is too small, or localId is invalid.
	/// @retval Busy The plugin is active, its ID is missing, or the call came from the wrong thread.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable The plugin has 64 panel registrations, or an exception prevented registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading the descriptor or writing the handle.
	/// @side client
	/// @thread ui
	/// @when load
	/// @since 0.2.0
	Panels::RegisterPanelFn registerPanel;

	/// Closes a panel and removes its registration. Remove any routes for the panel first.
	///
	/// While the registration is staged, call from the thread that registered it. After that, use the thread
	/// D2RLoader recorded when it first made panel registrations active. D2RLoader also removes registrations
	/// when the plugin unloads. D2R may keep the widget in its cache. Restart D2R to test changes to the layout JSON.
	/// @param context The plugin context.
	/// @param handle The panel registration owned by this plugin.
	/// @retval Success D2RLoader removed the registration.
	/// @retval Conflict A controller route still refers to the panel.
	/// @retval StaleHandle The registration changed or disappeared during the close.
	/// @retval NotFound No panel registration has this handle.
	/// @retval OwnerMismatch The registration belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval Busy The call came from the wrong thread, or D2R did not reach the closed state.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin for context.
	/// @retval Unavailable The root UI is absent, native UI access failed, or an exception prevented removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.2.0
	Panels::UnregisterPanelFn unregisterPanel;

	/// Reads a panel's registration and presentation states. It does not expose a native widget pointer.
	///
	/// While the registration is staged, call from the thread that registered it. After that, use the thread
	/// D2RLoader recorded when it first made panel registrations active.
	/// A staged panel or a missing widget reports Closed. A widget that is visible without being active,
	/// or active without being visible, reports Unknown.
	/// @param context The plugin context.
	/// @param handle The panel registration owned by this plugin.
	/// @param info The output buffer. Set structSize to PanelInfoSize.
	/// On success, structSize is the number of bytes written.
	/// @retval Success info contains the panel information.
	/// @retval NotFound No panel registration has this handle.
	/// @retval OwnerMismatch The registration belongs to a different plugin.
	/// @retval InvalidArgument context or info is null, handle is InvalidHandle, or info.structSize is too small.
	/// @retval Busy The call came from the wrong thread.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin for context.
	/// @retval Unavailable The root UI is absent for a panel that is no longer staged, or an exception prevented the read.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading or writing info.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.2.0
	Panels::GetPanelInfoFn getPanelInfo;

	/// Opens a registered panel. If the panel has a player page binding, D2RLoader applies it when the panel opens.
	///
	/// The plugin and panel registration must be active. Use the thread D2RLoader recorded when it first made
	/// panel registrations active. D2RLoader tries to close the panel if the binding fails. If the panel stays
	/// open through the native open command and the binding then fails, this call returns the binding error.
	/// @param context The plugin context.
	/// @param handle The panel registration owned by this plugin.
	/// @retval Success The panel is open and any grid binding succeeded.
	/// @retval NotFound The registration is missing, D2R could not find or load the panel, or the page or grid is missing.
	/// @retval Unsupported The local player is a corpse or uses AdvancedStash, or the page number, page dimensions,
	/// or grid cell size cannot be used for the binding.
	/// @retval StaleHandle The panel registration or grid binding changed or disappeared during binding.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerMismatch A different plugin owns the panel or the bound page.
	/// @retval Busy The call came from the wrong thread, the panel or bound page is not active,
	/// or D2R did not reach the open state.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin for context.
	/// @retval Unavailable The root UI, local player, player inventory, or page is unavailable, the character version
	/// is unsupported, native UI access or binding failed, or D2RLoader caught an exception.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Panels::OpenPanelFn openPanel;

	/// Closes a registered panel without removing its registration.
	///
	/// Use the thread D2RLoader recorded when it first made panel registrations active. The registration
	/// must be Active or Closing. A staged panel cannot close, even though the plugin can call while it loads.
	/// @param context The plugin context.
	/// @param handle The panel registration owned by this plugin.
	/// @retval Success The panel is closed or there is no cached widget for it.
	/// @retval NotFound No panel registration has this handle.
	/// @retval OwnerMismatch The registration belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval Busy The call came from the wrong thread, the registration is neither Active nor Closing,
	/// or D2R did not reach the closed state.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin for context.
	/// @retval Unavailable The root UI is absent, native UI access failed, or an exception prevented the close.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.2.0
	Panels::ClosePanelFn closePanel;

	/// Closes an open panel or opens a panel that is not open.
	///
	/// The plugin and panel registration must be active. Use the thread D2RLoader recorded when it first made
	/// panel registrations active. D2RLoader tries to close the panel if the binding fails. If the panel stays
	/// open through the native toggle command and the binding then fails, this call returns the binding error.
	/// @param context The plugin context.
	/// @param handle The panel registration owned by this plugin.
	/// @retval Success The panel reached the requested state and any grid binding succeeded.
	/// @retval NotFound The registration is missing, D2R could not find or load the panel, or the page or grid is missing.
	/// @retval Unsupported The local player is a corpse or uses AdvancedStash, or the page number, page dimensions,
	/// or grid cell size cannot be used for the binding.
	/// @retval StaleHandle The panel registration or grid binding changed or disappeared during binding.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerMismatch A different plugin owns the panel or the bound page.
	/// @retval Busy The call came from the wrong thread, the panel or bound page is not active,
	/// or D2R did not reach the requested state.
	/// @retval OwnerInactive D2RLoader could not obtain access to an active plugin for context.
	/// @retval Unavailable The root UI, local player, player inventory, or page is unavailable, the character version
	/// is unsupported, native UI access or binding failed, or D2RLoader caught an exception.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.2.0
	Panels::TogglePanelFn togglePanel;

	/// Connects an InventoryGridWidget child of a registered panel to a custom player page.
	///
	/// Each panel accepts one binding. D2RLoader copies childName and applies the binding when the panel opens.
	/// Call on the thread that registered the panel, while both registrations are staged.
	/// Use the exact name of a direct child, for example charm-inv/InventoryGrid. D2RLoader does not expose native pointers.
	/// @param context The plugin context.
	/// @param binding The descriptor. Set structSize to PlayerPageGridBindingSize and flags to zero. Both handles must
	/// belong to this plugin. childName is a null-terminated string of 1 to 64 printable ASCII characters.
	/// @retval Success D2RLoader saved the binding for use when the panel opens.
	/// @retval Conflict The panel already has a binding.
	/// @retval Unsupported flags is not zero.
	/// @retval NotFound The panel or page registration is missing.
	/// @retval OwnerMismatch A different plugin owns the panel or page.
	/// @retval InvalidArgument binding is null, structSize is too small, a handle is invalid, or childName is invalid.
	/// @retval Busy The plugin is active, either registration is not staged, or the call came from the wrong thread.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable An exception prevented D2RLoader from checking the page or saving the binding.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading the descriptor or childName.
	/// @side client
	/// @thread ui
	/// @when load
	/// @since 0.2.0
	Panels::BindPlayerPageGridFn bindPlayerPageGrid;

	/// Registers a plugin layout as a child of a stock panel without replacing the stock layout.
	///
	/// Use the same thread for all panel and child layout registrations of this plugin. If the service has already
	/// recorded a panel thread, use that thread.
	///
	/// For plugin charm-inv and local ID InventoryButton, use data/global/ui/layouts/charm-inv/InventoryButtonhd.json.
	/// The file must be strict JSON with a native widget as its root. An active mod can replace the file.
	/// With no input flag, the child can appear in classic, HD, and controller layouts, including handheld variants.
	/// A controller-only child can use a layout in the controller directory. If the current form has no panel layout or
	/// the mod layout has no placement for the child, the child does not appear.
	/// Supported panels are PlayerInventory, CharacterSheet, SkillTree, Stash, HirelingInventory, Vendor, QuestLog,
	/// Waypoints, Party, Trade, HoradricCube, Imbue, ScrollOfInifuss, and PauseMenu.
	/// @param context The plugin context.
	/// @param registration The descriptor. Set structSize to ChildLayoutRegistrationSize, stockPanel to a supported panel,
	/// and reserved to zero. localId is a null-terminated string of 1 to 64 ASCII letters, digits, hyphens, or underscores.
	/// @param handle Receives the handle. D2RLoader first sets it to InvalidChildLayoutHandle.
	/// @retval Success handle contains the staged child layout registration.
	/// @retval Conflict This plugin already uses localId for a panel or child layout.
	/// @retval Unsupported stockPanel has no supported layout in any form, reserved is not zero, or flags contains unsupported bits
	/// or combines KeyboardMouseOnly with ControllerOnly.
	/// @retval InvalidArgument registration or handle is null, structSize is too small, or localId is invalid.
	/// @retval Busy The plugin is active, its ID is missing, or the call came from the wrong thread.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable The plugin has 64 child layout registrations, or an exception prevented registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading the descriptor or writing the handle.
	/// @side client
	/// @thread ui
	/// @when load
	/// @since 0.2.0
	Panels::RegisterChildLayoutFn registerChildLayout;

	/// Removes a child layout registration from future layout loads. Widgets already loaded stay until D2R reloads
	/// the stock panel or restarts.
	///
	/// While the registration is staged, call from the thread that registered it. After that, use the thread
	/// D2RLoader recorded when it first made panel registrations active.
	/// @param context The plugin context.
	/// @param handle The child layout registration owned by this plugin.
	/// @retval Success D2RLoader removed the registration.
	/// @retval NotFound No child layout registration has this handle.
	/// @retval OwnerMismatch The registration belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidChildLayoutHandle.
	/// @retval Busy The call came from the wrong thread.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin for context.
	/// @retval Unavailable An exception prevented D2RLoader from removing the registration.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.2.0
	Panels::UnregisterChildLayoutFn unregisterChildLayout;

	/// Registers a panel as a tab of the controller UI switcher.
	///
	/// Call on the thread that registered the staged panel. If the service has already recorded a panel thread,
	/// use that thread. Routes with the same placement keep their registration order.
	/// If a mod's layout has no stock tab at that placement, the route has no tab.
	/// PairWithPlayerInventory opens the panel on the left and stock inventory on the right. With flags set to None,
	/// D2RLoader opens and focuses only the plugin panel. That panel cannot use GameplayLeftSlot.
	/// @param context The plugin context.
	/// @param registration The descriptor. Set structSize to ControllerRouteRegistrationSize and reserved to zero.
	/// D2RLoader copies localizedLabelKey. Use a null-terminated key with an initial at sign and at least one character
	/// after it. The key can contain at most 255 ASCII characters, including the at sign, with no spaces or controls.
	/// @param handle Receives the route handle. D2RLoader first sets it to InvalidControllerRouteHandle.
	/// @retval Success handle contains the staged route registration.
	/// @retval NotFound No panel registration has the specified panel handle.
	/// @retval OwnerMismatch The panel belongs to a different plugin.
	/// @retval Unsupported The placement or flag bits are unsupported, or reserved is not zero.
	/// @retval InvalidArgument registration or handle is null, structSize is too small, the panel handle is invalid,
	/// the label key is invalid, or a standalone route uses a GameplayLeftSlot panel.
	/// @retval Busy The plugin is active, the panel is not staged, or the call came from the wrong thread.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable The plugin has 8 routes, all plugins together have 64 routes, or an exception prevented registration.
	/// @retval CallbackFault D2RLoader caught a fault, for example while reading the descriptor or writing the handle.
	/// @side client
	/// @thread ui
	/// @when load
	/// @since 0.2.0
	Panels::RegisterControllerRouteFn registerControllerRoute;

	/// Removes a controller route without unregistering its panel. If the route is no longer staged, this call also
	/// closes the panel. If the route was selected, this call closes the controller UI switcher.
	///
	/// While the route is staged, call from the thread that registered it. After that, use the thread D2RLoader
	/// recorded when it first made panel registrations active.
	/// @param context The plugin context.
	/// @param handle The controller route owned by this plugin.
	/// @retval Success D2RLoader removed the route.
	/// @retval StaleHandle The route changed or disappeared during the close.
	/// @retval NotFound No controller route has this handle.
	/// @retval OwnerMismatch The route belongs to a different plugin.
	/// @retval InvalidArgument context is null or handle is InvalidControllerRouteHandle.
	/// @retval Busy The call came from the wrong thread, or D2R did not reach the closed state.
	/// @retval OwnerInactive D2RLoader could not obtain access to the plugin for context.
	/// @retval Unavailable The root UI is absent, native UI access failed, or an exception prevented removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.2.0
	Panels::UnregisterControllerRouteFn unregisterControllerRoute;

	/// Copies the last published client UI state.
	/// @param context The plugin context.
	/// @param state Receives the copy. Set structSize to UiStateSize.
	/// @retval Success state contains the last copy.
	/// @retval InvalidArgument state is null or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault while accessing plugin memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Panels::GetUiStateFn getUiState;

	/// Reads the selected stash or vendor view.
	/// @param context The plugin context.
	/// @param view Receives the view, with kind None if neither panel is open. Set structSize to ContainerViewSize.
	/// @retval Success view contains the current selection.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument view is null or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Panels::GetContainerViewFn getContainerView;

	/// Registers a listener for changes to stock panels, plugin panels, and the container view.
	/// The listener runs only on the UI thread. Its first notice can come after the next UI update.
	///
	/// D2RLoader removes the listener after three callback faults or when the plugin unloads.
	/// @param context The plugin context.
	/// @param listener The descriptor. Set structSize to UiStateListenerSize and flags and reserved to zero.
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
	Panels::RegisterUiStateListenerFn registerUiStateListener;

	/// Removes a UI state listener that belongs to the calling plugin.
	/// A call from another thread than the UI thread waits until a running notice of the listener returns.
	/// @param context The plugin context.
	/// @param handle The listener handle.
	/// @retval Success The listener was removed.
	/// @retval InvalidArgument The handle is zero.
	/// @retval NotFound The registration no longer exists.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader could not remove the registration.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Panels::UnregisterUiStateListenerFn unregisterUiStateListener;

	/// Opens a stock panel in a game, subject to the game's panel rules.
	/// @param context The plugin context.
	/// @param panel The stock panel to open.
	/// @retval Success The panel is open after the call.
	/// @retval Refused The game did not permit the operation in its current state.
	/// @retval Unsupported The value has no native panel ID.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Panels::OpenStockPanelFn openStockPanel;

	/// Closes a stock panel in a game, subject to the game's panel rules.
	/// @param context The plugin context.
	/// @param panel The stock panel to close.
	/// @retval Success The panel is closed after the call.
	/// @retval Refused The game did not permit the operation in its current state.
	/// @retval Unsupported The value has no native panel ID.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Panels::CloseStockPanelFn closeStockPanel;

	/// Registers a selectable entry in an NPC menu, after the stock entries and before the cancel entry.
	///
	/// Higher priority entries show first. Equal priorities use plugin load order, then registration order. The cancel entry always shows.
	/// If the stock rows fill the menu, no plugin entry shows. A plugin entry that does not fit in the ten rows does not show.
	/// D2RLoader logs the overflow one time for the plugin and the NPC.
	/// D2RLoader removes the registration after three callback faults or when the plugin unloads.
	/// @param context The plugin context.
	/// @param registration The descriptor. Set structSize to NpcMenuEntryRegistrationSize.
	/// @param handle Receives the registration handle.
	/// @retval Success The entry was registered.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument An argument is missing, or the descriptor is invalid.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader could not store the registration.
	/// @retval CallbackFault D2RLoader caught a fault during the call.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Panels::RegisterNpcMenuEntryFn registerNpcMenuEntry;

	/// Removes a registered NPC menu entry that belongs to the calling plugin.
	/// @param context The plugin context.
	/// @param handle The entry handle.
	/// @retval Success The entry was removed.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval InvalidArgument The handle is zero.
	/// @retval NotFound The entry no longer exists.
	/// @retval OwnerMismatch The entry belongs to a different plugin.
	/// @retval OwnerInactive D2RLoader could not obtain access for context.
	/// @retval Unavailable D2RLoader caught an exception while removing the entry.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Panels::UnregisterNpcMenuEntryFn unregisterNpcMenuEntry;
};

inline constexpr uint32_t PanelServiceSize                              = static_cast<uint32_t>(sizeof(PanelService));
inline constexpr uint32_t PanelServiceRegisterPanelFieldEnd             = static_cast<uint32_t>(offsetof(PanelService, registerPanel) + sizeof(Panels::RegisterPanelFn));
inline constexpr uint32_t PanelServiceUnregisterPanelFieldEnd           = static_cast<uint32_t>(offsetof(PanelService, unregisterPanel) + sizeof(Panels::UnregisterPanelFn));
inline constexpr uint32_t PanelServiceGetPanelInfoFieldEnd              = static_cast<uint32_t>(offsetof(PanelService, getPanelInfo) + sizeof(Panels::GetPanelInfoFn));
inline constexpr uint32_t PanelServiceOpenPanelFieldEnd                 = static_cast<uint32_t>(offsetof(PanelService, openPanel) + sizeof(Panels::OpenPanelFn));
inline constexpr uint32_t PanelServiceClosePanelFieldEnd                = static_cast<uint32_t>(offsetof(PanelService, closePanel) + sizeof(Panels::ClosePanelFn));
inline constexpr uint32_t PanelServiceTogglePanelFieldEnd               = static_cast<uint32_t>(offsetof(PanelService, togglePanel) + sizeof(Panels::TogglePanelFn));
inline constexpr uint32_t PanelServiceBindPlayerPageGridFieldEnd        = static_cast<uint32_t>(offsetof(PanelService, bindPlayerPageGrid) + sizeof(Panels::BindPlayerPageGridFn));
inline constexpr uint32_t PanelServiceRegisterChildLayoutFieldEnd       = static_cast<uint32_t>(offsetof(PanelService, registerChildLayout) + sizeof(Panels::RegisterChildLayoutFn));
inline constexpr uint32_t PanelServiceUnregisterChildLayoutFieldEnd     = static_cast<uint32_t>(offsetof(PanelService, unregisterChildLayout) + sizeof(Panels::UnregisterChildLayoutFn));
inline constexpr uint32_t PanelServiceRegisterControllerRouteFieldEnd   = static_cast<uint32_t>(offsetof(PanelService, registerControllerRoute) + sizeof(Panels::RegisterControllerRouteFn));
inline constexpr uint32_t PanelServiceUnregisterControllerRouteFieldEnd = static_cast<uint32_t>(offsetof(PanelService, unregisterControllerRoute) + sizeof(Panels::UnregisterControllerRouteFn));
inline constexpr uint32_t PanelServiceGetUiStateFieldEnd                = static_cast<uint32_t>(offsetof(PanelService, getUiState) + sizeof(Panels::GetUiStateFn));
inline constexpr uint32_t PanelServiceGetContainerViewFieldEnd          = static_cast<uint32_t>(offsetof(PanelService, getContainerView) + sizeof(Panels::GetContainerViewFn));
inline constexpr uint32_t PanelServiceRegisterUiStateListenerFieldEnd   = static_cast<uint32_t>(offsetof(PanelService, registerUiStateListener) + sizeof(Panels::RegisterUiStateListenerFn));
inline constexpr uint32_t PanelServiceUnregisterUiStateListenerFieldEnd = static_cast<uint32_t>(offsetof(PanelService, unregisterUiStateListener) + sizeof(Panels::UnregisterUiStateListenerFn));
inline constexpr uint32_t PanelServiceOpenStockPanelFieldEnd            = static_cast<uint32_t>(offsetof(PanelService, openStockPanel) + sizeof(Panels::OpenStockPanelFn));
inline constexpr uint32_t PanelServiceCloseStockPanelFieldEnd           = static_cast<uint32_t>(offsetof(PanelService, closeStockPanel) + sizeof(Panels::CloseStockPanelFn));
inline constexpr uint32_t PanelServiceRegisterNpcMenuEntryFieldEnd      = static_cast<uint32_t>(offsetof(PanelService, registerNpcMenuEntry) + sizeof(Panels::RegisterNpcMenuEntryFn));
inline constexpr uint32_t PanelServiceUnregisterNpcMenuEntryFieldEnd    = static_cast<uint32_t>(offsetof(PanelService, unregisterNpcMenuEntry) + sizeof(Panels::UnregisterNpcMenuEntryFn));
inline constexpr uint32_t PanelServiceRequiredSize                      = PanelServiceUnregisterControllerRouteFieldEnd;

inline auto HasPanelServiceField(const PanelService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == PanelService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<PanelService>);
static_assert(std::is_trivially_copyable_v<PanelService>);
static_assert(offsetof(PanelService, serviceSize) == 0);
static_assert(offsetof(PanelService, serviceVersion) == 4);
static_assert(offsetof(PanelService, registerPanel) == 8);
static_assert(offsetof(PanelService, unregisterPanel) == 16);
static_assert(offsetof(PanelService, getPanelInfo) == 24);
static_assert(offsetof(PanelService, openPanel) == 32);
static_assert(offsetof(PanelService, closePanel) == 40);
static_assert(offsetof(PanelService, togglePanel) == 48);
static_assert(offsetof(PanelService, bindPlayerPageGrid) == 56);
static_assert(offsetof(PanelService, registerChildLayout) == 64);
static_assert(offsetof(PanelService, unregisterChildLayout) == 72);
static_assert(offsetof(PanelService, registerControllerRoute) == 80);
static_assert(offsetof(PanelService, unregisterControllerRoute) == 88);
static_assert(PanelServiceRegisterPanelFieldEnd == 16);
static_assert(PanelServiceUnregisterPanelFieldEnd == 24);
static_assert(PanelServiceGetPanelInfoFieldEnd == 32);
static_assert(PanelServiceOpenPanelFieldEnd == 40);
static_assert(PanelServiceClosePanelFieldEnd == 48);
static_assert(PanelServiceTogglePanelFieldEnd == 56);
static_assert(PanelServiceBindPlayerPageGridFieldEnd == 64);
static_assert(PanelServiceRegisterChildLayoutFieldEnd == 72);
static_assert(PanelServiceUnregisterChildLayoutFieldEnd == 80);
static_assert(PanelServiceRegisterControllerRouteFieldEnd == 88);
static_assert(PanelServiceUnregisterControllerRouteFieldEnd == 96);
static_assert(PanelServiceRequiredSize == 96);
static_assert(PanelServiceGetUiStateFieldEnd == 104);
static_assert(PanelServiceGetContainerViewFieldEnd == 112);
static_assert(PanelServiceRegisterUiStateListenerFieldEnd == 120);
static_assert(PanelServiceUnregisterUiStateListenerFieldEnd == 128);
static_assert(PanelServiceOpenStockPanelFieldEnd == 136);
static_assert(PanelServiceCloseStockPanelFieldEnd == 144);
static_assert(PanelServiceRegisterNpcMenuEntryFieldEnd == 152);
static_assert(PanelServiceUnregisterNpcMenuEntryFieldEnd == 160);
static_assert(sizeof(PanelService) == 160);

}
