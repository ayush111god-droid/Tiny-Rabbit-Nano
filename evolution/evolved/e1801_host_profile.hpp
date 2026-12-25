#pragma once
#include <cstdint>
namespace tr::evolved{
struct HostProfile{static constexpr uint32_t kCpu=8,kRamMb=7401,kThr=2,kCtx=2048,kModels=6,kCapMb=15360;};
inline bool check(){return HostProfile::kThr>=1&&HostProfile::kCtx>=512;}
}
