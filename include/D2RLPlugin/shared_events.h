#pragma once

#include <D2RLPlugin/input.h>
#include <D2RLPlugin/inventory.h>
#include <D2RLPlugin/item.h>
#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace SharedEvents {

/// Identifies a listener that D2RLoader registered for a plugin. Use it with the matching unregister function.
/// InvalidHandle (zero) does not identify a listener.
/// @origin d2rloader
/// @since 0.2.0
using ListenerHandle = uint64_t;

inline constexpr ListenerHandle InvalidHandle = 0;

/// Reports the result of registering or unregistering a shared event listener.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// D2RLoader registered or removed the listener.
	Success         = 0,
	/// A required argument is missing or an input fails validation.
	InvalidArgument = 1,
	/// A registration uses unsupported flags, a nonzero reserved field, or unsupported tooltip placement.
	Unsupported     = 2,
	/// D2RLoader could not allocate or save the registration.
	Unavailable     = 3,
	/// The handle does not identify a registration of the requested listener type.
	NotFound        = 4,
	/// D2RLoader does not return this value from the shared event service.
	Busy            = 5,
	/// D2RLoader could not obtain access to the plugin for the operation.
	OwnerInactive   = 6,
	/// The registration belongs to a different plugin or an earlier load of the same plugin.
	OwnerMismatch   = 7,
	/// D2RLoader caught a fault during registration, such as a fault while reading the input or writing the handle.
	CallbackFault   = 8,
};

/// Tells D2RLoader whether to continue delivering a UI message after a listener returns.
/// @origin d2rloader
/// @since 0.2.0
enum class UiMessageAction : uint32_t {
	/// Let the remaining listeners run and allow normal handling if none consumes the message.
	Continue = 0,
	/// Stop all remaining listeners and prevent normal handling of the message.
	Consume  = 1,
};

/// Reports the mode selected on the character creation panel for a CharacterCreate:Create UI message.
/// @origin d2rloader
/// @since 0.2.0
enum class CharacterHardcoreMode : uint32_t {
	/// The message is not CharacterCreate:Create, or D2RLoader could not read the selected mode.
	Unknown  = 0,
	/// The panel's Hardcore checkbox is off.
	Softcore = 1,
	/// The panel's Hardcore checkbox is on.
	Hardcore = 2,
};

/// Selects the tooltip region for an addition. For an anchored addition, it selects the region for fallback placement.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemTooltipRegion : uint32_t {
	/// The upper item text, before the attribute section. This is the zero value.
	Description  = 0,
	/// The section below the description that contains base attributes and item properties.
	Attributes   = 1,
	/// The separate action text below the item text. Only Top and Bottom are supported here.
	ActionFooter = 2,
};

/// Selects the visual position of an item tooltip addition.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemTooltipPosition : uint32_t {
	/// Insert at the top of the region. This is the zero value and requires anchor None and fallback Omit.
	Top         = 0,
	/// Insert at the bottom of the region. Requires anchor None and fallback Omit.
	Bottom      = 1,
	/// Insert immediately above the named tooltip line. Requires an anchor other than None and excludes ActionFooter.
	AboveAnchor = 2,
	/// Insert immediately below the named tooltip line. Requires an anchor other than None and excludes ActionFooter.
	BelowAnchor = 3,
};

/// Selects the tooltip line to place an item text addition next to.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemTooltipAnchor : uint32_t {
	/// Do not look for a named line. Use this with Top or Bottom.
	None              = 0,
	/// The line that shows the item's defense.
	Defense           = 1,
	/// The line that shows damage, such as one-hand or two-hand damage.
	Damage            = 2,
	/// The line that shows the item's chance to block.
	ChanceToBlock     = 3,
	/// The line that shows current and maximum durability.
	Durability        = 4,
	/// The line that shows the stack quantity.
	Quantity          = 5,
	/// The line that shows the strength required to equip the item.
	RequiredStrength  = 6,
	/// The line that shows the dexterity required to equip the item.
	RequiredDexterity = 7,
	/// The line that shows the level required to use the item.
	RequiredLevel     = 8,
	/// The line that names the weapon's attack speed.
	AttackSpeed       = 9,
	/// The socket line, which can also include the ethereal label.
	Sockets           = 10,
};

/// Selects what to do with a tooltip addition if D2RLoader cannot find the named anchor line.
/// @origin d2rloader
/// @since 0.2.0
enum class ItemTooltipFallback : uint32_t {
	/// Do not show the addition if the anchor is missing. Use this zero value for Top or Bottom as well.
	Omit         = 0,
	/// Show the addition at the top of the selected region.
	RegionTop    = 1,
	/// Show the addition at the bottom of the selected region.
	RegionBottom = 2,
};

/// Holds one listener's text addition just before the game shows an item tooltip. D2RLoader fills this structure.
///
/// Item text starts in neutral white so it does not inherit a requirement or property color. An inline D2R color marker
/// can change it. The event and text buffer are valid only during the callback on the UI thread.
/// @origin d2rloader
/// @since 0.2.0
struct ItemTooltipEvent {
	/// The size of this structure in bytes. D2RLoader sets it to ItemTooltipEventSize.
	uint32_t   structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t   flags;
	/// The handle of the item for this plugin, or InvalidItemHandle if D2RLoader could not supply a handle.
	ItemHandle item;
	/// An initially empty buffer for only this listener's addition. Write UTF-8 in visual order, top to bottom.
	/// Do not change the pointer.
	char*      text;
	/// The number of bytes written, excluding the null terminator. Set it below capacity and terminate text at that offset.
	/// Leave it at zero to add nothing.
	uint32_t   length;
	/// The buffer size in bytes, including room for the null terminator. D2RLoader sets it to 65,536. Do not change it.
	uint32_t   capacity;
};

/// Holds the UI message that D2RLoader gives to a listener before normal handling.
///
/// The event and its strings are valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct UiMessageEvent {
	/// The size of this structure in bytes. D2RLoader sets it to UiMessageEventSize.
	uint32_t              structSize;
	/// Message event flags. D2RLoader sets this field to zero.
	uint32_t              flags;
	/// The native widget message target hash.
	uint64_t              targetHash;
	/// The native widget message command hash.
	uint64_t              commandHash;
	/// The null-terminated target name. It has at most 127 bytes before the null terminator.
	const char*           target;
	/// The null-terminated command name. It has at most 127 bytes before the null terminator.
	const char*           command;
	/// The null-terminated text payload, or null if no readable text payload is available.
	/// It has at most 65,535 bytes before the null terminator.
	const char*           text;
	/// The selected mode for CharacterCreate:Create. It is Unknown for other messages or if the selection cannot be read.
	CharacterHardcoreMode characterHardcoreMode;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t              reserved;
};

