#pragma once
#include <cstdint>
namespace tr::evolved{
struct CrusherE1804{
 static constexpr uint32_t kIn=95,kPass=92,kDedup=1,kGaps=7;
};
inline bool e1804_check(){return CrusherE1804::kPass>=1;}
}
