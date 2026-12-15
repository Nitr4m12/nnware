#include <nn/atk/fnd/string/atkfnd_String.h>

#include <algorithm>

namespace nn::atk::detail::fnd {

void String::Copy(char* dst, uint32_t dstCount, const char* src, uint32_t srcCount) {
    srcCount = std::min(dstCount, srcCount);
    for (uint32_t i{0}; i < srcCount; ++i)
        dst[i] = src[i];
}

void String::SafeCopy(char* dst, uint32_t dstCount, const char* src, uint32_t srcCount) {
    Copy(dst, dstCount, src, srcCount);
    if (srcCount != 0 && src[srcCount - 1] != '\0')
        dst[srcCount] = '\0';
}

int32_t String::IndexOf(const char* src, char value, uint32_t srcCount) {
    const char* match{};
    const char* begin{src};
    char curValue{*src};
    for (size_t i{0}; i != srcCount && *src; ++i) {
        if (value == curValue) {
            match = src;
            break;
        }
        ++src;
        curValue = *src;
    }

    return match == nullptr ? -1 : match - begin;
}

}  // namespace nn::atk::detail::fnd