/// Writes an addition for the displayed item tooltip. The callback sees an empty buffer for its own text.
/// @param context The context of the plugin that registered the listener.
/// @param event The tooltip event and its writable text buffer. Both are valid only during the callback.
/// @param userData The pointer from ItemTooltipListener, which can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.2.0
using ItemTooltipCallback = void(__cdecl*)(const PluginContext* context, ItemTooltipEvent* event, void* userData) noexcept;
/// Observes a UI message before normal handling and can stop its delivery.
/// @param context The context of the plugin that registered the listener.
/// @param event The UI message. The event and its borrowed strings are valid only during the callback.
/// @param userData The pointer from UiMessageListener, which can be null.
/// @retval Continue Let the remaining listeners run, then allow normal handling if none consumes the message.
/// @retval Consume Skip all remaining listeners, including those with equal priority, and prevent normal handling.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.2.0
using UiMessageCallback   = UiMessageAction(__cdecl*)(const PluginContext* context, const UiMessageEvent* event, void* userData) noexcept;

/// Holds the settings a plugin supplies to add text to the displayed item tooltip.
///
/// D2RLoader copies the settings during registration and removes the listener when its plugin unloads.
/// A listener can unregister itself from its callback.
/// @origin d2rloader
/// @since 0.2.0
struct ItemTooltipListener {
	/// The size of this structure in bytes. Set it to at least ItemTooltipListenerSize.
	uint32_t            structSize;
	/// Tooltip listener flags. Set this field to zero.
	uint32_t            flags;
	/// Higher values run first. Equal priorities run in registration order.
	/// At the same position and slot, higher values appear first.
	int32_t             priority;
	/// Display order at the same resolved position. Lower slots appear first.
	/// Priority and then registration order break ties.
	int32_t             slot;
	/// The region to add to at an edge or when a named anchor is missing. Zero selects Description.
	ItemTooltipRegion   region;
	/// The visual position in the region or next to the named anchor. Zero selects Top.
	ItemTooltipPosition position;
	/// The native line to place text next to. Use None (zero) for Top or Bottom.
	ItemTooltipAnchor   anchor;
	/// Placement if the named line is missing. Zero selects Omit and is required for Top or Bottom.
	ItemTooltipFallback fallback;
	/// The function that writes the tooltip addition. It must not be null.
	ItemTooltipCallback callback;
	/// A plugin pointer passed unchanged to each addition callback. It can be null.
	void*               userData;
};

/// Holds the settings a plugin supplies to observe UI messages before normal handling.
///
/// D2RLoader copies the settings during registration and removes the listener when its plugin unloads.
/// A listener can unregister itself from its callback.
/// @origin d2rloader
/// @since 0.2.0
struct UiMessageListener {
	/// The size of this structure in bytes. Set it to at least UiMessageListenerSize.
	uint32_t          structSize;
	/// UI message listener flags. Set this field to zero.
	uint32_t          flags;
	/// Higher values see the message first. Listeners with equal priority run in registration order.
	int32_t           priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t          reserved;
	/// The function that receives the message and selects whether to consume it. It must not be null.
	UiMessageCallback callback;
	/// A plugin pointer passed unchanged to each UI message callback. It can be null.
	void*             userData;
};

/// Holds the current ground item label and receives edits before the game measures the label.
/// D2RLoader fills this structure for each listener on the UI thread.
///
/// The event and its buffers are valid only during the callback.
/// Each listener sees the preceding valid text and palette edit. A fault or invalid edit keeps the preceding text
/// and palette. To change only the palette, leave replacementLength at zero. The retained text must be valid UTF-8
/// and fit in replacementCapacity, including the null terminator.
/// Check structSize against offsetof(GroundItemLabelEvent, hintCapacity) + sizeof(uint32_t) before using the hint fields.
/// Check structSize against offsetof(GroundItemLabelEvent, suffixCapacity) + sizeof(uint32_t) before using the hidden and suffix fields.
/// @origin d2rloader
/// @since 0.5.0
struct GroundItemLabelEvent {
	/// The size of this structure in bytes. D2RLoader sets it to GroundItemLabelEventSize.
	uint32_t    structSize;
	/// The native item quality value, the same value as ItemInfo::quality.
	uint32_t    quality;
	/// The handle of the ground item for this plugin, or InvalidItemHandle if no handle is available.
	ItemHandle  item;
	/// The current localized label, without its outer color marker, as a null-terminated string.
	const char* text;
	/// The length of the current label in UTF-8 bytes, excluding the null terminator.
	uint32_t    length;
	/// The item's socket count. D2RLoader reports zero if the native count is not positive.
	uint32_t    socketCount;
	/// Whether the native Ethereal item flag is set. D2RLoader writes 1 if it is set and 0 if it is clear.
	uint32_t    ethereal;
	/// The current native font palette index. To change the outer label color, set it to a value from 0 to 38.
	uint32_t    palette;
	/// The initially empty buffer for a UTF-8 replacement. Write a null-terminated string without embedded null bytes.
	/// Do not change the pointer.
	char*       replacement;
	/// Set this to the replacement length in bytes, excluding the null terminator. Leave it at zero to keep the text.
	uint32_t    replacementLength;
	/// The replacement buffer size in bytes, including room for the null terminator. D2RLoader sets it to 124.
	/// Do not change it.
	uint32_t    replacementCapacity;
	/// The buffer for a UTF-8 hint after the name, for example a button glyph and "Take". Do not change the pointer.
	/// It contains the preceding valid hint, or an empty string for the first listener. An invalid hint edit leaves it unchanged.
	/// D2RLoader appends a space and the hint after the name and any suffix if the full text fits. Otherwise it keeps
	/// the hint for later listeners without displaying it.
	/// @since 0.6.0
	char*       hint;
	/// The hint length in bytes, excluding the null terminator. Set it to zero to remove the hint.
	/// @since 0.6.0
	uint32_t    hintLength;
	/// The hint buffer size in bytes, including the null terminator. D2RLoader sets it to 64. Do not change it.
	/// @since 0.6.0
	uint32_t    hintCapacity;
	/// Set to 1 to request that the label be hidden. Later listeners receive this value and can set it back to zero.
	/// A hidden label is not drawn and cannot be clicked.
	/// @since 0.6.0
	uint32_t    hidden;
	/// The current suffix length in UTF-8 bytes, excluding the null terminator. Set it to zero to clear the suffix.
	/// @since 0.6.0
	uint32_t    suffixLength;
	/// A writable suffix buffer, initially empty for the first listener. Include any space or separator to append.
	/// Do not change the pointer. The label and suffix must fit together in replacementCapacity bytes.
	/// @since 0.6.0
	char*       suffix;
	/// The suffix buffer size in bytes, including space for the null terminator. Do not change it.
	/// @since 0.6.0
	uint32_t    suffixCapacity;
	/// Reserved. Leave this field at zero.
	/// @since 0.6.0
	uint32_t    reserved;
};

/// Edits a ground item label or hides it before the game measures it.
/// @param context The context of the plugin that registered the listener.
/// @param event The label event, including the current text and the writable replacement buffer. It is valid only during
/// the callback.
/// @param userData The pointer from GroundItemLabelListener, which can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.5.0
using GroundItemLabelCallback = void(__cdecl*)(const PluginContext* context, GroundItemLabelEvent* event, void* userData) noexcept;

