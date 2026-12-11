#include <nn/atk/atk_Voice.h>

#include <nn/util/util_BitUtil.h>

#include <nn/atk/atk_HardwareManager.h>
#include <nn/atk/atk_VoiceCommand.h>

namespace nn::atk::detail {

namespace {

const BiquadFilterCoefficients BiquadFilterCoefZero{0, 0, 0, 0, 0};

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
const OutputMix DefaultTvMix{
    {1.0, 1.0, 0.0, 0.0, 0.0, 0.0},
    {
        {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    },
};
#else
const OutputMix DefaultTvMix{
    {
        1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
    },
};
#endif

}  // anonymous namespace

void VoiceParam::Initialize() {
    m_Volume = 1.0f;
    m_Pitch = 1.0f;
    m_TvMix = DefaultTvMix;
    m_MonoFilterFlag = false;
    m_BiquadFilterFlag = false;
    m_BiquadFilterCoefficients = BiquadFilterCoefZero;
    m_MonoFilterCutoff = 0;
    m_InterpolationType = 0;
}

Voice::Voice() = default;

Voice::~Voice() = default;

void Voice::Initialize(uint32_t priority) {
    m_State = VoiceState_Stop;
    m_Priority = priority;

    m_VoiceParam.Initialize();

    m_SampleFormat = SampleFormat_PcmS16;
    m_SampleRate = 32000;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_SubMixIndex = 0;
#else
    m_pOutputReceiver = nullptr;
#endif
    m_PlayPosition = 0;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    m_VoiceInfoEnableFlag = 0;
    m_WaveBufferListBegin = nullptr;
    m_WaveBufferListEnd = nullptr;
#endif
}

bool Voice::IsAvailable() const {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (m_VoiceId == VirtualVoiceManager::InvalidVoiceId)
        return false;

    LowLevelVoice* lowLevelVoice{VirtualVoiceManager::GetInstance().GetLowLevelVoice(m_VoiceId)};
    if (lowLevelVoice == nullptr)
        return true;

    return lowLevelVoice->IsAvailable();
#else
    if (m_pLowLevelVoice == nullptr)
        return false;

    return m_pLowLevelVoice->IsAvailable();
#endif
}

bool Voice::AllocVoice(uint32_t priority) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    m_VoiceId = VirtualVoiceManager::GetInstance().AllocVirtualVoice();
    if (m_VoiceId == VirtualVoiceManager::InvalidVoiceId)
        return false;

    LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<VoiceCommandAlloc>(false)};
    if (command == nullptr)
        return false;

    command->id = VoiceCommandId_Alloc;
    command->voiceId = m_VoiceId;
    command->priority = priority;
    command->userId = this;

    m_CommandTag = cmdmgr.PushCommand(command);
    m_Priority = priority;
#else
    LowLevelVoice* lowLevelVoice{
        driver::HardwareManager::GetInstance().GetLowLevelVoiceAllocator().AllocVoice(),
    };
    if (lowLevelVoice == nullptr)
        return false;

    lowLevelVoice->SetPriority(priority);
    lowLevelVoice->SetVoice(this);
    m_pLowLevelVoice = lowLevelVoice;
#endif
    Initialize(priority);
    return true;
}

void Voice::Free() {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    {
        LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<VoiceCommandFree>(false)};
        if (command == nullptr) {
            FreeAllWaveBuffer();
            return;
        }
        command->id = VoiceCommandId_Free;
        command->voiceId = m_VoiceId;
        cmdmgr.PushCommand(command);
    }

    FreeAllWaveBuffer();
    if (m_VoiceId != VirtualVoiceManager::InvalidVoiceId) {
        VirtualVoiceManager::GetInstance().FreeVirtualVoice(m_VoiceId);
        m_VoiceId = VirtualVoiceManager::InvalidVoiceId;
    }

    m_PlayPosition = 0;
#else
    m_State = VoiceState_Stop;

    if (m_pLowLevelVoice == nullptr)
        return;

    driver::HardwareManager::GetInstance().GetLowLevelVoiceAllocator().FreeVoice(m_pLowLevelVoice);
    m_pLowLevelVoice = nullptr;
#endif
}

void Voice::SetPriority(uint32_t priority) {
    m_Priority = priority;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<VoiceCommandPriority>(false)};
    if (command == nullptr)
        return;

    command->id = VoiceCommandId_Priority;
    command->voiceId = m_VoiceId;
    command->priority = priority;
    cmdmgr.PushCommand(command);
#else
    if (m_pLowLevelVoice == nullptr)
        return;

    m_pLowLevelVoice->SetPriority(priority);
#endif
}

