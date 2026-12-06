#pragma once

#include <nn/os.h>
#include <nn/util/util_IntrusiveList.h>

#include <nn/atk/atk_AddonSoundArchive.h>
#include <nn/atk/atk_SoundArchive.h>
#include <nn/atk/atk_SoundDataManager.h>

namespace nn::atk::detail {

class AddonSoundArchiveContainer {
public:
    AddonSoundArchiveContainer();
    ~AddonSoundArchiveContainer();

    bool Initialize(const char* soundArchiveName, const AddonSoundArchive* pSoundArchive,
                    const SoundDataManager* pSoundDataManager);

    void Finalize();

    bool IsSameName(const char* name) const;

    bool IsActive() const { return m_IsActive; }

    const SoundArchive* GetSoundArchive() const { return m_pSoundArchive; }

    const SoundDataManager* GetSoundDataManager() const { return m_pSoundDataManager; }

    const char* GetSoundArchiveName() const { return m_SoundArchiveName; }

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    void SetAddTick(const os::Tick& tick);
    os::Tick GetAddTick() const { return m_AddTick; }
#endif

    static const int SoundArchiveNameLengthMax = 64;
    util::IntrusiveListNode m_ElementLink;

private:
    bool m_IsActive{false};
    [[maybe_unused]] uint8_t m_Padding[3];
    const SoundArchive* m_pSoundArchive{};
    const SoundDataManager* m_pSoundDataManager{};
    char m_SoundArchiveName[SoundArchiveNameLengthMax];
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    os::Tick m_AddTick{0};
#endif
};
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
static_assert(sizeof(AddonSoundArchiveContainer) == 0x68);
#else
static_assert(sizeof(AddonSoundArchiveContainer) == 0x70);
#endif

}  // namespace nn::atk::detail
