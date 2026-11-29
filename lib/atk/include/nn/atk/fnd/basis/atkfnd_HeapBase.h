#pragma once

#include <nn/util/util_BinTypes.h>
#include <nn/util/util_IntrusiveList.h>

namespace nn::atk::detail::fnd {

class HeapBase : public util::IntrusiveListBaseNode<HeapBase> {
public:
    using HeapList = util::IntrusiveList<HeapBase, util::IntrusiveListBaseNodeTraits<HeapBase>>;

    enum HeapType {
        HeapType_Exp,
        HeapType_Frame,
        HeapType_Unit,
        HeapType_Unknown,
    };

    enum FillType {
        FillType_NoUse,
        FillType_Alloc,
        FillType_Free,
        FillType_Max,
    };

    static const int32_t DefaultAlignment{4};

    static const uint32_t ExpHeapSignature{util::MakeSignature('H', 'P', 'X', 'E')};
    static const uint32_t FrameHeapSignature{util::MakeSignature('H', 'M', 'R', 'F')};
    static const uint32_t UnitHeapSignature{util::MakeSignature('H', 'T', 'N', 'U')};

    static const int32_t OptionZeroClear{1 << 0};
    static const int32_t OptionDebugFill{1 << 1};
    static const int32_t OptionThreadSafe{1 << 2};

    static const int32_t ErrorPrint{1};

    static HeapBase* FindContainHeap(const void* memBlock);
    static HeapBase* FindParentHeap(const HeapBase* pChild);

    void* GetHeapStartAddress() { return mHeapStart; }
    void* GetHeapEndAddress() { return mHeapEnd; }

    size_t GetTotalSize();
    size_t GetTotalUsableSize();

    uint32_t SetFillValue(FillType type, uint32_t val);
    uint32_t GetFillValue(FillType type);

    HeapType GetHeapType();

protected:
    static const int MIN_ALIGNMENT = DefaultAlignment;

    void Initialize(uint32_t signature, void* heapStart, void* heapEnd, uint16_t optFlag);
    void Finalize();

    uint32_t GetSignature() const { return m_Signature; }

    void* GetHeapStart() const { return mHeapStart; }
    void* GetHeapEnd() const { return mHeapEnd; }

    void LockHeap();
    void UnlockHeap();

    void FillFreeMemory(void* address, size_t size);
    void FillNoUseMemory(void* address, size_t size);
    void FillAllocMemory(void* address, size_t size);

    void* mHeapStart;
    void* mHeapEnd;

private:
    static HeapBase* FindContainHeap(HeapList* pList, const void* memBlock);
    static HeapList* FindListContainHeap(HeapBase* pHeapBase);

    uint16_t GetOptionFlag();
    void SetOptionFlag(uint16_t optFlag);

    uint32_t m_Signature;
    HeapList m_ChildList;
    uint32_t m_Attribute;
};
static_assert(sizeof(HeapBase) == 0x40);

}  // namespace nn::atk::detail::fnd
