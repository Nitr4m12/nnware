#include <nn/atk/fnd/basis/atkfnd_WorkBufferAllocator.h>

#include <nn/util/util_BitUtil.h>

namespace nn::atk::detail::fnd {

WorkBufferAllocator::WorkBufferAllocator(void* buffer, size_t size)
    : m_Buffer{reinterpret_cast<uintptr_t>(buffer)}, m_Size{size} {}

WorkBufferAllocator::WorkBufferAllocator(void* buffer, size_t size,
                                         [[maybe_unused]] size_t requiredAlignment)
    : WorkBufferAllocator(buffer, size) {}

void* WorkBufferAllocator::Allocate(size_t size) {
    return Allocate(size, 1);
}

void* WorkBufferAllocator::Allocate(size_t size, size_t alignment) {
    if (size == 0)
        return nullptr;

    const uintptr_t Result{util::align_up(m_Buffer + m_Offset, alignment)};
    const uintptr_t ResultEnd{Result + size};
    if (ResultEnd > m_Buffer + m_Size)
        return nullptr;

    m_Offset = ResultEnd - m_Buffer;
    return reinterpret_cast<void*>(Result);
}

void* WorkBufferAllocator::Allocate(size_t size, size_t alignment, int32_t count) {
    void* result{Allocate(size, alignment)};

    for (int i{1}; i < count; ++i)
        Allocate(size, alignment);

    return result;
}

}  // namespace nn::atk::detail::fnd