/// Holds the settings a plugin supplies to edit ground item labels.
///
/// D2RLoader copies the settings during registration and removes the listener when its plugin unloads.
/// A listener can unregister itself from its callback.
/// @origin d2rloader
/// @since 0.5.0
struct GroundItemLabelListener {
	/// The size of this structure in bytes. Set it to at least GroundItemLabelListenerSize.
	uint32_t                structSize;
	/// Ground label listener flags. Set this field to zero.
	uint32_t                flags;
	/// Higher values can edit the label first. Listeners with equal priority run in registration order.
	int32_t                 priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                reserved;
	/// The function that edits a ground label. It must not be null.
	GroundItemLabelCallback callback;
	/// A plugin pointer passed unchanged to each ground label callback. It can be null.
	void*                   userData;
};

inline constexpr uint32_t ItemTooltipEditIncludePreviews   = 1U;
inline constexpr uint32_t ItemTooltipEditIncludeNamedParts = 2U;

/// Identifies which piece of an item tooltip D2RLoader gives to an edit listener.
/// D2RLoader sends line edits during formatting, then sends the body edit after adding plugin text.
/// @origin d2rloader
/// @since 0.5.0
enum class ItemTooltipEditPart : uint32_t {
	/// The complete item text after line edits and text additions. It excludes the action footer and can contain
	/// grouped lines.
	Body              = 0,
	/// A single stat line, with the native stat ID, parameter, and value from the source item.
	Stat              = 1,
	/// The defense line, with defense in display units.
	Defense           = 2,
	/// A weapon damage line, with the two displayed endpoints.
	WeaponDamage      = 3,
	/// The displayed chance to block, in percent.
	/// @since 0.6.0
	ChanceToBlock     = 4,
	/// The current and maximum durability.
	/// @since 0.6.0
	Durability        = 5,
	/// The current and maximum stack quantity.
	/// @since 0.6.0
	Quantity          = 6,
	/// The displayed strength requirement.
	/// @since 0.6.0
	RequiredStrength  = 7,
	/// The displayed dexterity requirement.
	/// @since 0.6.0
	RequiredDexterity = 8,
	/// The displayed level requirement.
	/// @since 0.6.0
	RequiredLevel     = 9,
	/// The native line that combines the weapon class and the attack speed description.
	/// @since 0.6.0
	AttackSpeed       = 10,
	/// The socket count line, including the ethereal description when the game combines them.
	/// @since 0.6.0
	Sockets           = 11,
	/// The separate action text in visual order, after hints and footer additions. It is absent from previews.
	/// @since 0.6.0
	ActionFooter      = 12,
};

/// Holds the text and any typed values for one item tooltip edit. D2RLoader fills this structure.
///
/// Text uses native storage order. The game renders body lines from bottom to top. Each listener sees
/// the preceding valid edit. A fault or invalid edit keeps the preceding text. The event and its buffers are valid only
/// during the callback. Only a preview adds the fields of ItemTooltipPreviewEditEvent.
/// @origin d2rloader
/// @since 0.5.0
struct ItemTooltipEditEvent {
	/// ItemTooltipEditEventSize for a displayed or compared item, or ItemTooltipPreviewEditEventSize for a preview.
	uint32_t            structSize;
	/// Identifies the body or the kind of line this event holds.
	ItemTooltipEditPart part;
	/// The handle of the displayed or compared item for this plugin, or InvalidItemHandle if no handle is available.
	ItemHandle          item;
	/// The current null-terminated text. It can include the preceding listener's replacement.
	const char*         text;
	/// The number of bytes of current text, excluding the null terminator.
	uint32_t            length;
	/// The native stat ID for Stat. D2RLoader sets this field to zero for other parts.
	uint32_t            statId;
	/// The full native stat parameter for Stat. D2RLoader sets this field to zero for other parts.
	uint32_t            statParameter;
	/// The value in the source item's stored units for Stat, or the item's defense in display units for Defense.
	/// For WeaponDamage this is the lower endpoint. For named numeric lines it is the first displayed number.
	/// It is zero for Body, ActionFooter and AttackSpeed.
	int32_t             value;
	/// The upper damage endpoint for WeaponDamage or the maximum for Durability or Quantity. Otherwise zero.
	int32_t             secondValue;
	/// 1 if the current Stat or Defense line has verified bounds. 0 if bounds are unavailable or for other parts.
	uint32_t            hasBounds;
	/// The verified lower bound, in the same units as value. It is zero if hasBounds is zero.
	int32_t             minimum;
	/// The verified upper bound, in the same units as value. It can equal minimum. It is zero if hasBounds is zero.
	int32_t             maximum;
	/// The initially empty buffer for a UTF-8 replacement. Write a null-terminated string without embedded null bytes.
	/// Do not change the pointer.
	char*               replacement;
	/// Set this to the replacement length in bytes, excluding the null terminator. Leave it at zero to keep the text.
	uint32_t            replacementLength;
	/// The replacement buffer size in bytes, including room for the null terminator. D2RLoader sets it for the current part.
	/// Do not change it.
	uint32_t            replacementCapacity;
	/// Set to 1 to remove a line or the action footer. D2RLoader ignores this field for Body.
	/// Check structSize against offsetof(ItemTooltipEditEvent, remove) + sizeof(uint32_t) before using it.
	/// @since 0.6.0
	uint32_t            remove;
	/// Reserved. Leave this field at zero.
	/// @since 0.6.0
	uint32_t            reserved;
};

/// Holds an edit and the read-only identity of the temporary item that D2RLoader built for getItemPreviewTooltip.
///
/// When event->structSize is at least ItemTooltipEditEventPreviewFieldEnd, reinterpret the event pointer as a
/// pointer to ItemTooltipPreviewEditEvent. Check isPreview before reading the identity. Do not retain the pointer.
/// @origin d2rloader
/// @since 0.6.0
struct ItemTooltipPreviewEditEvent {
	/// The callback receives a pointer to this first member. Its item is InvalidItemHandle.
	ItemTooltipEditEvent edit;
	/// D2RLoader sets this field to 1 for a preview.
	uint32_t             isPreview;
	/// The four-byte base code from ItemPreviewSpec.
	uint32_t             code;
	/// The quality from ItemPreviewSpec.
	Items::Quality       quality;
	/// The zero-based SetItems or UniqueItems row for a set or unique preview. Otherwise UINT32_MAX.
	uint32_t             qualityRecordId;
};

/// Edits existing text for the displayed item, its equipped comparison and, on request, SDK previews.
/// @param context The context of the plugin that registered the listener.
/// @param event The tooltip text and writable replacement buffer. The event and its buffers are valid only during
/// the callback.
/// @param userData The pointer from ItemTooltipEditListener, which can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.5.0
using ItemTooltipEditCallback = void(__cdecl*)(const PluginContext* context, ItemTooltipEditEvent* event, void* userData) noexcept;

