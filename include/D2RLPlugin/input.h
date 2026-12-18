#pragma once

#include <D2RLPlugin/services.h>
#include <D2RLPlugin/units.h>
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
/// Identifies a registered listener of an InputService function of SDK 0.6.0. D2RLoader assigns it.
/// InvalidListenerHandle (zero) identifies no listener.
/// @origin d2rloader
/// @since 0.6.0
using ListenerHandle    = uint64_t;
/// Identifies an open text session. InvalidTextSessionHandle (zero) identifies no session.
/// @origin d2rloader
/// @since 0.6.0
using TextSessionHandle = uint64_t;

inline constexpr ActionHandle      InvalidHandle            = 0;
inline constexpr KeyListenerHandle InvalidKeyListenerHandle = 0;
inline constexpr ListenerHandle    InvalidListenerHandle    = 0;
inline constexpr TextSessionHandle InvalidTextSessionHandle = 0;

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
	/// The function cannot run now. For registerKeyListener: the plugin is already active, and it can register key
	/// listeners only during load. For a text session: another session is open, or a game text box has the keys.
	Busy            = 6,
	/// The plugin context is unknown or D2RLoader cannot grant the required access to its registrations.
	OwnerInactive   = 7,
	/// The registration belongs to D2RLoader or to a different plugin instance.
	OwnerMismatch   = 8,
	/// The handle is no longer valid. InputService does not currently return this result.
	StaleHandle     = 9,
	/// D2RLoader could not safely read or write plugin memory, or it caught a structured exception during the call.
	CallbackFault   = 10,
	/// The call came from a thread that the function does not accept. D2RLoader changed nothing.
	/// @since 0.6.0
	WrongThread     = 11,
	/// The plugin already holds the most registrations of this kind.
	/// @since 0.6.0
	LimitReached    = 12,
	/// The buffer of the plugin is too small. D2RLoader wrote the size that the result needs.
	/// @since 0.6.0
	BufferTooSmall  = 13,
};

/// Names the keyboard keys, mouse buttons, and wheel steps that D2RLoader uses for action bindings.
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
	/// The middle mouse button, as the main key of an action binding.
	/// @since 0.6.0
	MiddleMouse  = 0x04,
	/// The first side mouse button (Windows XBUTTON1, usually Back), as the main key of an action binding.
	/// @since 0.6.0
	MouseBack    = 0x05,
	/// The second side mouse button (Windows XBUTTON2, usually Forward), as the main key of an action binding.
	/// @since 0.6.0
	MouseForward = 0x06,
	/// One wheel step up, as the main key of an action binding. It has no Windows virtual-key code.
	/// The action gets a press and at once a release for each step.
	/// @since 0.6.0
	WheelUp      = 0x100,
	/// One wheel step down, as the main key of an action binding. It has no Windows virtual-key code.
	/// The action gets a press and at once a release for each step.
	/// @since 0.6.0
	WheelDown    = 0x101,
};

/// Selects the modifiers of a keyboard or mouse binding. The Controls menu accepts any combination of Shift, Ctrl,
/// and Alt for a plugin action.
/// @origin d2rloader
/// @since 0.2.0
enum class Modifier : uint32_t {
	/// Requires that Shift, Ctrl, and Alt are all up.
	None            = 0,
	/// Requires Shift without Ctrl or Alt.
	Shift           = 1,
	/// Requires Ctrl without Shift or Alt.
	Control         = 2,
	/// Requires Alt without Shift or Ctrl.
	Alt             = 3,
	/// Requires Shift and Ctrl without Alt.
	/// @since 0.6.0
	ShiftControl    = 4,
	/// Requires Shift and Alt without Ctrl.
	/// @since 0.6.0
	ShiftAlt        = 5,
	/// Requires Ctrl and Alt without Shift.
	/// @since 0.6.0
	ControlAlt      = 6,
	/// Requires Shift, Ctrl, and Alt.
	/// @since 0.6.0
	ShiftControlAlt = 7,
};

/// Selects one binding of a registered action: the two keyboard or mouse bindings, or the controller binding.
/// @origin d2rloader
/// @since 0.2.0
enum class BindingSlot : uint32_t {
	/// Selects the primary binding, which D2RLoader tries first for this action.
	Primary    = 0,
	/// Selects the secondary binding, which D2RLoader tries if the primary did not consume the press.
	Secondary  = 1,
	/// Selects the controller binding. getBinding writes it as a Binding: key holds the ControllerButton and modifier
	/// holds the button that must be held with it. Read it with ToControllerBinding.
	/// @since 0.6.0
	Controller = 2,
};

/// Names a controller button after the game mapped the device to its buttons. The values are single bits, so a set
/// of buttons is a bit mask of these values.
/// @origin game
/// @since 0.6.0
enum class ControllerButton : uint32_t {
	/// No button. An unbound controller binding uses this value.
	None         = 0,
	/// Up on the directional pad.
	DPadUp       = 0x0001,
	/// Down on the directional pad.
	DPadDown     = 0x0002,
	/// Left on the directional pad.
	DPadLeft     = 0x0004,
	/// Right on the directional pad.
	DPadRight    = 0x0008,
	/// The Start or Menu button.
	Start        = 0x0010,
	/// The Select, Back, or View button.
	Select       = 0x0020,
	/// A press on the left stick.
	LeftStick    = 0x0040,
	/// A press on the right stick.
	RightStick   = 0x0080,
	/// The left bumper (LB, L1).
	LeftBumper   = 0x0100,
	/// The right bumper (RB, R1).
	RightBumper  = 0x0200,
	/// The left trigger as a button (LT, L2).
	LeftTrigger  = 0x0400,
	/// The right trigger as a button (RT, R2).
	RightTrigger = 0x0800,
	/// The bottom face button (A, Cross).
	A            = 0x1000,
	/// The right face button (B, Circle).
	B            = 0x2000,
	/// The left face button (X, Square).
	X            = 0x4000,
	/// The top face button (Y, Triangle).
	Y            = 0x8000,
};

/// Holds the controller binding of an action: one button, or one button while a second button is held.
/// @origin d2rloader
/// @since 0.6.0
struct ControllerBinding {
	/// The button that starts the action, or ControllerButton::None for no controller binding.
	ControllerButton button;
	/// The button that must be held when button is pressed, for example LeftBumper for LB+A. Use ControllerButton::None
	/// for a single button.
	ControllerButton holdButton;
};

/// Selects when an action can start.
/// @origin d2rloader
/// @since 0.6.0
enum class ActionContext : uint32_t {
	/// In the game world, as in SDK 0.5.0: not while a game text box or a TextEntry plugin panel has the keys.
	World  = 0,
	/// Only while the panel that ActionRegistration::panelName names is open and has the focus. The action has priority
	/// over a game binding and a World action of the same key or button.
	Panel  = 1,
	/// With each focus, but not while a game text box, a TextEntry plugin panel, or a text session has the keys.
	Always = 2,
};

