#include <nn/atk/atk_SequenceSound.h>

#include <nn/atk/atk_DriverCommand.h>
#include <nn/atk/atk_SequenceSoundHandle.h>

namespace nn::atk::detail {

SequenceSound::SequenceSound(SequenceSoundInstanceManager& manager) : m_Manager{manager} {}

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
void SequenceSound::Initialize()
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
bool SequenceSound::Initialize()
#else
bool SequenceSound::Initialize(OutputReceiver* pOutputReceiver)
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
    m_IsCalledPrepare = false;
    m_InitializeFlag = true;
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    return true;
#endif
}

void SequenceSound::Finalize() {
    if (m_InitializeFlag) {
        m_InitializeFlag = false;
        m_IsCalledPrepare = false;
        BasicSound::Finalize();
        m_Manager.Free(this);
    }
}

void SequenceSound::Setup(driver::SequenceTrackAllocator* trackAllocator, uint32_t allocTracks,
                          driver::NoteOnCallback* noteOnCallback, int32_t channelPriority,
                          bool isReleasePriorityFix, SequenceUserProcCallback userproc,
                          void* userprocArg) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundSetup>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_SeqSetup;
        command->player = &m_PlayerInstance;

        driver::SequenceSoundPlayer::SetupArg arg;
        arg.trackAllocator = trackAllocator;
        arg.allocTracks = allocTracks;
        arg.callback = noteOnCallback;

        command->arg = arg;
        command->channelPriority = channelPriority;
        command->isReleasePriorityFix = isReleasePriorityFix;
        command->userproc = reinterpret_cast<uintptr_t>(userproc);
        command->userprocArg = userprocArg;

        cmdmgr.PushCommand(command);
    }
}

void SequenceSound::Prepare(const Resource& res,
                            const driver::SequenceSoundPlayer::StartInfo& startInfo) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundPrepare>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_SeqPrepare;
        command->player = &m_PlayerInstance;

        driver::SequenceSoundPlayer::PrepareArg arg;
        arg.seqFile = res.seq;

        for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
            arg.bankFiles[i] = res.banks[i];
            arg.warcFiles[i] = res.warcs[i];
            arg.warcIsIndividuals[i] = res.warcIsIndividuals[i];
        }

        arg.seqOffset = startInfo.seqOffset;
        arg.delayTime = startInfo.delayTime;
        arg.delayCount = startInfo.delayCount;
        arg.updateType = startInfo.updateType;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        arg.subMixIndex = startInfo.subMixIndex;
#endif

        command->arg = arg;

        cmdmgr.PushCommand(command);
    }

    if (startInfo.startOffset > 0)
        Skip(startInfo.startOffsetType, startInfo.startOffset);

    m_IsCalledPrepare = true;
}

void SequenceSound::Skip(driver::SequenceSoundPlayer::StartOffsetType offsetType, int32_t offset) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundSkip>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_SeqSkip;
        command->player = &m_PlayerInstance;
        command->offsetType = offsetType;
        command->offset = offset;

        cmdmgr.PushCommand(command);
    }
}

void SequenceSound::SetTempoRatio(float tempoRatio) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTempoRatio>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTempoRatio;
    command->player = &m_PlayerInstance;
    command->tempoRatio = tempoRatio;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetChannelPriority(int32_t priority) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundChannelPrio>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqChannelPrio;
    command->player = &m_PlayerInstance;
    command->priority = static_cast<uint8_t>(priority);

    cmdmgr.PushCommand(command);
}

void SequenceSound::OnUpdatePlayerPriority() {
    int priority{CalcCurrentPlayerPriority()};
    m_Manager.UpdatePriority(this, priority);
}

void SequenceSound::SetTrackMute(uint32_t trackBitFlag, SequenceMute mute) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackMute>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackMute;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->mute = mute;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackMute(uint32_t trackBitFlag, bool muteFlag) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackMute>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackMute;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->mute = muteFlag ? SequenceMute_Stop : SequenceMute_Off;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackSilence(uint32_t trackBitFlag, bool silenceFlag, int32_t fadeFrames) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackSilence>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackSilence;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->silenceFlag = silenceFlag;
    command->fadeFrames = fadeFrames;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackVolume(uint32_t trackBitFlag, float volume) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackVolume;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = volume;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackPitch(uint32_t trackBitFlag, float pitch) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackPitch;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = pitch;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackMainOutVolume(uint32_t trackBitFlag, float volume) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackTvVolume;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = volume;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackChannelMixParameter(uint32_t trackBitFlag, uint32_t srcChNo,
                                                const MixParameter& mixParam) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackMixParameter>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackTvMixParameter;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->srcChNo = srcChNo;

    for (int channel{0}; channel < ChannelIndex_Count; ++channel)
        command->param.ch[channel] = mixParam.ch[channel];

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackPan(uint32_t trackBitFlag, float pan) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackTvPan;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = pan;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackSurroundPan(uint32_t trackBitFlag, float surroundPan) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackTvSpan;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = surroundPan;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackMainSend(uint32_t trackBitFlag, float send) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackTvMainSend;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = send;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackFxSend(uint32_t trackBitFlag, AuxBus bus, float send) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackTvFxSend;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = send;
    command->uint32Value = static_cast<uint32_t>(bus);

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackLpfFreq(uint32_t trackBitFlag, float lpfFreq) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackParam>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackLpf;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->value = lpfFreq;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackBiquadFilter(uint32_t trackBitFlag, int32_t type, float value) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackBiquad>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackBiquad;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->type = type;
    command->value = value;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackBankIndex(uint32_t trackBitFlag, int32_t bankIndex) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackBankIndex>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackBankIndex;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->bankIndex = bankIndex;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackTranspose(uint32_t trackBitFlag, int8_t transpose) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackTranspose>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackTranspose;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->transpose = transpose;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackVelocityRange(uint32_t trackBitFlag, uint8_t velocityRange) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackVelocityRange>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackVelocityRange;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->range = velocityRange;

    cmdmgr.PushCommand(command);
}

