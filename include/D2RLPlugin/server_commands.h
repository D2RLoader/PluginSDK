#pragma once

#include <D2RLPlugin/client_commands.h>
#include <cstddef>
#include <cstdint>
#include <type_traits>

// A server command is one message that the host of a game sends to a game client,
// for example "a new room" or "the path of your player was wrong". The first byte
// of a server command is its opcode. (A client command goes the other way. See
// client_commands.h.) Use NetworkService observeServerCommands to watch the
// server commands that a client receives. Use wrapServerCommand to run code before
// the client handles a command.
//
// This header holds the opcode set that you give to observeServerCommands, and the
// layouts of the server commands that D2RLoader has checked in the game. All
// numbers are little-endian. Each layout is packed (no padding), because the game
// sends the bytes without padding.
//
// A published layout is a contract. D2RLoader changes it only with a new SDK
// release. A command without a layout here arrives as raw bytes. Do not guess its
// fields.
//
// The system messages of the game (opcodes 0xAF and above) and the private messages
// of D2RLoader are not server commands in this sense. A plugin cannot observe or
// wrap them.

namespace D2RL::ServerCommands {

// The game opcodes of server commands are 0x00 to 0xAE. This is the number of them.
inline constexpr uint32_t GameOpcodeCount = 0xAF;

// A server command observer uses the same opcode set as a client command observer.
// These names are here so that a plugin can write ServerCommands::MakeOpcodeMask.
using ClientCommands::ClearOpcode;
using ClientCommands::HasOpcode;
using ClientCommands::MakeOpcodeMask;
using ClientCommands::OpcodeMask;
using ClientCommands::SetOpcode;

// A set that holds every game opcode, 0x00 to 0xAE. Use it to watch all server
// commands.
// Example: HasOpcode(AllGameOpcodes(), 0xAE) is true, and HasOpcode(AllGameOpcodes(),
// 0xAF) is false.
constexpr auto AllGameOpcodes() noexcept -> OpcodeMask {
	OpcodeMask mask {};
	for (uint32_t opcode = 0; opcode < GameOpcodeCount; ++opcode) SetOpcode(&mask, static_cast<uint8_t>(opcode));

	return mask;
}

// The opcodes that have a published layout. The names in the comments are the
// names that the game uses.
inline constexpr uint8_t WarpXYOpcode      = 0x15; // SCMD_WARP_XY
inline constexpr uint8_t CorrectPathOpcode = 0x2B; // SCMD_CORRECT_PATH
inline constexpr uint8_t PlaySoundOpcode   = 0x2C; // SCMD_PLAY_SOUND

// The largest number of points in a path correction.
inline constexpr uint32_t MaxCorrectPathPoints = 50;

// The bits of WarpXYCommand::flags. D2RLoader has not checked the other bits.
inline constexpr uint8_t WarpXYRefreshLocalView = 0x01; // more camera and UI refresh work, when the unit is the local player
inline constexpr uint8_t WarpXYMovePathTarget   = 0x02; // the target of the unit's path moves by the distance of the jump

#pragma pack(push, 1)

// One point of a path. x and y are tile positions.
struct PathPoint {
	uint16_t x; // 0x00
	uint16_t y; // 0x02
};

// 0x15: the host moves a unit to a tile in one jump, without a walk (the game calls
// this a warp). The command has 11 bytes.
// - unitType: the type of the unit that moves. 0 is a player, and 1 is a monster.
//   D2RLoader drops a command with a type above 5, and the event then has the flag
//   Dropped.
// - unitId: the ID of that unit. The client ignores the command when it has no unit
//   with this type and ID.
// - x and y: the tile that the unit moves to.
// - flags: the WarpXY bits above.
// The client also ignores the command when the unit is on that tile already.
// Example: the host moves the monster with the ID 0x2A to the tile 5120,5730 and
// sends unitType 1, unitId 0x2A, x 5120, y 5730, and flags 0.
struct WarpXYCommand {
	uint8_t  opcode;   // 0x00
	uint8_t  unitType; // 0x01
	uint32_t unitId;   // 0x02
	uint16_t x;        // 0x06
	uint16_t y;        // 0x08
	uint8_t  flags;    // 0x0A
};

// 0x2B: the host corrects the path of the local player. The command always has 206
// bytes.
// - start: the first point of the path.
// - pointCount: how many entries of `points` the path uses. The valid range is 0
//   to 50 (MaxCorrectPathPoints). The byte can hold up to 255, so never read
//   points[pointCount] before you check the count. D2RLoader drops a command with a
//   count above 50, and the event then has the flag Dropped. A wrapper sees the
//   command before D2RLoader checks the count.
// Example: a path of 3 points has pointCount 3. The path uses points[0], points[1],
// and points[2]. The end of the path is points[2].
struct CorrectPathCommand {
	uint8_t   opcode;                       // 0x00
	PathPoint start;                        // 0x01
	uint8_t   pointCount;                   // 0x05
	PathPoint points[MaxCorrectPathPoints]; // 0x06
};

// 0x2C: a unit plays a sound. The command has 8 bytes.
// - unitType: the type of the unit that makes the sound. The value 0 is a player.
// - unitId: the ID of that unit.
// - soundId: the ID of the sound.
struct PlaySoundCommand {
	uint8_t  opcode;   // 0x00
	uint8_t  unitType; // 0x01
	uint32_t unitId;   // 0x02
	uint16_t soundId;  // 0x06
};

#pragma pack(pop)

inline constexpr uint32_t PathPointSize          = static_cast<uint32_t>(sizeof(PathPoint));
inline constexpr uint32_t WarpXYCommandSize      = static_cast<uint32_t>(sizeof(WarpXYCommand));
inline constexpr uint32_t CorrectPathCommandSize = static_cast<uint32_t>(sizeof(CorrectPathCommand));
inline constexpr uint32_t PlaySoundCommandSize   = static_cast<uint32_t>(sizeof(PlaySoundCommand));

static_assert(std::is_standard_layout_v<PathPoint> && std::is_trivially_copyable_v<PathPoint>);
static_assert(std::is_standard_layout_v<WarpXYCommand> && std::is_trivially_copyable_v<WarpXYCommand>);
static_assert(std::is_standard_layout_v<CorrectPathCommand> && std::is_trivially_copyable_v<CorrectPathCommand>);
static_assert(std::is_standard_layout_v<PlaySoundCommand> && std::is_trivially_copyable_v<PlaySoundCommand>);

static_assert(offsetof(PathPoint, x) == 0x00);
static_assert(offsetof(PathPoint, y) == 0x02);
static_assert(sizeof(PathPoint) == 0x04);

static_assert(offsetof(WarpXYCommand, opcode) == 0x00);
static_assert(offsetof(WarpXYCommand, unitType) == 0x01);
static_assert(offsetof(WarpXYCommand, unitId) == 0x02);
static_assert(offsetof(WarpXYCommand, x) == 0x06);
static_assert(offsetof(WarpXYCommand, y) == 0x08);
static_assert(offsetof(WarpXYCommand, flags) == 0x0A);
static_assert(sizeof(WarpXYCommand) == 0x0B);

static_assert(offsetof(CorrectPathCommand, opcode) == 0x00);
static_assert(offsetof(CorrectPathCommand, start) == 0x01);
static_assert(offsetof(CorrectPathCommand, pointCount) == 0x05);
static_assert(offsetof(CorrectPathCommand, points) == 0x06);
static_assert(sizeof(CorrectPathCommand) == 206);

static_assert(offsetof(PlaySoundCommand, opcode) == 0x00);
static_assert(offsetof(PlaySoundCommand, unitType) == 0x01);
static_assert(offsetof(PlaySoundCommand, unitId) == 0x02);
static_assert(offsetof(PlaySoundCommand, soundId) == 0x06);
static_assert(sizeof(PlaySoundCommand) == 0x08);

static_assert(GameOpcodeCount == 0xAF);
static_assert(MaxCorrectPathPoints == 50);
static_assert(WarpXYOpcode == 0x15 && CorrectPathOpcode == 0x2B && PlaySoundOpcode == 0x2C);
static_assert(WarpXYRefreshLocalView == 0x01 && WarpXYMovePathTarget == 0x02);

}