/// Holds the settings a plugin supplies to edit existing item tooltip text.
///
/// D2RLoader copies the settings during registration and removes the listener when its plugin unloads.
/// A listener can unregister itself from its callback.
/// @origin d2rloader
/// @since 0.5.0
struct ItemTooltipEditListener {
	/// The size of this structure in bytes. Set it to at least ItemTooltipEditListenerSize.
	uint32_t                structSize;
	/// Zero selects Body, Stat, Defense and WeaponDamage for displayed and compared items.
	/// Add ItemTooltipEditIncludePreviews for getItemPreviewTooltip, including size queries.
	/// Add ItemTooltipEditIncludeNamedParts for ChanceToBlock through ActionFooter. Combine both for named preview lines.
	uint32_t                flags;
	/// Higher values can edit the tooltip part first. Listeners with equal priority run in registration order.
	int32_t                 priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t                reserved;
	/// The function that receives the tooltip part and can replace its text. It must not be null.
	ItemTooltipEditCallback callback;
	/// A plugin pointer passed unchanged to each tooltip edit callback. It can be null.
	void*                   userData;
};

// Top and Bottom require anchor None. AboveAnchor and BelowAnchor require a
// named anchor and are not supported for ActionFooter. If that native field is
// absent, fallback selects the region edge or omits the contribution. Lower
// slots appear first visually at the same resolved position; priority and then
// registration order break ties. Higher priorities also run first. D2RLoader
// unregisters every listener when its owner plugin unloads. A listener may
// unregister itself from its callback.

/// Selects whether a unit can remain a candidate for controller Interact.
/// @origin d2rloader
/// @since 0.6.0
enum class InteractDecision : uint32_t {
	/// Keep the candidate in native selection with its current score.
	Native = 0,
	/// Exclude the candidate from Interact. Later listeners cannot reverse this decision.
	Reject = 1,
};

/// Holds a controller Interact candidate and its current score and decision. D2RLoader fills the event.
///
/// Each listener sees the preceding score and decision. After the first Reject, later listeners still run.
/// The event and its pointers are valid only during the callback.
/// @origin d2rloader
/// @since 0.6.0
struct InteractCandidateEvent {
	/// The size of this structure in bytes. D2RLoader sets it to InteractCandidateEventSize.
	uint32_t         structSize;
	/// The native target category: 0 player, 1 monster, 2 object, 3 item, 4 room tile, 5 non-attackable monster,
	/// 6 monster corpse, 7 own pet, 8 ally, 9 player corpse, 10 attackable unit with a hostile relation, 11 unused.
	uint32_t         category;
	/// A copy of the candidate's unit information.
	Units::UnitInfo  unit;
	/// The decision for this candidate. D2RLoader starts with Native.
	InteractDecision decision;
	/// The distance between the local player and the candidate, in subtiles.
	float            distance;
	/// The candidate score. D2RLoader starts with the stock score. A score of -1.0 or lower cannot win.
	float            score;
	/// The candidate handle for this plugin, or InvalidUnitHandle if no handle is available.
	UnitHandle       handle;
	/// The buttons held for this controller Interact candidate scan, as a mask of Input::ControllerButton bits.
	/// A mouse hover gives no event. If the input mode is not controller, this field is zero.
	/// Test InteractCandidateEventHeldButtonsFieldEnd before reading this field.
	/// @since 0.6.0
	uint32_t         heldButtons;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t         reserved1;
};

/// Edits the score or decision only for a controller Interact candidate. A mouse hover does not call this listener.
///
/// D2RLoader calls this once per candidate per slot scan in a client update. Return quickly.
/// @param context The context of the plugin that registered the listener.
/// @param event The candidate. It is valid only during this call.
/// @param userData The pointer supplied by the plugin at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using InteractCandidateCallback = void(__cdecl*)(const PluginContext* context, InteractCandidateEvent* event, void* userData) noexcept;

/// Holds the settings a plugin supplies to edit controller Interact candidates.
/// @origin d2rloader
/// @since 0.6.0
struct InteractCandidateListener {
	/// The size of this structure in bytes. Set it to at least InteractCandidateListenerSize.
	uint32_t                  structSize;
	/// Listener flags. Set this field to zero.
	uint32_t                  flags;
	/// Higher priorities run first. Equal priorities use plugin load order, then registration order within each plugin.
	int32_t                   priority;
	uint32_t                  reserved;
	/// The function that edits a candidate. It must not be null.
	InteractCandidateCallback callback;
	/// A plugin pointer passed unchanged to the callback. It can be null.
	void*                     userData;
};

/// Identifies which kind of unit a hover display describes.
/// @origin d2rloader
/// @since 0.6.0
enum class HoverDisplayKind : uint32_t {
	/// A monster with a name and detail lines.
	Monster = 0,
	/// An object, such as a door.
	Object  = 1,
	/// A non-player character with a name display.
	Npc     = 2,
	/// A player with a name display.
	Player  = 3,
};

/// Holds the name and detail lines of a unit hover display. D2RLoader fills the event.
///
/// Each listener receives the preceding valid text and color. Write null-terminated UTF-8 without embedded null bytes.
/// A replacement that consists only of @ followed by a localization key uses that key in the plugin's namespace.
/// An invalid replacement keeps the preceding text. The event and its pointers are valid only during the callback.
/// @origin d2rloader
/// @since 0.6.0
struct HoverDisplayEvent {
	/// The size of this structure in bytes. D2RLoader sets it to HoverDisplayEventSize.
	uint32_t         structSize;
	/// The kind of unit display.
	HoverDisplayKind kind;
	/// A copy of the hovered unit's information.
	Units::UnitInfo  unit;
	/// The unit handle for this plugin, or InvalidUnitHandle if no handle is available.
	UnitHandle       handle;
	/// The current null-terminated name, without its outer color marker.
	const char*      name;
	/// The name length in UTF-8 bytes, excluding the null terminator.
	uint32_t         nameLength;
	/// The native font palette index for the name. Set it to a value from 0 to 38 to change the color.
	uint32_t         palette;
	/// The initially empty buffer for a replacement name. Do not change the pointer.
	char*            nameReplacement;
	/// The replacement name length in bytes, excluding the null terminator. Leave it at zero to keep the name.
	uint32_t         nameReplacementLength;
	/// The name buffer size in bytes, including the null terminator. D2RLoader sets it to 128. Do not change it.
	uint32_t         nameReplacementCapacity;
	/// The current monster details, joined with newline bytes and null-terminated. Null for other kinds.
	const char*      lines;
	/// The detail text length in UTF-8 bytes, excluding the null terminator. Zero for other kinds.
	uint32_t         linesLength;
	/// The replacement detail length in bytes, excluding the null terminator. Leave it at zero to keep the details.
	uint32_t         linesReplacementLength;
	/// The initially empty buffer that replaces all monster details. To add a line, copy the existing lines first.
	/// Null for other kinds. Do not change the pointer.
	char*            linesReplacement;
	/// The detail buffer size in bytes, including the null terminator. It is 1024 for monsters and zero for other kinds.
	/// Do not change it.
	uint32_t         linesReplacementCapacity;
	uint32_t         reserved;
};

