#pragma once

#include <cstdint>
#include <cstring>

#include <nn/atk/fnd/basis/atkfnd_Config.h>

namespace nn::atk::detail::fnd {

inline size_t strncat(char* dst, size_t dstCount, const char* src, size_t srcCount) {
    size_t length{strlen(dst)};
    if (length + srcCount < dstCount)
        length = srcCount;
    else
        length = dstCount - 1 - length;

    std::strncat(dst, src, length);
    return length;
}

class String {
public:
    static void Copy(char* dst, uint32_t dstCount, const char* src, uint32_t srcCount);
    static void SafeCopy(char* dst, uint32_t dstCount, const char* src, uint32_t srcCount);
    static int32_t IndexOf(const char* src, char value, uint32_t srcCount);
    static int32_t LastIndexOf(const char* src, char value, uint32_t srcCount);

private:
    const static int32_t IndexNotFound{-1};
};

}  // namespace nn::atk::detail::fnd
