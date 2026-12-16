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

// The game opcodes that have a host handler. The comments give the native names.
inline constexpr uint8_t WalkXYOpcode                       = 0x01; // CCMD_WALKXY
inline constexpr uint8_t WalkIdOpcode                       = 0x02; // CCMD_WALKID
inline constexpr uint8_t RunXYOpcode                        = 0x03; // CCMD_RUNXY
inline constexpr uint8_t RunIdOpcode                        = 0x04; // CCMD_RUNID
inline constexpr uint8_t LeftSkillXYOpcode                  = 0x05; // CCMD_LSKILLXY
inline constexpr uint8_t LeftStartSkillIdOpcode             = 0x06; // CCMD_LSTARTSKILLID
inline constexpr uint8_t LeftStartSkillIdShiftOpcode        = 0x07; // CCMD_LSTARTSKILLIDSHIFT
inline constexpr uint8_t LeftPathSkillXYOpcode              = 0x08; // CCMD_LPATHSKILLXY
inline constexpr uint8_t LeftPathSkillIdOpcode              = 0x09; // CCMD_LPATHSKILLID
inline constexpr uint8_t LeftPathSkillIdShiftOpcode         = 0x0A; // CCMD_LPATHSKILLIDSHIFT
inline constexpr uint8_t AttackSkillXYOpcode                = 0x0B; // CCMD_ATTACKSKILLXY
inline constexpr uint8_t RightSkillXYOpcode                 = 0x0C; // CCMD_RSKILLXY
inline constexpr uint8_t RightStartSkillIdOpcode            = 0x0D; // CCMD_RSTARTSKILLID
inline constexpr uint8_t RightStartSkillIdShiftOpcode       = 0x0E; // CCMD_RSTARTSKILLIDSHIFT
inline constexpr uint8_t RightPathSkillXYOpcode             = 0x0F; // CCMD_RPATHSKILLXY
inline constexpr uint8_t RightPathSkillIdOpcode             = 0x10; // CCMD_RPATHSKILLID
inline constexpr uint8_t RightPathSkillIdShiftOpcode        = 0x11; // CCMD_RPATHSKILLIDSHIFT
inline constexpr uint8_t AttackSkillIdOpcode                = 0x12; // CCMD_ATTACKSKILLID
inline constexpr uint8_t LootCorpseOpcode                   = 0x13; // CCMD_LOOTCORPSE
inline constexpr uint8_t SwapItemSharedStashOpcode          = 0x14; // CCMD_SWAPITEMSHAREDSTASH
inline constexpr uint8_t DebugCheatOpcode                   = 0x15; // CCMD_DEBUGCHEAT
inline constexpr uint8_t OperateItemOpcode                  = 0x16; // CCMD_OPERATEITEM
inline constexpr uint8_t DropItemGroundOpcode               = 0x17; // CCMD_DROPITEMGROUND
inline constexpr uint8_t InsertItemInvGridOpcode            = 0x18; // CCMD_INSERTITEMINVGRID
inline constexpr uint8_t RemoveItemInvGridOpcode            = 0x19; // CCMD_REMOVEITEMINVGRID
inline constexpr uint8_t InsertItemBodyOpcode               = 0x1A; // CCMD_INSERTITEMBODY
inline constexpr uint8_t InsertRemoveOppositeItemBodyOpcode = 0x1B; // CCMD_INSERTRMVOPPITEMBODY
inline constexpr uint8_t RemoveItemBodyOpcode               = 0x1C; // CCMD_REMOVEITEMBODY
inline constexpr uint8_t SwapItemBodyOpcode                 = 0x1D; // CCMD_SWAPITEMBODY
inline constexpr uint8_t DoubleSwapItemBodyOpcode           = 0x1E; // CCMD_DOUBLESWAPITEMBODY
inline constexpr uint8_t SwapItemInvGridOpcode              = 0x1F; // CCMD_SWAPITEMINVGRID
inline constexpr uint8_t TransmuteOpcode                    = 0x20; // CCMD_TRANSMUTE
inline constexpr uint8_t StackItemOpcode                    = 0x21; // CCMD_STACKITEM
inline constexpr uint8_t DisplaceItemsOpcode                = 0x22; // CCMD_DISPLACEITEMS
inline constexpr uint8_t InsertItemBeltOpcode               = 0x23; // CCMD_INSERTITEMBELT
inline constexpr uint8_t RemoveItemBeltOpcode               = 0x24; // CCMD_REMOVEITEMBELT
inline constexpr uint8_t SwapItemBeltOpcode                 = 0x25; // CCMD_SWAPITEMBELT
inline constexpr uint8_t UseItemOpcode                      = 0x26; // CCMD_USEITEM
inline constexpr uint8_t BankGoldOpcode                     = 0x27; // CCMD_BANKGOLD
inline constexpr uint8_t InsertItemItemInvOpcode            = 0x28; // CCMD_INSERTITEMITEMINV
inline constexpr uint8_t InvAddScrollToBookOpcode           = 0x29; // CCMD_INVADDSCROLLTOBOOK
inline constexpr uint8_t InvTransmogrifyBoxOpcode           = 0x2A; // CCMD_INVTRANSMOGRIFYBOX
inline constexpr uint8_t TradeOfferOpcode                   = 0x2B; // CCMD_TRADEOFFER
inline constexpr uint8_t TradeSettingOpcode                 = 0x2C; // CCMD_TRADESETTING
inline constexpr uint8_t AttackSkillIdShiftOpcode           = 0x2D; // CCMD_ATTACKSKILLIDSHIFT
inline constexpr uint8_t UpgradeItemOpcode                  = 0x2E; // CCMD_UPGRADEITEM
inline constexpr uint8_t GetQuestDialogOpcode               = 0x2F; // CCMD_GET_QUEST_DIALOG
inline constexpr uint8_t EndQuestDialogOpcode               = 0x30; // CCMD_END_QUEST_DIALOG
inline constexpr uint8_t QuestDialogOpcode                  = 0x31; // CCMD_QUEST_DIALOG
inline constexpr uint8_t PurchaseTransactionOpcode          = 0x32; // CCMD_PURCHASE_TRANSACTION
inline constexpr uint8_t SellTransactionOpcode              = 0x33; // CCMD_SELL_TRANSACTION
inline constexpr uint8_t IdentifyTransactionOpcode          = 0x34; // CCMD_IDENTIFY_TRANSACTION
inline constexpr uint8_t RepairTransactionOpcode            = 0x35; // CCMD_REPAIR_TRANSACTION
inline constexpr uint8_t HireMercenaryTransactionOpcode     = 0x36; // CCMD_HIRE_MERCENARY_TRANSACTION
inline constexpr uint8_t TravelOpcode                       = 0x37; // CCMD_TRAVEL
inline constexpr uint8_t SubscribeToVendorOpcode            = 0x38; // CCMD_SUBSCRIBE_TO_VENDOR
inline constexpr uint8_t RespecOpcode                       = 0x39; // CCMD_RESPEC
inline constexpr uint8_t StatChangeOpcode                   = 0x3A; // CCMD_STATCHANGE
inline constexpr uint8_t NewSkillOpcode                     = 0x3B; // CCMD_NEWSKILL
inline constexpr uint8_t SetSkillOpcode                     = 0x3C; // CCMD_SETSKILL
inline constexpr uint8_t PlaySoundOpcode                    = 0x3D; // CCMD_PLAYSOUND
inline constexpr uint8_t RequestQuestStatusOpcode           = 0x3E; // CCMD_REQUESTQUESTSTATUS
inline constexpr uint8_t RestartOpcode                      = 0x3F; // CCMD_RESTART
inline constexpr uint8_t OperateWarpOpcode                  = 0x40; // CCMD_OPERATE_WARP
inline constexpr uint8_t OperateObjectOpcode                = 0x41; // CCMD_OPERATE_OBJECT
inline constexpr uint8_t MoveInDirectionOpcode              = 0x42; // CCMD_MOVE_IN_DIRECTION
inline constexpr uint8_t UnitRemovedByClientOpcode          = 0x43; // CCMD_UNITREMOVEDBYCLIENT
inline constexpr uint8_t HeardWelcomeOpcode                 = 0x44; // CCMD_HEARD_WELCOME
inline constexpr uint8_t InsertSharedStashItemOpcode        = 0x45; // CCMD_INSERTSHAREDSTASHITEM
inline constexpr uint8_t RemoveSharedStashItemOpcode        = 0x46; // CCMD_REMOVESHAREDSTASHITEM
inline constexpr uint8_t DropGoldOpcode                     = 0x47; // CCMD_PLAYERDROPGOLD
inline constexpr uint8_t SetHotkeyOpcode                    = 0x48; // CCMD_SETHOTKEY
inline constexpr uint8_t WalkToRunOpcode                    = 0x49; // CCMD_WALKTORUN
inline constexpr uint8_t RunToWalkOpcode                    = 0x4A; // CCMD_RUNTOWALK
inline constexpr uint8_t WarpToWaypointOpcode               = 0x4B; // CCMD_WARP_TO_WAYPOINT
inline constexpr uint8_t QuestCompleteSeenOpcode            = 0x4C; // CCMD_QUESTCOMPLETESEEN
inline constexpr uint8_t StopNpcRequestOpcode               = 0x4D; // CCMD_STOPNPCREQUEST
inline constexpr uint8_t RearrangeInventoryOpcode           = 0x4E; // CCMD_REARRANGE_INVENTORY
inline constexpr uint8_t PartyParamOpcode                   = 0x4F; // CCMD_PARTYPARAM
inline constexpr uint8_t WeaponSwapOpcode                   = 0x50; // CCMD_WEAPONSWAP
inline constexpr uint8_t GiveToHireableOpcode               = 0x51; // CCMD_GIVETOHIREABLE
inline constexpr uint8_t RezzMercenaryTransactionOpcode     = 0x52; // CCMD_REZZ_MERCENARY_TRANSACTION
inline constexpr uint8_t GridToBeltOpcode                   = 0x53; // CCMD_GRIDTOBELT
inline constexpr uint8_t GridToGridOpcode                   = 0x54; // CCMD_GRIDTOGRID
inline constexpr uint8_t GridSharedStashTransactionOpcode   = 0x55; // CCMD_GRIDSHAREDSTASHTRANSACTION
inline constexpr uint8_t GridToBodyOpcode                   = 0x56; // CCMD_GRIDTOBODY
inline constexpr uint8_t GridToBodyRemoveOppositeOpcode     = 0x57; // CCMD_GRIDTOBODYRMVOPP
inline constexpr uint8_t BodyToGridOpcode                   = 0x58; // CCMD_BODYTOGRID
inline constexpr uint8_t SwapGridToBodyOpcode               = 0x59; // CCMD_SWAPGRIDTOBODY
inline constexpr uint8_t DoubleSwapGridToBodyOpcode         = 0x5A; // CCMD_DOUBLESWAPGRIDTOBODY
inline constexpr uint8_t GridHireableTransactionOpcode      = 0x5B; // CCMD_GRIDHIREABLETRANSACTION
inline constexpr uint8_t BodyOrGridToGroundOpcode           = 0x5C; // CCMD_BODYORGRIDTOGROUND
inline constexpr uint8_t PopulateBeltOpcode                 = 0x5D; // CCMD_POPULATEBELT
inline constexpr uint8_t BeltToGridOrGroundOpcode           = 0x5E; // CCMD_BELTTOGRIDORGROUND
inline constexpr uint8_t OperateItemToCubeOpcode            = 0x5F; // CCMD_OPERATEITEMTOCUBE
inline constexpr uint8_t QuickDisplaceItemsOpcode           = 0x60; // CCMD_QUICKDISPLACEITEMS
inline constexpr uint8_t ClientShareOpcode                  = 0x61; // CCMD_CLIENTSHARE
inline constexpr uint8_t DebugDataRequestOpcode             = 0x62; // CCMD_DEBUGDATAREQUEST
inline constexpr uint8_t AdvancedStashItemOpcode            = 0x63; // CCMD_ADVANCEDSTASHITEMCMD
inline constexpr uint8_t SetChronicleCosmeticsOpcode        = 0x65; // CCMD_SET_CHRONICLE_COSMETICS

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

