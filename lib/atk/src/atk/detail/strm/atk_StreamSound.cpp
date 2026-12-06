#include <nn/atk/atk_StreamSound.h>

#include <nn/atk/atk_DriverCommand.h>
#include <nn/atk/atk_StreamSoundHandle.h>

namespace nn::atk::detail {

StreamSound::StreamSound(StreamSoundInstanceManager& manager) : m_Manager{manager} {}

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
void StreamSound::Initialize()
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
bool StreamSound::Initialize()
#else
bool StreamSound::Initialize(OutputReceiver* pOutputReceiver)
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

    for (int i{0}; i < static_cast<int>(StreamTrackCount); ++i) {
        m_TrackVolume[i].InitValue(0);
        m_TrackVolume[i].SetTarget(1.0f, 1);
    }

    for (int i{0}; i < static_cast<int>(WaveChannelMax); ++i)
        m_AvailableTrackBitFlag[i] = 0;

    m_InitializeFlag = true;
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    return true;
#endif
}

void StreamSound::Finalize() {
    if (m_InitializeFlag) {
        m_InitializeFlag = false;
        BasicSound::Finalize();
        m_Manager.Free(this);
    }
}

void StreamSound::Setup(const driver::StreamSoundPlayer::SetupArg& arg) {
    m_AllocTrackFlag = arg.allocTrackFlag;

    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundSetup>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_StrmSetup;
        command->player = &m_PlayerInstance;
        command->arg = arg;

        cmdmgr.PushCommand(command);
    }

    for (uint32_t trackNo{0}; trackNo < StreamTrackCount; ++trackNo) {
        const uint8_t trackChannelCount{arg.trackInfos.track[trackNo].channelCount};
        for (uint8_t channelNo{0}; channelNo < trackChannelCount; ++channelNo)
            m_AvailableTrackBitFlag[channelNo] += 1 << trackNo;
    }
}

void StreamSound::Prepare(const driver::StreamSoundPlayer::PrepareBaseArg& arg) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundPrepare>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_StrmPrepare;
        command->player = &m_PlayerInstance;
        command->arg.baseArg = arg;
        command->arg.cacheBuffer = m_pCacheBuffer;
        command->arg.cacheSize = m_CacheSize;

        cmdmgr.PushCommand(command);
    }
}

void StreamSound::PreparePrefetch(const void* strmPrefetchFile,
                                  const driver::StreamSoundPlayer::PrepareBaseArg& arg) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundPreparePrefetch>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_StrmPreparePrefetch;
        command->player = &m_PlayerInstance;
        command->arg.strmPrefetchFile = strmPrefetchFile;
        command->arg.baseArg = arg;

        cmdmgr.PushCommand(command);
    }
}

void StreamSound::UpdateMoveValue() {
    BasicSound::UpdateMoveValue();

    uint16_t bitFlag{m_AllocTrackFlag};
    for (int trackNo{0}; static_cast<uint32_t>(trackNo) < StreamTrackCount;
         ++trackNo, bitFlag >>= 1) {
        if (bitFlag & 1)
            m_TrackVolume[trackNo].Update();
    }
}

void StreamSound::OnUpdateParam() {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        uint16_t bitFlag{m_AllocTrackFlag};
        for (int trackNo{0}; static_cast<uint32_t>(trackNo) < StreamTrackCount;
             ++trackNo, bitFlag >>= 1) {
            if (bitFlag & 1) {
                auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                if (command == nullptr)
                    return;
#endif
                command->id = DriverCommandId_StrmTrackVolume;
                command->player = &m_PlayerInstance;
                command->trackBitFlag = 1 << trackNo;
                command->value = m_TrackVolume[trackNo].GetValue();

                cmdmgr.PushCommand(command);
            }
        }
    }
}

void StreamSound::SetTrackVolume(uint32_t trackBitFlag, float volume, int32_t frames) {
    if (trackBitFlag == 0)
        return;

    volume = volume < 0.0f ? 0.0f : volume;

    uint16_t bitFlag{static_cast<uint16_t>(m_AllocTrackFlag & trackBitFlag)};
    for (int trackNo{0}; trackNo < static_cast<int>(StreamTrackCount); ++trackNo, bitFlag >>= 1) {
        if (bitFlag & 1)
            m_TrackVolume[trackNo].SetTarget(volume, frames);
    }
}

