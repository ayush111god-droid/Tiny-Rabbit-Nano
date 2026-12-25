#pragma once
#include <cstdint>
namespace tr::tools{
inline constexpr uint32_t kTotalTools=216;
inline constexpr uint32_t kCategories=12;
inline bool tool_hub_check(){return kTotalTools>=216 && kCategories==12;}
}