// The client opcodes with a host handler: 0x01 to 0x63, and 0x65.
inline constexpr uint8_t FirstGameOpcode = 0x01;
inline constexpr uint8_t LastGameOpcode  = 0x65;

// A set that holds every client opcode with a host handler. Use it with the set
// functions of NetworkService to wrap all client commands.
// Example: HasOpcode(AllGameOpcodes(), 0x63) is true, and HasOpcode(AllGameOpcodes(),
// 0x64) is false.
constexpr auto AllGameOpcodes() noexcept -> OpcodeMask {
	OpcodeMask mask {};
	for (uint32_t opcode = FirstGameOpcode; opcode <= LastGameOpcode; ++opcode) SetOpcode(&mask, static_cast<uint8_t>(opcode));

	ClearOpcode(&mask, 0x64);
	return mask;
}

// The maximum number of points in a client move or path skill command.
inline constexpr uint32_t MaxMovePathPoints = 50;

#pragma pack(push, 1)

/// Requests movement or a path skill toward a tile. The command has 210 bytes, regardless of the path count.
/// @origin game
/// @since 0.6.0
struct MoveToPointCommand {
	/// WalkXYOpcode, RunXYOpcode, LeftPathSkillXYOpcode, or RightPathSkillXYOpcode, at byte offset 0x00.
	uint8_t  opcode;
	/// The destination tile's X coordinate, at byte offset 0x01.
	uint16_t targetX;
	/// The destination tile's Y coordinate, at byte offset 0x03.
	uint16_t targetY;
	/// The player's X tile coordinate on the client, at byte offset 0x05.
	uint16_t clientX;
	/// The player's Y tile coordinate on the client, at byte offset 0x07.
	uint16_t clientY;
	/// The number of path points, at byte offset 0x09. Do not read more than MaxMovePathPoints entries.
	uint8_t  pathCount;
	/// The path bytes start at byte offset 0x0A. Each point occupies four bytes.
	uint8_t  path[MaxMovePathPoints * 4];
};

