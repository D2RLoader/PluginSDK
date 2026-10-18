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
inline constexpr uint8_t SetChronicleCosmeticsOpcode = 0x65; // CCMD_SET_CHRONICLE_COSMETICS

// A set of opcodes. It has one bit for each opcode. Opcode N is bit (N % 64) of
// words[N / 64]. A zero-filled mask holds no opcode.
// Example: MakeOpcodeMask(DropGoldOpcode, StatChangeOpcode) holds 0x3A and 0x47.
struct OpcodeMask {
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

// 0x3A: the player spends free stat points on one base stat.
// - statId: 0 is Strength, 1 is Energy, 2 is Dexterity, 3 is Vitality. Any other
//   value spends no point.
// - countMinusOne: the number of points minus one. 0 means one point, and 65535
//   means 65536 points. The host spends points until it has no free point left.
// Example: statId 3 and countMinusOne 4 ask for 5 points of Vitality.
struct StatChangeCommand {
	uint8_t  opcode;        // 0x00
	uint16_t statId;        // 0x01
	uint16_t countMinusOne; // 0x03
};

// 0x47: the player drops carried gold on the ground.
// - claimedGold: the gold that the client shows. The host accepts the command only
//   when this equals the gold that the player carries.
// - amount: the gold to drop. The host accepts 1 to claimedGold.
// The host answers a command that it does not accept with result 1.
// Example: a player with 500 gold sends claimedGold 500 and amount 120. The host
// makes a gold pile of 120.
struct DropGoldCommand {
	uint8_t  opcode;      // 0x00
	uint32_t claimedGold; // 0x01
	uint32_t amount;      // 0x05
};

// 0x61: share data of one player. The host keeps the whole command and sends the
// payload to the other players.
// - payloadLength: the framing rule of the game. The command has
//   4 * payloadLength bytes in total.
// - The payload follows the header. It has (size - 3) bytes.
// D2RLoader accepts a command of 4 to 255 bytes whose size is 4 * payloadLength.
// It drops any other size (the event has the flag Dropped).
struct ClientShareCommandHeader {
	uint8_t opcode;        // 0x00
	uint8_t shareType;     // 0x01, the game client sends 1
	uint8_t payloadLength; // 0x02
};

// 0x62: a request for debug data about the host game. The host answers only
// when its debug tools are on.
// - category: 0 to 3. D2RLoader drops any other category (the event has the flag
//   Dropped).
// - argument1: signed in category 3. D2RLoader drops a category 3 request with a
//   value below -2.
// - argument2: its meaning depends on the category.
struct DebugDataRequestCommand {
	uint8_t  opcode;    // 0x00
	uint32_t category;  // 0x01
	uint32_t argument1; // 0x05
	uint32_t argument2; // 0x09
};

// 0x65: the player turns one Chronicle reward cosmetic on or off.
// - stateId: 218 (backlight), 219 (footprints), or 220 (portal). The host returns
//   3 for any other state.
// - selectedValue: 0 turns the state off. Any other value turns it on.
// - auxiliaryFlag: 0 or 1. D2RLoader returns 3 for a larger value (the event has
//   the flag Dropped).
struct SetChronicleCosmeticsCommand {
	uint8_t  opcode;        // 0x00
	uint32_t stateId;       // 0x01
	uint32_t selectedValue; // 0x05
	uint32_t auxiliaryFlag; // 0x09
};

#pragma pack(pop)

inline constexpr uint32_t StatChangeCommandSize            = static_cast<uint32_t>(sizeof(StatChangeCommand));
inline constexpr uint32_t DropGoldCommandSize              = static_cast<uint32_t>(sizeof(DropGoldCommand));
inline constexpr uint32_t ClientShareCommandHeaderSize     = static_cast<uint32_t>(sizeof(ClientShareCommandHeader));
inline constexpr uint32_t DebugDataRequestCommandSize      = static_cast<uint32_t>(sizeof(DebugDataRequestCommand));
inline constexpr uint32_t SetChronicleCosmeticsCommandSize = static_cast<uint32_t>(sizeof(SetChronicleCosmeticsCommand));

static_assert(sizeof(OpcodeMask) == 32);
static_assert(std::is_standard_layout_v<OpcodeMask>);
static_assert(std::is_trivially_copyable_v<OpcodeMask>);
static_assert(std::is_standard_layout_v<StatChangeCommand> && std::is_trivially_copyable_v<StatChangeCommand>);
static_assert(std::is_standard_layout_v<DropGoldCommand> && std::is_trivially_copyable_v<DropGoldCommand>);
static_assert(std::is_standard_layout_v<ClientShareCommandHeader> && std::is_trivially_copyable_v<ClientShareCommandHeader>);
static_assert(std::is_standard_layout_v<DebugDataRequestCommand> && std::is_trivially_copyable_v<DebugDataRequestCommand>);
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

static_assert(offsetof(SetChronicleCosmeticsCommand, opcode) == 0x00);
static_assert(offsetof(SetChronicleCosmeticsCommand, stateId) == 0x01);
static_assert(offsetof(SetChronicleCosmeticsCommand, selectedValue) == 0x05);
static_assert(offsetof(SetChronicleCosmeticsCommand, auxiliaryFlag) == 0x09);
static_assert(sizeof(SetChronicleCosmeticsCommand) == 0x0D);

static_assert(StatChangeOpcode == 0x3A && DropGoldOpcode == 0x47 && ClientShareOpcode == 0x61 && DebugDataRequestOpcode == 0x62 && SetChronicleCosmeticsOpcode == 0x65);

}
