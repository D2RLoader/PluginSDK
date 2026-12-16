#pragma once

#include <D2RLPlugin/native_types.h>
#include <cstddef>
#include <cstdint>

namespace D2RL::CoreExports {

inline constexpr const char* CoreDllName = "D2RCore.dll";

// Ordinal 0 is unused. D2RCore keeps 100-1999 for private loader calls.
inline constexpr uint16_t PublicOrdinalFirst  = 1;
inline constexpr uint16_t PublicOrdinalLast   = 99;
inline constexpr uint16_t PrivateOrdinalFirst = 100;
inline constexpr uint16_t PrivateOrdinalLast  = 1'999;

inline constexpr size_t MaxConsoleCommandLength = 512;

struct ExportInfo {
	const char* name;
	uint16_t    ordinal;
};

enum class CommandResult : int32_t {
	Handled          = 0,
	InvalidArguments = 1,
	Failed           = 2,
};

enum class CVarType : uint32_t {
	String = 0,
	Bool   = 1,
	Int    = 2,
	Float  = 3,
};

enum class MessageKind : int32_t {
	Input   = 0,
	Output  = 1,
	Debug   = 2,
	Error   = 3,
	Warning = 4,
};

enum class CommandScope : uint32_t {
	LocalOnly     = 0,
	RemoteAllowed = 1,
};

enum class CommandAccess : uint32_t {
	Any      = 0,
	Host     = 1,
	Operator = 2,
};

inline constexpr uint32_t CommandHidden       = 0x00000001U;
inline constexpr uint32_t SuppressCommandEcho = 0x00000002U;

struct CommandContext {
	uint32_t             structSize;
	uint32_t             inputLength;
	uint32_t             nameLength;
	uint32_t             argsLength;
	const char*          input;
	const char*          name;
	const char*          args;
	Native::RuntimeGame* runtimeGame;
};

using CommandCallback = CommandResult(__fastcall*)(Native::Client* client, const CommandContext* command, void* userData);

struct CommandRegistration {
	uint32_t        structSize;
	uint32_t        flags;
	const char*     name;
	const char*     description;
	CommandCallback callback;
	void*           userData;
	const char*     usage;
	const char*     aliases;
	const char*     source;
	CommandScope    scope;
	CommandAccess   access;
};

struct CVarContext {
	uint32_t    structSize;
	uint32_t    inputLength;
	uint32_t    nameLength;
	uint32_t    argsLength;
	const char* input;
	const char* name;
	const char* args;
	const char* currentValue;
};

using CVarChangedCallback = CommandResult(__fastcall*)(const CVarContext* context, const char* value, void* userData);

struct CVarRegistration {
	uint32_t            structSize;
	CVarType            type;
	uint32_t            flags;
	const char*         name;
	const char*         description;
	const char*         defaultValue;
	CVarChangedCallback changedCallback;
	void*               userData;
};

struct TextBuffer {
	char*  data;
	size_t size;
};

struct WideTextBuffer {
	wchar_t* data;
	size_t   size;
};

struct BinCompileResult {
	uint32_t written;
	uint32_t skipped;
	uint32_t failed;
	uint8_t  ran;
	uint8_t  alreadyRunning;
	uint8_t  launchParamsMissing;
	uint8_t  noTargetMod;
};

struct PackMpqResult {
	uint32_t fileCount;
	uint32_t skippedExcelTxt;
	uint64_t sourceBytes;
	uint64_t outputBytes;
	uint8_t  listfile;
	uint8_t  reserved[7];
};

inline constexpr uint32_t PackMpqNoListfile      = 0x00000001U;
inline constexpr uint32_t PackMpqIncludeExcelTxt = 0x00000002U;

struct PackMpqRequest {
	const wchar_t* modName;
	uint32_t       flags;
	uint32_t       reserved;
	WideTextBuffer outputPath;
	TextBuffer     error;
};

/// Returns the version of D2RLoader as text, for example "1.4.1".
///
/// The text is a constant in D2RCore.dll. It stays valid while D2RCore.dll is loaded. Do not change or free it.
/// @return A null-terminated text with the D2RLoader version. It is never null.
/// @thread any
/// @since 0.2.0
using VersionFn                = const char*(__cdecl*)() noexcept;
/// Tells if the game runs with a mod.
/// @return true if a mod is active, false if the game runs without a mod.
/// @thread any
/// @since 0.2.0
using HasActiveModFn           = bool(__cdecl*)() noexcept;
/// Tells if the D2RLoader debug mode is on.
///
/// The result is always false when the active mod turns off the debug features of D2RLoader.
/// @return true if the debug mode is on, false if it is off.
/// @thread any
/// @since 0.2.0
using IsDebugModeEnabledFn     = bool(__cdecl*)() noexcept;
/// Adds a console command. D2RLoader calls the callback of the command when the player types its name in the console.
///
/// D2RLoader copies the texts of the registration, so they do not have to stay valid after the call. The name and each
/// alias have 1 to 64 characters and no spaces. A comma or a space separates two aliases. D2RLoader changes the name
/// and the aliases to lower case. They must not be the name or the alias of a command that D2RLoader knows, or the
/// name of a CVar. D2RLoader cuts a longer description, usage, aliases, or source text to 512, 256, 512, or 128 bytes.
/// An unknown scope selects LocalOnly, and an unknown access selects Any.
///
/// A structSize that ends after userData is enough. The fields after the end of structSize get their defaults: no usage,
/// no aliases, LocalOnly, and Any. Without a source text, the source is the file name of the DLL that holds the callback.
///
/// D2RLoader does not check the calling thread, and it does not lock the command list. The console reads the list on
/// the UI thread.
/// @param command The registration. D2RLoader does not keep the pointer.
/// @return true if D2RLoader added the command. false if command or its callback is null, structSize is too small, a
/// name or an alias is not valid or is used already, or D2RLoader could not store the command.
/// @thread ui
/// @since 0.2.0
using RegisterCommandFn        = bool(__fastcall*)(const CommandRegistration* command) noexcept;
/// Adds a console variable (CVar). An earlier CVar with the same name is replaced, unless it is a built-in CVar.
///
/// D2RLoader copies the texts of the registration. The name has 1 to 64 characters and no spaces. D2RLoader changes it
/// to lower case. It must not be the name or the alias of a command. A built-in CVar of D2RLoader cannot be replaced.
/// The default value must be valid for the type. Bool accepts 0, 1, true, false, on, and off. The CVar starts with the
/// default value.
///
/// D2RLoader does not check the calling thread. The console reads its CVars on the UI thread.
/// @param cvar The registration. structSize must be at least the size of CVarRegistration. D2RLoader does not keep the
/// pointer.
/// @return true if D2RLoader added or replaced the CVar. false if cvar is null, structSize is too small, the name is
/// not valid or is the name or alias of a command or a built-in CVar, the type is unknown, the default value is not
/// valid for the type, or D2RLoader could not store the CVar.
/// @thread ui
/// @since 0.2.0
using RegisterCVarFn           = bool(__fastcall*)(const CVarRegistration* cvar) noexcept;
/// Writes text to the D2RLoader console. The message kind selects the label and the color of the text.
///
/// Each line break starts a new console line. D2RLoader writes nothing if the console does not exist yet.
/// D2RLoader does not check the calling thread. The console belongs to the UI thread.
/// @param text A null-terminated text. If text is null or empty, D2RLoader writes nothing.
/// @param messageKind The kind of the message, for example Output or Error.
/// @thread ui
/// @since 0.2.0
using WriteConsoleMessageFn    = void(__fastcall*)(const char* text, MessageKind messageKind) noexcept;
/// Returns the game data build number of the active mod, from the file data/global/dataversionbuild.txt of the mod.
/// @return The build number. 0 if no mod is active, the mod has no such file, or the file does not hold only a number.
/// @thread any
/// @since 0.2.0
using GetModBuildVersionFn     = uint32_t(__cdecl*)() noexcept;
using ModIntegrationFn         = bool(__fastcall*)(const wchar_t* modName, char* errorBuffer, size_t errorBufferSize) noexcept;
/// Adds the d2rloader folder and its files to a mod. The console command "d2rl init" does the same.
///
/// If the mod folder does not exist, D2RLoader creates it with a .mpq folder and a modinfo.json file. If the d2rloader
/// folder exists already, D2RLoader adds no files to it. For a folder-style .mpq, D2RLoader also writes
/// data/global/dataversionbuild.txt when it is missing.
/// @param modName The name of a folder in the mods folder. If modName is null or empty, D2RLoader uses the active mod.
/// @param errorBuffer A buffer for the error text. D2RLoader writes an empty text when the call succeeds. Can be null.
/// @param errorBufferSize The size of errorBuffer in bytes, with the null terminator. D2RLoader cuts a longer text.
/// @return true if the mod has the d2rloader folder after the call. false on a failure, for example: the name is not
/// valid, no mod is active, the mod archive is missing, or a file or folder could not be created. errorBuffer then
/// holds the reason.
/// @thread any
/// @since 0.2.0
using InitModIntegrationFn     = bool(__fastcall*)(const wchar_t* modName, char* errorBuffer, size_t errorBufferSize) noexcept;
/// Adds the missing D2RLoader files to the d2rloader folder of a mod. The console command "d2rl update" does the same.
///
/// The mod must have a d2rloader folder already. Use InitModIntegration to create it.
/// @param modName The name of a folder in the mods folder. If modName is null or empty, D2RLoader uses the active mod.
/// @param errorBuffer A buffer for the error text. D2RLoader writes an empty text when the call succeeds. Can be null.
/// @param errorBufferSize The size of errorBuffer in bytes, with the null terminator. D2RLoader cuts a longer text.
/// @return true if the files are complete after the call. false on a failure, for example: the name is not valid, no
/// mod is active, the mod folder, the mod archive, or the d2rloader folder is missing, or a file could not be written.
/// errorBuffer then holds the reason.
/// @thread any
/// @since 0.2.0
using UpdateModIntegrationFn   = bool(__fastcall*)(const wchar_t* modName, char* errorBuffer, size_t errorBufferSize) noexcept;
/// Compiles the Excel TXT tables of a mod to BIN files in its folder-style .mpq. It unloads and loads the game data tables.
///
/// Only one compilation runs at a time. Call on the thread that loaded the game data tables. This is the UI thread
/// in the graphical game and the game thread on a dedicated server. D2RLoader refuses calls from another thread,
/// while a game starts, or while a host game or client runtime still exists. A refusal does not unload tables or write files.
/// Plugin content is not written into the mod's files. A function cell with a name becomes "no function" in the BIN.
/// Ship the table as TXT to keep its named functions.
/// Before publication, a recoverable compile error returns false and a fatal game error stops the process, with final files unchanged and no new incomplete marker.
/// @param modName The name of a mod with a folder-style .mpq. If modName is null or empty, D2RLoader uses the active mod.
/// @param result Receives the counts and the flags of the compilation, also when the call fails. Can be null.
/// @param errorBuffer A buffer for the error text. D2RLoader writes an empty text when the call succeeds. Can be null.
/// @param errorBufferSize The size of errorBuffer in bytes, with the null terminator. D2RLoader cuts a longer text.
/// @return true if the compilation ran and no table failed. false if the mod is not valid, is missing, or has a packed
/// .mpq, no mod is active, a compilation runs already, the launch parameters of the game are not available, or a table
/// failed.
/// @thread owner
/// @since 0.2.0
using CompileModBinsFn         = bool(__fastcall*)(const wchar_t* modName, BinCompileResult* result, char* errorBuffer, size_t errorBufferSize) noexcept;
/// Packs the folder-style .mpq of a mod into one MPQ file with the name <mod>.packed.mpq, next to the .mpq folder.
///
/// Only one packing runs at a time. The request selects the mod and the options, and it receives the output path and
/// the error text.
/// @param request The mod, the flags, and the output buffers. If request or its modName is null, D2RLoader packs the
/// active mod. A null request uses the default options: with a listfile, without Excel TXT files.
/// @param result Receives the counts of the packing. All fields are 0 when the call fails. Can be null.
/// @return true if D2RLoader wrote the MPQ file. false if the mod is not valid, is missing, or has a packed .mpq, no
/// mod is active, a packing runs already, the folder has only skipped Excel TXT files, or the MPQ file could not be
/// written. The error buffer of the request then holds the reason.
/// @thread any
/// @since 0.2.0
using PackModMpqFn             = bool(__fastcall*)(const PackMpqRequest* request, PackMpqResult* result) noexcept;
/// Tells if the local game client is in a game.
/// @return true while the client is in a game, false in the menus.
/// @thread any
/// @since 0.2.0
using IsInGameFn               = bool(__cdecl*)() noexcept;
/// Runs one command in the D2RLoader console. Cheats are on while the command runs.
///
/// After the command, D2RLoader sets the cheat state back to its earlier value. The result tells only if D2RLoader
/// gave the input to the console. It does not tell if the work of the command succeeded.
/// @param command A null-terminated text of 1 to 512 bytes (MaxConsoleCommandLength), with at least one character that
/// is not a space.
/// @return true if D2RLoader gave the input to the console. false if the call is not on the UI thread, command is null,
/// empty, only spaces, or too long, the console does not exist, or the console did not handle the input.
/// @thread ui
/// @since 0.2.0
using ExecuteConsoleCommandFn  = bool(__fastcall*)(const char* command) noexcept;
/// Prepares the environment manifest of a dedicated server that does not use the host UI of D2RLoader.
///
/// Call it after all game data is loaded and before players join. The manifest covers each game version that the
/// server hosts. A second call succeeds and keeps the first manifest. The call fails when a game session is active.
/// Call it on the thread that loaded the game data.
/// @param errorBuffer A buffer for the error text. D2RLoader writes an empty text when the call succeeds. Can be null.
/// @param errorBufferSize The size of errorBuffer in bytes, with the null terminator. D2RLoader cuts a longer text.
/// @return true if the manifest is ready. false if a game session is active or the manifest could not be built.
/// errorBuffer then holds the reason.
/// @thread owner
/// @since 0.2.0
using PrepareHostEnvironmentFn = bool(__fastcall*)(char* errorBuffer, size_t errorBufferSize) noexcept;

inline constexpr ExportInfo VersionInfo { "Version", 1 };
inline constexpr ExportInfo HasActiveModInfo { "HasActiveMod", 2 };
inline constexpr ExportInfo IsDebugModeEnabledInfo { "IsDebugModeEnabled", 3 };
inline constexpr ExportInfo RegisterCommandInfo { "RegisterCommand", 4 };
inline constexpr ExportInfo RegisterCVarInfo { "RegisterCVar", 5 };
inline constexpr ExportInfo WriteConsoleMessageInfo { "WriteConsoleMessage", 6 };
inline constexpr ExportInfo GetModBuildVersionInfo { "GetModBuildVersion", 7 };
inline constexpr ExportInfo InitModIntegrationInfo { "InitModIntegration", 8 };
inline constexpr ExportInfo UpdateModIntegrationInfo { "UpdateModIntegration", 9 };
inline constexpr ExportInfo CompileModBinsInfo { "CompileModBins", 11 };
inline constexpr ExportInfo PackModMpqInfo { "PackModMpq", 12 };
inline constexpr ExportInfo IsInGameInfo { "IsInGame", 13 };
inline constexpr ExportInfo ExecuteConsoleCommandInfo { "ExecuteConsoleCommand", 14 };
inline constexpr ExportInfo PrepareHostEnvironmentInfo { "PrepareHostEnvironment", 15 };

static_assert(sizeof(CommandContext) == 48);
static_assert(offsetof(CommandContext, runtimeGame) == 40);
static_assert(sizeof(CommandRegistration) == 72);
static_assert(sizeof(CVarContext) == 48);
static_assert(sizeof(CVarRegistration) == 56);
static_assert(sizeof(BinCompileResult) == 16);
static_assert(sizeof(PackMpqResult) == 32);
static_assert(sizeof(PackMpqRequest) == 48);

}