/// Names the device of an input event or of an action press.
/// @origin d2rloader
/// @since 0.6.0
enum class InputDevice : uint32_t {
	/// No device. D2RLoader uses this value only in a field that it did not fill.
	None       = 0,
	/// The keyboard.
	Keyboard   = 1,
	/// The mouse.
	Mouse      = 2,
	/// The controller, after the game mapped it to its buttons.
	Controller = 3,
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

/// Holds an action binding. The plugin supplies keyboard and mouse defaults. For the controller slot, use
/// ToControllerBinding to read the result of getBinding.
/// @origin d2rloader
/// @since 0.2.0
struct Binding {
	/// The main key, mouse button, or wheel step. Use Key::None for an unbound slot.
	/// Shift, Control, and Alt are not valid main keys for plugin actions.
	Key      key;
	/// The required combination of modifiers. Use Modifier::None for no modifiers or an unbound slot.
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
	/// For a controller press, it has the form that BindingSlot::Controller describes.
	Binding         binding;
	/// The device of the press. Test ActionEventDeviceFieldEnd before you read it.
	/// @since 0.6.0
	InputDevice     device;
	/// Reserved for future use. D2RLoader sets this field to zero.
	/// @since 0.6.0
	uint32_t        reserved1;
};

/// Receives an action press or release for a binding on the local client.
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

/// Describes an action that the plugin registers, with its default keyboard, mouse, and controller bindings.
///
/// D2RLoader copies the text and callback fields before registration returns, and uses saved player bindings in
/// place of the supplied defaults. context selects when new presses can start the action. A focused input box in a
/// TextEntry plugin panel suppresses new presses, but an already pressed action can still receive its release.
///
/// Optional label keys use the same format as an action prompt. Start with an at sign followed by a local key
/// such as OpenBag or a qualified key such as d2r:strCancel. Use 2 to 255 printable ASCII characters including
/// the at sign, without spaces, then a null terminator. A local key uses the plugin ID as its namespace. D2RLoader copies
/// each key and uses the corresponding text field if the key is absent or the lookup returns no text.
/// @origin d2rloader
/// @since 0.2.0
struct ActionRegistration {
	/// The size of this structure in bytes. Set it to ActionRegistrationSize.
	uint32_t          structSize;
	/// Action registration flags. Set this field to zero.
	uint32_t          flags;
	/// The nonempty ID of the action, as null-terminated ASCII. Use only lowercase letters, digits, hyphens,
	/// underscores, and periods. Keep it unique within the plugin and stable so players keep their saved bindings.
	const char*       logicalId;
	/// The action name in the Controls menu, as nonempty, null-terminated UTF-8. The limit is 2,147,483,647 bytes
	/// before the null terminator.
	const char*       displayName;
	/// The Controls menu heading, as null-terminated UTF-8. The limit is 2,147,483,647 bytes before the null terminator.
	/// An empty string uses Extensions. This pointer must not be null.
	const char*       category;
	/// The default for the first binding slot. Use Key::None and Modifier::None to leave it unbound by default.
	Binding           defaultPrimary;
	/// The default for the alternate binding slot. Use Key::None and Modifier::None for no alternate key by default.
	Binding           defaultSecondary;
	/// The function that receives action presses and releases. It must not be null.
	ActionCallback    callback;
	/// A plugin pointer that D2RLoader passes unchanged to the action callback. It may be null.
	void*             userData;
	/// The default controller binding. Use ControllerButton::None in both fields for no controller binding.
	/// D2RLoader reads this field only when structSize reaches ActionRegistrationControllerFieldEnd.
	/// @since 0.6.0
	ControllerBinding defaultController;
	/// When the action can start. D2RLoader reads this field and panelName only when structSize reaches
	/// ActionRegistrationContextFieldEnd. A shorter registration uses ActionContext::World.
	/// @since 0.6.0
	ActionContext     context;
	/// Reserved for future use. Set this field to zero.
	/// @since 0.6.0
	uint32_t          reserved;
	/// For ActionContext::Panel: the localId of a panel of this plugin, or the widget name of a stock panel with the
	/// prefix "d2r:", for example "d2r:WaypointPanel". Null-terminated ASCII. For the other contexts it must be null.
	/// @since 0.6.0
	const char*       panelName;
	/// Optional key for displayName in Controls and conflict hints. Set it to null for literal text.
	/// D2RLoader reads it only when structSize reaches ActionRegistrationDisplayNameKeyFieldEnd.
	/// @since 0.6.0
	const char*       displayNameKey;
	/// Optional key for the category heading and conflict hints. Set it to null for literal text.
	/// D2RLoader reads it only when structSize reaches ActionRegistrationCategoryKeyFieldEnd.
	/// @since 0.6.0
	const char*       categoryKey;
};

/// Selects where an input listener runs on the input path.
/// @origin d2rloader
/// @since 0.6.0
enum class InputStage : uint32_t {
	/// Before the game UI and each game binding. Gets keyboard, mouse, and controller events.
	First     = 0,
	/// After the game UI did not consume the event, before the game bindings and the world action.
	/// Gets keyboard and mouse events only.
	Unhandled = 1,
};

/// Selects the devices of an input listener. Combine the bits.
/// @origin d2rloader
/// @since 0.6.0
enum class InputDeviceMask : uint32_t {
	/// The keyboard.
	Keyboard   = 0x00000001U,
	/// The mouse.
	Mouse      = 0x00000002U,
	/// The controller.
	Controller = 0x00000004U,
};

/// Selects the events of an input listener. Combine the bits. Mouse moves and controller axis changes come only to a
/// listener that selects them.
/// @origin d2rloader
/// @since 0.6.0
enum class InputEventMask : uint32_t {
	/// Key down, repeat, and up events.
	Key              = 0x00000001U,
	/// Mouse button down and up events.
	MouseButton      = 0x00000002U,
	/// Pointer moves.
	MouseMove        = 0x00000004U,
	/// Wheel steps.
	Wheel            = 0x00000008U,
	/// Controller button down and up events.
	ControllerButton = 0x00000010U,
	/// Controller stick and trigger changes.
	ControllerAxis   = 0x00000020U,
};

/// Describes an input event. D2RLoader sets it for the listener callback.
/// @origin d2rloader
/// @since 0.6.0
enum class InputEventKind : uint32_t {
	/// A key or button went down.
	Down   = 1,
	/// A key or button went up.
	Up     = 2,
	/// A held key repeats.
	Repeat = 3,
	/// The pointer moved.
	Move   = 4,
	/// The wheel turned. InputEvent::wheelSteps has the steps.
	Wheel  = 5,
	/// A stick or trigger changed. InputEvent::axisX and axisY have the values.
	Axis   = 6,
	/// The listener owned this key or button, and D2RLoader ended the press without an up event. The cause is the
	/// focus loss of the window, a controller change, an input mode change, or the unload of the plugin.
	Cancel = 7,
};

/// Names a mouse button in InputEvent::code and in the InputState button mask.
/// @origin d2rloader
/// @since 0.6.0
enum class MouseButton : uint32_t {
	/// No button.
	None    = 0,
	/// The left button.
	Left    = 1,
	/// The right button.
	Right   = 2,
	/// The middle button.
	Middle  = 3,
	/// The first side button (Windows XBUTTON1).
	Back    = 4,
	/// The second side button (Windows XBUTTON2).
	Forward = 5,
};

/// Names a stick or a trigger in InputEvent::code for an Axis event.
/// @origin d2rloader
/// @since 0.6.0
enum class ControllerAxis : uint32_t {
	/// The left stick. axisX and axisY are from -1 to 1. Up is positive.
	LeftStick    = 0,
	/// The right stick. axisX and axisY are from -1 to 1. Up is positive.
	RightStick   = 1,
	/// The left trigger. axisX is the pressure from 0 to 1. axisY is zero.
	LeftTrigger  = 2,
	/// The right trigger. axisX is the pressure from 0 to 1. axisY is zero.
	RightTrigger = 3,
};

/// The held modifier keys, left and right separate. Combine the bits.
/// @origin d2rloader
/// @since 0.6.0
enum class ModifierState : uint32_t {
	/// The left Shift key.
	LeftShift    = 0x00000001U,
	/// The right Shift key.
	RightShift   = 0x00000002U,
	/// The left Ctrl key.
	LeftControl  = 0x00000004U,
	/// The right Ctrl key.
	RightControl = 0x00000008U,
	/// The left Alt key.
	LeftAlt      = 0x00000010U,
	/// The right Alt key (AltGr on some layouts).
	RightAlt     = 0x00000020U,
};

/// The plugin returns this value to say whether its input listener consumed an event.
/// @origin d2rloader
/// @since 0.6.0
enum class InputEventResult : uint32_t {
	/// The event continues to later listeners and to the game.
	Native  = 0,
	/// The game and the later listeners do not get the event. For a down event, the listener owns the key or button
	/// until its up or cancel event.
	Consume = 1,
};

/// Holds one input event. D2RLoader fills it for the input listener callback.
///
/// The event is valid only during the callback. The only field that the listener can change is remap.
/// @origin d2rloader
/// @since 0.6.0
struct InputEvent {
	/// The size of this structure in bytes. D2RLoader sets it to InputEventSize.
	uint32_t       structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t       flags;
	/// The handle of the listener that gets this event.
	ListenerHandle listener;
	/// The device of the event.
	InputDevice    device;
	/// The kind of the event.
	InputEventKind kind;
	/// The key or button: a Windows virtual-key code for the keyboard (left and right Shift, Ctrl, and Alt have their
	/// own codes 0xA0 to 0xA5), a MouseButton for the mouse, a ControllerButton for a controller button, or a
	/// ControllerAxis for an Axis event. Zero for Move and Wheel.
	uint32_t       code;
	/// The held modifier keys as ModifierState bits.
	uint32_t       modifiers;
	/// The pointer position in client pixels of the game window. It can be outside the window during a drag.
	int32_t        pointerX;
	/// The pointer position in client pixels of the game window.
	int32_t        pointerY;
	/// The pointer position in the UI coordinates of the game.
	float          uiX;
	/// The pointer position in the UI coordinates of the game.
	float          uiY;
	/// The wheel steps of a Wheel event. Positive is up. Zero for the other kinds.
	int32_t        wheelSteps;
	/// The first axis value of an Axis event. Zero for the other kinds.
	float          axisX;
	/// The second axis value of an Axis event. Zero for the other kinds.
	float          axisY;
	/// The device generation. The game has no such value, so D2RLoader sets it to zero (see ControllerInfo).
	uint32_t       deviceGeneration;
	/// A number that increases by one for each event on the input path.
	uint64_t       sequence;
	/// For a controller button Down event at the stage First: set it to a different ControllerButton to remap the
	/// press. The game then gets the down and the up event of that button. D2RLoader sets it to code and ignores it
	/// for the other events.
	uint32_t       remap;
	uint32_t       reserved1;
};

/// Receives an input event on the stage of the listener.
///
/// After a controller button remap, each listener that received the press gets the release as the button it saw on the press.
/// A callback that faults three times is removed.
/// @param context The context of the plugin that registered the listener.
/// @param event The input event. It is valid only during this call. The listener can change only remap.
/// @param userData The pointer from InputListenerRegistration. It can be null.
/// @retval Native The event continues to later listeners and to the game.
/// @retval Consume The game and the later listeners do not get the event.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using InputListenerCallback = InputEventResult(__cdecl*)(const PluginContext* context, InputEvent* event, void* userData) noexcept;

/// Describes an input listener. The plugin fills it for registerInputListener.
/// @origin d2rloader
/// @since 0.6.0
struct InputListenerRegistration {
	/// The size of this structure in bytes. Set it to InputListenerRegistrationSize.
	uint32_t              structSize;
	/// Registration flags. Set this field to zero.
	uint32_t              flags;
	/// The order among the listeners of one stage. Higher values run first, then plugin load order, then registration
	/// order.
	int32_t               priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t              reserved;
	/// The stage of the listener.
	InputStage            stage;
	/// The devices as InputDeviceMask bits. It must not be zero. Controller is invalid with InputStage::Unhandled.
	uint32_t              devices;
	/// The events as InputEventMask bits. It must not be zero.
	uint32_t              events;
	/// Reserved for future use. Set this field to zero.
	uint32_t              reserved1;
	/// The function that gets the events. It must not be null.
	InputListenerCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to callback. It can be null.
	void*                 userData;
};

/// The flags of InputState.
/// @origin d2rloader
/// @since 0.6.0
enum class InputStateFlags : uint32_t {
	/// The game window has the focus.
	WindowFocused = 0x00000001U,
	/// The pointer is on a game UI control.
	PointerOnUi   = 0x00000002U,
	/// A game text box, a TextEntry plugin panel, or a text session has the keys.
	TextHasKeys   = 0x00000004U,
};

/// A copy of the keyboard and mouse state. The plugin passes it to getInputState.
/// @origin d2rloader
/// @since 0.6.0
struct InputState {
	/// The size of this structure in bytes. Set it to InputStateSize.
	uint32_t structSize;
	/// InputStateFlags bits.
	uint32_t flags;
	/// The held keys: one bit for each Windows virtual-key code, bit (code % 8) of byte (code / 8). Left and right
	/// Shift, Ctrl, and Alt are separate keys (0xA0 to 0xA5). The codes 0x10, 0x11, and 0x12 are set when either key of
	/// the pair is held. Mouse button codes are not set. Read a key with IsKeyHeld.
	uint8_t  heldKeys[32];
	/// The held mouse buttons: bit (MouseButton - 1) for each held button.
	uint32_t mouseButtons;
	/// The pointer position in client pixels of the game window.
	int32_t  pointerX;
	/// The pointer position in client pixels of the game window.
	int32_t  pointerY;
	/// The pointer position in the UI coordinates of the game.
	float    uiX;
	/// The pointer position in the UI coordinates of the game.
	float    uiY;
	/// The wheel steps since the client update before. Positive is up.
	int32_t  wheelSteps;
	/// A number that increases by one for each published state.
	uint64_t sequence;
};

/// Selects which controller state getControllerState gives.
/// @origin d2rloader
/// @since 0.6.0
enum class ControllerView : uint32_t {
	/// The state that the device gave, before the input listeners.
	Device    = 0,
	/// The state that the game got, after Consume and remap of the input listeners.
	Effective = 1,
};

/// The validity flags of ControllerState and the capability flags of ControllerInfo. Combine the bits.
/// @origin d2rloader
/// @since 0.6.0
enum class ControllerValue : uint32_t {
	/// The button masks.
	Buttons          = 0x00000001U,
	/// The left stick.
	LeftStick        = 0x00000002U,
	/// The right stick.
	RightStick       = 0x00000004U,
	/// The measured pressure of the left trigger.
	LeftTrigger      = 0x00000008U,
	/// The measured pressure of the right trigger.
	RightTrigger     = 0x00000010U,
	/// The device generation. The game has no such value, so this bit is never set.
	DeviceGeneration = 0x00000020U,
	/// A touch pad. Used only in ControllerInfo::capabilities.
	TouchPad         = 0x00000040U,
	/// Back buttons (paddles). Used only in ControllerInfo::capabilities.
	BackButtons      = 0x00000080U,
};

/// A copy of the controller state of the last controller poll. The plugin passes it to getControllerState.
/// @origin d2rloader
/// @since 0.6.0
struct ControllerState {
	/// The size of this structure in bytes. Set it to ControllerStateSize.
	uint32_t structSize;
	/// ControllerValue bits: the values that are valid. A value without its bit is zero.
	uint32_t valid;
	/// The held buttons as a mask of ControllerButton bits.
	uint32_t held;
	/// The buttons that went down since the client update before.
	uint32_t pressed;
	/// The buttons that went up since the client update before.
	uint32_t released;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t reserved;
	/// The left stick, from -1 to 1. Up is positive.
	float    leftX;
	/// The left stick, from -1 to 1. Up is positive.
	float    leftY;
	/// The right stick, from -1 to 1. Up is positive.
	float    rightX;
	/// The right stick, from -1 to 1. Up is positive.
	float    rightY;
	/// The pressure of the left trigger, from 0 to 1.
	float    leftTrigger;
	/// The pressure of the right trigger, from 0 to 1.
	float    rightTrigger;
	/// The device generation. The game has no such value: this field is zero, and valid has no DeviceGeneration bit.
	uint32_t deviceGeneration;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t reserved1;
	/// A number that increases by one for each published state.
	uint64_t sequence;
};

/// The device family of a controller, for button prompts.
/// @origin game
/// @since 0.6.0
enum class ControllerFamily : uint32_t {
	/// No controller, or a family that the game does not name.
	Unknown     = 0,
	/// An Xbox controller or an XInput device.
	Xbox        = 1,
	/// A PlayStation controller.
	PlayStation = 2,
	/// A Nintendo controller.
	Nintendo    = 3,
	/// A Steam Deck or a controller through Steam Input.
	SteamDeck   = 4,
};

/// Says why a controller capability is absent.
/// @origin d2rloader
/// @since 0.6.0
enum class AbsentReason : uint32_t {
	/// The capability is present.
	Present         = 0,
	/// No controller is connected.
	NotConnected    = 1,
	/// The game reads it on another device family, and the device of this family does not have it.
	DeviceLacks     = 2,
	/// The game reads it on no device family.
	GameDoesNotRead = 3,
};

/// The flags of ControllerInfo.
/// @origin d2rloader
/// @since 0.6.0
enum class ControllerInfoFlags : uint32_t {
	/// A controller is connected.
	Connected = 0x00000001U,
};

/// Describes the controller. The plugin passes it to getControllerInfo.
/// @origin d2rloader
/// @since 0.6.0
struct ControllerInfo {
	/// The size of this structure in bytes. Set it to ControllerInfoSize.
	uint32_t         structSize;
	/// ControllerInfoFlags bits.
	uint32_t         flags;
	/// The device family for prompts.
	ControllerFamily family;
	/// ControllerValue bits of the capabilities that the device has: LeftTrigger and RightTrigger for measured
	/// trigger pressure, TouchPad, BackButtons, and DeviceGeneration.
	uint32_t         capabilities;
	/// Why the measured trigger pressure is absent, or Present.
	AbsentReason     triggerPressure;
	/// Why the touch pad is absent, or Present.
	AbsentReason     touchPad;
	/// Why the back buttons are absent, or Present.
	AbsentReason     backButtons;
	/// Why the device generation is absent. The game has no such value, so it is GameDoesNotRead.
	AbsentReason     deviceGeneration;
};

/// The input mode of the game.
/// @origin game
/// @since 0.6.0
enum class InputMode : uint32_t {
	/// Keyboard and mouse.
	KeyboardMouse = 0,
	/// Controller.
	Controller    = 1,
};

/// The flags of InputModeInfo.
/// @origin d2rloader
/// @since 0.6.0
enum class InputModeFlags : uint32_t {
	/// The game uses its handheld layout (for example on a Steam Deck).
	Handheld = 0x00000001U,
};

/// The input mode of the game. The plugin passes it to getInputMode, and the input mode notice gets it.
/// @origin d2rloader
/// @since 0.6.0
struct InputModeInfo {
	/// The size of this structure in bytes. Set it to InputModeInfoSize.
	uint32_t  structSize;
	/// InputModeFlags bits.
	uint32_t  flags;
	/// The input mode.
	InputMode mode;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t  reserved;
};

/// Holds an input mode change. D2RLoader fills it for the notice callback.
/// @origin d2rloader
/// @since 0.6.0
struct InputModeEvent {
	/// The size of this structure in bytes. D2RLoader sets it to InputModeEventSize.
	uint32_t       structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t       flags;
	/// The handle of the listener that gets this event.
	ListenerHandle listener;
	/// The mode before the change.
	InputModeInfo  previous;
	/// The mode after the change.
	InputModeInfo  current;
};

/// Receives an input mode change after the game changed the mode.
/// @param context The context of the plugin that registered the listener.
/// @param event The change. It is valid only during this call.
/// @param userData The pointer from InputModeListenerRegistration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using InputModeCallback = void(__cdecl*)(const PluginContext* context, const InputModeEvent* event, void* userData) noexcept;

/// Describes an input mode listener. The plugin fills it for registerInputModeListener.
/// @origin d2rloader
/// @since 0.6.0
struct InputModeListenerRegistration {
	/// The size of this structure in bytes. Set it to InputModeListenerRegistrationSize.
	uint32_t          structSize;
	/// Registration flags. Set this field to zero.
	uint32_t          flags;
	/// The order of the notices. Higher values run first, then plugin load order, then registration order.
	int32_t           priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t          reserved;
	/// The function that gets the notices. It must not be null.
	InputModeCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to callback. It can be null.
	void*             userData;
};

/// The hand side of a skill.
/// @origin game
/// @since 0.6.0
enum class SkillHand : uint32_t {
	/// The left skill.
	Left  = 0,
	/// The right skill.
	Right = 1,
};

/// The flags of ControllerSkillInfo.
/// @origin d2rloader
/// @since 0.6.0
enum class ControllerSkillFlags : uint32_t {
	/// The player assigned a skill to the button.
	Assigned = 0x00000001U,
};

/// The skill that the player assigned to a controller button. The plugin passes it to getControllerSkill.
/// @origin d2rloader
/// @since 0.6.0
struct ControllerSkillInfo {
	/// The size of this structure in bytes. Set it to ControllerSkillInfoSize.
	uint32_t  structSize;
	/// ControllerSkillFlags bits.
	uint32_t  flags;
	/// The skill ID (the row of skills.txt). Zero when flags has no Assigned bit.
	uint32_t  skillId;
	/// The hand side that the game uses for the skill.
	SkillHand hand;
};

/// The mouse button of a world action.
/// @origin game
/// @since 0.6.0
enum class WorldActionButton : uint32_t {
	/// The left button.
	Left  = 0,
	/// The right button.
	Right = 1,
};

/// The phase of a world action.
/// @origin game
/// @since 0.6.0
enum class WorldActionPhase : uint32_t {
	/// The press of the button.
	Press   = 1,
	/// A repeat while the button is held.
	Held    = 2,
	/// The release of the button.
	Release = 3,
};

/// The run and stand-still flags of a world action. Combine the bits.
/// @origin game
/// @since 0.6.0
enum class WorldActionFlags : uint32_t {
	/// The player runs.
	Run        = 0x00000001U,
	/// The player stands still and acts at the position.
	StandStill = 0x00000002U,
};

/// The flags that D2RLoader sets in WorldActionEvent::flags.
/// @origin d2rloader
/// @since 0.6.0
enum class WorldActionEventFlags : uint32_t {
	/// The action has a target unit in target.
	HasTarget = 0x00000001U,
};

/// The decision of a world action listener.
/// @origin d2rloader
/// @since 0.6.0
enum class WorldActionDecision : uint32_t {
	/// The game does the action with the current actionFlags.
	Native = 0,
	/// The game does not do the action. Skip at a press also stops the held repeat of that press.
	Skip   = 1,
};

/// Holds a world action of the local player before the game starts it. D2RLoader fills it for the decision callback.
/// @origin d2rloader
/// @since 0.6.0
struct WorldActionEvent {
	/// The size of this structure in bytes. D2RLoader sets it to WorldActionEventSize.
	uint32_t            structSize;
	/// WorldActionEventFlags bits.
	uint32_t            flags;
	/// The handle of the listener that gets this event.
	ListenerHandle      listener;
	/// The mouse button.
	WorldActionButton   button;
	/// The phase.
	WorldActionPhase    phase;
	/// The world position (subtile X).
	int32_t             worldX;
	/// The world position (subtile Y).
	int32_t             worldY;
	/// WorldActionFlags bits. The listener can change Run and StandStill.
	uint32_t            actionFlags;
	/// The decision. D2RLoader sets Native. The listener can set Skip.
	WorldActionDecision decision;
	/// The target unit when flags has HasTarget. Otherwise its structSize is zero.
	Units::UnitInfo     target;
};

/// Decides a world action of the local player before the game starts it.
///
/// The game has read the mouse and found the target. It has not started the action. A callback that faults three times
/// is removed.
/// @param context The context of the plugin that registered the listener.
/// @param event The action. It is valid only during this call. The listener can change actionFlags and decision.
/// @param userData The pointer from WorldActionListenerRegistration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using WorldActionCallback = void(__cdecl*)(const PluginContext* context, WorldActionEvent* event, void* userData) noexcept;

/// Describes a world action listener. The plugin fills it for registerWorldActionListener.
/// @origin d2rloader
/// @since 0.6.0
struct WorldActionListenerRegistration {
	/// The size of this structure in bytes. Set it to WorldActionListenerRegistrationSize.
	uint32_t            structSize;
	/// Registration flags. Set this field to zero.
	uint32_t            flags;
	/// The order of the decisions. Higher values run first, then plugin load order, then registration order.
	int32_t             priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t            reserved;
	/// The function that gets the decisions. It must not be null.
	WorldActionCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to callback. It can be null.
	void*               userData;
};

/// A world action that the plugin starts with startWorldAction.
/// @origin d2rloader
/// @since 0.6.0
struct WorldActionRequest {
	/// The size of this structure in bytes. Set it to WorldActionRequestSize.
	uint32_t          structSize;
	/// WorldActionFlags bits.
	uint32_t          flags;
	/// The mouse button whose action the player does.
	WorldActionButton button;
	/// Reserved for future use. Set this field to zero.
	uint32_t          reserved;
	/// The world position (subtile X). D2RLoader ignores it when target is a unit.
	int32_t           worldX;
	/// The world position (subtile Y). D2RLoader ignores it when target is a unit.
	int32_t           worldY;
	/// The target unit, or InvalidUnitHandle for the position.
	UnitHandle        target;
};

/// Describes a text event. D2RLoader sets it for the text session callback.
/// @origin d2rloader
/// @since 0.6.0
enum class TextEventKind : uint32_t {
	/// A character of the active keyboard layout, also from a dead key. codePoint has it.
	Character         = 1,
	/// The composition text of an input method changed. text has it.
	CompositionUpdate = 2,
	/// The input method ended the composition. text has the result, which also comes as Character events.
	CompositionEnd    = 3,
	/// An edit key went down: Backspace, Delete, an arrow key, Home, End, Enter, Escape, or Tab. virtualKey has it.
	EditKey           = 4,
	/// D2RLoader ended the session. endReason has the cause. The handle is invalid after this event.
	Ended             = 5,
};

/// The cause of a session end.
/// @origin d2rloader
/// @since 0.6.0
enum class TextSessionEndReason : uint32_t {
	/// No end. Used for the other event kinds.
	None         = 0,
	/// The game window lost the focus.
	FocusLost    = 1,
	/// A game text box took the keys.
	GameTextBox  = 2,
	/// The plugin unloads.
	PluginUnload = 3,
};

/// Holds a text event. D2RLoader fills it for the text session callback.
/// @origin d2rloader
/// @since 0.6.0
struct TextEvent {
	/// The size of this structure in bytes. D2RLoader sets it to TextEventSize.
	uint32_t             structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t             flags;
	/// The session.
	TextSessionHandle    session;
	/// The kind of the event.
	TextEventKind        kind;
	/// The Unicode code point of a Character event. Zero for the other kinds.
	uint32_t             codePoint;
	/// The Windows virtual-key code of an EditKey event. Zero for the other kinds.
	uint32_t             virtualKey;
	/// The held modifier keys as ModifierState bits.
	uint32_t             modifiers;
	/// The composition text as null-terminated UTF-8 for CompositionUpdate and CompositionEnd. Otherwise an empty string.
	/// It is valid only during the callback.
	const char*          text;
	/// The bytes of text before the null.
	uint32_t             textSize;
	/// The cause of an Ended event.
	TextSessionEndReason endReason;
};

/// Receives the text events of a session.
/// @param context The context of the plugin that opened the session.
/// @param event The text event. It is valid only during this call.
/// @param userData The pointer from TextSessionRegistration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using TextSessionCallback = void(__cdecl*)(const PluginContext* context, const TextEvent* event, void* userData) noexcept;

/// Describes a text session. The plugin fills it for beginTextSession.
/// @origin d2rloader
/// @since 0.6.0
struct TextSessionRegistration {
	/// The size of this structure in bytes. Set it to TextSessionRegistrationSize.
	uint32_t            structSize;
	/// Registration flags. Set this field to zero.
	uint32_t            flags;
	/// Set this field to zero. One session is open at a time, so no order applies.
	int32_t             priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t            reserved;
	/// The function that gets the text events. It must not be null.
	TextSessionCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to callback. It can be null.
	void*               userData;
};

/// A rectangle in client pixels of the game window.
/// @origin d2rloader
/// @since 0.6.0
struct WindowRect {
	/// The left edge.
	int32_t x;
	/// The top edge.
	int32_t y;
	/// The width.
	int32_t width;
	/// The height.
	int32_t height;
};

/// The flags of GameWindowInfo.
/// @origin d2rloader
/// @since 0.6.0
enum class GameWindowFlags : uint32_t {
	/// The game window has the focus.
	Focused    = 0x00000001U,
	/// The game window is minimized.
	Minimized  = 0x00000002U,
	/// The game runs in fullscreen.
	Fullscreen = 0x00000004U,
};

/// Describes the game window. The plugin passes it to getGameWindowInfo, and the window notice gets it.
/// @origin d2rloader
/// @since 0.6.0
struct GameWindowInfo {
	/// The size of this structure in bytes. Set it to GameWindowInfoSize.
	uint32_t  structSize;
	/// GameWindowFlags bits.
	uint32_t  flags;
	/// The native window handle (HWND), for the owner and the position of a plugin window. A replaced window procedure
	/// on this window is not supported.
	uintptr_t window;
	/// The screen position of the client area, in pixels.
	int32_t   clientX;
	/// The screen position of the client area, in pixels.
	int32_t   clientY;
	/// The client width in pixels.
	int32_t   clientWidth;
	/// The client height in pixels.
	int32_t   clientHeight;
	/// The DPI of the window. 96 is a scale of 1.
	uint32_t  dpi;
	/// The DPI scale (dpi / 96).
	float     dpiScale;
	/// The ID of the thread that owns the window and runs its message loop.
	uint32_t  threadId;
	/// Reserved. D2RLoader sets this field to zero.
	uint32_t  reserved;
};

/// The changes of a window notice. Combine the bits.
/// @origin d2rloader
/// @since 0.6.0
enum class WindowChange : uint32_t {
	/// The client size changed.
	Size        = 0x00000001U,
	/// The position changed.
	Position    = 0x00000002U,
	/// The DPI changed.
	Dpi         = 0x00000004U,
	/// The window got the focus.
	FocusGained = 0x00000008U,
	/// The window lost the focus.
	FocusLost   = 0x00000010U,
	/// The window was minimized.
	Minimized   = 0x00000020U,
	/// The window was restored from minimized.
	Restored    = 0x00000040U,
};

/// Holds a window change. D2RLoader fills it for the notice callback.
/// @origin d2rloader
/// @since 0.6.0
struct WindowEvent {
	/// The size of this structure in bytes. D2RLoader sets it to WindowEventSize.
	uint32_t       structSize;
	/// Event flags. D2RLoader sets this field to zero.
	uint32_t       flags;
	/// The handle of the listener that gets this event.
	ListenerHandle listener;
	/// WindowChange bits.
	uint32_t       changes;
	/// Reserved for future use. D2RLoader sets this field to zero.
	uint32_t       reserved;
	/// The window after the change.
	GameWindowInfo window;
};

/// Receives a change of the game window after the window procedure handled it.
/// @param context The context of the plugin that registered the listener.
/// @param event The change. It is valid only during this call.
/// @param userData The pointer from WindowListenerRegistration. It can be null.
/// @side client
/// @thread ui
/// @origin d2rloader
/// @since 0.6.0
using WindowCallback = void(__cdecl*)(const PluginContext* context, const WindowEvent* event, void* userData) noexcept;

/// Describes a window listener. The plugin fills it for registerWindowListener.
/// @origin d2rloader
/// @since 0.6.0
struct WindowListenerRegistration {
	/// The size of this structure in bytes. Set it to WindowListenerRegistrationSize.
	uint32_t       structSize;
	/// Registration flags. Set this field to zero.
	uint32_t       flags;
	/// The order of the notices. Higher values run first, then plugin load order, then registration order.
	int32_t        priority;
	/// Reserved for future use. Set this field to zero.
	uint32_t       reserved;
	/// The function that gets the notices. It must not be null.
	WindowCallback callback;
	/// A plugin pointer that D2RLoader passes unchanged to callback. It can be null.
	void*          userData;
};

inline auto IsKeyHeld(const InputState& state, uint32_t virtualKey) noexcept -> bool {
	if (virtualKey >= 256) return false;
	return (state.heldKeys[virtualKey / 8] & (1U << (virtualKey % 8))) != 0;
}

inline auto ToControllerBinding(const Binding& binding) noexcept -> ControllerBinding {
	return ControllerBinding { static_cast<ControllerButton>(binding.key), static_cast<ControllerButton>(binding.modifier) };
}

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

using GetInputStateFn = Result(__cdecl*)(const PluginContext* context, InputState* state) noexcept;

using GetControllerStateFn = Result(__cdecl*)(const PluginContext* context, ControllerView view, ControllerState* state) noexcept;

using GetControllerInfoFn = Result(__cdecl*)(const PluginContext* context, ControllerInfo* info) noexcept;

using GetInputModeFn = Result(__cdecl*)(const PluginContext* context, InputModeInfo* mode) noexcept;

using RegisterInputModeListenerFn = Result(__cdecl*)(const PluginContext* context, const InputModeListenerRegistration* registration, ListenerHandle* listener) noexcept;

using RegisterInputListenerFn = Result(__cdecl*)(const PluginContext* context, const InputListenerRegistration* registration, ListenerHandle* listener) noexcept;

using GetControllerSkillFn = Result(__cdecl*)(const PluginContext* context, ControllerButton button, ControllerSkillInfo* info) noexcept;

using RegisterWorldActionListenerFn = Result(__cdecl*)(const PluginContext* context, const WorldActionListenerRegistration* registration, ListenerHandle* listener) noexcept;

using StartWorldActionFn = Result(__cdecl*)(const PluginContext* context, const WorldActionRequest* request) noexcept;

using BeginTextSessionFn = Result(__cdecl*)(const PluginContext* context, const TextSessionRegistration* registration, TextSessionHandle* session) noexcept;

using EndTextSessionFn = Result(__cdecl*)(const PluginContext* context, TextSessionHandle session) noexcept;

using SetTextSessionRectFn = Result(__cdecl*)(const PluginContext* context, TextSessionHandle session, const WindowRect* rect) noexcept;

using GetClipboardTextFn = Result(__cdecl*)(const PluginContext* context, char* buffer, uint32_t bufferSize, uint32_t* textSize) noexcept;

using SetClipboardTextFn = Result(__cdecl*)(const PluginContext* context, const char* text) noexcept;

using GetGameWindowInfoFn = Result(__cdecl*)(const PluginContext* context, GameWindowInfo* info) noexcept;

using RegisterWindowListenerFn = Result(__cdecl*)(const PluginContext* context, const WindowListenerRegistration* registration, ListenerHandle* listener) noexcept;

using UnregisterListenerFn = Result(__cdecl*)(const PluginContext* context, ListenerHandle listener) noexcept;

/// Requests hold-to-repeat for the built-in cube_transmute action. The plugin supplies the timing.
/// @origin d2rloader
/// @since 0.6.0
struct CubeTransmuteRepeat {
	/// The size of this structure in bytes. Set it to at least CubeTransmuteRepeatSize.
	uint32_t structSize;
	/// Set to zero.
	uint32_t flags;
	/// Milliseconds after the first press before the first repeat. Use a positive value.
	uint32_t delayMs;
	/// Milliseconds between repeats. Use a positive value. A late frame sends at most one repeat.
	uint32_t intervalMs;
};

inline constexpr uint32_t CubeTransmuteRepeatSize = sizeof(CubeTransmuteRepeat);
static_assert(std::is_standard_layout_v<CubeTransmuteRepeat> && std::is_trivially_copyable_v<CubeTransmuteRepeat>);
static_assert(sizeof(CubeTransmuteRepeat) == 16);
static_assert(offsetof(CubeTransmuteRepeat, delayMs) == 8);
static_assert(offsetof(CubeTransmuteRepeat, intervalMs) == 12);

using SetCubeTransmuteRepeatFn = Result(__cdecl*)(const PluginContext* context, const CubeTransmuteRepeat* repeat) noexcept;

} // namespace Input

