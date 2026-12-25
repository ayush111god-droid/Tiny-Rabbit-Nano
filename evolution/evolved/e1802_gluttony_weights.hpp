#pragma once
#include <cstdint>
namespace tr::evolved{
struct GluttonyE1802{
 static constexpr uint32_t kTeachers=6,kPassed=6,kDistilledRows=5,kTopPctX10=1000;
 static constexpr const char* kTopTeacher="anchor.gguf";
};
inline bool e1802_check(){return GluttonyE1802::kTeachers>=1 && GluttonyE1802::kTopPctX10<=1000;}
}