/// Requests movement or a path skill toward a unit. The command has 214 bytes, regardless of the path count.
/// @origin game
/// @since 0.6.0
struct MoveToUnitCommand {
	/// WalkIdOpcode, RunIdOpcode, or a left or right path skill ID opcode, at byte offset 0x00.
	uint8_t  opcode;
	/// The target's game unit type, at byte offset 0x01. Zero is a player and 1 is a monster.
	uint32_t unitType;
	/// The target's game unit ID, at byte offset 0x05.
	uint32_t unitId;
	/// The player's X tile coordinate on the client, at byte offset 0x09.
	uint16_t clientX;
	/// The player's Y tile coordinate on the client, at byte offset 0x0B.
	uint16_t clientY;
	/// The number of path points, at byte offset 0x0D. Do not read more than MaxMovePathPoints entries.
	uint8_t  pathCount;
	/// The path bytes start at byte offset 0x0E. Each point occupies four bytes.
	uint8_t  path[MaxMovePathPoints * 4];
};

/// Requests that the host start a skill at a tile without a path in the command.
/// @origin game
/// @since 0.6.0
struct SkillAtPointCommand {
	/// LeftSkillXYOpcode, AttackSkillXYOpcode, or RightSkillXYOpcode, at byte offset 0x00.
	uint8_t  opcode;
	/// The target tile's X coordinate, at byte offset 0x01.
	uint16_t x;
	/// The target tile's Y coordinate, at byte offset 0x03.
	uint16_t y;
};

