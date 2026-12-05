#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Input {

/// Identifies a registered input action. D2RLoader assigns it. InvalidHandle (zero) identifies no action.
/// @origin d2rloader
/// @since 0.2.0
using ActionHandle      = uint64_t;
/// Identifies a registered key listener. D2RLoader assigns it. InvalidKeyListenerHandle (zero) identifies no listener.
/// @origin d2rloader
/// @since 0.4.0
using KeyListenerHandle = uint64_t;

inline constexpr ActionHandle      InvalidHandle            = 0;
inline constexpr KeyListenerHandle InvalidKeyListenerHandle = 0;

/// Reports the outcome of an InputService call. D2RLoader returns one of these values.
/// @origin d2rloader
/// @since 0.2.0
enum class Result : uint32_t {
	/// The request completed successfully.
	Success         = 0,
	/// At least one argument is invalid for this call.
	InvalidArgument = 1,
	/// The registration requests flags that D2RLoader does not support.
	Unsupported     = 2,
	/// An internal exception prevented D2RLoader from completing the request.
	Unavailable     = 3,
	/// An action with this logical ID is already registered for the plugin.
	Conflict        = 4,
	/// D2RLoader found no registration for the supplied handle.
	NotFound        = 5,
	/// The plugin is already active. It can register actions and listeners only during load.
	Busy            = 6,
	/// The plugin context is unknown or D2RLoader cannot grant the required access to its registrations.
	OwnerInactive   = 7,
	/// The registration belongs to D2RLoader or to a different plugin instance.
	OwnerMismatch   = 8,
	/// The handle is no longer valid. InputService does not currently return this result.
	StaleHandle     = 9,
	/// D2RLoader could not safely read or write plugin memory, or it caught a structured exception during the call.
	CallbackFault   = 10,
};

/// Names the stable Windows virtual-key values that D2R uses. D2RLoader uses them for action bindings.
/// D2R's private modifier encoding is not part of the plugin ABI.
/// @origin game
/// @since 0.2.0
enum class Key : uint32_t {
	/// Leaves an action binding empty. Use Modifier::None with this value.
	None        = 0x00,
	/// The Backspace key, distinct from Delete.
	Backspace   = 0x08,
	/// The Tab key, without any modifier bits.
	Tab         = 0x09,
	/// The Enter virtual-key code, also named Return.
	Enter       = 0x0D,
	/// Either Shift key in a key event. Action bindings cannot use this as their main key.
	/// @since 0.4.0
	Shift       = 0x10,
	/// Either Ctrl key in a key event. Action bindings cannot use this as their main key.
	/// @since 0.4.0
	Control     = 0x11,
	/// Either Alt key in a key event. Action bindings cannot use this as their main key.
	/// @since 0.4.0
	Alt         = 0x12,
	/// The Pause key, often labeled Pause/Break.
	Pause       = 0x13,
	/// The Caps Lock key, not the current capitalization state.
	CapsLock    = 0x14,
	/// The space bar, as a key rather than a text character.
	Space       = 0x20,
	/// The Page Up navigation key.
	PageUp      = 0x21,
	/// The Page Down navigation key.
	PageDown    = 0x22,
	/// The End navigation key.
	End         = 0x23,
	/// The Home navigation key.
	Home        = 0x24,
	/// The Windows Print virtual-key code, distinct from PrintScreen.
	Print       = 0x2A,
	/// The Print Screen key. Windows calls this virtual-key code Snapshot.
	PrintScreen = 0x2C,
	/// The Insert key, often labeled Ins.
	Insert      = 0x2D,
	/// The Delete key, often labeled Del.
	Delete      = 0x2E,
	/// The dedicated Help key, distinct from F1.
	Help        = 0x2F,

	/// The 0 key on the main keyboard.
	Number0 = 0x30,
	/// The 1 key on the main keyboard.
	Number1 = 0x31,
	/// The 2 key on the main keyboard.
	Number2 = 0x32,
	/// The 3 key on the main keyboard.
	Number3 = 0x33,
	/// The 4 key on the main keyboard.
	Number4 = 0x34,
	/// The 5 key on the main keyboard.
	Number5 = 0x35,
	/// The 6 key on the main keyboard.
	Number6 = 0x36,
	/// The 7 key on the main keyboard.
	Number7 = 0x37,
	/// The 8 key on the main keyboard.
	Number8 = 0x38,
	/// The 9 key on the main keyboard.
	Number9 = 0x39,

