#include <nn/atk/fnd/string/atkfnd_String.h>

#include <algorithm>

namespace nn::atk::detail::fnd {

void String::Copy(char* dst, uint32_t dstCount, const char* src, uint32_t srcCount) {
    srcCount = std::min(dstCount, srcCount);
    for (int i{0}; static_cast<uint32_t>(i) < srcCount; ++i)
        dst[i] = src[i];
}

}  // namespace nn::atk::detail::fnd