/// Edits the name, color, or monster detail lines in a unit hover display.
/// @param context The context of the plugin that registered the listener.
/// @param event The display text and unit. It is valid only during this call.
/// @param userData The pointer supplied by the plugin at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using HoverDisplayCallback = void(__cdecl*)(const PluginContext* context, HoverDisplayEvent* event, void* userData) noexcept;

/// Holds the settings a plugin supplies to edit a unit hover display.
/// @origin d2rloader
/// @since 0.6.0
struct HoverDisplayListener {
	/// The size of this structure in bytes. Set it to at least HoverDisplayListenerSize.
	uint32_t             structSize;
	/// Listener flags. Set this field to zero.
	uint32_t             flags;
	/// Higher priorities run first. Equal priorities use plugin load order, then registration order within each plugin.
	int32_t              priority;
	uint32_t             reserved;
	/// The function that edits the hover display. It must not be null.
	HoverDisplayCallback callback;
	/// A plugin pointer passed unchanged to the callback. It can be null.
	void*                userData;
};

/// Holds the complete displayed skill tooltip. D2RLoader fills the event.
///
/// Each listener receives the preceding valid text. An invalid edit keeps that text.
/// The event and its pointers are valid only during the callback.
/// @origin d2rloader
/// @since 0.6.0
struct SkillTooltipEvent {
	/// The size of this structure in bytes. D2RLoader sets it to SkillTooltipEventSize.
	uint32_t    structSize;
	/// The native skill ID.
	uint32_t    skillId;
	/// The number of hard points in the skill.
	uint32_t    baseLevel;
	/// The effective skill level, including bonuses, as shown in the tooltip.
	uint32_t    level;
	/// The complete current null-terminated tooltip text in native storage order.
	const char* text;
	/// The current tooltip length in UTF-8 bytes, excluding the null terminator.
	uint32_t    length;
	/// The replacement length in bytes, excluding the null terminator. Leave it at zero to keep the text.
	uint32_t    replacementLength;
	/// The initially empty buffer for null-terminated UTF-8 without embedded null bytes. Do not change the pointer.
	char*       replacement;
	/// The replacement buffer size in bytes, including the null terminator. D2RLoader sets it to 4096. Do not change it.
	uint32_t    replacementCapacity;
	uint32_t    reserved;
};

/// Edits the complete text of a skill tooltip before display.
/// @param context The context of the plugin that registered the listener.
/// @param event The skill and its tooltip text. It is valid only during this call.
/// @param userData The pointer supplied by the plugin at registration.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using SkillTooltipCallback = void(__cdecl*)(const PluginContext* context, SkillTooltipEvent* event, void* userData) noexcept;

/// Holds the settings a plugin supplies to edit skill tooltips.
/// @origin d2rloader
/// @since 0.6.0
struct SkillTooltipListener {
	/// The size of this structure in bytes. Set it to at least SkillTooltipListenerSize.
	uint32_t             structSize;
	/// Listener flags. Set this field to zero.
	uint32_t             flags;
	/// Higher priorities run first. Equal priorities use plugin load order, then registration order within each plugin.
	int32_t              priority;
	uint32_t             reserved;
	/// The function that edits the tooltip. It must not be null.
	SkillTooltipCallback callback;
	/// A plugin pointer passed unchanged to the callback. It can be null.
	void*                userData;
};

/// One change to an item property for display. The plugin supplies it in ItemTooltipStatEvent.
/// @origin d2rloader
/// @since 0.6.0
struct ItemTooltipStat {
	/// An ItemStatCost row in the item's data bank, at most 32767. The game decides which stats have text.
	uint32_t statId;
	/// The full 32-bit native parameter. Use zero for an ordinary stat and the game's encoding for a skill.
	uint32_t parameter;
	/// The signed amount to add in stored units. A missing stat starts at zero. A zero total has no line.
	int32_t  delta;
};

inline constexpr uint32_t MaxItemTooltipStats = 32;

/// Holds a listener's changes for one displayed item or equipped comparison. D2RLoader supplies an empty array.
/// @origin d2rloader
/// @since 0.6.0
struct ItemTooltipStatEvent {
	/// The size of this structure in bytes. D2RLoader sets it to ItemTooltipStatEventSize.
	uint32_t        structSize;
	/// Set this to the number of entries you filled, at most MaxItemTooltipStats.
	uint32_t        count;
	/// The item handle for this plugin, or InvalidItemHandle if no handle is available.
	ItemHandle      item;
	/// Write one entry per stat ID and parameter pair. Do not repeat a pair in the same call.
	ItemTooltipStat stats[MaxItemTooltipStats];
};

/// Supplies extra item properties before the game groups and formats the lines. Do not change the item.
/// @param context The plugin context.
/// @param event The item and the entries to fill. The event is valid only during this call.
/// @param userData The pointer supplied at registration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using ItemTooltipStatCallback = void(__cdecl*)(const PluginContext* context, ItemTooltipStatEvent* event, void* userData) noexcept;

/// Holds the settings a plugin supplies to add item properties for display.
/// @origin d2rloader
/// @since 0.6.0
struct ItemTooltipStatListener {
	/// The size of this structure in bytes. Set it to at least ItemTooltipStatListenerSize.
	uint32_t                structSize;
	/// Set to zero.
	uint32_t                flags;
	/// Higher priorities run first. Equal priorities use registration order.
	int32_t                 priority;
	uint32_t                reserved;
	/// The function that supplies the changes. It must not be null.
	ItemTooltipStatCallback callback;
	/// A plugin pointer passed unchanged to the callback. It can be null.
	void*                   userData;
};

inline constexpr uint32_t ItemTooltipStatEventSize                  = sizeof(ItemTooltipStatEvent);
inline constexpr uint32_t ItemTooltipStatListenerSize               = sizeof(ItemTooltipStatListener);
inline constexpr uint32_t ItemTooltipEventSize                      = static_cast<uint32_t>(sizeof(ItemTooltipEvent));
inline constexpr uint32_t ItemTooltipEventRequiredSize              = ItemTooltipEventSize;
inline constexpr uint32_t UiMessageEventSize                        = static_cast<uint32_t>(sizeof(UiMessageEvent));
inline constexpr uint32_t UiMessageEventRequiredSize                = UiMessageEventSize;
inline constexpr uint32_t ItemTooltipListenerSize                   = static_cast<uint32_t>(sizeof(ItemTooltipListener));
inline constexpr uint32_t ItemTooltipListenerRequiredSize           = ItemTooltipListenerSize;
inline constexpr uint32_t UiMessageListenerSize                     = static_cast<uint32_t>(sizeof(UiMessageListener));
inline constexpr uint32_t UiMessageListenerRequiredSize             = UiMessageListenerSize;
inline constexpr uint32_t GroundItemLabelEventSize                  = static_cast<uint32_t>(sizeof(GroundItemLabelEvent));
inline constexpr uint32_t GroundItemLabelListenerSize               = static_cast<uint32_t>(sizeof(GroundItemLabelListener));
inline constexpr uint32_t ItemTooltipEditEventSize                  = static_cast<uint32_t>(sizeof(ItemTooltipEditEvent));
inline constexpr uint32_t ItemTooltipPreviewEditEventSize           = static_cast<uint32_t>(sizeof(ItemTooltipPreviewEditEvent));
inline constexpr uint32_t ItemTooltipEditEventPreviewFieldEnd       = static_cast<uint32_t>(offsetof(ItemTooltipPreviewEditEvent, qualityRecordId) + sizeof(uint32_t));
inline constexpr uint32_t ItemTooltipEditListenerSize               = static_cast<uint32_t>(sizeof(ItemTooltipEditListener));
inline constexpr uint32_t InteractCandidateEventSize                = static_cast<uint32_t>(sizeof(InteractCandidateEvent));
inline constexpr uint32_t InteractCandidateEventHeldButtonsFieldEnd = static_cast<uint32_t>(offsetof(InteractCandidateEvent, heldButtons) + sizeof(uint32_t));
inline constexpr uint32_t InteractCandidateListenerSize             = static_cast<uint32_t>(sizeof(InteractCandidateListener));
inline constexpr uint32_t HoverDisplayEventSize                     = static_cast<uint32_t>(sizeof(HoverDisplayEvent));
inline constexpr uint32_t HoverDisplayListenerSize                  = static_cast<uint32_t>(sizeof(HoverDisplayListener));
inline constexpr uint32_t SkillTooltipEventSize                     = static_cast<uint32_t>(sizeof(SkillTooltipEvent));
inline constexpr uint32_t SkillTooltipListenerSize                  = static_cast<uint32_t>(sizeof(SkillTooltipListener));

