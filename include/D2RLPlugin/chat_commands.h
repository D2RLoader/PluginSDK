#pragma once

#include <D2RLPlugin/services.h>
#include <cstdint>
#include <type_traits>

namespace D2RL {

namespace ChatCommands {

inline constexpr uint32_t MaxNameBytes  = 32;
inline constexpr uint32_t MaxReplyBytes = 512;

enum class Result : uint32_t {
	Success         = 0,
	InvalidArgument = 1,
	Unavailable     = 2,
	Conflict        = 3,
	NotFound        = 4,
	OwnerInactive   = 5,
	OwnerMismatch   = 6,
};

// Runs on the client chat thread. arguments is a borrowed UTF-8 string valid
// until the callback returns. It starts after the whitespace that separates the
// command and arguments. It can be empty. The rest of the text is unchanged.
using Callback = void(__cdecl*)(const PluginContext* context, const char* arguments, void* userData) noexcept;

// Use ASCII letters, digits, '_' or '-', without the slash. The loader copies
// name. Names match without regard to ASCII case. Native commands take priority.
// Registrations made during load become visible only after load succeeds.
using RegisterCommandFn = Result(__cdecl*)(const PluginContext* context, const char* name, Callback callback, void* userData) noexcept;

// Stops future calls. An invocation that already started can finish. Keep
// userData alive until those invocations return. Unload drains them first.
using UnregisterCommandFn = Result(__cdecl*)(const PluginContext* context, const char* name) noexcept;

// Call from this plugin's chat callback. Posts nonempty, null-terminated UTF-8
// text of at most MaxReplyBytes bytes to local system chat. Sends no packet.
using ReplyFn = Result(__cdecl*)(const PluginContext* context, const char* text) noexcept;

}

// Clients only. A headless process returns ServiceQueryResult::Unavailable.
struct ChatCommandService {
	static constexpr ServiceId Id         = ServiceId::ChatCommand;
	static constexpr uint32_t  AbiVersion = 1;

	uint32_t                          serviceSize;
	uint32_t                          serviceVersion;
	ChatCommands::RegisterCommandFn   registerCommand;
	ChatCommands::UnregisterCommandFn unregisterCommand;
	ChatCommands::ReplyFn             reply;
};

inline constexpr uint32_t ChatCommandServiceSize         = static_cast<uint32_t>(sizeof(ChatCommandService));
inline constexpr uint32_t ChatCommandServiceRequiredSize = ChatCommandServiceSize;

inline auto HasChatCommandServiceField(const ChatCommandService* service, uint32_t fieldEndOffset) noexcept -> bool {
	return service != nullptr && service->serviceVersion == ChatCommandService::AbiVersion && service->serviceSize >= fieldEndOffset;
}

static_assert(std::is_standard_layout_v<ChatCommandService> && std::is_trivially_copyable_v<ChatCommandService>);
static_assert(sizeof(ChatCommandService) == 32);

}