	/// The A letter key.
	A = 0x41,
	/// The B letter key.
	B = 0x42,
	/// The C letter key.
	C = 0x43,
	/// The D letter key.
	D = 0x44,
	/// The E letter key.
	E = 0x45,
	/// The F letter key.
	F = 0x46,
	/// The G letter key.
	G = 0x47,
	/// The H letter key.
	H = 0x48,
	/// The I letter key.
	I = 0x49,
	/// The J letter key.
	J = 0x4A,
	/// The K letter key.
	K = 0x4B,
	/// The L letter key.
	L = 0x4C,
	/// The M letter key.
	M = 0x4D,
	/// The N letter key.
	N = 0x4E,
	/// The O letter key.
	O = 0x4F,
	/// The P letter key.
	P = 0x50,
	/// The Q letter key.
	Q = 0x51,
	/// The R letter key.
	R = 0x52,
	/// The S letter key.
	S = 0x53,
	/// The T letter key.
	T = 0x54,
	/// The U letter key.
	U = 0x55,
	/// The V letter key.
	V = 0x56,
	/// The W letter key.
	W = 0x57,
	/// The X letter key.
	X = 0x58,
	/// The Y letter key.
	Y = 0x59,
	/// The Z letter key.
	Z = 0x5A,

	/// The 0 key on the numeric keypad.
	Numpad0  = 0x60,
	/// The 1 key on the numeric keypad.
	Numpad1  = 0x61,
	/// The 2 key on the numeric keypad.
	Numpad2  = 0x62,
	/// The 3 key on the numeric keypad.
	Numpad3  = 0x63,
	/// The 4 key on the numeric keypad.
	Numpad4  = 0x64,
	/// The 5 key on the numeric keypad.
	Numpad5  = 0x65,
	/// The 6 key on the numeric keypad.
	Numpad6  = 0x66,
	/// The 7 key on the numeric keypad.
	Numpad7  = 0x67,
	/// The 8 key on the numeric keypad.
	Numpad8  = 0x68,
	/// The 9 key on the numeric keypad.
	Numpad9  = 0x69,
	/// The asterisk key on the numeric keypad.
	Multiply = 0x6A,
	/// The plus key on the numeric keypad.
	Add      = 0x6B,
	/// The minus key on the numeric keypad.
	Subtract = 0x6D,
	/// The decimal separator key on the numeric keypad.
	Decimal  = 0x6E,
	/// The slash key on the numeric keypad.
	Divide   = 0x6F,

	/// Function key F1, distinct from the dedicated Help key.
	F1  = 0x70,
	/// Function key F2.
	F2  = 0x71,
	/// Function key F3.
	F3  = 0x72,
	/// Function key F4.
	F4  = 0x73,
	/// Function key F5.
	F5  = 0x74,
	/// Function key F6.
	F6  = 0x75,
	/// Function key F7.
	F7  = 0x76,
	/// Function key F8.
	F8  = 0x77,
	/// Function key F9.
	F9  = 0x78,
	/// Function key F10.
	F10 = 0x79,
	/// Function key F11.
	F11 = 0x7A,
	/// Function key F12.
	F12 = 0x7B,
	/// Function key F13.
	F13 = 0x7C,
	/// Function key F14.
	F14 = 0x7D,
	/// Function key F15.
	F15 = 0x7E,
	/// Function key F16.
	F16 = 0x7F,
	/// Function key F17.
	F17 = 0x80,
	/// Function key F18.
	F18 = 0x81,
	/// Function key F19.
	F19 = 0x82,
	/// Function key F20.
	F20 = 0x83,
	/// Function key F21.
	F21 = 0x84,
	/// Function key F22.
	F22 = 0x85,
	/// Function key F23.
	F23 = 0x86,
	/// Function key F24.
	F24 = 0x87,

