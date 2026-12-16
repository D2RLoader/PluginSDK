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

// The game opcodes accepted by the server command wrapper registry, including
// opcodes with a no-op client handler. The comments give the native names.
inline constexpr uint8_t GameInitDoneOpcode                   = 0x00; // SCMD_GAMEINITDONE
inline constexpr uint8_t NewGameOpcode                        = 0x01; // SCMD_NEWGAME
inline constexpr uint8_t ActInitDoneOpcode                    = 0x02; // SCMD_ACTINITDONE
inline constexpr uint8_t NewActOpcode                         = 0x03; // SCMD_NEWACT
inline constexpr uint8_t StartActOpcode                       = 0x04; // SCMD_STARTACT
inline constexpr uint8_t EndActOpcode                         = 0x05; // SCMD_ENDACT
inline constexpr uint8_t EndGameOpcode                        = 0x06; // SCMD_ENDGAME
inline constexpr uint8_t NewRoomOpcode                        = 0x07; // SCMD_NEWROOM
inline constexpr uint8_t RemoveRoomOpcode                     = 0x08; // SCMD_REMOVEROOM
inline constexpr uint8_t NewUnitOpcode                        = 0x09; // SCMD_NEWUNIT
inline constexpr uint8_t RemoveUnitOpcode                     = 0x0A; // SCMD_REMOVEUNIT
inline constexpr uint8_t UnitCtrlOpcode                       = 0x0B; // SCMD_UNITCTRL
inline constexpr uint8_t UnitChangeOpcode                     = 0x0C; // SCMD_UNITCHANGE
inline constexpr uint8_t UnitChangeXYOpcode                   = 0x0D; // SCMD_UNITCHANGE_XY
inline constexpr uint8_t UnitChangeIdOpcode                   = 0x0E; // SCMD_UNITCHANGE_ID
inline constexpr uint8_t UnitChangeXYPosOpcode                = 0x0F; // SCMD_UNITCHANGE_XYPOS
inline constexpr uint8_t UnitChangeIdPosOpcode                = 0x10; // SCMD_UNITCHANGE_IDPOS
inline constexpr uint8_t UnitDoOverlayOpcode                  = 0x11; // SCMD_UNIT_DOOVERLAY
inline constexpr uint8_t UnitChangeStateOpcode                = 0x12; // SCMD_UNITCHANGE_STATE
inline constexpr uint8_t UnitChangeStateValOpcode             = 0x13; // SCMD_UNITCHANGE_STATE_VAL
inline constexpr uint8_t UnitChangeStateValValOpcode          = 0x14; // SCMD_UNITCHANGE_STATE_VAL_VAL
inline constexpr uint8_t WarpXYOpcode                         = 0x15; // SCMD_WARP_XY
inline constexpr uint8_t UpdateOpcode                         = 0x16; // SCMD_UPDATE
inline constexpr uint8_t UnitPathOpcode                       = 0x17; // SCMD_UNITPATH
inline constexpr uint8_t PlayerCommonStatChangeBigOpcode      = 0x18; // SCMD_PLAYERCOMMONSTATCHANGE_BIG
inline constexpr uint8_t StatChangeControlGoldByteDeltaOpcode = 0x19; // SCMD_STATCHANGE_CONTROL_GOLD_BYTE_DELTA
inline constexpr uint8_t StatChangeControlExpByteDeltaOpcode  = 0x1A; // SCMD_STATCHANGE_CONTROL_EXP_BYTE_DELTA
inline constexpr uint8_t StatChangeControlExpWordDeltaOpcode  = 0x1B; // SCMD_STATCHANGE_CONTROL_EXP_WORD_DELTA
inline constexpr uint8_t StatChangeControlExpDwordOpcode      = 0x1C; // SCMD_STATCHANGE_CONTROL_EXP_DWORD
inline constexpr uint8_t StatChangeControlByteOpcode          = 0x1D; // SCMD_STATCHANGE_CONTROL_BYTE
inline constexpr uint8_t StatChangeControlWordOpcode          = 0x1E; // SCMD_STATCHANGE_CONTROL_WORD
inline constexpr uint8_t StatChangeControlDwordOpcode         = 0x1F; // SCMD_STATCHANGE_CONTROL_DWORD
inline constexpr uint8_t StatChangePlayerOpcode               = 0x20; // SCMD_STATCHANGE_PLAYER
inline constexpr uint8_t SetSkillLevelOpcode                  = 0x21; // SCMD_SETSKILLLEVEL
inline constexpr uint8_t SetSkillItemRefsOpcode               = 0x22; // SCMD_SETSKILLITEMREFS
inline constexpr uint8_t SetSkillOpcode                       = 0x23; // SCMD_SETSKILL
inline constexpr uint8_t UnitChangeMoveInDirectionOpcode      = 0x24; // SCMD_UNITCHANGE_MOVE_IN_DIRECTION
inline constexpr uint8_t PrintDebugStringFormattedOpcode      = 0x25; // SCMD_PRINTDEBUGSTRINGFORMATTED
inline constexpr uint8_t ChatStartOpcode                      = 0x26; // SCMD_CHATSTART
inline constexpr uint8_t PresetTalkOpcode                     = 0x27; // SCMD_PRESETTALK
inline constexpr uint8_t InteractionEnableOpcode              = 0x28; // SCMD_INTERACTION_ENABLE
inline constexpr uint8_t GameQuestRecordOpcode                = 0x29; // SCMD_GAMEQUESTRECORD
inline constexpr uint8_t TransactionResultsOpcode             = 0x2A; // SCMD_TRANSACTION_RESULTS
inline constexpr uint8_t CorrectPathOpcode                    = 0x2B; // SCMD_CORRECT_PATH
inline constexpr uint8_t PlaySoundOpcode                      = 0x2C; // SCMD_PLAY_SOUND
inline constexpr uint8_t EchoCLoopOpcode                      = 0x2D; // SCMD_ECHOCLOOP
inline constexpr uint8_t TradeEventOpcode                     = 0x2E; // SCMD_TRADEEVENT
inline constexpr uint8_t DropItemGroundOpcode                 = 0x2F; // SCMD_DROPITEMGROUND
inline constexpr uint8_t PlaceItemGroundOpcode                = 0x30; // SCMD_PLACEITEMGROUND
inline constexpr uint8_t InsertItemInvGridOpcode              = 0x31; // SCMD_INSERTITEMINVGRID
inline constexpr uint8_t RemoveItemInvGridOpcode              = 0x32; // SCMD_REMOVEITEMINVGRID
inline constexpr uint8_t InsertItemBodyOpcode                 = 0x33; // SCMD_INSERTITEMBODY
inline constexpr uint8_t InsertItemBodyRemoveOppositeOpcode   = 0x34; // SCMD_INSERTITEMBODYRMVOPP
inline constexpr uint8_t RemoveItemBodyOpcode                 = 0x35; // SCMD_REMOVEITEMBODY
inline constexpr uint8_t SwapItemBodyOpcode                   = 0x36; // SCMD_SWAPITEMBODY
inline constexpr uint8_t StackItemOpcode                      = 0x37; // SCMD_STACKITEM
inline constexpr uint8_t InsertItemInvOnlyOpcode              = 0x38; // SCMD_INSERTITEMINVONLY
inline constexpr uint8_t DestroyItemInvOnlyOpcode             = 0x39; // SCMD_DESTROYITEMINVONLY
inline constexpr uint8_t SwapItemGridOpcode                   = 0x3A; // SCMD_SWAPITEMGRID
inline constexpr uint8_t InsertItemBeltOpcode                 = 0x3B; // SCMD_INSERTITEMBELT
inline constexpr uint8_t RemoveItemBeltOpcode                 = 0x3C; // SCMD_REMOVEITEMBELT
inline constexpr uint8_t SwapItemBeltOpcode                   = 0x3D; // SCMD_SWAPITEMBELT
inline constexpr uint8_t ItemUpdateStatOpcode                 = 0x3E; // SCMD_ITEMUPDATESTAT
inline constexpr uint8_t SetSpellIconOpcode                   = 0x3F; // SCMD_SETSPELLICON
inline constexpr uint8_t ItemSetFlagOpcode                    = 0x40; // SCMD_ITEMSETFLAG
inline constexpr uint8_t DoubleSwapOppositeRemoveInsertOpcode = 0x41; // SCMD_DSWAPOPPRMVINSERT
inline constexpr uint8_t DestroyHandItemOpcode                = 0x42; // SCMD_DESTROYHANDITEM
inline constexpr uint8_t SetHandItemOpcode                    = 0x43; // SCMD_SETHANDITEM
inline constexpr uint8_t InsertItemItemInvOpcode              = 0x44; // SCMD_INSERTITEMITEMINV
inline constexpr uint8_t ItemStatTimedListOpcode              = 0x45; // SCMD_ITEMSTATTIMEDLIST
inline constexpr uint8_t ItemTransferGridToBodyOpcode         = 0x46; // SCMD_ITEMTRANSFERGRIDTOBODY
inline constexpr uint8_t ItemUpdateModifiersOpcode            = 0x47; // SCMD_ITEMUPDATEMODIFIERS
inline constexpr uint8_t ItemUpdateRequirementsMetOpcode      = 0x48; // SCMD_ITEMUPDATEREQUIREMENTSMET
inline constexpr uint8_t ItemRecreateOpcode                   = 0x49; // SCMD_ITEMRECREATE
inline constexpr uint8_t UnlockAchievementOpcode              = 0x4A; // SCMD_UNLOCK_ACHIEVEMENT
inline constexpr uint8_t ItemCheckOpcode                      = 0x4B; // SCMD_ITEMCHECK
inline constexpr uint8_t SkillIdOpcode                        = 0x4C; // SCMD_SKILL_ID
inline constexpr uint8_t SkillXYOpcode                        = 0x4D; // SCMD_SKILL_XY
inline constexpr uint8_t AddToMercenaryListOpcode             = 0x4E; // SCMD_ADDTOMERCENARYLIST
inline constexpr uint8_t InitMercenaryListOpcode              = 0x4F; // SCMD_INITMERCENARYLIST
inline constexpr uint8_t QuestDataOpcode                      = 0x50; // SCMD_QUESTDATA
inline constexpr uint8_t NewObjectOpcode                      = 0x51; // SCMD_NEWOBJECT
inline constexpr uint8_t QuestStatusOpcode                    = 0x52; // SCMD_QUESTSTATUS
inline constexpr uint8_t ActTimeOfDayOpcode                   = 0x53; // SCMD_ACTTIMEOFDAY
inline constexpr uint8_t PrecipitationOpcode                  = 0x54; // SCMD_PRECIPITATION
inline constexpr uint8_t DebugDataOpcode                      = 0x55; // SCMD_DEBUGDATA
inline constexpr uint8_t DebugDataBlockOpcode                 = 0x56; // SCMD_DEBUGDATABLOCK
inline constexpr uint8_t ChangeMonsterUnitOpcode              = 0x57; // SCMD_CHANGEMONSTERUNIT
inline constexpr uint8_t ItemAcceptOpcode                     = 0x58; // SCMD_ITEMACCEPT
inline constexpr uint8_t NewPlayerUnitOpcode                  = 0x59; // SCMD_NEWPLAYERUNIT
inline constexpr uint8_t SystemMsgOpcode                      = 0x5A; // SCMD_SYSTEMMSG
inline constexpr uint8_t NewClientOpcode                      = 0x5B; // SCMD_NEWCLIENT
inline constexpr uint8_t RemoveClientOpcode                   = 0x5C; // SCMD_REMOVECLIENT
inline constexpr uint8_t QuestAlertOpcode                     = 0x5D; // SCMD_QUESTALERT
inline constexpr uint8_t QuestPicksOpcode                     = 0x5E; // SCMD_QUESTPICKS
inline constexpr uint8_t PortalFlagsOpcode                    = 0x5F; // SCMD_PORTALFLAGS
inline constexpr uint8_t SetWarpDestOpcode                    = 0x60; // SCMD_SETWARPDEST
inline constexpr uint8_t VideoPlayOpcode                      = 0x61; // SCMD_VIDEOPLAY
inline constexpr uint8_t InteractionStopOpcode                = 0x62; // SCMD_INTERACTION_STOP
inline constexpr uint8_t WaypointListOpcode                   = 0x63; // SCMD_WAYPOINTLIST
inline constexpr uint8_t VisitWaypointResponseOpcode          = 0x64; // SCMD_VISIT_WAYPOINT_RESPONSE
inline constexpr uint8_t ScoreUpdateOpcode                    = 0x65; // SCMD_SCORE_UPDATE
inline constexpr uint8_t PartyUpdateOpcode                    = 0x66; // SCMD_PARTYUPDATE
inline constexpr uint8_t UnitChangeMonsterXYPathOpcode        = 0x67; // SCMD_UNITCHANGE_MONSTERXYPATH
inline constexpr uint8_t UnitChangeMonsterIdPathOpcode        = 0x68; // SCMD_UNITCHANGE_MONSTERIDPATH
inline constexpr uint8_t UnitChangeMonsterXYNoPathOpcode      = 0x69; // SCMD_UNITCHANGE_MONSTERXYNOPATH
inline constexpr uint8_t UnitChangeMonsterIdNoPathOpcode      = 0x6A; // SCMD_UNITCHANGE_MONSTERIDNOPATH
inline constexpr uint8_t UnitChangeMonsterXYPositionOpcode    = 0x6B; // SCMD_UNITCHANGE_MONSTERXYPOSITION
inline constexpr uint8_t UnitChangeMonsterIdPositionOpcode    = 0x6C; // SCMD_UNITCHANGE_MONSTERIDPOSITION
inline constexpr uint8_t UnitChangeMonsterNeutralOpcode       = 0x6D; // SCMD_UNITCHANGE_MONSTERNEUTRAL
inline constexpr uint8_t UnitChangeMonsterPh1Opcode           = 0x6E; // SCMD_UNITCHANGE_MONSTERPH1
inline constexpr uint8_t UnitChangeMonsterPh2Opcode           = 0x6F; // SCMD_UNITCHANGE_MONSTERPH2
inline constexpr uint8_t DesecrateUpdateOpcode                = 0x70; // SCMD_DESECRATE_UPDATE
inline constexpr uint8_t SkillXYPathOpcode                    = 0x71; // SCMD_SKILL_XYPATH
inline constexpr uint8_t SkillIdPathOpcode                    = 0x72; // SCMD_SKILL_IDPATH
inline constexpr uint8_t CreateMissileOpcode                  = 0x73; // SCMD_CREATEMISSILE
inline constexpr uint8_t SynchDeadBodyOpcode                  = 0x74; // SCMD_SYNCHDEADBODY
inline constexpr uint8_t UpdateRosterOpcode                   = 0x75; // SCMD_UPDATEROSTER
inline constexpr uint8_t ChatEndOpcode                        = 0x76; // SCMD_CHATEND
inline constexpr uint8_t TradeRequestOpcode                   = 0x77; // SCMD_TRADEREQUEST
inline constexpr uint8_t ClientShareOpcode                    = 0x78; // SCMD_CLIENTSHARE
inline constexpr uint8_t ServerVerOpcode                      = 0x79; // SCMD_SERVERVER
inline constexpr uint8_t UpdatePetOpcode                      = 0x7A; // SCMD_UPDATEPET
inline constexpr uint8_t SynchHotkeysOpcode                   = 0x7B; // SCMD_SYNCHOTKEYS
inline constexpr uint8_t SetItemUnusedOpcode                  = 0x7C; // SCMD_SETITEMUNUSED
inline constexpr uint8_t SetItemBrokenOpcode                  = 0x7D; // SCMD_SETITEMBROKEN
inline constexpr uint8_t PopulateSeedOpcode                   = 0x7E; // SCMD_POPULATESEED
inline constexpr uint8_t PartyStatUpdateOpcode                = 0x7F; // SCMD_PARTYSTATUPDATE
inline constexpr uint8_t DebugUpdateMissileOpcode             = 0x80; // SCMD_DEBUGUPDATEMISSILE
inline constexpr uint8_t UpdatePetParamsOpcode                = 0x81; // SCMD_UPDATEPETPARAMS
inline constexpr uint8_t LinkTownPortalOpcode                 = 0x82; // SCMD_LINKTOWNPORTAL
inline constexpr uint8_t UnitLinkSharedStashOpcode            = 0x83; // SCMD_UNITLINKSHAREDSTASH
inline constexpr uint8_t SendPlatformSessionIdOpcode          = 0x84; // SCMD_SEND_PLATFORM_SESSION_ID
inline constexpr uint8_t MissileHitOpcode                     = 0x85; // SCMD_MISSILEHIT
inline constexpr uint8_t RemoveMissileOpcode                  = 0x86; // SCMD_REMOVEMISSILE
inline constexpr uint8_t ChronicleUpdateOpcode                = 0x87; // SCMD_CHRONICLE_UPDATE
inline constexpr uint8_t GuildRosterOpcode                    = 0x88; // SCMD_GUILDROSTER
inline constexpr uint8_t QuestEventTriggerOpcode              = 0x89; // SCMD_QUESTEVENTTRIGGER
inline constexpr uint8_t NpcHailStartOpcode                   = 0x8A; // SCMD_NPCHAILSTART
inline constexpr uint8_t PlayerButtonOpcode                   = 0x8B; // SCMD_PLAYERBUTTON
inline constexpr uint8_t PlayerFlagsOpcode                    = 0x8C; // SCMD_PLAYERFLAGS
inline constexpr uint8_t PlayerPartyOpcode                    = 0x8D; // SCMD_PLAYERPARTY
inline constexpr uint8_t LinkDeadBodyOpcode                   = 0x8E; // SCMD_LINKDEADBODY
inline constexpr uint8_t HeartbeatPingOpcode                  = 0x8F; // SCMD_HEARTBEAT_PING
inline constexpr uint8_t PartyLocUpdateOpcode                 = 0x90; // SCMD_PARTYLOCUPDATE
inline constexpr uint8_t WelcomeBackOpcode                    = 0x91; // SCMD_WELCOME_BACK
inline constexpr uint8_t ClearInventoryOpcode                 = 0x92; // SCMD_CLEARINVENTORY
inline constexpr uint8_t DeltaAllSkillsOpcode                 = 0x93; // SCMD_DELTAALLSKILLS
inline constexpr uint8_t SetAllSkillsOpcode                   = 0x94; // SCMD_SETALLSKILLS
inline constexpr uint8_t PlayerCommonStatChangeMediumOpcode   = 0x95; // SCMD_PLAYERCOMMONSTATCHANGE_MEDIUM
inline constexpr uint8_t PlayerCommonStatChangeSmallOpcode    = 0x96; // SCMD_PLAYERCOMMONSTATCHANGE_SMALL
inline constexpr uint8_t WeaponSwapOpcode                     = 0x97; // SCMD_WEAPONSWAP
inline constexpr uint8_t SetSpawnerMonsterOpcode              = 0x98; // SCMD_SETSPAWNERMONSTER
inline constexpr uint8_t ItemSkillIdOpcode                    = 0x99; // SCMD_ITEM_SKILL_ID
inline constexpr uint8_t ItemSkillXYOpcode                    = 0x9A; // SCMD_ITEM_SKILL_XY
inline constexpr uint8_t DeadHirelingOpcode                   = 0x9B; // SCMD_DEAD_HIRELING
inline constexpr uint8_t ItemExOpcode                         = 0x9C; // SCMD_ITEMEX
inline constexpr uint8_t ItemUnitExOpcode                     = 0x9D; // SCMD_ITEMUNITEX
inline constexpr uint8_t StatChangeMonsterByteOpcode          = 0x9E; // SCMD_STATCHANGE_MONSTER_BYTE
inline constexpr uint8_t StatChangeMonsterWordOpcode          = 0x9F; // SCMD_STATCHANGE_MONSTER_WORD
inline constexpr uint8_t StatChangeMonsterDwordOpcode         = 0xA0; // SCMD_STATCHANGE_MONSTER_DWORD
inline constexpr uint8_t StatChangeMonsterByteDeltaOpcode     = 0xA1; // SCMD_STATCHANGE_MONSTER_BYTE_DELTA
inline constexpr uint8_t StatChangeMonsterWordDeltaOpcode     = 0xA2; // SCMD_STATCHANGE_MONSTER_WORD_DELTA
inline constexpr uint8_t ProgressiveSkillOpcode               = 0xA3; // SCMD_PROGRESSIVE_SKILL
inline constexpr uint8_t PreloadMonsterOpcode                 = 0xA4; // SCMD_PRELOAD_MONSTER
inline constexpr uint8_t ForceStopSkillOpcode                 = 0xA5; // SCMD_FORCESTOPSKILL
inline constexpr uint8_t DataTableUpdateOpcode                = 0xA6; // SCMD_DATATABLEUPDATE
inline constexpr uint8_t UnitStateOnExOpcode                  = 0xA7; // SCMD_UNITSTATE_ON_EX
inline constexpr uint8_t UnitStateOnValExOpcode               = 0xA8; // SCMD_UNITSTATE_ONVAL_EX
inline constexpr uint8_t UnitStateOffExOpcode                 = 0xA9; // SCMD_UNITSTATE_OFF_EX
inline constexpr uint8_t UnitStateAllExOpcode                 = 0xAA; // SCMD_UNITSTATE_ALL_EX
inline constexpr uint8_t HealthUpdateOpcode                   = 0xAB; // SCMD_HEALTH_UPDATE
inline constexpr uint8_t NewMonsterExOpcode                   = 0xAC; // SCMD_NEWMONSTER_EX
inline constexpr uint8_t AttackResultOpcode                   = 0xAD; // SCMD_ATTACK_RESULT
inline constexpr uint8_t WardenDataOpcode                     = 0xAE; // SCMD_WARDENDATA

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