/// Requests that the host start a skill on a unit without a path in the command.
/// @origin game
/// @since 0.6.0
struct SkillOnUnitCommand {
	/// A left start, right start, or attack skill ID opcode, with or without Shift, at byte offset 0x00.
	uint8_t  opcode;
	/// The target's game unit type, at byte offset 0x01. Zero is a player and 1 is a monster.
	uint32_t unitType;
	/// The target's game unit ID, at byte offset 0x05.
	uint32_t unitId;
};

/// Requests that the host swap the item on the cursor with an item on a shared stash page.
/// @origin game
/// @since 0.6.0
struct SwapItemSharedStashCommand {
	/// SwapItemSharedStashOpcode (0x14), at byte offset 0x00.
	uint8_t  opcode;
	/// The unit ID of the item on the cursor, at byte offset 0x01.
	uint32_t cursorItemId;
	/// The unit ID of the item on the stash page, at byte offset 0x05.
	uint32_t stashItemId;
	/// The unit ID of the shared stash proxy, at byte offset 0x09.
	uint32_t stashId;
	/// The current cell of the stash item, at byte offset 0x0D. X is in the low 16 bits and Y is in the high 16 bits.
	uint32_t stashCell;
	/// The destination cell of the cursor item, at byte offset 0x11. X is in the low 16 bits and Y is in the high 16 bits.
	uint32_t targetCell;
};

/// Requests that the host move gold between the player's carried gold and a stash.
/// @origin game
/// @since 0.6.0
struct BankGoldCommand {
	/// BankGoldOpcode (0x27), at byte offset 0x00.
	uint8_t  opcode;
	/// The unit ID at byte offset 0x01. The player's ID names the personal stash. A proxy ID names a shared stash page.
	uint32_t stashId;
	/// The stash gold shown by the client, at byte offset 0x05.
	uint32_t bankGold;
	/// The carried gold shown by the client, at byte offset 0x09.
	uint32_t carriedGold;
	/// The value at byte offset 0x0D. For a withdrawal, use the amount minus one. For a deposit, complement that value.
	uint32_t amount;
};