	/// The Scroll Lock key, not the current lock state.
	ScrollLock   = 0x91,
	/// The semicolon and colon key on a US layout.
	Semicolon    = 0xBA,
	/// The equals and plus key on a US layout, distinct from keypad Add.
	Equals       = 0xBB,
	/// The comma and less-than key on a US layout.
	Comma        = 0xBC,
	/// The hyphen and underscore key on a US layout, distinct from keypad Subtract.
	Minus        = 0xBD,
	/// The period and greater-than key on a US layout, distinct from keypad Decimal.
	Period       = 0xBE,
	/// The slash and question mark key on a US layout, distinct from keypad Divide.
	Slash        = 0xBF,
	/// The grave accent and tilde key on a US layout.
	Backquote    = 0xC0,
	/// The left square bracket and left brace key on a US layout.
	LeftBracket  = 0xDB,
	/// The backslash and vertical bar key on a US layout.
	Backslash    = 0xDC,
	/// The right square bracket and right brace key on a US layout.
	RightBracket = 0xDD,
	/// The apostrophe and double quote key on a US layout.
	Quote        = 0xDE,
};

/// Selects the optional modifier for a keyboard binding. The Controls menu supports no modifier or exactly one.
/// @origin d2rloader
/// @since 0.2.0
enum class Modifier : uint32_t {
	/// Requires that Shift, Ctrl, and Alt are all up.
	None    = 0,
	/// Requires Shift without Ctrl or Alt.
	Shift   = 1,
	/// Requires Ctrl without Shift or Alt.
	Control = 2,
	/// Requires Alt without Shift or Ctrl.
	Alt     = 3,
};

/// Selects one of the two keyboard bindings for a registered action.
/// @origin d2rloader
/// @since 0.2.0
enum class BindingSlot : uint32_t {
	/// Selects the primary binding, which D2RLoader tries first for this action.
	Primary   = 0,
	/// Selects the secondary binding, which D2RLoader tries if the primary did not consume the press.
	Secondary = 1,
};

/// Describes a change in the pressed state of an action binding. D2RLoader sets it for the action callback.
/// @origin d2rloader
/// @since 0.2.0
enum class ActionEventKind : uint32_t {
	/// The key and its required modifier state matched the binding on a key press.
	Pressed  = 1,
	/// The binding was pressed, and its main key or required modifier was released.
	Released = 2,
};

/// The plugin returns this value to say whether it consumed an action press. D2RLoader ignores the value for releases.
/// @origin d2rloader
/// @since 0.2.0
enum class ActionResult : uint32_t {
	/// Lets D2RLoader continue to dispatch the press.
	Ignored = 0,
	/// Stops further dispatch of the press on this input path.
	Handled = 1,
};

/// Describes the direction of a key event. D2RLoader sets it for the listener callback.
/// @origin d2rloader
/// @since 0.4.0
enum class KeyEventKind : uint32_t {
	/// A key press. D2RLoader suppresses repeated presses for tracked virtual-key codes below 256.
	Down = 1,
	/// A key release. For tracked codes below 256, D2RLoader delivers it only if it tracked a press.
	Up   = 2,
};

/// The plugin returns this value to say whether its listener consumed a key event.
/// @origin d2rloader
/// @since 0.4.0
enum class KeyEventResult : uint32_t {
	/// Lets D2RLoader offer the event to later listeners.
	Continue = 0,
	/// Stops later listeners and marks the event consumed on the listener path.
	Block    = 1,
};

/// Holds a local keyboard event. D2RLoader fills it for the listener callback.
///
/// The event is valid only during the callback.
/// @origin d2rloader
/// @since 0.4.0
struct KeyEvent {
	/// The size of this structure in bytes. D2RLoader sets it to KeyEventSize.
	uint32_t          structSize;
	/// Key event flags. D2RLoader sets this field to zero.
	uint32_t          flags;
	/// The handle D2RLoader assigned to the listener that receives this event.
	KeyListenerHandle listener;
	/// Whether the key was pressed or released.
	KeyEventKind      kind;
	/// The Windows virtual-key code from D2R. It can be a code that the Key enum does not name.
	/// D2R reports left and right Shift, Ctrl, and Alt with the same code for each pair.
	uint32_t          virtualKey;
	uint32_t          reserved;
};