struct InputService {
	static constexpr ServiceId Id         = ServiceId::Input;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                             serviceSize;
	uint32_t                             serviceVersion;
	/// Registers a named action for the local game's Controls menu, with keyboard, mouse, and controller bindings.
	///
	/// A registration during load becomes active when the plugin finishes loading. A registration while the plugin is
	/// active (since 0.6.0) becomes active at once. context selects when a press can start the action (ActionContext;
	/// a registration shorter than ActionRegistrationContextFieldEnd uses World). A focused input box in a TextEntry
	/// plugin panel, a game text box, and a text session suppress new presses. D2RLoader copies the text and callback
	/// fields and uses saved player bindings in place of the supplied defaults. Keep logicalId stable and unique within
	/// the plugin so that the player keeps those bindings.
	///
	/// logicalId is nonempty, null-terminated ASCII with only lowercase letters, digits, hyphens, underscores, and
	/// periods. displayName and category are null-terminated UTF-8 with at most 2,147,483,647 bytes before the null.
	/// displayName must not be empty. An empty category uses Extensions, and a null category is invalid.
	/// Use the optional displayNameKey and categoryKey in ActionRegistration for labels that follow the game language
	/// without registering the action again. Keep the text fields as fallbacks.
	/// Each default binding uses a supported key or mouse key and a Modifier value. Shift, Control, and Alt cannot be the
	/// key. Use Key::None with Modifier::None for an unbound slot. The default controller binding cannot use
	/// ControllerButton::Start (Menu) or ControllerButton::Select (View), as the button or as the hold button: the
	/// Controls menu reserves them. panelName must be set exactly when context is Panel.
	/// @param context The plugin context with a nonempty plugin ID. It must not be null.
	/// @param registration A nonnull action description. Set structSize to ActionRegistrationSize and supply a callback.
	/// userData may be null.
	/// @param action A writable handle pointer. D2RLoader writes InvalidHandle before it validates the registration.
	/// @retval Success action has the new handle.
	/// @retval Conflict An action with this logicalId is already registered for this plugin ID and is not closing.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument A required pointer is null, the plugin ID is empty, structSize is less than
	/// ActionRegistrationRequiredSize, or the registration text, a label key, a default binding, context, or panelName
	/// is invalid.
	/// @retval OwnerInactive D2RLoader could not grant access to the plugin context for registration.
	/// @retval Unavailable An exception prevented D2RLoader from preparing or storing the action.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example when it read or wrote plugin memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.2.0
	Input::RegisterActionFn              registerAction;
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
	Input::UnregisterActionFn            unregisterAction;
	/// Reads the current binding in one slot of an action that the plugin registered.
	/// @param context The plugin context. It must not be null.
	/// @param action The handle from registerAction.
	/// @param slot Primary, Secondary, or Controller (since 0.6.0).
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
	Input::GetBindingFn                  getBinding;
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
	/// @retval Busy The plugin is already active.
	/// @retval OwnerInactive D2RLoader could not grant access to the plugin context for registration.
	/// @retval Unavailable An exception prevented D2RLoader from storing the listener.
	/// @retval CallbackFault D2RLoader caught a structured exception, for example when it read or wrote plugin memory.
	/// If the final write of the handle fails, D2RLoader discards the registration.
	/// @side client
	/// @thread any
	/// @when load
	/// @since 0.4.0
	Input::RegisterKeyListenerFn         registerKeyListener;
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
	Input::UnregisterKeyListenerFn       unregisterKeyListener;
	/// Copies the keyboard and mouse state that D2RLoader published at the last client update.
	///
	/// When the game window loses the focus, no key and no button is held. When it gets the focus again, D2RLoader
	/// reads the held keys from the system. The copy is the state of the last update, so a read on the render thread
	/// can be one update old.
	/// @param context The plugin context. It must not be null.
	/// @param state The state to fill. Set structSize to InputStateSize or to a smaller size of an older SDK.
	/// @retval Success state has the copy.
	/// @retval InvalidArgument context or state is null, or structSize is less than InputStateRequiredSize.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it wrote state.
	/// @side client
	/// @thread any
	/// @when active
	/// @since 0.6.0
	Input::GetInputStateFn               getInputState;
	/// Copies the controller state of the last controller poll of the game.
	///
	/// pressed and released hold the edges since the client update before. The game does not poll the controller one
	/// time for each update. A value that the game does not have is zero, and valid has no bit for it.
	/// @param context The plugin context. It must not be null.
	/// @param view Device for the state before the input listeners, Effective for the state that the game got.
	/// @param state The state to fill. Set structSize to ControllerStateSize.
	/// @retval Success state has the copy. With no controller, valid is zero.
	/// @retval InvalidArgument context or state is null, structSize is less than ControllerStateRequiredSize, or view is
	/// invalid.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it wrote state.
	/// @side client
	/// @thread any
	/// @when active
	/// @since 0.6.0
	Input::GetControllerStateFn          getControllerState;
	/// Describes the controller: connected or not, the device family for prompts, and the capabilities.
	///
	/// Each absent capability has a reason. The game has no device generation, so its reason is GameDoesNotRead.
	/// @param context The plugin context. It must not be null.
	/// @param info The description to fill. Set structSize to ControllerInfoSize.
	/// @retval Success info has the description.
	/// @retval InvalidArgument context or info is null, or structSize is less than ControllerInfoRequiredSize.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it wrote info.
	/// @side client
	/// @thread any
	/// @when active
	/// @since 0.6.0
	Input::GetControllerInfoFn           getControllerInfo;
	/// Reads the input mode of the game: keyboard and mouse, or controller, and the handheld flag.
	/// @param context The plugin context. It must not be null.
	/// @param mode The mode to fill. Set structSize to InputModeInfoSize.
	/// @retval Success mode has the input mode.
	/// @retval InvalidArgument context or mode is null, or structSize is less than InputModeInfoRequiredSize.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it wrote mode.
	/// @side client
	/// @thread any
	/// @when active
	/// @since 0.6.0
	Input::GetInputModeFn                getInputMode;
	/// Registers a notice for a change of the input mode.
	///
	/// The notice comes after the game changed the mode. A registration at load starts when the plugin becomes active.
	/// Remove it with unregisterListener. A callback that faults three times is removed.
	/// @param context The plugin context. It must not be null.
	/// @param registration The listener. Set structSize to InputModeListenerRegistrationSize and supply a callback.
	/// @param listener A writable handle pointer. D2RLoader writes InvalidListenerHandle before validation.
	/// @retval Success listener has the new handle.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument A required pointer is null, structSize is too small, or reserved is not zero.
	/// @retval LimitReached The plugin already has 4 input mode listeners.
	/// @retval OwnerInactive The plugin context is unknown or closing.
	/// @retval Unavailable An exception prevented D2RLoader from storing the listener.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read or wrote plugin memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Input::RegisterInputModeListenerFn   registerInputModeListener;
	/// Registers a listener that decides for each input event of its stage, devices, and events.
	///
	/// At the stage First, the listener runs before the game UI and each game binding. At the stage Unhandled, it runs
	/// when the game UI did not consume the event, before the game bindings and the world action. Consume stops the
	/// game and the later listeners. The listener that consumes a down event owns that key or button: it gets the up
	/// event, also when a modifier went up first or the pointer left the window, and the mouse moves of a drag. When
	/// the window loses the focus, the controller changes, the input mode changes, or the plugin unloads, the owner
	/// gets one Cancel event in place of the up event, and the game has no held key or button from that press.
	/// Controller events come only at the stage First, after the game mapped the device to its buttons and before the
	/// game acts. The SDK promises no order between an axis event and a button event. Remove the listener with
	/// unregisterListener. A callback that faults three times is removed.
	/// @param context The plugin context. It must not be null.
	/// @param registration The listener. Set structSize to InputListenerRegistrationSize and supply a callback.
	/// @param listener A writable handle pointer. D2RLoader writes InvalidListenerHandle before validation.
	/// @retval Success listener has the new handle.
	/// @retval Unsupported flags is not zero, or devices or events has an unknown bit.
	/// @retval InvalidArgument A required pointer is null, structSize is too small, a reserved field is not zero, stage
	/// is invalid, devices or events is zero, or stage is Unhandled with the Controller device.
	/// @retval LimitReached The plugin already has 4 input listeners.
	/// @retval OwnerInactive The plugin context is unknown or closing.
	/// @retval Unavailable An exception prevented D2RLoader from storing the listener.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read or wrote plugin memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Input::RegisterInputListenerFn       registerInputListener;
	/// Reads the skill that the player assigned to a controller button, with its hand side.
	///
	/// To use a different skill on the button, consume the button with an input listener and start the cast.
	/// @param context The plugin context. It must not be null.
	/// @param button One ControllerButton bit.
	/// @param info The skill to fill. Set structSize to ControllerSkillInfoSize.
	/// @retval Success info has the skill, or flags has no Assigned bit.
	/// @retval InvalidArgument context or info is null, structSize is less than ControllerSkillInfoRequiredSize, or
	/// button is not one ControllerButton bit.
	/// @retval Unavailable No local player exists.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it wrote info.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Input::GetControllerSkillFn          getControllerSkill;
	/// Registers a decision before the local player starts a world action from the mouse.
	///
	/// The decision comes for the press, the held repeat, and the release of the left and the right button. The game
	/// has read the mouse and found the target, and it has not started the action. Skip stops the action, and Skip at
	/// a press also stops the held repeat of that press. An action from a controller does not pass this point. Remove
	/// the listener with unregisterListener. A callback that faults three times is removed.
	/// @param context The plugin context. It must not be null.
	/// @param registration The listener. Set structSize to WorldActionListenerRegistrationSize and supply a callback.
	/// @param listener A writable handle pointer. D2RLoader writes InvalidListenerHandle before validation.
	/// @retval Success listener has the new handle.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument A required pointer is null, structSize is too small, or reserved is not zero.
	/// @retval LimitReached The plugin already has 4 world action listeners.
	/// @retval OwnerInactive The plugin context is unknown or closing.
	/// @retval Unavailable An exception prevented D2RLoader from storing the listener.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read or wrote plugin memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Input::RegisterWorldActionListenerFn registerWorldActionListener;
	/// Makes the local player do the left or right action at a world position or at a unit, as for a click.
	///
	/// The game makes its usual tests. The world action listeners do not get this action.
	/// @param context The plugin context. It must not be null.
	/// @param request The action. Set structSize to WorldActionRequestSize.
	/// @retval Success The game got the action. Its tests can still refuse it.
	/// @retval InvalidArgument context or request is null, structSize is too small, button is invalid, or flags has an
	/// unknown bit.
	/// @retval NotFound target is not a unit of the client.
	/// @retval Unavailable No local player exists.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read request.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Input::StartWorldActionFn            startWorldAction;
	/// Opens a text session: the plugin gets the characters, the composition text, and the edit keys.
	///
	/// While the session is open, the game gets no key event, no game binding and no plugin action runs, and the input
	/// listeners get no keyboard event. Mouse and controller input continue. One session is open at a time for all
	/// plugins. D2RLoader ends the session with an Ended event when the window loses the focus, when a game text box
	/// takes the keys, and when the plugin unloads.
	/// @param context The plugin context. It must not be null.
	/// @param registration The session. Set structSize to TextSessionRegistrationSize and supply a callback.
	/// @param session A writable handle pointer. D2RLoader writes InvalidTextSessionHandle before validation.
	/// @retval Success session has the new handle.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument A required pointer is null, structSize is too small, or priority or reserved is not zero.
	/// @retval Busy A session is open, or a game text box has the keys.
	/// @retval Unavailable The game window does not have the focus.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin context is unknown or closing.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read or wrote plugin memory.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Input::BeginTextSessionFn            beginTextSession;
	/// Closes a text session of the plugin. The plugin gets no Ended event for it.
	/// @param context The plugin context. It must not be null.
	/// @param session The handle from beginTextSession.
	/// @retval Success The session is closed.
	/// @retval InvalidArgument context is null or session is InvalidTextSessionHandle.
	/// @retval NotFound No open session has this handle.
	/// @retval OwnerMismatch The session belongs to a different plugin.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @side client
	/// @thread ui
	/// @when any
	/// @since 0.6.0
	Input::EndTextSessionFn              endTextSession;
	/// Sets the place of the text cursor, so that the candidate window of an input method is next to it.
	/// @param context The plugin context. It must not be null.
	/// @param session The handle from beginTextSession.
	/// @param rect The text cursor in client pixels of the game window.
	/// @retval Success D2RLoader gave the place to the input method.
	/// @retval InvalidArgument context or rect is null, session is InvalidTextSessionHandle, or width or height is
	/// negative.
	/// @retval NotFound No open session has this handle.
	/// @retval OwnerMismatch The session belongs to a different plugin.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read rect.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Input::SetTextSessionRectFn          setTextSessionRect;
	/// Copies the text of the system clipboard as null-terminated UTF-8.
	/// @param context The plugin context. It must not be null.
	/// @param buffer The buffer for the text. It can be null when bufferSize is zero.
	/// @param bufferSize The bytes of buffer, with room for the null.
	/// @param textSize A writable pointer. D2RLoader writes the bytes of the text before the null.
	/// @retval Success buffer has the text. An empty clipboard or a clipboard without text gives an empty string.
	/// @retval BufferTooSmall buffer cannot hold the text and its null. textSize has the bytes of the text.
	/// @retval InvalidArgument context or textSize is null, or buffer is null and bufferSize is not zero.
	/// @retval Unavailable Windows did not open the clipboard.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it wrote plugin memory.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Input::GetClipboardTextFn            getClipboardText;
	/// Puts text on the system clipboard.
	/// @param context The plugin context. It must not be null.
	/// @param text Null-terminated UTF-8 of at most 1,048,575 bytes before the null.
	/// @retval Success The clipboard has the text.
	/// @retval InvalidArgument context or text is null, text is longer than the limit, or text is not valid UTF-8.
	/// @retval Unavailable Windows did not open or fill the clipboard.
	/// @retval WrongThread The call did not come from the UI thread.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read text.
	/// @side client
	/// @thread ui
	/// @when active
	/// @since 0.6.0
	Input::SetClipboardTextFn            setClipboardText;
	/// Describes the game window: the native handle, the thread that owns it, the client size and position, the DPI,
	/// and the flags focus, minimized, and fullscreen.
	///
	/// The handle is for the owner and the position of a plugin window. Do not destroy the window. A replaced window
	/// procedure on it is not supported. A loading plugin can call this function, for example from a start-up listener.
	/// @param context The plugin context. It must not be null.
	/// @param info The description to fill. Set structSize to GameWindowInfoSize.
	/// @retval Success info has the description.
	/// @retval InvalidArgument context or info is null, or structSize is less than GameWindowInfoRequiredSize.
	/// @retval Unavailable The game window does not exist yet.
	/// @retval OwnerInactive D2RLoader could not get access to a loading or active plugin for this context.
	/// @retval CallbackFault D2RLoader caught a structured exception when it wrote info.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Input::GetGameWindowInfoFn           getGameWindowInfo;
	/// Registers a notice for a change of the game window: the size, the position, the DPI, the focus, or minimized.
	///
	/// The notice comes after the window procedure handled the change. Remove it with unregisterListener. A callback
	/// that faults three times is removed.
	/// @param context The plugin context. It must not be null.
	/// @param registration The listener. Set structSize to WindowListenerRegistrationSize and supply a callback.
	/// @param listener A writable handle pointer. D2RLoader writes InvalidListenerHandle before validation.
	/// @retval Success listener has the new handle.
	/// @retval Unsupported flags is not zero.
	/// @retval InvalidArgument A required pointer is null, structSize is too small, or reserved is not zero.
	/// @retval LimitReached The plugin already has 4 window listeners.
	/// @retval OwnerInactive The plugin context is unknown or closing.
	/// @retval Unavailable An exception prevented D2RLoader from storing the listener.
	/// @retval CallbackFault D2RLoader caught a structured exception when it read or wrote plugin memory.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Input::RegisterWindowListenerFn      registerWindowListener;
	/// Removes an input, input mode, world action, or window listener that the plugin registered.
	///
	/// The call waits for callbacks on other threads. On the UI thread, the listener gets one Cancel event for each
	/// key or button it still owns before the call succeeds. No new callback starts after Success.
	/// Keep the callback and userData valid until removal succeeds and any callback that made the call returns.
	/// After WrongThread, keep them valid and retry on the UI thread, for example with ThreadService::runOnUiThread.
	/// @param context The plugin context. It must not be null.
	/// @param listener The handle from a register function of SDK 0.6.0.
	/// @retval Success D2RLoader removed the listener.
	/// @retval InvalidArgument context is null or listener is InvalidListenerHandle.
	/// @retval NotFound No registered listener has this handle.
	/// @retval OwnerMismatch The listener belongs to a different plugin.
	/// @retval WrongThread The call came from another thread while this listener owned a key or button press.
	/// D2RLoader keeps the registration and the press.
	/// @retval OwnerInactive The plugin context is unknown.
	/// @retval Unavailable An exception prevented D2RLoader from finishing the removal.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Input::UnregisterListenerFn          unregisterListener;
	/// Sets or clears this plugin's request to repeat Transmute Horadric Cube while the player holds its binding.
	///
	/// D2RLoader copies one request per plugin. The first active plugin in load order with a request sets the timing.
	/// The press still sends Convert once to the open Cube or Bank panel. Only a handled key or mouse button press
	/// can repeat. Wheel steps never repeat. The game checks each transmute as usual.
	///
	/// Release, loss of focus, a change of target panel or a change of the selected request stops the repeat.
	/// Unloading the selected plugin also stops it. A new request needs a new press.
	/// @param context The plugin context. It must not be null.
	/// @param repeat The timing to copy, or null to remove the request.
	/// @retval Success D2RLoader saved the request or the plugin has no request left. This does not promise a transmute.
	/// @retval InvalidArgument context is null, the structure is too small, or a time is zero.
	/// @retval Unsupported flags is not zero.
	/// @retval CallbackFault D2RLoader could not read the timing.
	/// @retval OwnerInactive D2RLoader could not obtain access for this plugin.
	/// @retval Unavailable D2RLoader could not lock or update the requests.
	/// @side client
	/// @thread any
	/// @when any
	/// @since 0.6.0
	Input::SetCubeTransmuteRepeatFn      setCubeTransmuteRepeat;
};