void Voice::SetState(VoiceState state) {
    m_State = state;

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    if (m_pLowLevelVoice == nullptr)
        return;
#endif

    switch (m_State) {
    case VoiceState_Play: {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<VoiceCommandPlay>(false)};
        if (command == nullptr)
            break;

        command->id = VoiceCommandId_Play;
        command->voiceId = m_VoiceId;
        command->sampleFormat = m_SampleFormat;
        command->sampleRate = m_SampleRate;
        command->adpcmParam = m_AdpcmParam;
        command->subMixIndex = m_SubMixIndex;

        cmdmgr.PushCommand(command);
#else
        m_pLowLevelVoice->SetSampleRate(m_SampleRate);
        m_pLowLevelVoice->SetSampleFormat(m_SampleFormat);
        m_pLowLevelVoice->SetAdpcmParam(m_AdpcmParam);
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        m_pLowLevelVoice->SetSubMixIndex(m_SubMixIndex);
#else
        m_pLowLevelVoice->SetOutputReceiver(m_pOutputReceiver);
#endif
#endif
        break;
    }
    case VoiceState_Stop: {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<VoiceCommandFree>(false)};
        if (command == nullptr) {
            FreeAllWaveBuffer();
            break;
        }

        command->id = VoiceCommandId_Stop;
        command->voiceId = m_VoiceId;

        cmdmgr.PushCommand(command);
        FreeAllWaveBuffer();
#else
        m_pLowLevelVoice->FreeAllWaveBuffer();
#endif
        break;
    }
    case VoiceState_Pause: {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<VoiceCommandPause>(false)};
        if (command == nullptr)
            break;

        command->id = VoiceCommandId_Pause;
        command->voiceId = m_VoiceId;

        cmdmgr.PushCommand(command);
#endif
        break;
    }
    }

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    m_pLowLevelVoice->SetState(state);
#endif
}

void Voice::AppendWaveBuffer(WaveBuffer* waveBuffer) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    {
        LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<VoiceCommandAppendWaveBuffer>(false)};
        if (command == nullptr)
            return;

        command->id = VoiceCommandId_AppendWaveBuffer;
        command->voiceId = m_VoiceId;
        command->tag = waveBuffer;
        command->bufferAddress = waveBuffer->bufferAddress;
        command->bufferSize = waveBuffer->bufferSize;
        command->sampleLength = waveBuffer->sampleLength;
        command->sampleOffset = waveBuffer->sampleOffset;
        if (waveBuffer->pAdpcmContext != nullptr) {
            command->adpcmContext = *waveBuffer->pAdpcmContext;
            command->adpcmContextEnable = true;
        } else {
            command->adpcmContextEnable = false;
        }
        command->loopFlag = waveBuffer->loopFlag;

        cmdmgr.PushCommand(command);
    }

    waveBuffer->next = nullptr;
    waveBuffer->status = WaveBuffer::Status_Wait;
    if (m_WaveBufferListEnd == nullptr)
        m_WaveBufferListBegin = waveBuffer;
    else
        m_WaveBufferListEnd->next = waveBuffer;
    m_WaveBufferListEnd = waveBuffer;
#else
    if (m_pLowLevelVoice == nullptr)
        return;

    m_pLowLevelVoice->AppendWaveBuffer(waveBuffer);
#endif
}

void Voice::FreeAllWaveBuffer() {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    for (WaveBuffer* waveBuffer{m_WaveBufferListBegin}; waveBuffer != nullptr;
         waveBuffer = waveBuffer->next)
        waveBuffer->status = WaveBuffer::Status_Done;

    m_WaveBufferListBegin = nullptr;
    m_WaveBufferListEnd = nullptr;
#endif
}

void Voice::UpdateParam() {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<VoiceCommandParam>(false)};
    if (command == nullptr)
        return;

    command->id = VoiceCommandId_Param;
    command->voiceId = m_VoiceId;
    command->voiceParam = m_VoiceParam;

    cmdmgr.PushCommand(command);
#else
    if (m_pLowLevelVoice == nullptr)
        return;

    m_pLowLevelVoice->SetVoiceParam(m_VoiceParam);
#endif
}

position_t Voice::GetPlayPosition() const {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    return m_PlayPosition;
#else
    if (m_pLowLevelVoice == nullptr)
        return 0;

    return m_pLowLevelVoice->GetPlayPosition();
#endif
}

void Voice::SetMonoFilter(bool enable, uint16_t cutoff) {
    m_VoiceParam.m_MonoFilterFlag = enable;
    if (enable)
        m_VoiceParam.m_MonoFilterCutoff = cutoff;
}