/// Receives a local keyboard event before action dispatch on the listener path.
///
/// D2RLoader calls listeners in registration order. For a tracked key, a blocked press also marks its release as consumed.
/// Blocking a release on the global key-up path does not stop matching action releases.
/// D2RLoader calls the listener during UI input dispatch and does not check the calling thread.
/// @param context The context of the plugin that registered the listener.
/// @param event The keyboard event. It is valid only during this call.
/// @param userData The pointer from KeyListenerRegistration. It may be null.
/// @retval Continue D2RLoader continues to the next listener, if any. This does not clear a prior block for this key.
/// @retval Block D2RLoader skips later listeners and marks the event consumed on this input path.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.4.0
using KeyListenerCallback = KeyEventResult(__cdecl*)(const PluginContext* context, const KeyEvent* event, void* userData) noexcept;

/// Describes a key listener that the plugin registers while it loads.
///
/// On the key-down path, listeners run before plugin actions and D2R key bindings. Return Block to consume the event.
/// On the global key-up path, listeners run before plugin action releases. Bound releases can bypass listeners.
/// @origin d2rloader
/// @since 0.4.0
struct KeyListenerRegistration {
	/// The size of this structure in bytes. Set it to KeyListenerRegistrationSize.
	uint32_t            structSize;
	/// Listener registration flags. Set this field to zero.
	uint32_t            flags;
	/// The function that receives key events. It must not be null.
	KeyListenerCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to the listener. It may be null.
	void*               userData;
};

/// Holds a keyboard shortcut. The plugin supplies defaults, and D2RLoader reports the current bindings.
/// @origin d2rloader
/// @since 0.2.0
struct Binding {
	/// The main key, as a Windows virtual-key code used by D2R. Use Key::None for an unbound slot.
	/// Shift, Control, and Alt are not valid main keys for plugin actions.
	Key      key;
	/// The single modifier that must be held with the key, or Modifier::None. Use Modifier::None if the slot is unbound.
	Modifier modifier;
};

/// Holds an action press or release. D2RLoader fills it for the action callback.
///
/// The event is valid only during the callback.
/// @origin d2rloader
/// @since 0.2.0
struct ActionEvent {
	/// The size of this structure in bytes. D2RLoader sets it to ActionEventSize.
	uint32_t        structSize;
	/// Action event flags. D2RLoader sets this field to zero.
	uint32_t        flags;
	/// The handle that D2RLoader assigned to the action that received the press or release.
	ActionHandle    action;
	/// Whether the action binding became pressed or was released.
	ActionEventKind kind;
	uint32_t        reserved;
	/// The current binding of the slot that triggered this event, even if releasing its modifier triggered the event.
	Binding         binding;
};

/// Receives an action press or release for a binding on the local client.
///
/// D2RLoader calls the callback during UI input dispatch and does not check the calling thread.
/// @param context The context of the plugin that registered the action.
/// @param event The action event. It is valid only during this call.
/// @param userData The pointer from ActionRegistration. It may be null.
/// @retval Ignored For a press, D2RLoader continues dispatch. For a release, D2RLoader ignores the result.
/// @retval Handled For a press, D2RLoader stops dispatch on this input path. For a release, it ignores the result.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.2.0
using ActionCallback = ActionResult(__cdecl*)(const PluginContext* context, const ActionEvent* event, void* userData) noexcept;

/// Describes a keyboard action that the plugin registers while it loads.
///
/// D2RLoader copies the text and callback fields before registration returns.
/// New action presses use the normal in-game keyboard context. A focused input box in a TextEntry plugin panel
/// suppresses new presses, but an already pressed action can still receive its release.
/// D2RLoader uses saved player bindings in place of the supplied defaults.
/// @origin d2rloader
/// @since 0.2.0
struct ActionRegistration {
	/// The size of this structure in bytes. Set it to ActionRegistrationSize.
	uint32_t       structSize;
	/// Action registration flags. Set this field to zero.
	uint32_t       flags;
	/// The nonempty ID of the action, as null-terminated ASCII. Use only lowercase letters, digits, hyphens,
	/// underscores, and periods. Keep it unique within the plugin and stable so players keep their saved bindings.
	const char*    logicalId;
	/// The action name in the Controls menu, as nonempty, null-terminated UTF-8. The limit is 2,147,483,647 bytes
	/// before the null terminator.
	const char*    displayName;
	/// The Controls menu heading, as null-terminated UTF-8. The limit is 2,147,483,647 bytes before the null terminator.
	/// An empty string uses Extensions. This pointer must not be null.
	const char*    category;
	/// The default for the first binding slot. Use Key::None and Modifier::None to leave it unbound by default.
	Binding        defaultPrimary;
	/// The default for the alternate binding slot. Use Key::None and Modifier::None for no alternate key by default.
	Binding        defaultSecondary;
	/// The function that receives action presses and releases. It must not be null.
	ActionCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to the action callback. It may be null.
	void*          userData;
};