inline constexpr uint32_t InputServiceSize                          = static_cast<uint32_t>(sizeof(InputService));
inline constexpr uint32_t InputServiceRequiredSize                  = static_cast<uint32_t>(offsetof(InputService, getBinding) + sizeof(Input::GetBindingFn));
// Check these field ends before calling the appended key-listener functions.
inline constexpr uint32_t InputServiceRegisterKeyListenerFieldEnd   = static_cast<uint32_t>(offsetof(InputService, registerKeyListener) + sizeof(Input::RegisterKeyListenerFn));
inline constexpr uint32_t InputServiceUnregisterKeyListenerFieldEnd = static_cast<uint32_t>(offsetof(InputService, unregisterKeyListener) + sizeof(Input::UnregisterKeyListenerFn));

// Check these field ends before calling the functions of SDK 0.6.0.
inline constexpr uint32_t InputServiceGetInputStateFieldEnd               = static_cast<uint32_t>(offsetof(InputService, getInputState) + sizeof(Input::GetInputStateFn));
inline constexpr uint32_t InputServiceGetControllerStateFieldEnd          = static_cast<uint32_t>(offsetof(InputService, getControllerState) + sizeof(Input::GetControllerStateFn));
inline constexpr uint32_t InputServiceGetControllerInfoFieldEnd           = static_cast<uint32_t>(offsetof(InputService, getControllerInfo) + sizeof(Input::GetControllerInfoFn));
inline constexpr uint32_t InputServiceGetInputModeFieldEnd                = static_cast<uint32_t>(offsetof(InputService, getInputMode) + sizeof(Input::GetInputModeFn));
inline constexpr uint32_t InputServiceRegisterInputModeListenerFieldEnd   = static_cast<uint32_t>(offsetof(InputService, registerInputModeListener) + sizeof(Input::RegisterInputModeListenerFn));
inline constexpr uint32_t InputServiceRegisterInputListenerFieldEnd       = static_cast<uint32_t>(offsetof(InputService, registerInputListener) + sizeof(Input::RegisterInputListenerFn));
inline constexpr uint32_t InputServiceGetControllerSkillFieldEnd          = static_cast<uint32_t>(offsetof(InputService, getControllerSkill) + sizeof(Input::GetControllerSkillFn));
inline constexpr uint32_t InputServiceRegisterWorldActionListenerFieldEnd = static_cast<uint32_t>(offsetof(InputService, registerWorldActionListener) + sizeof(Input::RegisterWorldActionListenerFn));
inline constexpr uint32_t InputServiceStartWorldActionFieldEnd            = static_cast<uint32_t>(offsetof(InputService, startWorldAction) + sizeof(Input::StartWorldActionFn));
inline constexpr uint32_t InputServiceBeginTextSessionFieldEnd            = static_cast<uint32_t>(offsetof(InputService, beginTextSession) + sizeof(Input::BeginTextSessionFn));
inline constexpr uint32_t InputServiceEndTextSessionFieldEnd              = static_cast<uint32_t>(offsetof(InputService, endTextSession) + sizeof(Input::EndTextSessionFn));
inline constexpr uint32_t InputServiceSetTextSessionRectFieldEnd          = static_cast<uint32_t>(offsetof(InputService, setTextSessionRect) + sizeof(Input::SetTextSessionRectFn));
inline constexpr uint32_t InputServiceGetClipboardTextFieldEnd            = static_cast<uint32_t>(offsetof(InputService, getClipboardText) + sizeof(Input::GetClipboardTextFn));
inline constexpr uint32_t InputServiceSetClipboardTextFieldEnd            = static_cast<uint32_t>(offsetof(InputService, setClipboardText) + sizeof(Input::SetClipboardTextFn));
inline constexpr uint32_t InputServiceGetGameWindowInfoFieldEnd           = static_cast<uint32_t>(offsetof(InputService, getGameWindowInfo) + sizeof(Input::GetGameWindowInfoFn));
inline constexpr uint32_t InputServiceRegisterWindowListenerFieldEnd      = static_cast<uint32_t>(offsetof(InputService, registerWindowListener) + sizeof(Input::RegisterWindowListenerFn));
inline constexpr uint32_t InputServiceUnregisterListenerFieldEnd          = static_cast<uint32_t>(offsetof(InputService, unregisterListener) + sizeof(Input::UnregisterListenerFn));
inline constexpr uint32_t InputServiceSetCubeTransmuteRepeatFieldEnd      = static_cast<uint32_t>(offsetof(InputService, setCubeTransmuteRepeat) + sizeof(Input::SetCubeTransmuteRepeatFn));

