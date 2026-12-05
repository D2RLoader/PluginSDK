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

/// Holds one tile position that the host sends as part of a path correction.
/// @origin game
/// @since 0.4.0
struct PathPoint {
	/// The tile's X coordinate, at byte offset 0x00.
	uint16_t x;
	/// The tile's Y coordinate, at byte offset 0x02.
	uint16_t y;
};

/// Tells the client to move a unit to a tile without walking. The game calls this a warp. The command has 11 bytes.
///
/// The client ignores the command if the unit is already on the destination tile.
/// Example: unitType 1, unitId 0x2A, x 5120, y 5730, and flags 0 move that monster to tile (5120, 5730).
/// @origin game
/// @since 0.5.0
struct WarpXYCommand {
	/// WarpXYOpcode (0x15), at byte offset 0x00.
	uint8_t  opcode;
	/// The game unit type at byte offset 0x01. Zero is a player and 1 is a monster.
	/// D2RLoader drops a type above 5 and sets the Dropped flag on the event.
	uint8_t  unitType;
	/// The game unit ID at byte offset 0x02. The client ignores the command when it finds no unit with this type and ID.
	uint32_t unitId;
	/// The destination tile's X coordinate, at byte offset 0x06.
	uint16_t x;
	/// The destination tile's Y coordinate, at byte offset 0x08.
	uint16_t y;
	/// The movement options at byte offset 0x0A. See WarpXYRefreshLocalView and WarpXYMovePathTarget.
	uint8_t  flags;
};

/// Tells the client how to correct the local player's path. The command always has 206 bytes.
///
/// A wrapper sees the command before D2RLoader checks pointCount. Validate the count before reading points.
/// Example: with pointCount 3, the path uses points[0] through points[2] and ends at points[2].
/// @origin game
/// @since 0.4.0
struct CorrectPathCommand {
	/// CorrectPathOpcode (0x2B), at byte offset 0x00.
	uint8_t   opcode;
	/// The starting tile of the path, at byte offset 0x01.
	PathPoint start;
	/// The number of entries used in points, at byte offset 0x05. Valid counts are 0 to MaxCorrectPathPoints (50).
	/// The byte can hold up to 255. D2RLoader drops a count above 50 and sets the Dropped flag on the event.
	uint8_t   pointCount;
	/// The path tiles start at byte offset 0x06. Only the first pointCount entries are used, after validation.
	PathPoint points[MaxCorrectPathPoints];
};

/// Tells the client to play a sound from a unit. The command has 8 bytes.
/// @origin game
/// @since 0.4.0
struct PlaySoundCommand {
	/// PlaySoundOpcode (0x2C), at byte offset 0x00.
	uint8_t  opcode;
	/// The game type of the unit that makes the sound, at byte offset 0x01. Zero is a player.
	uint8_t  unitType;
	/// The game unit ID of the source of the sound, at byte offset 0x02.
	uint32_t unitId;
	/// The game sound ID to play, at byte offset 0x06.
	uint16_t soundId;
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