using RegisterItemTooltipListenerFn         = Result(__cdecl*)(const PluginContext* context, const ItemTooltipListener* listener, ListenerHandle* handle) noexcept;
using UnregisterItemTooltipListenerFn       = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterUiMessageListenerFn           = Result(__cdecl*)(const PluginContext* context, const UiMessageListener* listener, ListenerHandle* handle) noexcept;
using UnregisterUiMessageListenerFn         = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterGroundItemLabelListenerFn     = Result(__cdecl*)(const PluginContext* context, const GroundItemLabelListener* listener, ListenerHandle* handle) noexcept;
using UnregisterGroundItemLabelListenerFn   = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterItemTooltipEditListenerFn     = Result(__cdecl*)(const PluginContext* context, const ItemTooltipEditListener* listener, ListenerHandle* handle) noexcept;
using UnregisterItemTooltipEditListenerFn   = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterInteractCandidateListenerFn   = Result(__cdecl*)(const PluginContext* context, const InteractCandidateListener* listener, ListenerHandle* handle) noexcept;
using UnregisterInteractCandidateListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterHoverDisplayListenerFn        = Result(__cdecl*)(const PluginContext* context, const HoverDisplayListener* listener, ListenerHandle* handle) noexcept;
using UnregisterHoverDisplayListenerFn      = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterSkillTooltipListenerFn        = Result(__cdecl*)(const PluginContext* context, const SkillTooltipListener* listener, ListenerHandle* handle) noexcept;
using UnregisterSkillTooltipListenerFn      = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;
using RegisterItemTooltipStatListenerFn     = Result(__cdecl*)(const PluginContext* context, const ItemTooltipStatListener* listener, ListenerHandle* handle) noexcept;
using UnregisterItemTooltipStatListenerFn   = Result(__cdecl*)(const PluginContext* context, ListenerHandle handle) noexcept;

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
static_assert(sizeof(GroundItemLabelEvent) == 96);
static_assert(offsetof(GroundItemLabelEvent, replacement) == 40);
static_assert(offsetof(GroundItemLabelEvent, hint) == 56);
static_assert(offsetof(GroundItemLabelEvent, hidden) == 72);
static_assert(offsetof(GroundItemLabelEvent, suffixLength) == 76);
static_assert(offsetof(GroundItemLabelEvent, suffix) == 80);
static_assert(offsetof(GroundItemLabelEvent, suffixCapacity) == 88);
static_assert(offsetof(GroundItemLabelEvent, reserved) == 92);
static_assert(sizeof(GroundItemLabelListener) == 32);
static_assert(std::is_standard_layout_v<ItemTooltipEditEvent> && std::is_trivially_copyable_v<ItemTooltipEditEvent>);
static_assert(std::is_standard_layout_v<ItemTooltipEditListener> && std::is_trivially_copyable_v<ItemTooltipEditListener>);
static_assert(sizeof(ItemTooltipEditEvent) == 80);
static_assert(std::is_standard_layout_v<ItemTooltipPreviewEditEvent> && std::is_trivially_copyable_v<ItemTooltipPreviewEditEvent>);
static_assert(sizeof(ItemTooltipPreviewEditEvent) == 96 && ItemTooltipEditEventPreviewFieldEnd == 96);
static_assert(offsetof(ItemTooltipPreviewEditEvent, edit) == 0);
static_assert(offsetof(ItemTooltipPreviewEditEvent, isPreview) == 80);
static_assert(offsetof(ItemTooltipPreviewEditEvent, code) == 84);
static_assert(offsetof(ItemTooltipPreviewEditEvent, quality) == 88);
static_assert(offsetof(ItemTooltipPreviewEditEvent, qualityRecordId) == 92);
static_assert(offsetof(ItemTooltipEditEvent, replacement) == 56);
static_assert(offsetof(ItemTooltipEditEvent, remove) == 72);
static_assert(offsetof(ItemTooltipEditEvent, reserved) == 76);
static_assert(sizeof(ItemTooltipEditListener) == 32);
static_assert(sizeof(InteractDecision) == 4);
static_assert(sizeof(HoverDisplayKind) == 4);
static_assert(std::is_standard_layout_v<InteractCandidateEvent> && std::is_trivially_copyable_v<InteractCandidateEvent>);
static_assert(std::is_standard_layout_v<HoverDisplayEvent> && std::is_trivially_copyable_v<HoverDisplayEvent>);
static_assert(std::is_standard_layout_v<SkillTooltipEvent> && std::is_trivially_copyable_v<SkillTooltipEvent>);
static_assert(std::is_standard_layout_v<InteractCandidateListener> && std::is_trivially_copyable_v<InteractCandidateListener>);
static_assert(std::is_standard_layout_v<HoverDisplayListener> && std::is_trivially_copyable_v<HoverDisplayListener>);
static_assert(std::is_standard_layout_v<SkillTooltipListener> && std::is_trivially_copyable_v<SkillTooltipListener>);
static_assert(offsetof(InteractCandidateEvent, heldButtons) == 104 && InteractCandidateEventHeldButtonsFieldEnd == 108);
static_assert(offsetof(InteractCandidateEvent, reserved1) == 108 && sizeof(InteractCandidateEvent) == 112);
static_assert(sizeof(HoverDisplayEvent) == 152);
static_assert(sizeof(SkillTooltipEvent) == 48);
static_assert(sizeof(InteractCandidateListener) == 32);
static_assert(sizeof(HoverDisplayListener) == 32);
static_assert(sizeof(SkillTooltipListener) == 32);
static_assert(std::is_standard_layout_v<ItemTooltipStat> && std::is_trivially_copyable_v<ItemTooltipStat>);
static_assert(std::is_standard_layout_v<ItemTooltipStatEvent> && std::is_trivially_copyable_v<ItemTooltipStatEvent>);
static_assert(std::is_standard_layout_v<ItemTooltipStatListener> && std::is_trivially_copyable_v<ItemTooltipStatListener>);
static_assert(sizeof(ItemTooltipStat) == 12);
static_assert(offsetof(ItemTooltipStat, parameter) == 4);
static_assert(offsetof(ItemTooltipStat, delta) == 8);
static_assert(sizeof(ItemTooltipStatEvent) == 400);
static_assert(offsetof(ItemTooltipStatEvent, item) == 8);
static_assert(offsetof(ItemTooltipStatEvent, stats) == 16);
static_assert(sizeof(ItemTooltipStatListener) == 32);
static_assert(offsetof(ItemTooltipStatListener, callback) == 16);
static_assert(offsetof(ItemTooltipStatListener, userData) == 24);

}