namespace Input {

inline constexpr uint32_t ActionEventDeviceFieldEnd                   = static_cast<uint32_t>(offsetof(ActionEvent, device) + sizeof(InputDevice));
inline constexpr uint32_t ActionRegistrationControllerFieldEnd        = static_cast<uint32_t>(offsetof(ActionRegistration, defaultController) + sizeof(ControllerBinding));
inline constexpr uint32_t ActionRegistrationContextFieldEnd           = static_cast<uint32_t>(offsetof(ActionRegistration, panelName) + sizeof(const char*));
inline constexpr uint32_t ActionRegistrationDisplayNameKeyFieldEnd    = static_cast<uint32_t>(offsetof(ActionRegistration, displayNameKey) + sizeof(const char*));
inline constexpr uint32_t ActionRegistrationCategoryKeyFieldEnd       = static_cast<uint32_t>(offsetof(ActionRegistration, categoryKey) + sizeof(const char*));
inline constexpr uint32_t ControllerBindingSize                       = static_cast<uint32_t>(sizeof(ControllerBinding));
inline constexpr uint32_t InputEventSize                              = static_cast<uint32_t>(sizeof(InputEvent));
inline constexpr uint32_t InputListenerRegistrationSize               = static_cast<uint32_t>(sizeof(InputListenerRegistration));
inline constexpr uint32_t InputListenerRegistrationRequiredSize       = static_cast<uint32_t>(offsetof(InputListenerRegistration, userData) + sizeof(void*));
inline constexpr uint32_t InputStateSize                              = static_cast<uint32_t>(sizeof(InputState));
inline constexpr uint32_t InputStateRequiredSize                      = static_cast<uint32_t>(offsetof(InputState, sequence) + sizeof(uint64_t));
inline constexpr uint32_t ControllerStateSize                         = static_cast<uint32_t>(sizeof(ControllerState));
inline constexpr uint32_t ControllerStateRequiredSize                 = static_cast<uint32_t>(offsetof(ControllerState, sequence) + sizeof(uint64_t));
inline constexpr uint32_t ControllerInfoSize                          = static_cast<uint32_t>(sizeof(ControllerInfo));
inline constexpr uint32_t ControllerInfoRequiredSize                  = static_cast<uint32_t>(offsetof(ControllerInfo, deviceGeneration) + sizeof(AbsentReason));
inline constexpr uint32_t InputModeInfoSize                           = static_cast<uint32_t>(sizeof(InputModeInfo));
inline constexpr uint32_t InputModeInfoRequiredSize                   = static_cast<uint32_t>(offsetof(InputModeInfo, reserved) + sizeof(uint32_t));
inline constexpr uint32_t InputModeEventSize                          = static_cast<uint32_t>(sizeof(InputModeEvent));
inline constexpr uint32_t InputModeListenerRegistrationSize           = static_cast<uint32_t>(sizeof(InputModeListenerRegistration));
inline constexpr uint32_t InputModeListenerRegistrationRequiredSize   = static_cast<uint32_t>(offsetof(InputModeListenerRegistration, userData) + sizeof(void*));
inline constexpr uint32_t ControllerSkillInfoSize                     = static_cast<uint32_t>(sizeof(ControllerSkillInfo));
inline constexpr uint32_t ControllerSkillInfoRequiredSize             = static_cast<uint32_t>(offsetof(ControllerSkillInfo, hand) + sizeof(SkillHand));
inline constexpr uint32_t WorldActionEventSize                        = static_cast<uint32_t>(sizeof(WorldActionEvent));
inline constexpr uint32_t WorldActionListenerRegistrationSize         = static_cast<uint32_t>(sizeof(WorldActionListenerRegistration));
inline constexpr uint32_t WorldActionListenerRegistrationRequiredSize = static_cast<uint32_t>(offsetof(WorldActionListenerRegistration, userData) + sizeof(void*));
inline constexpr uint32_t WorldActionRequestSize                      = static_cast<uint32_t>(sizeof(WorldActionRequest));
inline constexpr uint32_t WorldActionRequestRequiredSize              = static_cast<uint32_t>(offsetof(WorldActionRequest, target) + sizeof(UnitHandle));
inline constexpr uint32_t TextEventSize                               = static_cast<uint32_t>(sizeof(TextEvent));
inline constexpr uint32_t TextSessionRegistrationSize                 = static_cast<uint32_t>(sizeof(TextSessionRegistration));
inline constexpr uint32_t TextSessionRegistrationRequiredSize         = static_cast<uint32_t>(offsetof(TextSessionRegistration, userData) + sizeof(void*));
inline constexpr uint32_t GameWindowInfoSize                          = static_cast<uint32_t>(sizeof(GameWindowInfo));
inline constexpr uint32_t GameWindowInfoRequiredSize                  = static_cast<uint32_t>(offsetof(GameWindowInfo, dpiScale) + sizeof(float));
inline constexpr uint32_t WindowEventSize                             = static_cast<uint32_t>(sizeof(WindowEvent));
inline constexpr uint32_t WindowListenerRegistrationSize              = static_cast<uint32_t>(sizeof(WindowListenerRegistration));
inline constexpr uint32_t WindowListenerRegistrationRequiredSize      = static_cast<uint32_t>(offsetof(WindowListenerRegistration, userData) + sizeof(void*));
inline constexpr uint32_t MaxListenersPerPlugin                       = 4;
inline constexpr uint32_t MaxClipboardTextBytes                       = 1'048'575;

} // namespace Input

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
static_assert(Input::ActionEventRequiredSize == 32);
static_assert(std::is_standard_layout_v<Input::ActionRegistration>);
static_assert(std::is_trivially_copyable_v<Input::ActionRegistration>);
static_assert(offsetof(Input::ActionRegistration, logicalId) == 8);
static_assert(offsetof(Input::ActionRegistration, displayName) == 16);
static_assert(offsetof(Input::ActionRegistration, category) == 24);
static_assert(offsetof(Input::ActionRegistration, defaultPrimary) == 32);
static_assert(offsetof(Input::ActionRegistration, defaultSecondary) == 40);
static_assert(offsetof(Input::ActionRegistration, callback) == 48);
static_assert(offsetof(Input::ActionRegistration, userData) == 56);
static_assert(Input::ActionRegistrationRequiredSize == 64);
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
static_assert(offsetof(InputService, getInputState) == 48);
static_assert(offsetof(InputService, getControllerState) == 56);
static_assert(offsetof(InputService, getControllerInfo) == 64);
static_assert(offsetof(InputService, getInputMode) == 72);
static_assert(offsetof(InputService, registerInputModeListener) == 80);
static_assert(offsetof(InputService, registerInputListener) == 88);
static_assert(offsetof(InputService, getControllerSkill) == 96);
static_assert(offsetof(InputService, registerWorldActionListener) == 104);
static_assert(offsetof(InputService, startWorldAction) == 112);
static_assert(offsetof(InputService, beginTextSession) == 120);
static_assert(offsetof(InputService, endTextSession) == 128);
static_assert(offsetof(InputService, setTextSessionRect) == 136);
static_assert(offsetof(InputService, getClipboardText) == 144);
static_assert(offsetof(InputService, setClipboardText) == 152);
static_assert(offsetof(InputService, getGameWindowInfo) == 160);
static_assert(offsetof(InputService, registerWindowListener) == 168);
static_assert(offsetof(InputService, unregisterListener) == 176);
static_assert(InputServiceUnregisterListenerFieldEnd == 184);
static_assert(offsetof(InputService, setCubeTransmuteRepeat) == 184);
static_assert(InputServiceSetCubeTransmuteRepeatFieldEnd == 192);
static_assert(sizeof(InputService) == 192);
static_assert(offsetof(Input::ActionEvent, device) == 32);
static_assert(Input::ActionEventDeviceFieldEnd == 36);
static_assert(sizeof(Input::ActionEvent) == 40);
static_assert(sizeof(Input::ControllerBinding) == 8);
static_assert(offsetof(Input::ActionRegistration, defaultController) == 64);
static_assert(offsetof(Input::ActionRegistration, context) == 72);
static_assert(offsetof(Input::ActionRegistration, panelName) == 80);
static_assert(Input::ActionRegistrationControllerFieldEnd == 72);
static_assert(Input::ActionRegistrationContextFieldEnd == 88);
static_assert(offsetof(Input::ActionRegistration, displayNameKey) == 88);
static_assert(offsetof(Input::ActionRegistration, categoryKey) == 96);
static_assert(Input::ActionRegistrationDisplayNameKeyFieldEnd == 96);
static_assert(Input::ActionRegistrationCategoryKeyFieldEnd == 104);
static_assert(sizeof(Input::ActionRegistration) == 104);
static_assert(std::is_standard_layout_v<Input::InputEvent>);
static_assert(offsetof(Input::InputEvent, listener) == 8);
static_assert(offsetof(Input::InputEvent, device) == 16);
static_assert(offsetof(Input::InputEvent, code) == 24);
static_assert(offsetof(Input::InputEvent, pointerX) == 32);
static_assert(offsetof(Input::InputEvent, uiX) == 40);
static_assert(offsetof(Input::InputEvent, wheelSteps) == 48);
static_assert(offsetof(Input::InputEvent, axisX) == 52);
static_assert(offsetof(Input::InputEvent, deviceGeneration) == 60);
static_assert(offsetof(Input::InputEvent, sequence) == 64);
static_assert(offsetof(Input::InputEvent, remap) == 72);
static_assert(sizeof(Input::InputEvent) == 80);
static_assert(offsetof(Input::InputListenerRegistration, priority) == 8);
static_assert(offsetof(Input::InputListenerRegistration, stage) == 16);
static_assert(offsetof(Input::InputListenerRegistration, callback) == 32);
static_assert(offsetof(Input::InputListenerRegistration, userData) == 40);
static_assert(sizeof(Input::InputListenerRegistration) == 48);
static_assert(offsetof(Input::InputState, heldKeys) == 8);
static_assert(offsetof(Input::InputState, mouseButtons) == 40);
static_assert(offsetof(Input::InputState, wheelSteps) == 60);
static_assert(offsetof(Input::InputState, sequence) == 64);
static_assert(sizeof(Input::InputState) == 72);
static_assert(offsetof(Input::ControllerState, held) == 8);
static_assert(offsetof(Input::ControllerState, leftX) == 24);
static_assert(offsetof(Input::ControllerState, deviceGeneration) == 48);
static_assert(offsetof(Input::ControllerState, sequence) == 56);
static_assert(sizeof(Input::ControllerState) == 64);
static_assert(offsetof(Input::ControllerInfo, family) == 8);
static_assert(offsetof(Input::ControllerInfo, deviceGeneration) == 28);
static_assert(sizeof(Input::ControllerInfo) == 32);
static_assert(sizeof(Input::InputModeInfo) == 16);
static_assert(offsetof(Input::InputModeEvent, previous) == 16);
static_assert(offsetof(Input::InputModeEvent, current) == 32);
static_assert(sizeof(Input::InputModeEvent) == 48);
static_assert(sizeof(Input::InputModeListenerRegistration) == 32);
static_assert(sizeof(Input::ControllerSkillInfo) == 16);
static_assert(offsetof(Input::WorldActionEvent, button) == 16);
static_assert(offsetof(Input::WorldActionEvent, actionFlags) == 32);
static_assert(offsetof(Input::WorldActionEvent, decision) == 36);
static_assert(offsetof(Input::WorldActionEvent, target) == 40);
static_assert(sizeof(Input::WorldActionEvent) == 112);
static_assert(sizeof(Input::WorldActionListenerRegistration) == 32);
static_assert(offsetof(Input::WorldActionRequest, target) == 24);
static_assert(sizeof(Input::WorldActionRequest) == 32);
static_assert(offsetof(Input::TextEvent, session) == 8);
static_assert(offsetof(Input::TextEvent, text) == 32);
static_assert(offsetof(Input::TextEvent, endReason) == 44);
static_assert(sizeof(Input::TextEvent) == 48);
static_assert(sizeof(Input::TextSessionRegistration) == 32);
static_assert(sizeof(Input::WindowRect) == 16);
static_assert(offsetof(Input::GameWindowInfo, window) == 8);
static_assert(offsetof(Input::GameWindowInfo, dpi) == 32);
static_assert(offsetof(Input::GameWindowInfo, threadId) == 40);
static_assert(offsetof(Input::GameWindowInfo, reserved) == 44);
static_assert(sizeof(Input::GameWindowInfo) == 48);
static_assert(offsetof(Input::WindowEvent, window) == 24);
static_assert(sizeof(Input::WindowEvent) == 72);
static_assert(sizeof(Input::WindowListenerRegistration) == 32);

} // namespace D2RL