/// Requests that the host buy an item from an NPC and place it at the specified destination.
/// @origin game
/// @since 0.6.0
struct PurchaseTransactionCommand {
	/// PurchaseTransactionOpcode (0x32), at byte offset 0x00.
	uint8_t  opcode;
	/// The price shown by the client, in gold, at byte offset 0x01.
	uint32_t cost;
	/// The unit ID of the item in the NPC's stock, at byte offset 0x05.
	uint32_t itemId;
	/// The NPC's game unit ID, at byte offset 0x09.
	uint32_t npcId;
	/// The value the host passes to its purchase function, at byte offset 0x0D.
	uint32_t position;
	/// The value at byte offset 0x11. It holds a packed cell, a body location, or a belt slot, depending on mode.
	uint32_t location;
	/// The page of the NPC's stock, at byte offset 0x15. The host treats a value of 5 or more as 255.
	uint8_t  page;
	/// The destination at byte offset 0x16. Use 0 for inventory, 1 for body, 2 for belt, or 4 for the cursor.
	uint8_t  mode;
	/// The options at byte offset 0x17. Bit 0 selects gambling. Bit 1 requests the whole stack.
	uint8_t  flags;
};

/// Requests that the host walk or run in a direction.
/// @origin game
/// @since 0.6.0
struct MoveInDirectionCommand {
	/// MoveInDirectionOpcode (0x42), at byte offset 0x00.
	uint8_t  opcode;
	/// At byte offset 0x01. Bits 0 to 9 hold the angle, bits 10 to 14 hold the magnitude, and bit 15 selects running.
	uint16_t direction;
	/// The player's X tile coordinate on the client, at byte offset 0x03.
	uint16_t x;
	/// The player's Y tile coordinate on the client, at byte offset 0x05.
	uint16_t y;
};

/// Requests that the host move an item between the cursor and a shared stash page.
/// @origin game
/// @since 0.6.0
struct SharedStashItemCommand {
	/// InsertSharedStashItemOpcode (0x45) or RemoveSharedStashItemOpcode (0x46), at byte offset 0x00.
	uint8_t  opcode;
	/// The item's game unit ID, at byte offset 0x01.
	uint32_t itemId;
	/// The unit ID of the shared stash proxy, at byte offset 0x05.
	uint32_t stashId;
	/// The cell on the stash page, at byte offset 0x09. X is in the low 16 bits and Y is in the high 16 bits.
	uint32_t cell;
};

/// Requests that the host exchange items between the player's cursor and the mercenary's equipment.
/// @origin game
/// @since 0.6.0
struct GiveToHireableCommand {
	/// GiveToHireableOpcode (0x51), at byte offset 0x00.
	uint8_t  opcode;
	/// The unit ID of the cursor item, at byte offset 0x01. Use 0xFFFFFFFF if there is no cursor item.
	uint32_t cursorItemId;
	/// The game unit ID of the player's living mercenary, at byte offset 0x05.
	uint32_t mercenaryId;
	/// The unit ID of the equipped item, at byte offset 0x09. Use 0xFFFFFFFF if there is no equipped item at bodyLocation.
	uint32_t mercenaryItemId;
	/// The mercenary's equipment slot, at byte offset 0x0D. The host treats a value of 11 or more as 0.
	uint32_t bodyLocation;
};

/// Requests that the host move an item between the player's inventory and a shared stash page.
/// @origin game
/// @since 0.6.0
struct GridSharedStashTransactionCommand {
	/// GridSharedStashTransactionOpcode (0x55), at byte offset 0x00.
	uint8_t  opcode;
	/// The item's game unit ID, at byte offset 0x01.
	uint32_t itemId;
	/// The unit ID of the shared stash proxy, at byte offset 0x05.
	uint32_t stashId;
	/// The page that contains the item, at byte offset 0x09.
	uint32_t fromPage;
	/// The current cell's column, at byte offset 0x0D.
	uint16_t fromX;
	/// The current cell's row, at byte offset 0x0F.
	uint16_t fromY;
	/// The page that receives the item, at byte offset 0x11.
	uint32_t toPage;
	/// The destination cell in the game's packed format, at byte offset 0x15.
	uint32_t toPosition;
	/// The direction at byte offset 0x19. Zero moves into the stash. Any other value moves out of it.
	uint32_t direction;
};

