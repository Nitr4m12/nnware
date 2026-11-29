#pragma once

#include <nn/atk/atk_SoundArchive.h>
#include <nn/atk/atk_SoundDataManager.h>
#include <nn/atk/detail/atk_AddonSoundArchiveContainer.h>
#include <nn/atk/detail/atk_IntrusiveList.h>

namespace nn::atk::detail {

class SoundArchiveManager {
public:
    class SnapShot {
    public:
        SnapShot(const SoundArchive& mainSoundArchive, const SoundDataManager& mainSoundDataManager,
                 const SoundArchive& currentSoundArchive,
                 const SoundDataManager& currentSoundDataManager)
            : m_MainSoundArchive{mainSoundArchive}, m_MainSoundDataManager{mainSoundDataManager},
              m_CurrentSoundArchive{currentSoundArchive},
              m_CurrentSoundDataManager{currentSoundDataManager} {}

        const SoundArchive& GetMainSoundArchive() const { return m_MainSoundArchive; }

        const SoundDataManager& GetMainSoundDataManager() const { return m_MainSoundDataManager; }

        // NOLINTNEXTLINE(clang-analyzer-core.uninitialized.UndefReturn)
        const SoundArchive& GetCurrentSoundArchive() const { return m_CurrentSoundArchive; }

        const SoundDataManager& GetCurrentSoundDataManager() const {
            return m_CurrentSoundDataManager;
        }

    private:
        const SoundArchive& m_MainSoundArchive;
        const SoundDataManager& m_MainSoundDataManager;
        const SoundArchive& m_CurrentSoundArchive;
        const SoundDataManager& m_CurrentSoundDataManager;
    };

    SoundArchiveManager();
    // NOLINTNEXTLINE(performance-trivially-destructible)
    ~SoundArchiveManager();

    void Initialize(const SoundArchive* pSoundArchive, const SoundDataManager* pSoundDataManager);
    void Finalize();

    void Add(AddonSoundArchiveContainer& container);
    void Remove(AddonSoundArchiveContainer& container);

    bool IsAvailable() const;

    void ChangeTargetArchive(const char* soundArchiveName);

    SnapShot GetSnapShot() const {
        SnapShot snapShot{*m_pMainSoundArchive, *m_pMainSoundDataManager, *m_pCurrentSoundArchive,
                          *m_pCurrentSoundDataManager};
        return snapShot;
    }

    const SoundArchive* GetMainSoundArchive() const { return m_pMainSoundArchive; }
    const SoundDataManager* GetMainSoundDataManager() const { return m_pMainSoundDataManager; }

    // NOLINTNEXTLINE(clang-analyzer-core.uninitialized.UndefReturn)
    const SoundArchive* GetCurrentSoundArchive() const { return m_pCurrentSoundArchive; }
    const SoundDataManager* GetCurrentSoundDataManager() const {
        return m_pCurrentSoundDataManager;
    }

    const AddonSoundArchive* GetAddonSoundArchive(const char* soundArchiveName) const;
    int GetAddonSoundArchiveCount() const { return m_ContainerList.Count(); }

    const AddonSoundArchiveContainer* GetAddonSoundArchiveContainer(int index) const;
    AddonSoundArchiveContainer* GetAddonSoundArchiveContainer(int index);

    const SoundDataManager* GetAddonSoundDataManager(const char* soundArchiveName) const;

    void SetParametersHook(SoundArchiveParametersHook* parametersHook);
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    SoundArchiveParametersHook* GetParametersHook() const;
#endif

private:
    using ContainerList = IntrusiveList<AddonSoundArchiveContainer>;

    const SoundArchive* m_pMainSoundArchive{};
    const SoundDataManager* m_pMainSoundDataManager{};
    ContainerList m_ContainerList;
    const SoundArchive* m_pCurrentSoundArchive{};
    const SoundDataManager* m_pCurrentSoundDataManager{};
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    SoundArchiveParametersHook* m_pParametersHook;
#endif
};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
static_assert(sizeof(SoundArchiveManager) == 0x30);
#else
static_assert(sizeof(SoundArchiveManager) == 0x38);
#endif

}  // namespace nn::atk::detail
