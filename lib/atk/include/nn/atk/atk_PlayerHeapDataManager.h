#pragma once

#include <nn/atk/atk_DisposeCallback.h>
#include <nn/atk/atk_SoundArchive.h>
#include <nn/atk/atk_SoundArchiveLoader.h>

namespace nn::atk::detail {

// NOLINTNEXTLINE(misc-multiple-inheritance)
class PlayerHeapDataManager : public driver::DisposeCallback, public SoundArchiveLoader {
public:
    static const int FileAddressCount{9};

    PlayerHeapDataManager();
    ~PlayerHeapDataManager() override;

    void Initialize(const SoundArchive* arc);
    void Finalize();

    const void* SetFileAddress(SoundArchive::FileId fileId, const void* address);
    const void* GetFileAddress(SoundArchive::FileId fileId) const;

protected:
    void InvalidateData(const void* start, const void* end) override;

    const void* SetFileAddressToTable(SoundArchive::FileId fileId, const void* address) override;
    const void* GetFileAddressFromTable(SoundArchive::FileId fileId) const override;
    const void* GetFileAddressImpl(SoundArchive::FileId fileId) const override;
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    audio::MemoryPoolType* GetMemoryPoolPointerFromTable(SoundArchive::FileId fileId) override;
#endif

private:
    struct FileAddress {
        SoundArchive::FileId fileId;
        const void* address;
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
        audio::MemoryPoolType memoryPool;
#endif
    };
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    static_assert(sizeof(FileAddress) == 0x18);
#else
    static_assert(sizeof(FileAddress) == 0x10);
#endif

    FileAddress m_FileAddress[FileAddressCount];
    bool m_IsInitialized{false};
    bool m_IsFinalized{true};
};
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
static_assert(sizeof(PlayerHeapDataManager) == 0x310);
#else
static_assert(sizeof(PlayerHeapDataManager) == 0x2c8);
#endif

}  // namespace nn::atk::detail