/// Requests that the host exchange items between the player's inventory and the mercenary's equipment.
/// @origin game
/// @since 0.6.0
struct GridHireableTransactionCommand {
	/// GridHireableTransactionOpcode (0x5B), at byte offset 0x00.
	uint8_t  opcode;
	/// The unit ID of the item on inventory page 0, at byte offset 0x01. Use 0xFFFFFFFF if there is no player item.
	uint32_t playerItemId;
	/// The mercenary's game unit ID, at byte offset 0x05.
	uint32_t mercenaryId;
	/// The unit ID of the equipped item, at byte offset 0x09. Use 0xFFFFFFFF if there is no equipped item at bodyLocation.
	uint32_t mercenaryItemId;
	/// The mercenary's equipment slot, at byte offset 0x0D. The host treats a value of 11 or more as 0.
	uint32_t bodyLocation;
	/// The cell of the player item, at byte offset 0x11. X is in the low 16 bits and Y is in the high 16 bits.
	uint32_t sourceCell;
	/// The cell for the returned item, at byte offset 0x15. X is in the low 16 bits and Y is in the high 16 bits.
	uint32_t targetCell;
};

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

inline constexpr uint32_t MoveToPointCommandSize                = static_cast<uint32_t>(sizeof(MoveToPointCommand));
inline constexpr uint32_t MoveToUnitCommandSize                 = static_cast<uint32_t>(sizeof(MoveToUnitCommand));
inline constexpr uint32_t SkillAtPointCommandSize               = static_cast<uint32_t>(sizeof(SkillAtPointCommand));
inline constexpr uint32_t SkillOnUnitCommandSize                = static_cast<uint32_t>(sizeof(SkillOnUnitCommand));
inline constexpr uint32_t SwapItemSharedStashCommandSize        = static_cast<uint32_t>(sizeof(SwapItemSharedStashCommand));
inline constexpr uint32_t BankGoldCommandSize                   = static_cast<uint32_t>(sizeof(BankGoldCommand));
inline constexpr uint32_t PurchaseTransactionCommandSize        = static_cast<uint32_t>(sizeof(PurchaseTransactionCommand));
inline constexpr uint32_t MoveInDirectionCommandSize            = static_cast<uint32_t>(sizeof(MoveInDirectionCommand));
inline constexpr uint32_t SharedStashItemCommandSize            = static_cast<uint32_t>(sizeof(SharedStashItemCommand));
inline constexpr uint32_t GiveToHireableCommandSize             = static_cast<uint32_t>(sizeof(GiveToHireableCommand));
inline constexpr uint32_t GridSharedStashTransactionCommandSize = static_cast<uint32_t>(sizeof(GridSharedStashTransactionCommand));
inline constexpr uint32_t GridHireableTransactionCommandSize    = static_cast<uint32_t>(sizeof(GridHireableTransactionCommand));

inline constexpr uint32_t StatChangeCommandSize            = static_cast<uint32_t>(sizeof(StatChangeCommand));
inline constexpr uint32_t DropGoldCommandSize              = static_cast<uint32_t>(sizeof(DropGoldCommand));
inline constexpr uint32_t ClientShareCommandHeaderSize     = static_cast<uint32_t>(sizeof(ClientShareCommandHeader));
inline constexpr uint32_t DebugDataRequestCommandSize      = static_cast<uint32_t>(sizeof(DebugDataRequestCommand));
inline constexpr uint32_t AdvancedStashItemCommandSize     = static_cast<uint32_t>(sizeof(AdvancedStashItemCommand));
inline constexpr uint32_t SetChronicleCosmeticsCommandSize = static_cast<uint32_t>(sizeof(SetChronicleCosmeticsCommand));