void Voice::SetBiquadFilter(bool enable, const BiquadFilterCoefficients* coef) {
    m_VoiceParam.m_BiquadFilterFlag = enable;
    if (enable)
        m_VoiceParam.m_BiquadFilterCoefficients = *coef;
}

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
void Voice::UpdateVoiceStatus() {
    if (m_VoiceId == VirtualVoiceManager::InvalidVoiceId)
        return;

    if (m_VoiceInfoEnableFlag == 0) {
        LowLevelVoiceCommand& cmdmgr{LowLevelVoiceCommand::GetInstance()};
        if (!cmdmgr.IsFinishCommand(m_CommandTag))
            return;

        m_VoiceInfoEnableFlag = 1;
    }

    VoiceInfo* voiceInfo{VirtualVoiceManager::GetInstance().GetVoiceInfo(m_VoiceId)};
    if (voiceInfo->userId != this)
        return;

    m_State = voiceInfo->voiceState;
    if (voiceInfo->voiceState != VoiceState_Play)
        return;

    switch (voiceInfo->waveBufferStatus) {
    case WaveBuffer::Status_Free: {
        FreeAllWaveBuffer();
        break;
    }
    default: {
        WaveBuffer* waveBuffer{m_WaveBufferListBegin};
        if (waveBuffer == nullptr)
            break;

        while (waveBuffer != nullptr && waveBuffer != voiceInfo->waveBufferTag) {
            waveBuffer->status = WaveBuffer::Status_Done;
            waveBuffer = waveBuffer->next;
        }

        if (waveBuffer == nullptr) {
            FreeAllWaveBuffer();
            break;
        }

        if (waveBuffer == voiceInfo->waveBufferTag) {
            waveBuffer->status = voiceInfo->waveBufferStatus;
            m_WaveBufferListBegin = waveBuffer;
        }
        break;
    }
    }

    m_PlayPosition = voiceInfo->playPosition;
}
#endif

__attribute__((noinline)) VirtualVoiceManager& VirtualVoiceManager::GetInstance() {
    static VirtualVoiceManager instance;
    return instance;
}

void VirtualVoiceManager::Initialize() {
    m_VoiceInfoTableRead = 0;

    m_VoiceInfoDirtyTable[0].Set();
    m_VoiceInfoDirtyTable[1].Set();

    for (int i{0}; i < VirtualVoiceElementCount; ++i)
        m_VirtualVoiceAllocationTable[i] = InvalidVoiceId;

    for (uint32_t i{0}; i < VirtualVoiceCount; ++i) {
        m_LowLevelVoiceTable[i] = nullptr;
        m_VoiceInfoTable[0][i].voiceState = VoiceState_Stop;
        m_VoiceInfoTable[1][i].voiceState = VoiceState_Stop;
    }
}

uint32_t VirtualVoiceManager::AllocVirtualVoice() {
    uint32_t disableBit{0};
    uint32_t tableIndex{0};
    while (tableIndex < VirtualVoiceElementCount) {
        const uint32_t x{(m_VirtualVoiceAllocationTable[tableIndex] ^ disableBit)};
        if (x == 0) {
            disableBit = 0;
            ++tableIndex;
            continue;
        }

        const uint32_t allocatableBit{util::isols1b(x)};
        const uint32_t shift{static_cast<uint32_t>(util::popcount(allocatableBit - 1))};

        const uint32_t voiceId{
            (tableIndex * (VirtualVoiceCount / VirtualVoiceElementCount)) | shift,
        };
        if (m_LowLevelVoiceTable[voiceId] == nullptr) {
            m_VirtualVoiceAllocationTable[tableIndex] ^= allocatableBit;
            return voiceId;
        }

        disableBit |= allocatableBit;
    }

    return InvalidVoiceId;
}

void VirtualVoiceManager::FreeVirtualVoice(uint32_t voiceId) {
    uint32_t i{voiceId >> 5};
    uint32_t shift{static_cast<uint32_t>(1 << (voiceId & 31))};
    m_VirtualVoiceAllocationTable[i] = m_VirtualVoiceAllocationTable[i] | shift;
}

void VirtualVoiceManager::UpdateVoiceInfo() {
    uint32_t writeIndex{m_VoiceInfoTableRead == 0};

    for (uint32_t i{0}; i < VirtualVoiceCount; ++i) {
        VoiceInfo* voiceInfo{&m_VoiceInfoTable[writeIndex][i]};
        if (m_LowLevelVoiceTable[i] != nullptr) {
            m_LowLevelVoiceTable[i]->UpdateVoiceInfo(voiceInfo);
            m_VoiceInfoDirtyTable[writeIndex].Set(i);
        } else {
            if (m_VoiceInfoDirtyTable[writeIndex].Test(i)) {
                voiceInfo->voiceState = VoiceState_Stop;
                voiceInfo->waveBufferStatus = WaveBuffer::Status_Free;
                voiceInfo->userId = nullptr;
                m_VoiceInfoDirtyTable[writeIndex].Reset(i);
            }
        }
    }

    m_VoiceInfoTableRead = writeIndex;
}

int32_t VirtualVoiceManager::GetAllocatedVirtualVoiceCount() const {
    int32_t allocatedCount{0};

    for (int i{0}; i < VirtualVoiceElementCount; ++i) {
        uint32_t allocatedFlag{~m_VirtualVoiceAllocationTable[i]};
        allocatedCount += util::popcount(allocatedFlag);
    }

    return allocatedCount;
}

int32_t VirtualVoiceManager::GetUnreleasedLowLevelVoiceCount() const {
    int32_t count{0};

    for (int i{0}; i < VirtualVoiceCount; ++i) {
        if (m_LowLevelVoiceTable[i] != nullptr)
            ++count;
    }

    return count;
}

}  // namespace nn::atk::detail