struct SharedEventService {
	static constexpr ServiceId Id         = ServiceId::SharedEvent;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                                            serviceSize;
	uint32_t                                            serviceVersion;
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
	/// after three callback faults or when the plugin unloads. Changing the buffer pointer or capacity, or returning
	/// a length that does not point to a null byte inside the buffer, also counts as a fault.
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
	SharedEvents::RegisterItemTooltipListenerFn         registerItemTooltipListener;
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
	/// @retval Unavailable An internal exception interrupted listener removal or the wait for its callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	SharedEvents::UnregisterItemTooltipListenerFn       unregisterItemTooltipListener;
	/// Registers a listener for UI messages before normal panel handling.
	///
	/// On the UI thread, the callback receives copies of target, command, and any available text. If no text
	/// is available, text is null. The strings are valid only during the callback. CharacterCreate:Create
	/// reports Hardcore or Softcore if D2RLoader can read the selection. Other messages report Unknown.
	///
	/// The listener can receive messages for plugin targets before D2R discards an unknown target. Returning
	/// Consume stops the remaining listeners and normal panel handling. Higher priorities run first. Equal
	/// priorities run in registration order. D2RLoader removes the listener after three callback faults or when the
	/// plugin unloads. An invalid action also counts as a fault.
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
	SharedEvents::RegisterUiMessageListenerFn           registerUiMessageListener;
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
	/// @retval Unavailable An internal exception interrupted listener removal or the wait for its callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.2.0
	SharedEvents::UnregisterUiMessageListenerFn         unregisterUiMessageListener;
	/// Registers a listener that edits or hides a ground item label.
	///
	/// On the UI thread, before D2R measures the label, the callback receives the localized name without its outer
	/// color marker, the quality, the ethereal flag, the actual socket count, and the palette index. The item
	/// handle belongs to the receiving plugin. The edit does not change loot filtering or inventory names.
	///
	/// Write null-terminated UTF-8 to replacement. Set replacementLength to the byte count before the final
	/// null byte. replacementCapacity includes that byte. Leave replacementLength at zero to keep the name.
	/// To change only the color, set palette to a value from 0 to 38. The retained name must be valid UTF-8 and
	/// fit, including its final null byte. The text and replacement pointers are valid only during the callback.
	///
	/// A hint does not affect which name edits are valid. D2RLoader appends the suffix first, then a space and
	/// the hint if the full text fits. A hidden label is not drawn and cannot be clicked.
	///
	/// Higher priorities run first. Equal priorities run in registration order. Each listener sees the preceding
	/// valid edit. A fault or invalid edit keeps the preceding text and color. D2RLoader removes the listener
	/// after three callback faults or when the plugin unloads.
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
	/// @since 0.5.0
	SharedEvents::RegisterGroundItemLabelListenerFn     registerGroundItemLabelListener;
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
	/// @retval Unavailable An internal exception interrupted listener removal or the wait for its callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.5.0
	SharedEvents::UnregisterGroundItemLabelListenerFn   unregisterGroundItemLabelListener;
	/// Registers a listener that edits existing item tooltip text.
	///
	/// The callback runs on the UI thread for the displayed item and the item in its equipped comparison.
	/// The item handle belongs to the receiving plugin. The edit does not change the item.
	/// ItemTooltipEditListener flags select SDK previews and additional named parts independently.
	/// A preview has no item handle. A nested getItemPreviewTooltip call returns Busy.
	/// Named lines require an unambiguous match to the native format. The action footer is a separate block.
	///
	/// Stat gives the stat ID, full parameter, and actual stored value. Defense uses display units. If hasBounds
	/// is 1, minimum and maximum give verified bounds for Stat or Defense, even if the tooltip hides ranges. The
	/// bounds can be equal. Crafted items and items with socketed jewels do not have verified bounds.
	/// WeaponDamage gives the displayed endpoints in value and secondValue. For a single damage value they are equal.
	///
	/// Body gives the complete item text after typed edits and text additions, without the action footer.
	/// Use it to edit grouped lines. The callback uses native text order, which D2R displays from bottom to top.
	///
	/// Write null-terminated UTF-8 to replacement. Set replacementLength to the byte count before the final
	/// null byte. replacementCapacity includes that byte. Leave replacementLength at zero to keep the text.
	/// The text and replacement pointers are valid only during the callback.
	///
	/// Higher priorities run first. Equal priorities run in registration order. Each listener sees the preceding
	/// valid edit. A fault or invalid edit keeps the preceding text. D2RLoader removes the listener after three
	/// callback faults or when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least ItemTooltipEditListenerSize.
	/// @param handle Receives the listener handle. It must not be null.
	/// @retval Success The listener is registered and handle contains its handle.
	/// @retval Unsupported flags contains an unknown bit or reserved is not zero.
	/// @retval InvalidArgument context, listener, handle, or callback is null, or structSize is too small.
	/// @retval OwnerInactive D2RLoader could not obtain access to a loading or active plugin for context.
	/// @retval Unavailable D2RLoader could not allocate or save the registration.
	/// @retval CallbackFault D2RLoader could not read listener or write to handle because of a fault.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.5.0
	SharedEvents::RegisterItemTooltipEditListenerFn     registerItemTooltipEditListener;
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
	/// @retval Unavailable An internal exception interrupted listener removal or the wait for its callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.5.0
	SharedEvents::UnregisterItemTooltipEditListenerFn   unregisterItemTooltipEditListener;
	/// Registers a listener that scores or rejects candidates only for controller Interact. A mouse hover gives no event.
	///
	/// The game's type rules still apply. For example, a ground item never replaces a Town Portal as the target,
	/// regardless of their scores. A changed score decides between candidates that no type rule orders.
	///
	/// Higher priorities run first. Equal priorities use plugin load order, then registration order within each plugin.
	/// D2RLoader removes the listener after three callback faults or when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least InteractCandidateListenerSize.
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
	/// @since 0.6.0
	SharedEvents::RegisterInteractCandidateListenerFn   registerInteractCandidateListener;
	/// Removes a controller Interact candidate listener.
	///
	/// A listener can remove itself. A call from another thread waits for its running callback to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerInteractCandidateListener.
	/// @retval Success The listener is removed.
	/// @retval NotFound No Interact candidate listener has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for context.
	/// @retval Unavailable D2RLoader could not lock the registry or wait for the callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	SharedEvents::UnregisterInteractCandidateListenerFn unregisterInteractCandidateListener;
	/// Registers a listener that edits the name, color, or detail lines in a unit hover display.
	///
	/// Higher priorities run first. Equal priorities use plugin load order, then registration order within each plugin.
	/// D2RLoader removes the listener after three callback faults or when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least HoverDisplayListenerSize.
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
	/// @since 0.6.0
	SharedEvents::RegisterHoverDisplayListenerFn        registerHoverDisplayListener;
	/// Removes a unit hover display listener.
	///
	/// A listener can remove itself. A call from another thread waits for its running callback to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerHoverDisplayListener.
	/// @retval Success The listener is removed.
	/// @retval NotFound No hover display listener has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for context.
	/// @retval Unavailable D2RLoader could not lock the registry or wait for the callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	SharedEvents::UnregisterHoverDisplayListenerFn      unregisterHoverDisplayListener;
	/// Registers a listener that edits the complete text of a skill tooltip.
	///
	/// Higher priorities run first. Equal priorities use plugin load order, then registration order within each plugin.
	/// D2RLoader removes the listener after three callback faults or when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Use structSize of at least SkillTooltipListenerSize.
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
	/// @since 0.6.0
	SharedEvents::RegisterSkillTooltipListenerFn        registerSkillTooltipListener;
	/// Removes a skill tooltip listener.
	///
	/// A listener can remove itself. A call from another thread waits for its running callback to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerSkillTooltipListener.
	/// @retval Success The listener is removed.
	/// @retval NotFound No skill tooltip listener has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for context.
	/// @retval Unavailable D2RLoader could not lock the registry or wait for the callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	SharedEvents::UnregisterSkillTooltipListenerFn      unregisterSkillTooltipListener;
	/// Adds display values to the ordinary properties of an identified item. The item and its equipped stats do not change.
	///
	/// Changes from different listeners add together. D2RLoader ignores a listener's entire batch on an invalid entry,
	/// a repeated key, a signed 32-bit total overflow or more than 128 distinct keys across listeners. A callback fault
	/// discards the batch. The third fault removes the listener. The game formats the combined values before text edits.
	/// Changed keys show values instead of roll ranges. Text editors still receive the original stored value, or zero
	/// for a new key. This does not recalculate base defense or weapon damage. SDK snapshots and previews are excluded.
	/// @param context The plugin context. It must not be null.
	/// @param listener The settings to copy. Set structSize to at least ItemTooltipStatListenerSize.
	/// @param handle Receives the handle for removal. It must be writable.
	/// @retval Success D2RLoader saved the listener and wrote the handle.
	/// @retval InvalidArgument An argument or callback is null, or the structure is too small.
	/// @retval Unsupported flags or reserved is not zero.
	/// @retval OwnerInactive D2RLoader could not obtain access for the plugin.
	/// @retval CallbackFault D2RLoader could not read the settings or write the handle.
	/// @retval Unavailable D2RLoader could not allocate or store the listener.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	SharedEvents::RegisterItemTooltipStatListenerFn     registerItemTooltipStatListener;
	/// Removes a listener that supplies item properties for display.
	///
	/// A listener can remove itself. A call from another thread waits for its running callback to finish.
	/// @param context The owning plugin context. It must not be null.
	/// @param handle The handle from registerItemTooltipStatListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound No item tooltip stat listener has this handle.
	/// @retval OwnerMismatch Another plugin owns the listener.
	/// @retval InvalidArgument context is null or handle is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not obtain cleanup access for the plugin.
	/// @retval Unavailable D2RLoader could not lock the registry or wait for the callback.
	/// @side shared
	/// @thread any
	/// @when any
	/// @since 0.6.0
	SharedEvents::UnregisterItemTooltipStatListenerFn   unregisterItemTooltipStatListener;
};