static_assert(sizeof(OpcodeMask) == 32);
static_assert(std::is_standard_layout_v<OpcodeMask>);
static_assert(std::is_trivially_copyable_v<OpcodeMask>);
static_assert(std::is_standard_layout_v<MoveToPointCommand> && std::is_trivially_copyable_v<MoveToPointCommand>);
static_assert(std::is_standard_layout_v<MoveToUnitCommand> && std::is_trivially_copyable_v<MoveToUnitCommand>);
static_assert(std::is_standard_layout_v<SkillAtPointCommand> && std::is_trivially_copyable_v<SkillAtPointCommand>);
static_assert(std::is_standard_layout_v<SkillOnUnitCommand> && std::is_trivially_copyable_v<SkillOnUnitCommand>);
static_assert(std::is_standard_layout_v<SwapItemSharedStashCommand> && std::is_trivially_copyable_v<SwapItemSharedStashCommand>);
static_assert(std::is_standard_layout_v<BankGoldCommand> && std::is_trivially_copyable_v<BankGoldCommand>);
static_assert(std::is_standard_layout_v<PurchaseTransactionCommand> && std::is_trivially_copyable_v<PurchaseTransactionCommand>);
static_assert(std::is_standard_layout_v<MoveInDirectionCommand> && std::is_trivially_copyable_v<MoveInDirectionCommand>);
static_assert(std::is_standard_layout_v<SharedStashItemCommand> && std::is_trivially_copyable_v<SharedStashItemCommand>);
static_assert(std::is_standard_layout_v<GiveToHireableCommand> && std::is_trivially_copyable_v<GiveToHireableCommand>);
static_assert(std::is_standard_layout_v<GridSharedStashTransactionCommand> && std::is_trivially_copyable_v<GridSharedStashTransactionCommand>);
static_assert(std::is_standard_layout_v<GridHireableTransactionCommand> && std::is_trivially_copyable_v<GridHireableTransactionCommand>);
static_assert(std::is_standard_layout_v<StatChangeCommand> && std::is_trivially_copyable_v<StatChangeCommand>);
static_assert(std::is_standard_layout_v<DropGoldCommand> && std::is_trivially_copyable_v<DropGoldCommand>);
static_assert(std::is_standard_layout_v<ClientShareCommandHeader> && std::is_trivially_copyable_v<ClientShareCommandHeader>);
static_assert(std::is_standard_layout_v<DebugDataRequestCommand> && std::is_trivially_copyable_v<DebugDataRequestCommand>);
static_assert(std::is_standard_layout_v<AdvancedStashItemCommand> && std::is_trivially_copyable_v<AdvancedStashItemCommand>);
static_assert(std::is_standard_layout_v<SetChronicleCosmeticsCommand> && std::is_trivially_copyable_v<SetChronicleCosmeticsCommand>);

static_assert(offsetof(MoveToPointCommand, opcode) == 0x00);
static_assert(offsetof(MoveToPointCommand, targetX) == 0x01);
static_assert(offsetof(MoveToPointCommand, targetY) == 0x03);
static_assert(offsetof(MoveToPointCommand, clientX) == 0x05);
static_assert(offsetof(MoveToPointCommand, clientY) == 0x07);
static_assert(offsetof(MoveToPointCommand, pathCount) == 0x09);
static_assert(offsetof(MoveToPointCommand, path) == 0x0A);
static_assert(sizeof(MoveToPointCommand) == 0xD2);

static_assert(offsetof(MoveToUnitCommand, opcode) == 0x00);
static_assert(offsetof(MoveToUnitCommand, unitType) == 0x01);
static_assert(offsetof(MoveToUnitCommand, unitId) == 0x05);
static_assert(offsetof(MoveToUnitCommand, clientX) == 0x09);
static_assert(offsetof(MoveToUnitCommand, clientY) == 0x0B);
static_assert(offsetof(MoveToUnitCommand, pathCount) == 0x0D);
static_assert(offsetof(MoveToUnitCommand, path) == 0x0E);
static_assert(sizeof(MoveToUnitCommand) == 0xD6);

static_assert(offsetof(SkillAtPointCommand, opcode) == 0x00);
static_assert(offsetof(SkillAtPointCommand, x) == 0x01);
static_assert(offsetof(SkillAtPointCommand, y) == 0x03);
static_assert(sizeof(SkillAtPointCommand) == 0x05);

static_assert(offsetof(SkillOnUnitCommand, opcode) == 0x00);
static_assert(offsetof(SkillOnUnitCommand, unitType) == 0x01);
static_assert(offsetof(SkillOnUnitCommand, unitId) == 0x05);
static_assert(sizeof(SkillOnUnitCommand) == 0x09);

static_assert(offsetof(SwapItemSharedStashCommand, opcode) == 0x00);
static_assert(offsetof(SwapItemSharedStashCommand, cursorItemId) == 0x01);
static_assert(offsetof(SwapItemSharedStashCommand, stashItemId) == 0x05);
static_assert(offsetof(SwapItemSharedStashCommand, stashId) == 0x09);
static_assert(offsetof(SwapItemSharedStashCommand, stashCell) == 0x0D);
static_assert(offsetof(SwapItemSharedStashCommand, targetCell) == 0x11);
static_assert(sizeof(SwapItemSharedStashCommand) == 0x15);

