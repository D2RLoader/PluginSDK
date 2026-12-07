#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

// A client command is one message that a game client sends to the host to ask
// for an action, for example "drop 120 gold" or "spend a stat point". The first
// byte of a client command is its opcode (0 to 255). Use NetworkService
// observeClientCommands to watch the commands that reach the host.
//
// This header holds the opcode set that you give to observeClientCommands, and
// the layouts of the commands that D2RLoader has checked in the game. All
// numbers are little-endian. Each layout is packed (no padding), because the
// game sends the bytes without padding.
//
// A published layout is a contract. D2RLoader changes it only with a new SDK
// release. A command without a layout here arrives as raw bytes. Do not guess
// its fields.

namespace D2RL::ClientCommands {

// The number of possible opcodes.
inline constexpr uint32_t OpcodeCount = 256;

// The opcodes that have a published layout. The names in the comments are the
// names that the game uses.
inline constexpr uint8_t StatChangeOpcode            = 0x3A; // CCMD_STATCHANGE
inline constexpr uint8_t DropGoldOpcode              = 0x47; // CCMD_PLAYERDROPGOLD
inline constexpr uint8_t ClientShareOpcode           = 0x61; // CCMD_CLIENTSHARE
inline constexpr uint8_t DebugDataRequestOpcode      = 0x62; // CCMD_DEBUGDATAREQUEST
inline constexpr uint8_t AdvancedStashItemOpcode     = 0x63; // CCMD_ADVANCEDSTASHITEMCMD
inline constexpr uint8_t SetChronicleCosmeticsOpcode = 0x65; // CCMD_SET_CHRONICLE_COSMETICS

// The values of AdvancedStashItemCommand::subcommand. The host refuses any other
// value.
inline constexpr uint32_t AdvancedStashMove     = 0; // an item goes into the advanced stash
inline constexpr uint32_t AdvancedStashTakeOne  = 1; // one item of a stack comes out
inline constexpr uint32_t AdvancedStashTakeMany = 2; // up to a count of items of a stack come out
inline constexpr uint32_t AdvancedStashMoveAll  = 3; // all stacks move to another advanced stash

// The values of the mode byte of AdvancedStashTakeOne and AdvancedStashTakeMany. The
// mode says where the item that comes out goes. Any other value puts it on the
// cursor.
inline constexpr uint8_t AdvancedStashTakeToInventory = 1; // the first free cell of the inventory
inline constexpr uint8_t AdvancedStashTakeToCube      = 2; // the first free cell of the Horadric Cube
inline constexpr uint8_t AdvancedStashTakeToBelt      = 3; // a belt slot that the host selects

/// Holds the opcodes a plugin selects. A zero-filled mask holds no opcode.
///
/// Example: MakeOpcodeMask(DropGoldOpcode, StatChangeOpcode) holds 0x3A and 0x47.
/// @origin d2rloader
/// @since 0.4.0
struct OpcodeMask {
	/// Four words with one bit per opcode. Opcode N is bit (N % 64) of words[N / 64].
	uint64_t words[4];
};

constexpr void SetOpcode(OpcodeMask* mask, uint8_t opcode) noexcept {
	mask->words[opcode >> 6U] |= uint64_t { 1 } << (opcode & 63U);
}

constexpr void ClearOpcode(OpcodeMask* mask, uint8_t opcode) noexcept {
	mask->words[opcode >> 6U] &= ~(uint64_t { 1 } << (opcode & 63U));
}

constexpr auto HasOpcode(const OpcodeMask& mask, uint8_t opcode) noexcept -> bool {
	return (mask.words[opcode >> 6U] >> (opcode & 63U) & 1U) != 0;
}

template <typename... Opcodes>
constexpr auto MakeOpcodeMask(Opcodes... opcodes) noexcept -> OpcodeMask {
	OpcodeMask mask {};
	(SetOpcode(&mask, static_cast<uint8_t>(opcodes)), ...);
	return mask;
}

#pragma pack(push, 1)

/// Requests that the host spend the player's free stat points on one base stat.
///
/// Example: statId 3 and countMinusOne 4 ask for 5 points of Vitality.
/// @origin game
/// @since 0.4.0
struct StatChangeCommand {
	/// StatChangeOpcode (0x3A), at byte offset 0x00.
	uint8_t  opcode;
	/// The base stat at byte offset 0x01. Use 0 for Strength, 1 for Energy, 2 for Dexterity, or 3 for Vitality.
	/// Any other value spends no points.
	uint16_t statId;
	/// The requested point count minus one, at byte offset 0x03. Zero requests one point and 65,535 requests 65,536.
	/// The host stops when it cannot spend another point, for example when no free points remain.
	uint16_t countMinusOne;
};

/// Requests that the host drop part or all of the player's carried gold on the ground.
///
/// The host returns 1 when it rejects the gold values in this command.
/// Example: a player with 500 gold sends claimedGold 500 and amount 120. The host makes a gold pile of 120.
/// @origin game
/// @since 0.4.0
struct DropGoldCommand {
	/// DropGoldOpcode (0x47), at byte offset 0x00.
	uint8_t  opcode;
	/// The carried gold shown by the client, at byte offset 0x01. It must match the host's value for the player.
	uint32_t claimedGold;
	/// The gold to drop, at byte offset 0x05. The minimum is 1. The maximum is the lower of claimedGold and 2,147,483,647.
	uint32_t amount;
};

/// Starts the command that shares one player's data. The host stores the whole command and relays the data to other players.
///
/// The payload follows this three-byte header. D2RLoader accepts commands of 3 to 255 bytes in total. It drops a command
/// outside that range or with a size other than 3 plus payloadLength, and sets the Dropped flag on the event.
/// @origin game
/// @since 0.4.0
struct ClientShareCommandHeader {
	/// ClientShareOpcode (0x61), at byte offset 0x00.
	uint8_t opcode;
	/// The share type at byte offset 0x01. The game client sends 1. The host does not check this field.
	uint8_t shareType;
	/// The number of payload bytes after this header, at byte offset 0x02. It must equal the total size minus 3.
	uint8_t payloadLength;
};

/// Requests debug data about the host game. The host answers only when its debug tools are on.
/// @origin game
/// @since 0.4.0
struct DebugDataRequestCommand {
	/// DebugDataRequestOpcode (0x62), at byte offset 0x00.
	uint8_t  opcode;
	/// The debug data category at byte offset 0x01. D2RLoader drops a category above 3 and sets the event's Dropped flag.
	uint32_t category;
	/// The first category argument, at byte offset 0x05. In category 3 it is signed, and D2RLoader drops values below -2.
	uint32_t argument1;
	/// The second argument, at byte offset 0x09. Its meaning depends on category.
	uint32_t argument2;
};

/// Requests a change to the player's advanced stash, which holds gems, runes, and materials. The command has 25 bytes.
///
/// The game client sets param0, param1, and param2 to zero for a move from inventory. The host returns 1 for a refusal.
/// Example: subcommand 1, itemId 412, stashId 90, and param0 1 ask to take one rune from stack 412 into the inventory.
/// @origin game
/// @since 0.5.0
struct AdvancedStashItemCommand {
	/// AdvancedStashItemOpcode (0x63), at byte offset 0x00.
	uint8_t  opcode;
	/// The operation at byte offset 0x01. AdvancedStashMove (0) puts an item in the stash.
	/// AdvancedStashTakeOne (1) takes one item from a stack. AdvancedStashTakeMany (2) can take several.
	/// AdvancedStashMoveAll (3) moves all stacks from stashId into the advanced stash named by itemId.
	uint32_t subcommand;
	/// The unit ID at byte offset 0x05. It names an item to move, an item stack to take from, or the MoveAll target stash.
	uint32_t itemId;
	/// The advanced stash unit ID at byte offset 0x09. The unit must exist, be an advanced stash, and belong to the sender.
	uint32_t stashId;
	/// At byte offset 0x0D. For Move, this is the unit ID of the source page.
	/// For TakeOne or TakeMany, only the low byte counts. Use AdvancedStashTakeToInventory, AdvancedStashTakeToCube,
	/// AdvancedStashTakeToBelt, or any other value for the cursor. MoveAll does not read this field.
	uint32_t param0;
	/// At byte offset 0x11. For Move, this is the position on the source page, in the game's unpublished packed format.
	/// For TakeMany, this is the maximum number of items to take. TakeOne and MoveAll do not read this field.
	uint32_t param1;
	/// At byte offset 0x15. For Move, zero selects the player's inventory and any other value selects a shared stash page.
	/// TakeOne, TakeMany, and MoveAll do not read this field.
	uint32_t param2;
};

/// Requests that the host turn one Chronicle reward cosmetic on or off.
/// @origin game
/// @since 0.4.0
struct SetChronicleCosmeticsCommand {
	/// SetChronicleCosmeticsOpcode (0x65), at byte offset 0x00.
	uint8_t  opcode;
	/// The game state at byte offset 0x01: 218 for backlight, 219 for footprints, or 220 for the portal.
	/// If the player has a Chronicle discovery context, the host returns 3 for any other state.
	uint32_t stateId;
	/// The selection at byte offset 0x05. Zero turns the state off and any other value turns it on.
	uint32_t selectedValue;
	/// The customization index at byte offset 0x09. Use 0 or 1. With a valid state, a larger value returns 3 and sets
	/// Dropped.
	uint32_t auxiliaryFlag;
};

#pragma pack(pop)

inline constexpr uint32_t StatChangeCommandSize            = static_cast<uint32_t>(sizeof(StatChangeCommand));
inline constexpr uint32_t DropGoldCommandSize              = static_cast<uint32_t>(sizeof(DropGoldCommand));
inline constexpr uint32_t ClientShareCommandHeaderSize     = static_cast<uint32_t>(sizeof(ClientShareCommandHeader));
inline constexpr uint32_t DebugDataRequestCommandSize      = static_cast<uint32_t>(sizeof(DebugDataRequestCommand));
inline constexpr uint32_t AdvancedStashItemCommandSize     = static_cast<uint32_t>(sizeof(AdvancedStashItemCommand));
inline constexpr uint32_t SetChronicleCosmeticsCommandSize = static_cast<uint32_t>(sizeof(SetChronicleCosmeticsCommand));

static_assert(sizeof(OpcodeMask) == 32);
static_assert(std::is_standard_layout_v<OpcodeMask>);
static_assert(std::is_trivially_copyable_v<OpcodeMask>);
static_assert(std::is_standard_layout_v<StatChangeCommand> && std::is_trivially_copyable_v<StatChangeCommand>);
static_assert(std::is_standard_layout_v<DropGoldCommand> && std::is_trivially_copyable_v<DropGoldCommand>);
static_assert(std::is_standard_layout_v<ClientShareCommandHeader> && std::is_trivially_copyable_v<ClientShareCommandHeader>);
static_assert(std::is_standard_layout_v<DebugDataRequestCommand> && std::is_trivially_copyable_v<DebugDataRequestCommand>);
static_assert(std::is_standard_layout_v<AdvancedStashItemCommand> && std::is_trivially_copyable_v<AdvancedStashItemCommand>);
static_assert(std::is_standard_layout_v<SetChronicleCosmeticsCommand> && std::is_trivially_copyable_v<SetChronicleCosmeticsCommand>);

static_assert(offsetof(StatChangeCommand, opcode) == 0x00);
static_assert(offsetof(StatChangeCommand, statId) == 0x01);
static_assert(offsetof(StatChangeCommand, countMinusOne) == 0x03);
static_assert(sizeof(StatChangeCommand) == 0x05);

static_assert(offsetof(DropGoldCommand, opcode) == 0x00);
static_assert(offsetof(DropGoldCommand, claimedGold) == 0x01);
static_assert(offsetof(DropGoldCommand, amount) == 0x05);
static_assert(sizeof(DropGoldCommand) == 0x09);

static_assert(offsetof(ClientShareCommandHeader, opcode) == 0x00);
static_assert(offsetof(ClientShareCommandHeader, shareType) == 0x01);
static_assert(offsetof(ClientShareCommandHeader, payloadLength) == 0x02);
static_assert(sizeof(ClientShareCommandHeader) == 0x03);

static_assert(offsetof(DebugDataRequestCommand, opcode) == 0x00);
static_assert(offsetof(DebugDataRequestCommand, category) == 0x01);
static_assert(offsetof(DebugDataRequestCommand, argument1) == 0x05);
static_assert(offsetof(DebugDataRequestCommand, argument2) == 0x09);
static_assert(sizeof(DebugDataRequestCommand) == 0x0D);

static_assert(offsetof(AdvancedStashItemCommand, opcode) == 0x00);
static_assert(offsetof(AdvancedStashItemCommand, subcommand) == 0x01);
static_assert(offsetof(AdvancedStashItemCommand, itemId) == 0x05);
static_assert(offsetof(AdvancedStashItemCommand, stashId) == 0x09);
static_assert(offsetof(AdvancedStashItemCommand, param0) == 0x0D);
static_assert(offsetof(AdvancedStashItemCommand, param1) == 0x11);
static_assert(offsetof(AdvancedStashItemCommand, param2) == 0x15);
static_assert(sizeof(AdvancedStashItemCommand) == 0x19);

static_assert(offsetof(SetChronicleCosmeticsCommand, opcode) == 0x00);
static_assert(offsetof(SetChronicleCosmeticsCommand, stateId) == 0x01);
static_assert(offsetof(SetChronicleCosmeticsCommand, selectedValue) == 0x05);
static_assert(offsetof(SetChronicleCosmeticsCommand, auxiliaryFlag) == 0x09);
static_assert(sizeof(SetChronicleCosmeticsCommand) == 0x0D);

static_assert(StatChangeOpcode == 0x3A && DropGoldOpcode == 0x47 && ClientShareOpcode == 0x61 && DebugDataRequestOpcode == 0x62 && SetChronicleCosmeticsOpcode == 0x65);
static_assert(AdvancedStashItemOpcode == 0x63);
static_assert(AdvancedStashMove == 0 && AdvancedStashTakeOne == 1 && AdvancedStashTakeMany == 2 && AdvancedStashMoveAll == 3);
static_assert(AdvancedStashTakeToInventory == 1 && AdvancedStashTakeToCube == 2 && AdvancedStashTakeToBelt == 3);

}