inline constexpr uint32_t BindingSize                         = static_cast<uint32_t>(sizeof(Binding));
inline constexpr uint32_t ActionEventSize                     = static_cast<uint32_t>(sizeof(ActionEvent));
inline constexpr uint32_t ActionEventRequiredSize             = static_cast<uint32_t>(offsetof(ActionEvent, binding) + sizeof(Binding));
inline constexpr uint32_t KeyEventSize                        = static_cast<uint32_t>(sizeof(KeyEvent));
inline constexpr uint32_t KeyListenerRegistrationSize         = static_cast<uint32_t>(sizeof(KeyListenerRegistration));
inline constexpr uint32_t KeyListenerRegistrationRequiredSize = static_cast<uint32_t>(offsetof(KeyListenerRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ActionRegistrationSize              = static_cast<uint32_t>(sizeof(ActionRegistration));
inline constexpr uint32_t ActionRegistrationRequiredSize      = static_cast<uint32_t>(offsetof(ActionRegistration, userData) + sizeof(void*));

inline auto HasActionEventField(const ActionEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasKeyEventField(const KeyEvent* event, uint32_t fieldEndOffset) noexcept -> bool {
	return event != nullptr && event->structSize >= fieldEndOffset;
}

inline auto HasActionRegistrationField(const ActionRegistration* registration, uint32_t fieldEndOffset) noexcept -> bool {
	return registration != nullptr && registration->structSize >= fieldEndOffset;
}

using RegisterActionFn = Result(__cdecl*)(const PluginContext* context, const ActionRegistration* registration, ActionHandle* action) noexcept;

using UnregisterActionFn = Result(__cdecl*)(const PluginContext* context, ActionHandle action) noexcept;

using GetBindingFn = Result(__cdecl*)(const PluginContext* context, ActionHandle action, BindingSlot slot, Binding* binding) noexcept;

using RegisterKeyListenerFn = Result(__cdecl*)(const PluginContext* context, const KeyListenerRegistration* registration, KeyListenerHandle* listener) noexcept;

using UnregisterKeyListenerFn = Result(__cdecl*)(const PluginContext* context, KeyListenerHandle listener) noexcept;

} // namespace Input

struct InputService {
	static constexpr ServiceId Id         = ServiceId::Input;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                       serviceSize;
	uint32_t                       serviceVersion;
	/// Registers a named keyboard action for the local game's Controls menu.
	///
	/// The action becomes active when the plugin finishes loading. Its callback runs in the normal in-game keyboard
	/// context. A focused input box in a TextEntry plugin panel suppresses action presses.
	///
	/// D2RLoader copies the text and callback fields. It uses saved bindings in place of the supplied defaults.
	/// Keep logicalId stable and unique within the plugin so the player keeps those bindings.
	///
	/// Use a nonempty, null-terminated logicalId. It accepts lowercase ASCII letters, digits, hyphens, underscores,
	/// and periods.
	/// Use null-terminated UTF-8 for displayName and category. Each can have at most 2,147,483,647 bytes before the null.
	/// displayName must not be empty. An empty category uses Extensions. A null category is invalid.
	///
	/// Each default binding uses a supported key and at most one modifier. Shift, Control, and Alt cannot be the key.
	/// Use Key::None with Modifier::None for an unbound slot.
	/// @param context The plugin context with a nonempty plugin ID. It must not be null.
	/// @param registration A nonnull action description. Set structSize to ActionRegistrationSize and supply a callback.
	/// userData may be null.
	/// @param action A writable handle pointer. D2RLoader writes InvalidHandle before it validates the registration.
	/// @retval Success action has the new handle.
	/// @retval Conflict An action with this logicalId is already registered for this plugin ID and is not closing.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument A required pointer is null, the plugin ID is empty, structSize is less than
	/// ActionRegistrationRequiredSize, or the registration text or a default binding is invalid.
	/// @retval Busy The plugin is active. Register an action while the plugin loads.
	/// @retval OwnerInactive D2RLoader could not grant access to the plugin context for registration.
	/// @retval Unavailable An exception prevented D2RLoader from preparing or storing the action.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example when it read or wrote plugin memory.
	/// @side client
	/// @thread any
	/// @when load
	/// @since 0.2.0
	Input::RegisterActionFn        registerAction;
	/// Removes an action that the plugin registered.
	///
	/// The call waits for callbacks for this action to finish, unless the action's callback is making the call.
	/// @param context The plugin context. It must not be null.
	/// @param action The handle from registerAction.
	/// @retval Success D2RLoader removed the action.
	/// @retval NotFound No registered action has this handle.
	/// @retval OwnerMismatch The action is built in or belongs to a different plugin instance.
	/// @retval InvalidArgument context is null or action is InvalidHandle.
	/// @retval OwnerInactive D2RLoader could not grant access to the plugin context for cleanup.
	/// @retval Unavailable An exception prevented D2RLoader from finishing the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Input::UnregisterActionFn      unregisterAction;
	/// Reads the current binding in one slot of an action that the plugin registered.
	/// @param context The plugin context. It must not be null.
	/// @param action The handle from registerAction.
	/// @param slot Primary or Secondary.
	/// @param binding A writable binding pointer. An unbound slot has Key::None and Modifier::None.
	/// @retval Success binding has the current binding for the slot.
	/// @retval NotFound No registered action has this handle.
	/// @retval OwnerMismatch The action is built in or belongs to a different plugin instance.
	/// @retval InvalidArgument context or binding is null, action is InvalidHandle, or slot is invalid.
	/// @retval OwnerInactive D2RLoader could not grant access to the plugin context, or the action is closing.
	/// @retval Unavailable An exception prevented D2RLoader from reading the binding.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example when it wrote the binding.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Input::GetBindingFn            getBinding;
	/// Registers a listener for key presses and releases on the local client.
	///
	/// The listener becomes active when the plugin finishes loading. On the key-down path, listeners run before plugin
	/// actions and D2R key bindings. Return Block to stop later listeners and consume the event on the listener path.
	/// Blocking a key-up event does not stop releases for plugin actions that were already pressed. A separate key-up
	/// path can release pressed plugin actions and call the native key-up handler without the listeners.
	/// @param context The plugin context. It must not be null.
	/// @param registration A nonnull listener description. Set structSize to KeyListenerRegistrationSize.
	/// Supply a callback. userData may be null.
	/// @param listener A writable handle pointer. D2RLoader writes InvalidKeyListenerHandle before validation.
	/// @retval Success listener has the new handle.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument A required pointer is null or structSize is less than KeyListenerRegistrationRequiredSize.
	/// @retval Busy The plugin is active. Register a listener while the plugin loads.
	/// @retval OwnerInactive D2RLoader could not grant access to the plugin context for registration.
	/// @retval Unavailable An exception prevented D2RLoader from storing the listener.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example when it read or wrote plugin memory.
	/// If the final write of the handle fails, the listener remains registered.
	/// @side client
	/// @thread any
	/// @when load
	/// @since 0.4.0
	Input::RegisterKeyListenerFn   registerKeyListener;
	/// Removes a key listener that the plugin registered.
	///
	/// The call waits for callbacks for this listener to finish, unless the listener's callback is making the call.
	/// @param context The plugin context. It must not be null.
	/// @param listener The handle from registerKeyListener.
	/// @retval Success D2RLoader removed the listener.
	/// @retval NotFound No registered listener has this handle.
	/// @retval OwnerMismatch The listener belongs to a different plugin instance.
	/// @retval InvalidArgument context is null or listener is InvalidKeyListenerHandle.
	/// @retval OwnerInactive D2RLoader could not grant access to the plugin context for cleanup.
	/// @retval Unavailable An exception prevented D2RLoader from finishing the removal.
	/// @retval CallbackFault D2RLoader caught a structured exception during the call.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.4.0
	Input::UnregisterKeyListenerFn unregisterKeyListener;
};

inline constexpr uint32_t InputServiceSize                          = static_cast<uint32_t>(sizeof(InputService));
inline constexpr uint32_t InputServiceRequiredSize                  = static_cast<uint32_t>(offsetof(InputService, getBinding) + sizeof(Input::GetBindingFn));
// Check these field ends before calling the appended key-listener functions.
inline constexpr uint32_t InputServiceRegisterKeyListenerFieldEnd   = static_cast<uint32_t>(offsetof(InputService, registerKeyListener) + sizeof(Input::RegisterKeyListenerFn));
inline constexpr uint32_t InputServiceUnregisterKeyListenerFieldEnd = static_cast<uint32_t>(offsetof(InputService, unregisterKeyListener) + sizeof(Input::UnregisterKeyListenerFn));

inline auto HasInputServiceField(const InputService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == InputService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(sizeof(Input::Key) == sizeof(uint32_t));
static_assert(sizeof(Input::Modifier) == sizeof(uint32_t));
static_assert(sizeof(Input::BindingSlot) == sizeof(uint32_t));
static_assert(sizeof(Input::ActionEventKind) == sizeof(uint32_t));
static_assert(sizeof(Input::ActionResult) == sizeof(uint32_t));
static_assert(sizeof(Input::Result) == sizeof(uint32_t));
static_assert(sizeof(Input::ActionHandle) == sizeof(uint64_t));
static_assert(sizeof(Input::KeyListenerHandle) == sizeof(uint64_t));
static_assert(sizeof(Input::KeyEventKind) == sizeof(uint32_t));
static_assert(sizeof(Input::KeyEventResult) == sizeof(uint32_t));
static_assert(offsetof(Input::KeyEvent, listener) == 8);
static_assert(offsetof(Input::KeyEvent, kind) == 16);
static_assert(offsetof(Input::KeyEvent, virtualKey) == 20);
static_assert(sizeof(Input::KeyEvent) == 32);
static_assert(offsetof(Input::KeyListenerRegistration, callback) == 8);
static_assert(offsetof(Input::KeyListenerRegistration, userData) == 16);
static_assert(sizeof(Input::KeyListenerRegistration) == 24);
static_assert(std::is_standard_layout_v<Input::Binding>);
static_assert(std::is_trivially_copyable_v<Input::Binding>);
static_assert(offsetof(Input::Binding, key) == 0);
static_assert(offsetof(Input::Binding, modifier) == 4);
static_assert(sizeof(Input::Binding) == 8);
static_assert(std::is_standard_layout_v<Input::ActionEvent>);
static_assert(std::is_trivially_copyable_v<Input::ActionEvent>);
static_assert(offsetof(Input::ActionEvent, action) == 8);
static_assert(offsetof(Input::ActionEvent, kind) == 16);
static_assert(offsetof(Input::ActionEvent, binding) == 24);
static_assert(sizeof(Input::ActionEvent) == 32);
static_assert(std::is_standard_layout_v<Input::ActionRegistration>);
static_assert(std::is_trivially_copyable_v<Input::ActionRegistration>);
static_assert(offsetof(Input::ActionRegistration, logicalId) == 8);
static_assert(offsetof(Input::ActionRegistration, displayName) == 16);
static_assert(offsetof(Input::ActionRegistration, category) == 24);
static_assert(offsetof(Input::ActionRegistration, defaultPrimary) == 32);
static_assert(offsetof(Input::ActionRegistration, defaultSecondary) == 40);
static_assert(offsetof(Input::ActionRegistration, callback) == 48);
static_assert(offsetof(Input::ActionRegistration, userData) == 56);
static_assert(sizeof(Input::ActionRegistration) == 64);
static_assert(std::is_standard_layout_v<InputService>);
static_assert(std::is_trivially_copyable_v<InputService>);
static_assert(offsetof(InputService, serviceSize) == 0);
static_assert(offsetof(InputService, serviceVersion) == 4);
static_assert(offsetof(InputService, registerAction) == 8);
static_assert(offsetof(InputService, unregisterAction) == 16);
static_assert(offsetof(InputService, getBinding) == 24);
static_assert(offsetof(InputService, registerKeyListener) == 32);
static_assert(offsetof(InputService, unregisterKeyListener) == 40);
static_assert(InputServiceRequiredSize == 32);
static_assert(InputServiceRegisterKeyListenerFieldEnd == 40);
static_assert(InputServiceUnregisterKeyListenerFieldEnd == 48);
static_assert(sizeof(InputService) == 48);

} // namespace D2RL