void SequenceSound::SetTrackOutputLine(uint32_t trackBitFlag, uint32_t outputLine) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackOutputLine>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackOutputline;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;
    command->outputLine = outputLine;

    cmdmgr.PushCommand(command);
}

void SequenceSound::ResetTrackOutputLine(uint32_t trackBitFlag) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundTrackOutputLine>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqTrackOutputlineReset;
    command->player = &m_PlayerInstance;
    command->trackBitFlag = trackBitFlag;

    cmdmgr.PushCommand(command);
}

bool SequenceSound::ReadVariable(int32_t varNo, int16_t* var) const {
    if (IsPlayerAvailable())
        *var = m_PlayerInstance.GetLocalVariable(varNo);
    else
        *var = -1;

    return true;
}

bool SequenceSound::ReadGlobalVariable(int32_t varNo, int16_t* var) {
    *var = driver::SequenceSoundPlayer::GetGlobalVariable(varNo);
    return true;
}

bool SequenceSound::ReadTrackVariable(int32_t trackNo, int32_t varNo, int16_t* var) const {
    if (IsPlayerAvailable()) {
        const driver::SequenceTrack* track{m_PlayerInstance.GetPlayerTrack(trackNo)};
        if (track != nullptr)
            *var = track->GetTrackVariable(varNo);
        else
            *var = -1;
    } else {
        *var = -1;
    }

    return true;
}

void SequenceSound::WriteVariable(int32_t varNo, int16_t var) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundSetVar>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqSetVar;
    command->player = &m_PlayerInstance;
    command->varNo = varNo;
    command->var = var;

    cmdmgr.PushCommand(command);
}

void SequenceSound::WriteGlobalVariable(int32_t varNo, int16_t var) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundSetVar>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqSetGvar;
    command->varNo = varNo;
    command->var = var;

    cmdmgr.PushCommand(command);
}

void SequenceSound::WriteTrackVariable(int32_t trackNo, int32_t varNo, int16_t var) {
    DriverCommand& cmdmgr{DriverCommand::GetInstance()};

    auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundSetVar>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = DriverCommandId_SeqSetTvar;
    command->player = &m_PlayerInstance;
    command->trackNo = trackNo;
    command->varNo = varNo;
    command->var = var;

    cmdmgr.PushCommand(command);
}

uint32_t SequenceSound::GetTick() const {
    if (!IsPlayerAvailable())
        return 0;

    return m_PlayerInstance.GetTickCounter();
}

bool SequenceSound::IsAttachedTempSpecialHandle() {
    return m_pTempSpecialHandle != nullptr;
}

void SequenceSound::DetachTempSpecialHandle() {
    m_pTempSpecialHandle->DetachSound();
}

void SequenceSound::RegisterDataLoadTask(const driver::SequenceSoundLoader::LoadInfo& loadInfo,
                                         const driver::SequenceSoundPlayer::StartInfo& startInfo) {
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};

        auto* command{cmdmgr.AllocCommand<DriverCommandSequenceSoundLoad>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_SeqLoad;
        command->player = &m_PlayerInstance;
        command->startInfo = startInfo;
        command->arg.soundArchive = loadInfo.soundArchive;
        command->arg.soundDataManager = loadInfo.soundDataManager;
        command->arg.soundPlayer = loadInfo.soundPlayer;
        command->arg.loadInfoSeq = *loadInfo.loadInfoSeq;

        for (int i{0}; i < static_cast<int>(SeqBankMax); ++i)
            command->arg.loadInfoBanks[i] = *loadInfo.loadInfoBanks[i];

        cmdmgr.PushCommand(command);
    }
}

}  // namespace nn::atk::detail