inline constexpr uint32_t SharedEventServiceSize         = static_cast<uint32_t>(sizeof(SharedEventService));
inline constexpr uint32_t SharedEventServiceRequiredSize = 40;
inline constexpr uint32_t SharedEventServiceGroundItemLabelFieldEnd
    = static_cast<uint32_t>(offsetof(SharedEventService, unregisterGroundItemLabelListener) + sizeof(SharedEvents::UnregisterGroundItemLabelListenerFn));
inline constexpr uint32_t SharedEventServiceItemTooltipEditFieldEnd
    = static_cast<uint32_t>(offsetof(SharedEventService, unregisterItemTooltipEditListener) + sizeof(SharedEvents::UnregisterItemTooltipEditListenerFn));
inline constexpr uint32_t SharedEventServiceInteractCandidateFieldEnd
    = static_cast<uint32_t>(offsetof(SharedEventService, unregisterInteractCandidateListener) + sizeof(SharedEvents::UnregisterInteractCandidateListenerFn));
inline constexpr uint32_t SharedEventServiceHoverDisplayFieldEnd
    = static_cast<uint32_t>(offsetof(SharedEventService, unregisterHoverDisplayListener) + sizeof(SharedEvents::UnregisterHoverDisplayListenerFn));
inline constexpr uint32_t SharedEventServiceSkillTooltipFieldEnd
    = static_cast<uint32_t>(offsetof(SharedEventService, unregisterSkillTooltipListener) + sizeof(SharedEvents::UnregisterSkillTooltipListenerFn));

inline constexpr uint32_t SharedEventServiceRegisterItemTooltipStatListenerFieldEnd
    = static_cast<uint32_t>(offsetof(SharedEventService, registerItemTooltipStatListener) + sizeof(SharedEvents::RegisterItemTooltipStatListenerFn));
inline constexpr uint32_t SharedEventServiceUnregisterItemTooltipStatListenerFieldEnd
    = static_cast<uint32_t>(offsetof(SharedEventService, unregisterItemTooltipStatListener) + sizeof(SharedEvents::UnregisterItemTooltipStatListenerFn));

inline auto HasSharedEventServiceField(const SharedEventService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == SharedEventService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<SharedEventService> && std::is_trivially_copyable_v<SharedEventService>);
static_assert(sizeof(SharedEventService) == 136);
static_assert(offsetof(SharedEventService, registerItemTooltipStatListener) == 120);
static_assert(offsetof(SharedEventService, unregisterItemTooltipStatListener) == 128);
static_assert(SharedEventServiceRegisterItemTooltipStatListenerFieldEnd == 128);
static_assert(SharedEventServiceUnregisterItemTooltipStatListenerFieldEnd == 136);
static_assert(offsetof(SharedEventService, registerInteractCandidateListener) == 72);
static_assert(offsetof(SharedEventService, registerHoverDisplayListener) == 88);
static_assert(offsetof(SharedEventService, registerSkillTooltipListener) == 104);

}
