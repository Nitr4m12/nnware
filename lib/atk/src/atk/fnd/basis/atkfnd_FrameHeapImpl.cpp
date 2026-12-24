#include <nn/atk/fnd/basis/atkfnd_FrameHeapImpl.h>

#include <functional>

#include <nn/atk/fnd/basis/atkfnd_Inlines.h>

namespace nn::atk::detail::fnd {

FrameHeapImpl* FrameHeapImpl::Create(void* startAddress, size_t size, uint16_t optFlag) {
    void* endAddress{startAddress};

    endAddress = RoundDown(AddOffsetToPtr(endAddress, size), HeapBase::DefaultAlignment);
    startAddress = RoundUp(startAddress, HeapBase::DefaultAlignment);

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (reinterpret_cast<ptrdiff_t>(startAddress) > reinterpret_cast<ptrdiff_t>(endAddress))
        return nullptr;
#else
    if (startAddress > endAddress)
        return nullptr;
#endif

    if (static_cast<size_t>(GetOffsetFromPtr(startAddress, endAddress)) < sizeof(FrameHeapImpl))
        return nullptr;

    FrameHeapImpl* pHeap{new (startAddress) FrameHeapImpl};
    pHeap->Initialize(HeapBase::FrameHeapSignature, AddOffsetToPtr(pHeap, sizeof(FrameHeapImpl)),
                      endAddress, optFlag);
    pHeap->m_pHeadAllocator = pHeap->GetHeapStart();
    pHeap->m_pTailAllocator = pHeap->GetHeapEnd();
    pHeap->m_pState = nullptr;
    return pHeap;
}

void* FrameHeapImpl::Destroy() {
    HeapBase::Finalize();
    return this;
}

void* FrameHeapImpl::Alloc(size_t size, int alignment) {
    void* memory{};

    size = RoundUp(size == 0 ? DefaultAlignment : size, DefaultAlignment);

    LockHeap();
    if (alignment >= 0)
        memory = AllocFromHead(size, alignment);
    else
        memory = AllocFromTail(size, -alignment);
    UnlockHeap();

    return memory;
}

void* FrameHeapImpl::AllocFromHead(size_t size, int alignment) {
    void* newBlock{RoundUp(m_pHeadAllocator, alignment)};
    void* endAddress{AddOffsetToPtr(newBlock, size)};

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (reinterpret_cast<ptrdiff_t>(endAddress) > reinterpret_cast<ptrdiff_t>(m_pTailAllocator))
        return nullptr;
#else
    if (std::greater<void>{}(reinterpret_cast<uintptr_t>(endAddress),
                             reinterpret_cast<uintptr_t>(m_pTailAllocator)))
        return nullptr;
#endif

    size = static_cast<uint32_t>(GetOffsetFromPtr(m_pHeadAllocator, endAddress));
    FillAllocMemory(m_pHeadAllocator, size);
    m_pHeadAllocator = endAddress;
    return newBlock;
}

void* FrameHeapImpl::AllocFromTail(size_t size, int alignment) {
    void* newBlock{
        RoundDown(AddOffsetToPtr(m_pTailAllocator, -static_cast<int32_t>(size)), alignment),
    };

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (reinterpret_cast<ptrdiff_t>(newBlock) < reinterpret_cast<ptrdiff_t>(m_pHeadAllocator))
        return nullptr;
#else
    if (std::less<void>{}(reinterpret_cast<uintptr_t>(newBlock),
                          reinterpret_cast<uintptr_t>(m_pHeadAllocator)))
        return nullptr;
#endif

    size = static_cast<uint32_t>(GetOffsetFromPtr(newBlock, m_pTailAllocator));
    FillAllocMemory(newBlock, size);
    m_pTailAllocator = newBlock;
    return newBlock;
}

size_t FrameHeapImpl::ResizeForMBlock(void* memBlock, size_t newSize) {
    newSize = newSize != 0 ? RoundUp(newSize, DefaultAlignment) : DefaultAlignment;

    {
        HeapBase::LockHeap();

        const ptrdiff_t oldSize{GetOffsetFromPtr(memBlock, m_pHeadAllocator)};
        void* endAddress{AddOffsetToPtr(memBlock, newSize)};
        if (static_cast<int32_t>(newSize) != oldSize) {
            if (newSize > static_cast<uint32_t>(oldSize)) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                if (reinterpret_cast<ptrdiff_t>(endAddress) <=
                    reinterpret_cast<ptrdiff_t>(m_pTailAllocator))
#else
                if (endAddress <= m_pTailAllocator)
#endif
                    FillAllocMemory(m_pHeadAllocator, newSize - oldSize);
                else
                    newSize = 0;
            } else {
                FillFreeMemory(endAddress, oldSize - newSize);
            }
            m_pHeadAllocator = endAddress;
        }
        HeapBase::UnlockHeap();
    }

