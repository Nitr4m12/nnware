#include <nn/atk/atk_WaveSound.h>

#include <algorithm>

#include <nn/atk/atk_DriverCommand.h>
#include <nn/atk/atk_WaveFileReader.h>

namespace nn::atk::detail {

WaveSound::WaveSound(WaveSoundInstanceManager& manager) : m_Manager{manager} {}

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
void WaveSound::Initialize()
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
bool WaveSound::Initialize()
#else
bool WaveSound::Initialize(OutputReceiver* pOutputReceiver)
#endif
{
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    BasicSound::Initialize();
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    bool result{BasicSound::Initialize()};
#else
    bool result{BasicSound::Initialize(pOutputReceiver)};
#endif

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    if (!result)
        return false;
#endif

    m_pTempSpecialHandle = nullptr;
    m_pWaveFile = nullptr;
    m_WaveType = WaveType_Invalid;
    m_IsCalledPrepare = false;
    m_InitializeFlag = true;
    m_ChannelCount = 0;
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    return true;
#endif
}

void WaveSound::Finalize() {
    if (m_InitializeFlag) {
        m_InitializeFlag = false;
        m_IsCalledPrepare = false;
        m_ChannelCount = 0;
        BasicSound::Finalize();
        m_Manager.Free(this);
    }
}

void WaveSound::Prepare(const void* wsdFile, const void* waveFile,
                        const driver::WaveSoundPlayer::StartInfo& startInfo, int8_t waveType) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandWaveSoundPrepare>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_WsdPrepare;
        command->player = &m_PlayerInstance;
        command->startInfo = startInfo;
        command->arg.wsdFile = wsdFile;
        command->arg.waveFile = waveFile;
        command->arg.waveType = waveType;

        cmdmgr.PushCommand(command);
    }

    m_WaveType = waveType;
    m_pWaveFile = waveFile;
    m_IsCalledPrepare = true;

    WaveFileReader reader{waveFile, waveType};
    WaveInfo waveInfo;

    if (!reader.ReadWaveInfo(&waveInfo, nullptr))
        return;

    m_ChannelCount = std::min(waveInfo.channelCount, 2);
}

void WaveSound::RegisterDataLoadTask(const driver::WaveSoundLoader::LoadInfo& loadInfo,
                                     const driver::WaveSoundPlayer::StartInfo& startInfo) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandWaveSoundLoad>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_WsdLoad;
        command->player = &m_PlayerInstance;
        command->startInfo = startInfo;
        command->arg.soundDataManager = loadInfo.soundDataManager;
        command->arg.soundArchive = loadInfo.soundArchive;
        command->arg.soundPlayer = loadInfo.soundPlayer;
        command->arg.loadInfoWsd = *loadInfo.loadInfoWsd;
        command->arg.index = startInfo.index;

        cmdmgr.PushCommand(command);
    }
}

void WaveSound::SetChannelPriority(int32_t priority) {
    uint8_t uint8_t_prio{static_cast<uint8_t>(priority)};
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandWaveSoundChannelPrio>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_WsdChannelPrio;
        command->player = &m_PlayerInstance;
        command->priority = uint8_t_prio;

        cmdmgr.PushCommand(command);
    }
}

void WaveSound::InitializeChannelParam(int32_t priority, bool isReleasePriorityFix) {
    uint8_t uint8_t_prio{static_cast<uint8_t>(priority)};
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandWaveSoundChannelParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_WsdChannelParam;
        command->player = &m_PlayerInstance;
        command->priority = uint8_t_prio;
        command->isReleasePriorityFix = isReleasePriorityFix;

        cmdmgr.PushCommand(command);
    }
}

void WaveSound::OnUpdatePlayerPriority() {
    int priority{CalcCurrentPlayerPriority()};
    m_Manager.UpdatePriority(this, priority);
}

bool WaveSound::IsAttachedTempSpecialHandle() {
    return m_pTempSpecialHandle != nullptr;
}

void WaveSound::DetachTempSpecialHandle() {}

bool WaveSound::ReadWaveSoundDataInfo(WaveSoundDataInfo* info) const {
    const void* waveFile{m_pWaveFile};
    if (waveFile == nullptr && (!IsPlayerAvailable() || m_PlayerInstance.GetWaveFile() == nullptr))
        return false;

    if (m_WaveType != WaveType_Nwwav)
        return false;

    WaveFileReader reader{waveFile, m_WaveType};

    WaveInfo waveInfo;
    if (!reader.ReadWaveInfo(&waveInfo, nullptr))
        return false;

    info->loopFlag = waveInfo.loopFlag;
    info->sampleRate = waveInfo.sampleRate;
    info->loopStart = waveInfo.originalLoopStartFrame;
    info->loopEnd =
        waveInfo.loopEndFrame - waveInfo.loopStartFrame + waveInfo.originalLoopStartFrame;
    info->compatibleLoopStart = waveInfo.loopStartFrame;
    info->compatibleLoopEnd = waveInfo.loopEndFrame;
    info->channelCount = std::min(waveInfo.channelCount, 2);
    return true;
}

position_t WaveSound::GetPlaySamplePosition(bool isOriginalSamplePosition) const {
    if (!IsPlayerAvailable())
        return 0;

    driver::AtkStateAndParameterUpdateLock lock{};
    return m_PlayerInstance.GetPlaySamplePosition(isOriginalSamplePosition);
}

}  // namespace nn::atk::detail