static_assert(offsetof(BankGoldCommand, opcode) == 0x00);
static_assert(offsetof(BankGoldCommand, stashId) == 0x01);
static_assert(offsetof(BankGoldCommand, bankGold) == 0x05);
static_assert(offsetof(BankGoldCommand, carriedGold) == 0x09);
static_assert(offsetof(BankGoldCommand, amount) == 0x0D);
static_assert(sizeof(BankGoldCommand) == 0x11);

static_assert(offsetof(PurchaseTransactionCommand, opcode) == 0x00);
static_assert(offsetof(PurchaseTransactionCommand, cost) == 0x01);
static_assert(offsetof(PurchaseTransactionCommand, itemId) == 0x05);
static_assert(offsetof(PurchaseTransactionCommand, npcId) == 0x09);
static_assert(offsetof(PurchaseTransactionCommand, position) == 0x0D);
static_assert(offsetof(PurchaseTransactionCommand, location) == 0x11);
static_assert(offsetof(PurchaseTransactionCommand, page) == 0x15);
static_assert(offsetof(PurchaseTransactionCommand, mode) == 0x16);
static_assert(offsetof(PurchaseTransactionCommand, flags) == 0x17);
static_assert(sizeof(PurchaseTransactionCommand) == 0x18);

static_assert(offsetof(MoveInDirectionCommand, opcode) == 0x00);
static_assert(offsetof(MoveInDirectionCommand, direction) == 0x01);
static_assert(offsetof(MoveInDirectionCommand, x) == 0x03);
static_assert(offsetof(MoveInDirectionCommand, y) == 0x05);
static_assert(sizeof(MoveInDirectionCommand) == 0x07);

static_assert(offsetof(SharedStashItemCommand, opcode) == 0x00);
static_assert(offsetof(SharedStashItemCommand, itemId) == 0x01);
static_assert(offsetof(SharedStashItemCommand, stashId) == 0x05);
static_assert(offsetof(SharedStashItemCommand, cell) == 0x09);
static_assert(sizeof(SharedStashItemCommand) == 0x0D);

static_assert(offsetof(GiveToHireableCommand, opcode) == 0x00);
static_assert(offsetof(GiveToHireableCommand, cursorItemId) == 0x01);
static_assert(offsetof(GiveToHireableCommand, mercenaryId) == 0x05);
static_assert(offsetof(GiveToHireableCommand, mercenaryItemId) == 0x09);
static_assert(offsetof(GiveToHireableCommand, bodyLocation) == 0x0D);
static_assert(sizeof(GiveToHireableCommand) == 0x11);

static_assert(offsetof(GridSharedStashTransactionCommand, opcode) == 0x00);
static_assert(offsetof(GridSharedStashTransactionCommand, itemId) == 0x01);
static_assert(offsetof(GridSharedStashTransactionCommand, stashId) == 0x05);
static_assert(offsetof(GridSharedStashTransactionCommand, fromPage) == 0x09);
static_assert(offsetof(GridSharedStashTransactionCommand, fromX) == 0x0D);
static_assert(offsetof(GridSharedStashTransactionCommand, fromY) == 0x0F);
static_assert(offsetof(GridSharedStashTransactionCommand, toPage) == 0x11);
static_assert(offsetof(GridSharedStashTransactionCommand, toPosition) == 0x15);
static_assert(offsetof(GridSharedStashTransactionCommand, direction) == 0x19);
static_assert(sizeof(GridSharedStashTransactionCommand) == 0x1D);

static_assert(offsetof(GridHireableTransactionCommand, opcode) == 0x00);
static_assert(offsetof(GridHireableTransactionCommand, playerItemId) == 0x01);
static_assert(offsetof(GridHireableTransactionCommand, mercenaryId) == 0x05);
static_assert(offsetof(GridHireableTransactionCommand, mercenaryItemId) == 0x09);
static_assert(offsetof(GridHireableTransactionCommand, bodyLocation) == 0x0D);
static_assert(offsetof(GridHireableTransactionCommand, sourceCell) == 0x11);
static_assert(offsetof(GridHireableTransactionCommand, targetCell) == 0x15);
static_assert(sizeof(GridHireableTransactionCommand) == 0x19);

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