    return newSize;
}

size_t FrameHeapImpl::GetAllocatableSize(int alignment) {
    if (alignment < 0)
        alignment = -alignment;

    {
        size_t retVal{0};
        const void* block{RoundUp(m_pHeadAllocator, alignment)};

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (reinterpret_cast<ptrdiff_t>(m_pTailAllocator) >= reinterpret_cast<ptrdiff_t>(block))
#else
        if (m_pTailAllocator >= block)
#endif
            retVal = GetOffsetFromPtr(block, m_pTailAllocator);

        return retVal;
    }
}

void FrameHeapImpl::Free(int mode) {
    LockHeap();

    if (mode & FreeHeadMode)
        FreeHead();

    if (mode & FreeTailMode)
        FreeTail();

    UnlockHeap();
}

void FrameHeapImpl::FreeHead() {
    FillFreeMemory(GetHeapStart(),
                   static_cast<uint32_t>(GetOffsetFromPtr(GetHeapStart(), m_pHeadAllocator)));
    m_pHeadAllocator = GetHeapStart();
    m_pState = nullptr;
}

void FrameHeapImpl::FreeTail() {
    FillFreeMemory(m_pTailAllocator,
                   static_cast<uint32_t>(GetOffsetFromPtr(m_pTailAllocator, GetHeapEnd())));
    for (FrameHeapImpl::HeapState* pState{m_pState}; pState != nullptr; pState = pState->pPrevState)
        pState->tailAllocator = GetHeapEnd();

    m_pTailAllocator = GetHeapEnd();
}

bool FrameHeapImpl::RecordState(uint32_t tagName) {
    bool retVal{false};

    {
        LockHeap();

        void* oldHeadAllocator{m_pHeadAllocator};
        void* stateHeap{AllocFromHead(sizeof(HeapState), HeapBase::DefaultAlignment)};

        if (stateHeap != nullptr) {
            HeapState* pState{new (stateHeap) HeapState};
            pState->tagName = tagName;
            pState->headAllocator = oldHeadAllocator;
            pState->tailAllocator = m_pTailAllocator;
            pState->pPrevState = m_pState;
            m_pState = pState;
            retVal = true;
        }

        UnlockHeap();
    }

    return retVal;
}

bool FrameHeapImpl::FreeByState(uint32_t tagName) {
    bool retVal{false};

    {
        LockHeap();

        HeapState* pState{m_pState};

        if (tagName != 0) {
            while (pState != nullptr) {
                if (pState->tagName == tagName)
                    break;
                pState = pState->pPrevState;
            }
        }

        if (pState != nullptr) {
            void* oldHeadAllocator{m_pHeadAllocator};
            void* oldTailAllocator{m_pTailAllocator};

            m_pHeadAllocator = pState->headAllocator;
            m_pTailAllocator = pState->tailAllocator;
            m_pState = pState->pPrevState;

            FillFreeMemory(m_pHeadAllocator, static_cast<uint32_t>(GetOffsetFromPtr(
                                                 m_pHeadAllocator, oldHeadAllocator)));
            FillFreeMemory(oldTailAllocator, static_cast<uint32_t>(GetOffsetFromPtr(
                                                 oldTailAllocator, m_pTailAllocator)));

            retVal = true;
        }

        UnlockHeap();
    }

    return retVal;
}

uint32_t FrameHeapImpl::Adjust() {
    uint32_t retVal{0};

    {
        LockHeap();

        if (GetOffsetFromPtr(m_pTailAllocator, mHeapEnd) <= 0) {
            m_pTailAllocator = m_pHeadAllocator;
            mHeapEnd = m_pTailAllocator;
            retVal = static_cast<uint32_t>(GetOffsetFromPtr(this, m_pTailAllocator));
        }

        UnlockHeap();
    }

    return retVal;
}

}  // namespace nn::atk::detail::fnd
