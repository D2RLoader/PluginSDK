#pragma once

#include <cstdint>

// Private to the Debug sample and its check. The coordinates are game client pixels.
struct ImguiSampleCheck {
	uint32_t structSize;
	uint32_t clickCount;
	uint64_t frameNumber;
	int32_t  buttonX;
	int32_t  buttonY;
	int32_t  textX;
	int32_t  textY;
	uint32_t textSessionActive;
	char     text[128];
};

using ReadImguiSampleCheckFn = bool(__cdecl*)(ImguiSampleCheck* check) noexcept;