void StreamSound::SetTrackInitialVolume(uint32_t trackBitFlag, uint32_t volume) {
    uint16_t bitFlag{static_cast<uint16_t>(trackBitFlag & m_AllocTrackFlag)};

    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackInitialVolume>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackInitialVolume;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = bitFlag;
    command->value = volume;

    cmdmgr.PushCommand(command);
}

void StreamSound::SetTrackOutputLine(uint32_t trackBitFlag, uint32_t lineFlag) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackOutputline;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->uint32Value = lineFlag;

    cmdmgr.PushCommand(command);
}

void StreamSound::ResetTrackOutputLine(uint32_t trackBitFlag) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackOutputlineReset;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;

    cmdmgr.PushCommand(command);
}

void StreamSound::SetTrackMainOutVolume(uint32_t trackBitFlag, float volume) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackTvVolume;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = volume;

    cmdmgr.PushCommand(command);
}

void StreamSound::SetTrackChannelMixParameter(uint32_t trackBitFlag, uint32_t srcChNo,
                                              const MixParameter& mixParam) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackMixParameter>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackTvMixParameter;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->srcChNo = srcChNo;

    for (int channel{0}; channel < ChannelIndex_Count; ++channel)
        command->param.ch[channel] = mixParam.ch[channel];

    cmdmgr.PushCommand(command);
}

void StreamSound::SetTrackPan(uint32_t trackBitFlag, float pan) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackTvPan;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = pan;

    cmdmgr.PushCommand(command);
}

void StreamSound::SetTrackSurroundPan(uint32_t trackBitFlag, float span) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackTvSpan;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = span;

    cmdmgr.PushCommand(command);
}

void StreamSound::SetTrackMainSend(uint32_t trackBitFlag, float send) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackTvMainSend;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = send;

    cmdmgr.PushCommand(command);
}

void StreamSound::SetTrackFxSend(uint32_t trackBitFlag, AuxBus bus, float send) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandStreamSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_StrmTrackTvFxSend;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = send;
    command->uint32Value = static_cast<uint32_t>(bus);

    cmdmgr.PushCommand(command);
}

void StreamSound::OnUpdatePlayerPriority() {
    m_Manager.UpdatePriority(this, CalcCurrentPlayerPriority());
}

bool StreamSound::IsAttachedTempSpecialHandle() {
    return m_pTempSpecialHandle != nullptr;
}

void StreamSound::DetachTempSpecialHandle() {
    m_pTempSpecialHandle->DetachSound();
}

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
bool StreamSound::ReadStreamDataInfo(StreamDataInfo* info) const {
    if (!IsPlayerAvailable())
        return false;

    return m_PlayerInstance.ReadStreamDataInfo(info);
}
#else
bool StreamSound::ReadStreamSoundDataInfo(StreamSoundDataInfo* info) const {
    if (!IsPlayerAvailable())
        return false;

    return m_PlayerInstance.ReadStreamSoundDataInfo(info);
}
#endif

int64_t StreamSound::GetPlayLoopCount() const {
    if (!IsPlayerAvailable())
        return 0;

    return m_PlayerInstance.GetPlayLoopCount();
}

position_t StreamSound::GetPlaySamplePosition(bool isOriginalSamplePosition) const {
    if (!IsPlayerAvailable())
        return 0;

    return m_PlayerInstance.GetPlaySamplePosition(isOriginalSamplePosition);
}

float StreamSound::GetFilledBufferPercentage() const {
    if (!IsPlayerAvailable())
        return 0;

    return m_PlayerInstance.GetFilledBufferPercentage();
}

int32_t StreamSound::GetBufferBlockCount(WaveBuffer::Status status) const {
    if (!IsPlayerAvailable())
        return 0;

    return m_PlayerInstance.GetBufferBlockCount(status);
}

int32_t StreamSound::GetTotalBufferBlockCount() const {
    if (!IsPlayerAvailable())
        return 0;

    return m_PlayerInstance.GetTotalBufferBlockCount();
}

bool StreamSound::IsPrepared() const {
    if (!IsPlayerAvailable())
        return false;

    return m_PlayerInstance.IsPrepared();
}

bool StreamSound::IsSuspendByLoadingDelay() const {
    if (!IsPlayerAvailable())
        return false;

    return m_PlayerInstance.IsSuspendByLoadingDelay();
}

bool StreamSound::IsLoadingDelayState() const {
    if (!IsPlayerAvailable())
        return false;

    return m_PlayerInstance.IsLoadingDelayState();
}

}  // namespace nn::atk::detail
