#pragma once

#include <D2RLPlugin/services.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace D2RL {

struct PluginContext;

namespace Input {

using ActionHandle      = uint64_t;
using KeyListenerHandle = uint64_t;

inline constexpr ActionHandle      InvalidHandle            = 0;
inline constexpr KeyListenerHandle InvalidKeyListenerHandle = 0;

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
};

// These are stable virtual-key values. D2R's private modifier encoding is not
// part of the plugin ABI.
enum class Key : uint32_t {
	None        = 0x00,
	Backspace   = 0x08,
	Tab         = 0x09,
	Enter       = 0x0D,
	Shift       = 0x10,
	Control     = 0x11,
	Alt         = 0x12,
	Pause       = 0x13,
	CapsLock    = 0x14,
	Space       = 0x20,
	PageUp      = 0x21,
	PageDown    = 0x22,
	End         = 0x23,
	Home        = 0x24,
	Print       = 0x2A,
	PrintScreen = 0x2C,
	Insert      = 0x2D,
	Delete      = 0x2E,
	Help        = 0x2F,

	Number0 = 0x30,
	Number1 = 0x31,
	Number2 = 0x32,
	Number3 = 0x33,
	Number4 = 0x34,
	Number5 = 0x35,
	Number6 = 0x36,
	Number7 = 0x37,
	Number8 = 0x38,
	Number9 = 0x39,

	A = 0x41,
	B = 0x42,
	C = 0x43,
	D = 0x44,
	E = 0x45,
	F = 0x46,
	G = 0x47,
	H = 0x48,
	I = 0x49,
	J = 0x4A,
	K = 0x4B,
	L = 0x4C,
	M = 0x4D,
	N = 0x4E,
	O = 0x4F,
	P = 0x50,
	Q = 0x51,
	R = 0x52,
	S = 0x53,
	T = 0x54,
	U = 0x55,
	V = 0x56,
	W = 0x57,
	X = 0x58,
	Y = 0x59,
	Z = 0x5A,

	Numpad0  = 0x60,
	Numpad1  = 0x61,
	Numpad2  = 0x62,
	Numpad3  = 0x63,
	Numpad4  = 0x64,
	Numpad5  = 0x65,
	Numpad6  = 0x66,
	Numpad7  = 0x67,
	Numpad8  = 0x68,
	Numpad9  = 0x69,
	Multiply = 0x6A,
	Add      = 0x6B,
	Subtract = 0x6D,
	Decimal  = 0x6E,
	Divide   = 0x6F,

	F1  = 0x70,
	F2  = 0x71,
	F3  = 0x72,
	F4  = 0x73,
	F5  = 0x74,
	F6  = 0x75,
	F7  = 0x76,
	F8  = 0x77,
	F9  = 0x78,
	F10 = 0x79,
	F11 = 0x7A,
	F12 = 0x7B,
	F13 = 0x7C,
	F14 = 0x7D,
	F15 = 0x7E,
	F16 = 0x7F,
	F17 = 0x80,
	F18 = 0x81,
	F19 = 0x82,
	F20 = 0x83,
	F21 = 0x84,
	F22 = 0x85,
	F23 = 0x86,
	F24 = 0x87,

	ScrollLock   = 0x91,
	Semicolon    = 0xBA,
	Equals       = 0xBB,
	Comma        = 0xBC,
	Minus        = 0xBD,
	Period       = 0xBE,
	Slash        = 0xBF,
	Backquote    = 0xC0,
	LeftBracket  = 0xDB,
	Backslash    = 0xDC,
	RightBracket = 0xDD,
	Quote        = 0xDE,
};

// The native keyboard menu supports no modifier or exactly one modifier.
enum class Modifier : uint32_t {
	None    = 0,
	Shift   = 1,
	Control = 2,
	Alt     = 3,
};

enum class BindingSlot : uint32_t {
	Primary   = 0,
	Secondary = 1,
};

enum class ActionEventKind : uint32_t {
	Pressed  = 1,
	Released = 2,
};

enum class ActionResult : uint32_t {
	Ignored = 0,
	Handled = 1,
};

enum class KeyEventKind : uint32_t {
	Down = 1,
	Up   = 2,
};

enum class KeyEventResult : uint32_t {
	Continue = 0,
	Block    = 1,
};

struct KeyEvent {
	uint32_t          structSize;
	uint32_t          flags;
	KeyListenerHandle listener;
	KeyEventKind      kind;
	uint32_t          virtualKey;
	uint32_t          reserved;
};

using KeyListenerCallback = KeyEventResult(__cdecl*)(const PluginContext* context, const KeyEvent* event, void* userData) noexcept;

// Register a key listener while the plugin loads. It runs before plugin
// actions and D2R key bindings. Return Block to consume a key event.
struct KeyListenerRegistration {
	uint32_t            structSize;
	uint32_t            flags;
	KeyListenerCallback callback;
	void*               userData;
};

struct Binding {
	Key      key;
	Modifier modifier;
};

struct ActionEvent {
	uint32_t        structSize;
	uint32_t        flags;
	ActionHandle    action;
	ActionEventKind kind;
	uint32_t        reserved;
	Binding         binding;
};

using ActionCallback = ActionResult(__cdecl*)(const PluginContext* context, const ActionEvent* event, void* userData) noexcept;

// Register actions while the plugin is loading. D2RLoader copies all text and
// callback fields before returning. Keep logicalId stable, lowercase ASCII, and
// unique inside the plugin. An empty category uses "Extensions".
// V1 actions run in the normal in-game keyboard context. A TextEntry plugin
// panel suppresses actions while its input text box has focus.
struct ActionRegistration {
	uint32_t       structSize;
	uint32_t       flags;
	const char*    logicalId;
	const char*    displayName;
	const char*    category;
	Binding        defaultPrimary;
	Binding        defaultSecondary;
	ActionCallback callback;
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
