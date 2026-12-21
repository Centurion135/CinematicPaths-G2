#include <Union/Hook.h>
#include <ZenGin/zGothicAPI.h>
#include <cmath>
#include <string>
#include "Common.hpp"

#ifdef __G2
#define GOTHIC_NAMESPACE Gothic_II_Classic
#define ADDR_RENDER    0x0066B930
#define ADDR_CAMERA_AI 0x004A2AD0
#define ADDR_HUMAN_AI  0x0063F2E0
HOOKSPACE(Gothic_II_Classic, GetGameVersion() == Engine_G2);
#include "Plugin.hpp"
#undef GOTHIC_NAMESPACE
#undef ADDR_RENDER
#undef ADDR_CAMERA_AI
#undef ADDR_HUMAN_AI
#endif

#ifdef __G2A
#define GOTHIC_NAMESPACE Gothic_II_Addon
#define ADDR_RENDER    0x006C86A0
#define ADDR_CAMERA_AI 0x004A4FB0
#define ADDR_HUMAN_AI  0x0069BAB0
HOOKSPACE(Gothic_II_Addon, GetGameVersion() == Engine_G2A);
#include "Plugin.hpp"
#undef GOTHIC_NAMESPACE
#undef ADDR_RENDER
#undef ADDR_CAMERA_AI
#undef ADDR_HUMAN_AI
#endif

HOOKSPACE(Global, true);
