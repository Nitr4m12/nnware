#include <nn/atk/detail/atk_AdvancedWaveSoundRuntime.h>

#include <nn/atk/atk_SoundRuntimeUtility.h>
#include <nn/atk/atk_SoundSystem.h>

namespace nn::atk::detail {

AdvancedWaveSoundRuntime::AdvancedWaveSoundRuntime() = default;

AdvancedWaveSoundRuntime::~AdvancedWaveSoundRuntime() = default;

bool AdvancedWaveSoundRuntime::Initialize(int32_t soundCount, void** pOutAllocatedAddr,
                                          const void* endAddr) {
    bool isSuccess{false};

    if (reinterpret_cast<uintptr_t>(*pOutAllocatedAddr) % 64 == 0) {
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        const SoundInstanceConfig config{SoundSystem::GetSoundInstanceConfig()};
#endif

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        size_t requireSize{
            util::align_up(AdvancedWaveSoundInstanceManager::GetRequiredMemSize(soundCount), 64),
        };
#else
        size_t requireSize{
            util::align_up(AdvancedWaveSoundInstanceManager::GetRequiredMemSize(soundCount, config),
                           64),
        };
#endif

        void* estimateEndAddr{util::BytePtr(*pOutAllocatedAddr, requireSize).Get()};
        if (util::ConstBytePtr(endAddr).Distance(estimateEndAddr) > 0) {
            isSuccess = false;
        } else {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            size_t createdCount{
                static_cast<size_t>(m_InstanceManager.Create(*pOutAllocatedAddr, requireSize)),
            };
#else
            size_t createdCount{
                static_cast<size_t>(
                    m_InstanceManager.Create(*pOutAllocatedAddr, requireSize, config)),
            };
#endif
            *pOutAllocatedAddr = estimateEndAddr;
            isSuccess = static_cast<int64_t>(createdCount) == soundCount;
            return isSuccess;
        }
    }

    return isSuccess;
}

void AdvancedWaveSoundRuntime::Finalize() {
    m_InstanceManager.Destroy();
}

size_t AdvancedWaveSoundRuntime::GetRequiredMemorySize(
    const SoundArchive::SoundArchivePlayerInfo& soundArchivePlayerInfo, size_t alignmentSize) {
    size_t size{0};
    size = soundArchivePlayerInfo.waveSoundCount;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    size = AdvancedWaveSoundInstanceManager::GetRequiredMemSize(size);
#else
    size = AdvancedWaveSoundInstanceManager::GetRequiredMemSize(
        size, SoundSystem::GetSoundInstanceConfig());
#endif
    size = util::align_up(size, alignmentSize);

    return size;
}

int32_t AdvancedWaveSoundRuntime::GetFreeAdvancedWaveSoundCount() const {
    return m_InstanceManager.GetFreeCount();
}

void AdvancedWaveSoundRuntime::SetupUserParam(void** startAddr, size_t adjustSize) {
    void* curAddr{*startAddr};

    auto& list{m_InstanceManager.GetFreeList()};
    for (auto itr(list.begin()); itr != list.end(); ++itr) {
        itr->SetUserParamBuffer(curAddr, adjustSize);
        curAddr = util::BytePtr(curAddr, adjustSize).Get();
    }

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    *startAddr = curAddr;
#endif
}

void AdvancedWaveSoundRuntime::Update() {
    m_InstanceManager.SortPriorityList();
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
AdvancedWaveSound* AdvancedWaveSoundRuntime::AllocSound(SoundArchive::ItemId soundId,
                                                        int32_t priority, int32_t ambientPriority,
                                                        BasicSound::AmbientInfo* ambientArgInfo) {
    return SoundRuntimeUtility::AllocSound(&m_InstanceManager, soundId, priority, ambientPriority,
                                           ambientArgInfo);
}
#else
AdvancedWaveSound* AdvancedWaveSoundRuntime::AllocSound(SoundArchive::ItemId soundId,
                                                        int32_t priority, int32_t ambientPriority,
                                                        BasicSound::AmbientInfo* ambientArgInfo,
                                                        OutputReceiver* pOutputReceiver) {
    return SoundRuntimeUtility::AllocSound(&m_InstanceManager, soundId, priority, ambientPriority,
                                           ambientArgInfo, pOutputReceiver);
}
#endif

SoundStartable::StartResult AdvancedWaveSoundRuntime::PrepareImpl(
    const SoundArchive* pSoundArchive, const SoundDataManager* pSoundDataManager,
    SoundArchive::ItemId soundId, AdvancedWaveSound* sound,
    const SoundArchive::SoundInfo* commonInfo, const StartInfoReader& startInfoReader) {
    SoundArchive::AdvancedWaveSoundInfo info;
    if (!pSoundArchive->detail_ReadAdvancedWaveSoundInfo(soundId, &info))
        return SoundStartable::StartResult::ResultCode_ErrorInvalidSoundId;

    const void* pAwsdFile{pSoundDataManager->detail_GetFileAddress(commonInfo->fileId)};
    if (pAwsdFile == nullptr)
        return SoundStartable::StartResult::ResultCode_ErrorNotWsdLoaded;

    const void* pWarcFile{pSoundDataManager->detail_GetFileAddressByItemId(info.waveArchiveId)};
    if (pWarcFile == nullptr)
        return SoundStartable::StartResult::ResultCode_ErrorNotWarcLoaded;

    driver::AdvancedWaveSoundPlayer::PrepareParameter parameter;
    parameter.advancedWaveSoundInfo.waveArchiveId = info.waveArchiveId;
    parameter.updateType = startInfoReader.GetUpdateType();
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    parameter.subMixIndex = startInfoReader.GetSubMixIndex();
#endif
    parameter.pAwsdFile = pAwsdFile;
    parameter.pWarcFile = pWarcFile;

    sound->Prepare(parameter);

    return SoundStartable::StartResult::ResultCode_Success;
}

void AdvancedWaveSoundRuntime::DumpMemory(
    [[maybe_unused]] const SoundArchive* pSoundArchive) const {}

}  // namespace nn::atk::detail
