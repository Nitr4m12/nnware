#include <nn/atk/atk_HardwareManager.h>

#include <nn/diag.h>

#include <nn/atk/atk_BiquadFilterPresets.h>
#include <nn/atk/atk_DriverCommand.h>
#include <nn/atk/atk_SoundThread.h>
#include <nn/atk/fnd/basis/atkfnd_Inlines.h>
#include <nn/atk/fnd/os/atkfnd_ScopedLock.h>

namespace {

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
const int8_t AudioChannelIndexSettings[6]{
    nn::atk::ChannelIndex_FrontLeft,   nn::atk::ChannelIndex_FrontRight,
    nn::atk::ChannelIndex_FrontCenter, nn::atk::ChannelIndex_Lfe,
    nn::atk::ChannelIndex_RearLeft,    nn::atk::ChannelIndex_RearRight,
};

const int8_t AtkChannelIndexSettings[6]{
    nn::atk::ChannelIndex_FrontLeft, nn::atk::ChannelIndex_FrontRight,
    nn::atk::ChannelIndex_RearLeft,  nn::atk::ChannelIndex_RearRight,
    nn::atk::ChannelIndex_Lfe,       nn::atk::ChannelIndex_FrontCenter,
};
#endif

const int32_t SubMixMainBusIndex{0};
[[maybe_unused]] const int32_t FinalMixBusCount{1};
const int32_t AdditionalSubMixBusCount{1};

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
int32_t ConvertAuxBusIndexToSubMixBusIndex(nn::atk::AuxBus bus) {
    return static_cast<int32_t>(bus) + 1;
}
#endif

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void InitializeChannelSetting(nn::atk::ChannelIndex* pChannel) {
    for (int i{0}; i < nn::atk::ChannelIndex_Count; ++i)
        pChannel[i] = nn::atk::ChannelIndex_Count;
}
#endif

}  // anonymous namespace

namespace nn::atk::detail::driver {

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
const int8_t HardwareManager::ChannelIndexSettings[HardwareManager::ChannelCountMax]{
    nn::atk::ChannelIndex_FrontLeft,   nn::atk::ChannelIndex_FrontRight,
    nn::atk::ChannelIndex_FrontCenter, nn::atk::ChannelIndex_Lfe,
    nn::atk::ChannelIndex_RearLeft,    nn::atk::ChannelIndex_RearRight,
};
#endif

const BiquadFilterLpf BiquadFilterInstanceLpf;
const BiquadFilterHpf BiquadFilterInstanceHpf;
const BiquadFilterBpf512 BiquadFilterInstanceBpf512;
const BiquadFilterBpf1024 BiquadFilterInstanceBpf1024;
const BiquadFilterBpf2048 BiquadFilterInstanceBpf2048;
const BiquadFilterLpfNw4fCompatible48k BiquadFilterInstanceLpfNw4fCompatible48k;
const BiquadFilterHpfNw4fCompatible48k BiquadFilterInstanceHpfNw4fCompatible48k;
const BiquadFilterBpf512Nw4fCompatible48k BiquadFilterInstanceBpf512Nw4fCompatible48k;
const BiquadFilterBpf1024Nw4fCompatible48k BiquadFilterInstanceBpf1024Nw4fCompatible48k;
const BiquadFilterBpf2048Nw4fCompatible48k BiquadFilterInstanceBpf2048Nw4fCompatible48k;

HardwareManager::EffectAuxListScopedLock::EffectAuxListScopedLock() {
    HardwareManager::GetInstance().LockEffectAuxList();
}

HardwareManager::EffectAuxListScopedLock::~EffectAuxListScopedLock() {
    HardwareManager::GetInstance().UnlockEffectAuxList();
}

HardwareManager::EffectAuxListForFinalMixScopedLock::EffectAuxListForFinalMixScopedLock() {
    HardwareManager::GetInstance().LockEffectAuxListForFinalMix();
}

HardwareManager::EffectAuxListForFinalMixScopedLock::~EffectAuxListForFinalMixScopedLock() {
    HardwareManager::GetInstance().UnlockEffectAuxListForFinalMix();
}

HardwareManager::EffectAuxListForAdditionalSubMixScopedLock::
    EffectAuxListForAdditionalSubMixScopedLock() {
    HardwareManager::GetInstance().LockEffectAuxListForAdditionalSubMix();
}

HardwareManager::EffectAuxListForAdditionalSubMixScopedLock::
    ~EffectAuxListForAdditionalSubMixScopedLock() {
    HardwareManager::GetInstance().UnlockEffectAuxListForAdditionalSubMix();
}

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
HardwareManager::SubMixListScopedLock::SubMixListScopedLock() {
    HardwareManager::GetInstance().LockSubMixList();
}

HardwareManager::SubMixListScopedLock::~SubMixListScopedLock() {
    HardwareManager::GetInstance().UnlockSubMixList();
}

void HardwareManager::HardwareManagerParameter::SetSubMixParameter(
    bool isStereoModeEnabled, bool isEffectEnabled, bool isSubMixEnabled,
    bool isAdditionalEffectBusEnabled, bool isAdditionalSubMixEnabled, bool isCustomSubMixEnabled,
    int32_t customSubMixCount, int32_t customMixTotalChannelCount) {
    m_IsCustomSubMixEnabled = isSubMixEnabled && isCustomSubMixEnabled &&
                              !isAdditionalEffectBusEnabled && !isAdditionalSubMixEnabled;
    m_IsPresetSubMixEnabled = isSubMixEnabled && !m_IsCustomSubMixEnabled;
    m_IsAdditionalEffectBusEnabled = isAdditionalEffectBusEnabled && !m_IsCustomSubMixEnabled;
    m_IsAdditionalSubMixEnabled = isAdditionalSubMixEnabled && !m_IsCustomSubMixEnabled;

    int subMixCount{DefaultRendererSubMixCount};
    int mixBufferCount{DefaultRendererMixBufferCount};
    const int channelCountMax{!isStereoModeEnabled ? ChannelIndex_Count : 2};
    if (m_IsCustomSubMixEnabled) {
        subMixCount = customSubMixCount;
        mixBufferCount = channelCountMax + customMixTotalChannelCount;
    } else {
        if (!isEffectEnabled)
            mixBufferCount = channelCountMax * 2;

        if (isAdditionalEffectBusEnabled) {
            mixBufferCount += isEffectEnabled ? MixBufferCountForAdditionalEffect :
                                                AuxBusCountForAdditionalEffect;
            subMixCount += SubMixCountForAdditionalEffect;
        }

        if (isAdditionalSubMixEnabled) {
            mixBufferCount += isEffectEnabled ? channelCountMax : 0;
            subMixCount += AdditionalSubMixBusCount;
        }

        if (!isSubMixEnabled) {
            mixBufferCount = channelCountMax;
            subMixCount = 0;
        }
    }

    m_SubMixCount = subMixCount;
    m_MixBufferCount = mixBufferCount;
}
#endif

HardwareManager::HardwareManager() {
    ResetParameters();
}

void HardwareManager::ResetParameters() {
    m_SrcType = SampleRateConverterType_4Tap;
    m_MasterVolume.InitValue(1.0f);
    m_VolumeForReset.InitValue(1.0f);

    for (int i{0}; i < OutputDevice_Count; ++i) {
        m_OutputMode[i] = OutputMode_Count;
        m_EndUserOutputMode[i] = OutputMode_Count;
    }

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    for (int bus{0}; bus < MixerCount; ++bus) {
        m_AuxUserVolume[bus].InitValue(1.0f);
        for (int channel{0}; channel < ChannelCountMax; ++channel)
            m_AuxBusChannelVolume[bus][channel] = 1.0f;
    }
#endif

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    for (int i{0}; i < AuxBusCountForAdditionalEffect; ++i)
        m_AuxUserVolumeForAdditionalEffect[i].InitValue(1.0f);

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    for (int srcChannel{0}; srcChannel < ChannelCountForAdditionalEffect; ++srcChannel) {
        for (int dstChannel{0}; dstChannel < ChannelCountMax; ++dstChannel) {
            float volume{srcChannel == dstChannel ? 1.0f : 0.0f};
            m_MainBusChannelVolumeForAdditionalEffect[srcChannel][dstChannel] = volume;
            for (int bus{0}; bus < AuxBusCountForAdditionalEffect; ++bus) {
                m_AuxBusChannelVolumeForAdditionalEffect[bus][srcChannel][dstChannel] = volume;
            }
        }
    }
#endif
#endif

    audio::InitializeAudioRendererParameter(&m_AudioRendererParameter);
    m_AudioRendererParameter.sampleRate = DefaultRendererSampleRate;
    m_AudioRendererParameter.sampleCount = DefaultRendererSampleCount;
    m_AudioRendererParameter.mixBufferCount = DefaultRendererMixBufferCount;
    m_AudioRendererParameter.subMixCount = DefaultRendererSubMixCount;
    m_AudioRendererParameter.voiceCount = DefaultRendererVoiceCountMax;
    m_AudioRendererParameter.sinkCount = DefaultRendererSinkCount;
    m_AudioRendererParameter.effectCount =
        DefaultRendererSystemEffectCount + DefaultRendererUserEffectCount;
    m_AudioRendererParameter.performanceFrameCount = DefaultRendererPerformanceFrameCount;
    m_AudioRendererParameter.isVoiceDropEnabled = DefaultRendererIsVoiceDropEnabled;
    if (!audio::IsValidAudioRendererParameter(m_AudioRendererParameter))
        NN_ABORT;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    SetupMixBufferIndices(ChannelCountMax);
#endif
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void HardwareManager::SetupMixBufferIndices(int32_t channelCount) {
    {
        int8_t bufferIndex{0};
        for (int channel{0}; channel < channelCount; ++channel) {
            m_MainBusMixBufferIndices[channel] = bufferIndex++;
        }

        for (int bus{0}; bus < MixerCount; ++bus) {
            for (int channel{0}; channel < channelCount; ++channel) {
                m_AuxBusMixBufferIndices[bus][channel] = bufferIndex++;
            }
        }
    }

    {
        int8_t bufferIndex{0};
        for (int channel{0}; channel < ChannelCountForAdditionalEffect; ++channel) {
            m_MainBusMixBufferIndicesForAdditionalEffect[channel] = bufferIndex++;
        }

        for (int bus{0}; bus < AuxBusCountForAdditionalEffect; ++bus) {
            for (int channel{0}; channel < ChannelCountForAdditionalEffect; ++channel) {
                m_AuxBusMixBufferIndicesForAdditionalEffect[bus][channel] = bufferIndex++;
            }
        }
    }

    {
        int8_t channelIndex{0};
        for (int i{0}; i < channelCount; ++i) {
            m_SubMixChannelIndexSettings[i] = channelIndex++;
        }
    }

    for (int i{0}; i < channelCount; ++i) {
        m_AudioChannelIndexSettings[i] = ChannelIndexSettings[i];
    }

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    for (int channelIndex{0}; channelIndex < channelCount; ++channelIndex) {
        m_FinalMixChannelIndexSettings[channelIndex] = channelIndex;
    }
#endif

    for (int channelIndex{0}; channelIndex < channelCount; ++channelIndex) {
        m_AdditionalMixChannelIndexSettings[channelIndex] = channelIndex;
    }
}
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
audio::MemoryPoolType::State HardwareManager::GetMemoryPoolState(audio::MemoryPoolType* pPool) {
    UpdateAudioRendererScopedLock lock;
    return audio::GetMemoryPoolState(pPool);
}
#endif

void HardwareManager::SetupAudioRendererParameter(audio::AudioRendererParameter* pOutValue,
                                                  const HardwareManagerParameter& parameter) const {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    const int channelCountMax{!parameter.IsStereoModeEnabled() ? ChannelIndex_Count : 2};
#endif

    audio::InitializeAudioRendererParameter(pOutValue);
    pOutValue->sampleRate = parameter.GetRendererSampleRate();
    pOutValue->sampleCount = (parameter.GetRendererSampleRate() * SoundFrameIntervalMsec) / 1000;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    pOutValue->mixBufferCount = DefaultRendererMixBufferCount;
    pOutValue->subMixCount = DefaultRendererSubMixCount;
#else
    pOutValue->mixBufferCount = parameter.GetMixBufferCount();
    pOutValue->subMixCount = parameter.GetSubMixCount();
#endif
    pOutValue->voiceCount = parameter.GetVoiceCount();
    pOutValue->sinkCount = DefaultRendererSinkCount;
    pOutValue->effectCount = parameter.GetUserEffectCount() + DefaultRendererSystemEffectCount;
    pOutValue->performanceFrameCount = DefaultRendererPerformanceFrameCount;
    pOutValue->isVoiceDropEnabled = parameter.IsVoiceDropEnabled();

    if (parameter.IsProfilerEnabled())
        pOutValue->performanceFrameCount = MaxRendererPerformanceFrameCount;

    if (!parameter.IsEffectEnabled()) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        pOutValue->mixBufferCount = channelCountMax * 2;
#endif
        pOutValue->effectCount = 0;
    }

    if (parameter.IsRecordingEnabled())
        ++pOutValue->sinkCount;

    if (parameter.IsUserCircularBufferSinkEnabled())
        ++pOutValue->sinkCount;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    if (parameter.IsAdditionalEffectBusEnabled()) {
        pOutValue->mixBufferCount += parameter.IsEffectEnabled() ?
                                         MixBufferCountForAdditionalEffect :
                                         AuxBusCountForAdditionalEffect;
        pOutValue->subMixCount += SubMixCountForAdditionalEffect;
    }

    if (parameter.IsAdditionalSubMixEnabled()) {
        pOutValue->mixBufferCount += parameter.IsEffectEnabled() ? channelCountMax : 0;
        pOutValue->subMixCount += AdditionalSubMixBusCount;
    }

    if (!parameter.IsPresetSubMixEnabled()) {
        pOutValue->mixBufferCount = channelCountMax;
        pOutValue->subMixCount = 0;
    }
#endif

    if (parameter.IsUserThreadRenderingEnabled()) {
        pOutValue->renderingDevice = audio::AudioRendererRenderingDevice_Cpu;
        pOutValue->executionMode = audio::AudioRendererExecutionMode_ManualExecution;
    }
}

size_t HardwareManager::GetRequiredMemSize(
    const HardwareManagerParameter& hardwareManagerParameter) const {
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    const bool isEffectEnabled{hardwareManagerParameter.IsEffectEnabled()};
#endif
    audio::AudioRendererParameter param;
    SetupAudioRendererParameter(&param, hardwareManagerParameter);

    size_t result{0};
    result += audio::GetAudioRendererWorkBufferSize(param);
    result += audio::GetAudioRendererConfigWorkBufferSize(param);
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    result += FinalMix::GetRequiredMemorySize(isEffectEnabled);

    if (hardwareManagerParameter.IsPresetSubMixEnabled()) {
        const int busCount{hardwareManagerParameter.IsEffectEnabled() ? BusCount : 1};
        const int channelCountMax{
            hardwareManagerParameter.IsStereoModeEnabled() ? 2 : ChannelIndex_Count,
        };
        const bool isAdditionalSubMixEnabled{hardwareManagerParameter.IsAdditionalSubMixEnabled()};

#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
        result += SubMix::GetRequiredMemorySize(busCount, channelCountMax, 1, channelCountMax,
                                                isEffectEnabled);
#else
        result += SubMix::GetRequiredMemorySize(busCount, channelCountMax, 1, channelCountMax,
                                                isEffectEnabled, true);
#endif
        if (isAdditionalSubMixEnabled) {
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
            result += SubMix::GetRequiredMemorySize(1, channelCountMax, 1, channelCountMax,
                                                    isEffectEnabled);
#else
            result += SubMix::GetRequiredMemorySize(1, channelCountMax, 1, channelCountMax,
                                                    isEffectEnabled, true);
            result += 8;
#endif
        }

        if (hardwareManagerParameter.IsAdditionalEffectBusEnabled()) {
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
            result += SubMix::GetRequiredMemorySize(MixerCount, AuxBusCountForAdditionalEffect, 1,
                                                    channelCountMax, isEffectEnabled);
#else
            result += SubMix::GetRequiredMemorySize(MixerCount, AuxBusCountForAdditionalEffect, 1,
                                                    channelCountMax, isEffectEnabled, true);
            result += 8;
#endif
        }
    }
#endif

    return result;
}

size_t HardwareManager::GetRequiredMemSizeForMemoryPool(int32_t voiceCount) const {
    size_t voiceBufferSize{LowLevelVoiceAllocator::GetRequiredMemSize(voiceCount)};

    return voiceBufferSize;
}

size_t HardwareManager::GetRequiredRecorderWorkBufferSize(
    const HardwareManagerParameter& hardwareManagerParameter) const {
    size_t result{0};
    result += GetRequiredCircularBufferSinkWithMemoryPoolBufferSize(hardwareManagerParameter);
    result += GetRequiredCircularBufferSinkBufferSize(hardwareManagerParameter);

    return result;
}

size_t HardwareManager::GetRequiredCircularBufferSinkWithMemoryPoolBufferSize(
    const HardwareManagerParameter& hardwareManagerParameter) const {
    size_t result{GetRequiredCircularBufferSinkBufferSize(hardwareManagerParameter)};

    result = (result + (8192 - 1)) & (~(audio::MemoryPoolType::AddressAlignment - 1));
    return result;
}

size_t HardwareManager::GetRequiredCircularBufferSinkBufferSize(
    const HardwareManagerParameter& hardwareManagerParameter) const {
    audio::AudioRendererParameter param;
    SetupAudioRendererParameter(&param, hardwareManagerParameter);
    return audio::GetRequiredBufferSizeForCircularBufferSink(
        &param, GetChannelCountMax(), hardwareManagerParameter.GetRecordingAudioFrameCount(),
        audio::SampleFormat_PcmInt16);
}

bool HardwareManager::RegisterRecorder(DeviceOutRecorder* pRecorder) {
    SoundThreadLock lock;
    if (m_pRecorder != nullptr)
        return false;

    m_pRecorder = pRecorder;
    return true;
}

void HardwareManager::UnregisterRecorder([[maybe_unused]] DeviceOutRecorder* pRecorder) {
    SoundThreadLock lock;
    m_pRecorder = nullptr;
}

void HardwareManager::UpdateRecorder() {
    if (m_pRecorder == nullptr)
        return;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (!m_IsRecordingEnabled)
        return;
#else
    if (m_RecordingCircularBufferSinkState != CircularBufferSinkState_Started)
        return;
#endif

    if (m_IsRecordingCircularBufferSinkAllocated)
        return;

    {
        int16_t* buffer{static_cast<int16_t*>(m_RecordingBuffer)};
        size_t size{0};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        {
            UpdateAudioRendererScopedLock lock;
            size = audio::ReadCircularBufferSink(&m_RecordingCircularBufferSink, buffer,
                                                 m_RecordingBufferSize);
        }
#else
        size = ReadRecordingCircularBufferSink(buffer, m_RecordingBufferSize);
#endif
        if (size != 0)
            m_pRecorder->RecordSamples(buffer, size / 2);
    }
}

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
audio::CircularBufferSinkType* HardwareManager::AllocateRecordingSink()
#else
audio::CircularBufferSinkType* HardwareManager::AllocateRecordingCircularBufferSink()
#endif
{
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (!m_IsRecordingEnabled)
        return nullptr;
#else
    if (m_RecordingCircularBufferSinkState == CircularBufferSinkState_Invalid)
        return nullptr;
#endif

    if (m_IsRecordingCircularBufferSinkAllocated)
        return nullptr;

    m_IsRecordingCircularBufferSinkAllocated = true;
    return &m_RecordingCircularBufferSink;
}

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
void HardwareManager::FreeRecordingSink([[maybe_unused]] audio::CircularBufferSinkType* pSink)
#else
void HardwareManager::FreeRecordingCircularBufferSink(
    [[maybe_unused]] audio::CircularBufferSinkType* pSink)
#endif
{
    m_IsRecordingCircularBufferSinkAllocated = false;
}

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
void HardwareManager::StartRecordingCircularBufferSink() {
    {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        NN_ABORT_IF_FAIL(audio::AddCircularBufferSink(
            &m_Config, &m_RecordingCircularBufferSink, &m_FinalMix, m_FinalMixChannelIndexSettings,
            GetChannelCountMax(), m_RecordingCircularBufferSinkBuffer, m_RecordingBufferSize,
            audio::SampleFormat_PcmInt16))
#else
        UpdateAudioRendererScopedLock lock;
        NN_ABORT_IF_FAIL(audio::AddCircularBufferSink(
            &m_Config, &m_RecordingCircularBufferSink, m_FinalMix.GetAudioFinalMixInstance(),
            AtkChannelIndexSettings, GetChannelCountMax(), m_RecordingCircularBufferSinkBuffer,
            m_RecordingBufferSize, audio::SampleFormat_PcmInt16))
#endif
    }

    m_RecordingCircularBufferSinkState = CircularBufferSinkState_Started;
}

size_t HardwareManager::ReadRecordingCircularBufferSink(void* pOutBuffer, size_t bufferSize) {
    if (m_RecordingCircularBufferSinkState != CircularBufferSinkState_Started)
        return 0;

    UpdateAudioRendererScopedLock lock;
    return audio::ReadCircularBufferSink(&m_RecordingCircularBufferSink, pOutBuffer, bufferSize);
}

void HardwareManager::StopUserCircularBufferSink() {
    if (m_UserCircularBufferSinkState != CircularBufferSinkState_Started)
        return;
    {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        audio::RemoveCircularBufferSink(&m_Config, &m_UserCircularBufferSink, &m_FinalMix);
#else
        UpdateAudioRendererScopedLock lock;
        audio::RemoveCircularBufferSink(&m_Config, &m_UserCircularBufferSink,
                                        m_FinalMix.GetAudioFinalMixInstance());
#endif
    }

    m_UserCircularBufferSinkState = CircularBufferSinkState_Stopped;
}

void HardwareManager::StartUserCircularBufferSink(bool isForceStartMode) {
    if (!isForceStartMode && m_UserCircularBufferSinkState != CircularBufferSinkState_Stopped)
        return;

    {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        NN_ABORT_IF_FAIL(audio::AddCircularBufferSink(
            &m_Config, &m_UserCircularBufferSink, &m_FinalMix, m_FinalMixChannelIndexSettings,
            GetChannelCountMax(), m_UserCircularBufferSinkBuffer,
            m_UserCircularBufferSinkBufferSize, audio::SampleFormat_PcmInt16))
#else
        UpdateAudioRendererScopedLock lock;
        NN_ABORT_IF_FAIL(audio::AddCircularBufferSink(
            &m_Config, &m_UserCircularBufferSink, m_FinalMix.GetAudioFinalMixInstance(),
            AtkChannelIndexSettings, GetChannelCountMax(), m_UserCircularBufferSinkBuffer,
            m_UserCircularBufferSinkBufferSize, audio::SampleFormat_PcmInt16))
#endif
    }

    m_UserCircularBufferSinkState = CircularBufferSinkState_Started;
}

size_t HardwareManager::ReadUserCircularBufferSink(void* pOutBuffer, size_t bufferSize) {
    if (m_UserCircularBufferSinkState != CircularBufferSinkState_Started)
        return 0;

    UpdateAudioRendererScopedLock lock;
    return audio::ReadCircularBufferSink(&GetInstance().GetUserCircularBufferSink(), pOutBuffer,
                                         bufferSize);
}
#endif

void HardwareManager::AttachMemoryPool(audio::MemoryPoolType* pPool, void* buffer,
                                       size_t bufferSize, bool isSoundThreadEnabled) {
    {
        UpdateAudioRendererScopedLock lock;
        audio::AcquireMemoryPool(&m_Config, pPool, buffer, bufferSize);
        [[maybe_unused]] bool resultForPool{audio::RequestAttachMemoryPool(pPool)};
    }

    if (isSoundThreadEnabled && m_IsInitializedSoundThread && !IsUserThreadRenderingEnabled()) {
        while (GetMemoryPoolState(pPool) != audio::MemoryPoolType::State_Attached) {
            os::SleepThread(TimeSpan::FromMicroSeconds(SoundFrameIntervalUsec));
        }
    } else {
        NN_ABORT_IF_FAIL(RequestUpdateAudioRenderer())
    }
}

void HardwareManager::DetachMemoryPool(audio::MemoryPoolType* pPool, bool isSoundThreadEnabled) {
    {
        UpdateAudioRendererScopedLock lock;
        [[maybe_unused]] bool resultForPool{audio::RequestDetachMemoryPool(pPool)};
    }

    if (isSoundThreadEnabled && m_IsInitializedSoundThread && !IsUserThreadRenderingEnabled()) {
        while (GetMemoryPoolState(pPool) != audio::MemoryPoolType::State_Detached) {
            os::SleepThread(TimeSpan::FromMicroSeconds(SoundFrameIntervalUsec));
        }
    } else {
        while (GetMemoryPoolState(pPool) != audio::MemoryPoolType::State_Detached) {
            NN_ABORT_IF_FAIL(RequestUpdateAudioRenderer())
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
            if (m_IsUserThreadRenderingEnabled)
                ExecuteAudioRendererRendering();
#endif
            WaitAudioRendererEvent();
        }
    }

    {
        UpdateAudioRendererScopedLock lock;
        audio::ReleaseMemoryPool(&m_Config, pPool);
    }
}

void HardwareManager::LockEffectAuxList() {
    m_EffectAuxListLock.Lock();
}

void HardwareManager::UnlockEffectAuxList() {
    m_EffectAuxListLock.Unlock();
}

void HardwareManager::LockEffectAuxListForFinalMix() {
    m_EffectAuxListForFinalMixLock.Lock();
}

void HardwareManager::UnlockEffectAuxListForFinalMix() {
    m_EffectAuxListForFinalMixLock.Unlock();
}

void HardwareManager::LockEffectAuxListForAdditionalSubMix() {
    m_EffectAuxListForAdditionalSubMixLock.Lock();
}

void HardwareManager::UnlockEffectAuxListForAdditionalSubMix() {
    m_EffectAuxListForAdditionalSubMixLock.Unlock();
}

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
void HardwareManager::LockSubMixList() {
    m_SubMixListLock.Lock();
}

void HardwareManager::UnlockSubMixList() {
    m_SubMixListLock.Unlock();
}
#endif

int32_t HardwareManager::GetDroppedLowLevelVoiceCount() const {
    return m_LowLevelVoiceAllocator.GetDroppedVoiceCount();
}

size_t HardwareManager::GetRequiredPerformanceFramesBufferSize(
    const HardwareManagerParameter& hardwareManagerParameter) const {
    audio::AudioRendererParameter param;
    SetupAudioRendererParameter(&param, hardwareManagerParameter);
    size_t bufferSize{audio::GetRequiredBufferSizeForPerformanceFrames(param)};
    return util::align_up(bufferSize, 64);
}

// NON_MATCHING on versions lower than 4.0.0
Result HardwareManager::Initialize(void* buffer, [[maybe_unused]] size_t bufferSize,
                                   void* memoryPoolBuffer,
                                   [[maybe_unused]] size_t memoryPoolBufferSize,
                                   void* circularBufferSinkBuffer,
                                   [[maybe_unused]] size_t circularBufferSinkBufferSize,
                                   const HardwareManagerParameter& parameter) {
    if (m_IsInitialized)
        return result::detail::ErrorResultBase<209, 1>();

    m_IsInitializedEffect = parameter.IsEffectEnabled();
    m_IsPresetSubMixEnabled = parameter.IsPresetSubMixEnabled();
    m_IsAdditionalEffectEnabled = parameter.IsAdditionalEffectBusEnabled();
    m_IsAdditionalSubMixEnabled = parameter.IsAdditionalSubMixEnabled();
    m_IsStereoModeEnabled = parameter.IsStereoModeEnabled();
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_IsUnusedEffectChannelMutingEnabled = parameter.IsUnusedEffectChannelMutingEnabled();
#endif
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    m_IsMemoryPoolAttachCheckEnabled = parameter.IsMemoryPoolAttachCheckEnabled();
#endif

    SetupAudioRendererParameter(&m_AudioRendererParameter, parameter);
    if (!audio::IsValidAudioRendererParameter(m_AudioRendererParameter))
        NN_ABORT;

    util::BytePtr ptrWorkBuffer{buffer};
    util::BytePtr ptrMemoryPool{memoryPoolBuffer};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    SetupMixBufferIndices(GetChannelCountMax());
#endif
    size_t workBufferSize{audio::GetAudioRendererWorkBufferSize(m_AudioRendererParameter)};
    m_pAudioRendererWorkBuffer = ptrWorkBuffer.Get();
    ptrWorkBuffer += workBufferSize;

    Result result{
        audio::OpenAudioRenderer(&m_RendererHandle, &m_SystemEvent, m_AudioRendererParameter,
                                 m_pAudioRendererWorkBuffer, workBufferSize),
    };
    if (!result.IsSuccess()) {
        m_pAudioRendererWorkBuffer = nullptr;
        return result;
    }

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    m_AudioRendererUpdateCount = 0;
#endif

    size_t configBufferSize{audio::GetAudioRendererConfigWorkBufferSize(m_AudioRendererParameter)};
    m_pAudioRendererConfigWorkBuffer = ptrWorkBuffer.Get();
    ptrWorkBuffer += configBufferSize;
    audio::InitializeAudioRendererConfig(&m_Config, m_AudioRendererParameter,
                                         m_pAudioRendererConfigWorkBuffer, configBufferSize);

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    audio::AcquireFinalMix(&m_Config, &m_FinalMix, GetChannelCountMax());
#else
    const bool isEffectEnabled{m_IsInitializedEffect};
    const size_t finalMixBufferSize{FinalMix::GetRequiredMemorySize(isEffectEnabled)};
    m_FinalMix.Initialize(&m_Config, GetChannelCountMax(), isEffectEnabled, ptrWorkBuffer.Get(),
                          finalMixBufferSize);
    ptrWorkBuffer += finalMixBufferSize;
#endif

    if (!parameter.IsUserThreadRenderingEnabled()) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        audio::AddDeviceSink(&m_Config, &m_Sink, &m_FinalMix, m_AudioChannelIndexSettings,
                             GetChannelCountMax(), "MainAudioOut");
#else
        audio::AddDeviceSink(&m_Config, &m_Sink, m_FinalMix.GetAudioFinalMixInstance(),
                             AudioChannelIndexSettings, GetChannelCountMax(), "MainAudioOut");
#endif
        if (parameter.IsCompatibleDownMixSettingEnabled()) {
            audio::DeviceSinkType::DownMixParameter downMixParameter;
            downMixParameter.coeff[0] = 1.0f;
            downMixParameter.coeff[1] = 0.0f;
            downMixParameter.coeff[2] = 0.0f;
            downMixParameter.coeff[3] = 1.0f;
            downMixParameter.coeff[4] = 0.0f;
            downMixParameter.coeff[5] = 0.0f;
            downMixParameter.coeff[6] = 0.0f;
            downMixParameter.coeff[7] = 0.0f;
            downMixParameter.coeff[8] = 0.0f;
            downMixParameter.coeff[9] = 0.0f;
            downMixParameter.coeff[10] = 0.0f;
            downMixParameter.coeff[11] = 0.0f;
            downMixParameter.coeff[12] = 0.0f;
            downMixParameter.coeff[13] = 0.0f;
            downMixParameter.coeff[14] = 0.0f;
            downMixParameter.coeff[15] = 0.0f;

            audio::SetDownMixParameter(&m_Sink, &downMixParameter);
            audio::SetDownMixParameterEnabled(&m_Sink, true);
        } else {
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
            audio::SetDownMixParameterEnabled(&m_Sink, false);
#endif
        }
    }

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    if (m_IsPresetSubMixEnabled) {
        const int32_t bufferCount{
            parameter.IsEffectEnabled() ? GetChannelCountMax() * BusCount : GetChannelCountMax(),
        };
        audio::AcquireSubMix(&m_Config, &m_SubMix[0], GetRendererSampleRate(), bufferCount);

        const int32_t busCount{parameter.IsEffectEnabled() ? BusCount : 1};
        if (!parameter.IsAdditionalSubMixEnabled()) {
            const uint32_t channelCount{static_cast<uint32_t>(GetChannelCountMax())};
            audio::SetSubMixDestination(&m_Config, &m_SubMix[0], &m_FinalMix);
            for (int bus{0}; bus != busCount; ++bus) {
                for (int32_t channel{0}; static_cast<uint32_t>(channel) < channelCount; ++channel) {
                    const int32_t srcIdx{static_cast<int32_t>(channel + bus * channelCount)};
                    const int32_t dstIdx{channel};
                    audio::SetSubMixMixVolume(&m_SubMix[0], &m_FinalMix, 1.0f, srcIdx, dstIdx);
                }
            }
        } else {
            audio::AcquireSubMix(&m_Config, &m_AdditionalSubMix, GetRendererSampleRate(),
                                 GetChannelCountMax());

            const uint32_t channelCount{static_cast<uint32_t>(GetChannelCountMax())};
            audio::SetSubMixDestination(&m_Config, &m_SubMix[0], &m_AdditionalSubMix);
            for (int bus{0}; bus != busCount; ++bus) {
                for (int32_t channel{0}; static_cast<uint32_t>(channel) < channelCount; ++channel) {
                    const int32_t srcIdx{static_cast<int32_t>(channel + bus * channelCount)};
                    const int32_t dstIdx{channel};
                    audio::SetSubMixMixVolume(&m_SubMix[0], &m_AdditionalSubMix, 1.0f, srcIdx,
                                              dstIdx);
                }
            }

            const uint32_t additionalChannelCount{static_cast<uint32_t>(GetChannelCountMax())};
            audio::SetSubMixDestination(&m_Config, &m_AdditionalSubMix, &m_FinalMix);
            for (uint32_t channel{0}; channel < additionalChannelCount; ++channel) {
                audio::SetSubMixMixVolume(&m_AdditionalSubMix, &m_FinalMix, 1.0f, channel, channel);
            }
        }

        if (parameter.IsAdditionalEffectBusEnabled()) {
            audio::AcquireSubMix(&m_Config, &m_SubMix[1], GetRendererSampleRate(), ChannelCountMax);

            const uint32_t additionalBusCount{parameter.IsEffectEnabled() ? MixerCount : 1u};
            audio::SetSubMixDestination(&m_Config, &m_SubMix[1], &m_FinalMix);
            for (uint32_t bus{0}; bus < additionalBusCount; ++bus) {
                for (int channel{0}; channel < ChannelCountForAdditionalEffect; ++channel) {
                    const uint32_t srcIdx{channel + bus * ChannelCountForAdditionalEffect};
                    const int32_t dstIdx{channel};
                    audio::SetSubMixMixVolume(&m_SubMix[1], &m_FinalMix, 1.0f, srcIdx, dstIdx);
                }
            }
        }
    }
#endif

    if (parameter.IsRecordingEnabled()) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        NN_ABORT_IF_FAIL(SetupCircularBufferSink(ptrWorkBuffer, m_RecordingCircularBufferSink,
                                                 m_RecordingCircularBufferSinkMemoryPool,
                                                 parameter.GetRecordingAudioFrameCount()))

        m_RecordingBuffer = ptrWorkBuffer.Get();
        m_RecordingBufferSize = audio::GetRequiredBufferSizeForCircularBufferSink(
            &m_AudioRendererParameter, GetChannelCountMax(),
            parameter.GetRecordingAudioFrameCount(), audio::SampleFormat_PcmInt16);
        m_IsRecordingEnabled = true;
#else
        ptrWorkBuffer.AlignUp(audio::MemoryPoolType::AddressAlignment);
        workBufferSize = audio::GetRequiredBufferSizeForCircularBufferSink(
            &m_AudioRendererParameter, GetChannelCountMax(),
            parameter.GetRecordingAudioFrameCount(), audio::SampleFormat_PcmInt16);

        m_RecordingBufferSize = workBufferSize;
        m_RecordingCircularBufferSinkBuffer = ptrWorkBuffer.Get();

        const size_t granularitySize{
            util::align_up(workBufferSize, audio::MemoryPoolType::AddressAlignment),
        };
        AttachMemoryPool(&m_RecordingCircularBufferSinkMemoryPool,
                         m_RecordingCircularBufferSinkBuffer, granularitySize, false);
        StartRecordingCircularBufferSink();

        ptrWorkBuffer += granularitySize;
        m_RecordingBuffer = ptrWorkBuffer.Get();

        ptrWorkBuffer += m_RecordingBufferSize;
#endif
    }

    if (parameter.IsUserCircularBufferSinkEnabled()) {
        util::BytePtr ptrCircularBufferSinkBuffer{circularBufferSinkBuffer};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        Result setupResult{
            SetupCircularBufferSink(ptrCircularBufferSinkBuffer, m_UserCircularBufferSink,
                                    m_UserCircularBufferSinkMemoryPool,
                                    parameter.GetRecordingAudioFrameCount()),
        };

        m_UserCircularBufferSinkBufferSize = audio::GetRequiredBufferSizeForCircularBufferSink(
            &m_AudioRendererParameter, GetChannelCountMax(),
            parameter.GetRecordingAudioFrameCount(), audio::SampleFormat_PcmInt16);

        NN_ABORT_IF_FAIL(Result{setupResult})
#else
        ptrCircularBufferSinkBuffer.AlignUp(audio::MemoryPoolType::AddressAlignment);
        workBufferSize = audio::GetRequiredBufferSizeForCircularBufferSink(
            &m_AudioRendererParameter, GetChannelCountMax(),
            parameter.GetRecordingAudioFrameCount(), audio::SampleFormat_PcmInt16);

        m_UserCircularBufferSinkBufferSize = workBufferSize;
        m_UserCircularBufferSinkBuffer = ptrCircularBufferSinkBuffer.Get();

        const size_t granularitySize{
            util::align_up(workBufferSize, audio::MemoryPoolType::AddressAlignment),
        };
        AttachMemoryPool(&m_UserCircularBufferSinkMemoryPool, m_UserCircularBufferSinkBuffer,
                         granularitySize, false);
        StartUserCircularBufferSink(true);
#endif
    }

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    m_IsCircularBufferSinkEnabled = parameter.IsUserCircularBufferSinkEnabled();
#endif
    m_IsPreviousSdkVersionLowPassFilterCompatible =
        parameter.IsPreviousSdkVersionLowPassFilterCompatible();
    m_IsInitializedSoundThread = parameter.IsSoundThreadEnabled();
    m_IsCompatibleBusVolumeEnabled = parameter.IsCompatibleBusVolumeEnabled();
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    m_IsUserThreadRenderingEnabled = parameter.IsUserThreadRenderingEnabled();
#endif

    NN_ABORT_IF_FAIL(RequestUpdateAudioRenderer())

    const size_t voiceBufferSize{
        LowLevelVoiceAllocator::GetRequiredMemSize(parameter.GetVoiceCount()),
    };
    m_LowLevelVoiceAllocator.Initialize(parameter.GetVoiceCount(), ptrMemoryPool.Get(),
                                        voiceBufferSize);

    audio::StartAudioRenderer(m_RendererHandle);
    m_AudioRendererSuspendCount = 0;

    for (int i{0}; i < BiquadFilterType_Max + 1; ++i)
        m_BiquadFilterCallbackTable[i] = nullptr;

    SetBiquadFilterCallback(BiquadFilterType_LowPassFilter, &BiquadFilterInstanceLpf);
    SetBiquadFilterCallback(BiquadFilterType_HighPassFilter, &BiquadFilterInstanceHpf);
    SetBiquadFilterCallback(BiquadFilterType_BandPassFilter512, &BiquadFilterInstanceBpf512);
    SetBiquadFilterCallback(BiquadFilterType_BandPassFilter1024, &BiquadFilterInstanceBpf1024);
    SetBiquadFilterCallback(BiquadFilterType_BandPassFilter2048, &BiquadFilterInstanceBpf2048);
    SetBiquadFilterCallback(BiquadFilterType_LowPassFilterNw4fCompatible48k,
                            &BiquadFilterInstanceLpfNw4fCompatible48k);
    SetBiquadFilterCallback(BiquadFilterType_HighPassFilterNw4fCompatible48k,
                            &BiquadFilterInstanceHpfNw4fCompatible48k);
    SetBiquadFilterCallback(BiquadFilterType_BandPassFilter512Nw4fCompatible48k,
                            &BiquadFilterInstanceBpf512Nw4fCompatible48k);
    SetBiquadFilterCallback(BiquadFilterType_BandPassFilter1024Nw4fCompatible48k,
                            &BiquadFilterInstanceBpf1024Nw4fCompatible48k);
    SetBiquadFilterCallback(BiquadFilterType_BandPassFilter2048Nw4fCompatible48k,
                            &BiquadFilterInstanceBpf2048Nw4fCompatible48k);

    SetEndUserOutputMode(OutputMode_Surround);
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    SetOutputMode(OutputMode_Stereo, OutputDevice_Main);
#else
    SetOutputMode(OutputMode_Surround, OutputDevice_Main);
#endif

    for (int i{0}; i < OutputLineIndex_Max; ++i)
        m_OutputDeviceFlag[i] = i <= 0 ? 1 << i : 0;

    m_IsInitialized = true;

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    if (m_IsPresetSubMixEnabled) {
        const bool isUnusedEffectChannelMutingEnabled{
            parameter.IsUnusedEffectChannelMutingEnabled(),
        };
        const int32_t busCount{parameter.IsEffectEnabled() ? BusCount : 1};
        const int32_t channelCount{GetChannelCountMax()};
        const int32_t FinalMixBusIndex{FinalMixBusCount - 1};

        if (!parameter.IsAdditionalSubMixEnabled()) {
            const size_t subMixBufferSize{
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
                SubMix::GetRequiredMemorySize(busCount, channelCount, 1, channelCount,
                                              isEffectEnabled),
#else
                SubMix::GetRequiredMemorySize(busCount, channelCount, 1, channelCount,
                                              isEffectEnabled, true),
#endif
            };
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
            m_SubMix[SubMixMainBusIndex].Initialize(busCount, channelCount, 1, channelCount,
                                                    isEffectEnabled, ptrWorkBuffer.Get(),
                                                    subMixBufferSize);
#else
            m_SubMix[SubMixMainBusIndex].Initialize(busCount, channelCount, 1, channelCount,
                                                    isEffectEnabled, true, ptrWorkBuffer.Get(),
                                                    subMixBufferSize);
#endif
            m_SubMix[SubMixMainBusIndex].SetMuteUnusedEffectChannel(
                isUnusedEffectChannelMutingEnabled);
            ptrWorkBuffer += subMixBufferSize;

            m_SubMix[SubMixMainBusIndex].SetDestination(&m_FinalMix);
            for (int bus{0}; bus < busCount; ++bus)
                m_SubMix[SubMixMainBusIndex].SetSend(bus, FinalMixBusIndex, 1.0);
        } else {
            const size_t subMixBufferSize{
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
                SubMix::GetRequiredMemorySize(busCount, channelCount, 1, channelCount,
                                              isEffectEnabled),
#else
                SubMix::GetRequiredMemorySize(busCount, channelCount, 1, channelCount,
                                              isEffectEnabled, true),
#endif
            };
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
            m_SubMix[SubMixMainBusIndex].Initialize(busCount, channelCount, 1, channelCount,
                                                    isEffectEnabled, ptrWorkBuffer.Get(),
                                                    subMixBufferSize);
#else
            m_SubMix[SubMixMainBusIndex].Initialize(busCount, channelCount, 1, channelCount,
                                                    isEffectEnabled, true, ptrWorkBuffer.Get(),
                                                    subMixBufferSize);
#endif
            m_SubMix[SubMixMainBusIndex].SetMuteUnusedEffectChannel(
                isUnusedEffectChannelMutingEnabled);
            ptrWorkBuffer += subMixBufferSize;
            ptrWorkBuffer.AlignUp(8);

            const size_t additionalSubMixBufferSize{
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
                SubMix::GetRequiredMemorySize(1, channelCount, 1, channelCount, isEffectEnabled),
#else
                SubMix::GetRequiredMemorySize(1, channelCount, 1, channelCount, isEffectEnabled,
                                              true),
#endif
            };
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
            m_AdditionalSubMix.Initialize(1, channelCount, 1, channelCount, isEffectEnabled,
                                          ptrWorkBuffer.Get(), additionalSubMixBufferSize);
#else
            m_AdditionalSubMix.Initialize(1, channelCount, 1, channelCount, isEffectEnabled, true,
                                          ptrWorkBuffer.Get(), additionalSubMixBufferSize);
#endif
            m_AdditionalSubMix.SetMuteUnusedEffectChannel(isUnusedEffectChannelMutingEnabled);
            ptrWorkBuffer += additionalSubMixBufferSize;

            m_SubMix[SubMixMainBusIndex].SetDestination(&m_AdditionalSubMix);
            m_AdditionalSubMix.SetDestination(&m_FinalMix);

            const int32_t AdditionalSubMixIndex{AdditionalSubMixBusCount - 1};
            for (int bus{0}; bus < busCount; ++bus)
                m_SubMix[SubMixMainBusIndex].SetSend(bus, AdditionalSubMixIndex, 1.0);
            m_AdditionalSubMix.SetSend(SubMixMainBusIndex, FinalMixBusIndex, 1.0f);
        }

        if (parameter.IsAdditionalEffectBusEnabled()) {
            ptrWorkBuffer.AlignUp(8);
            const int32_t additionalBusCount{MixerCount};
            const size_t effectSubMixBufferSize{
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
                SubMix::GetRequiredMemorySize(additionalBusCount, ChannelCountForAdditionalEffect,
                                              1, channelCount, isEffectEnabled),
#else
                SubMix::GetRequiredMemorySize(additionalBusCount, ChannelCountForAdditionalEffect,
                                              1, channelCount, isEffectEnabled, true),
#endif
            };
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
            m_SubMix[1].Initialize(additionalBusCount, ChannelCountForAdditionalEffect, 1,
                                   channelCount, isEffectEnabled, ptrWorkBuffer.Get(),
                                   effectSubMixBufferSize);
#else
            m_SubMix[1].Initialize(additionalBusCount, ChannelCountForAdditionalEffect, 1,
                                   channelCount, isEffectEnabled, true, ptrWorkBuffer.Get(),
                                   effectSubMixBufferSize);
#endif
            m_SubMix[1].SetMuteUnusedEffectChannel(isUnusedEffectChannelMutingEnabled);
            m_SubMix[1].SetDestination(&m_FinalMix);
            for (int bus{0}; bus < additionalBusCount; ++bus)
                m_SubMix[1].SetSend(bus, FinalMixBusIndex, 1.0f);
        }
    }
#endif

    return nn::ResultSuccess();
}

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
Result HardwareManager::SetupCircularBufferSink(util::BytePtr& ptrCircularBufferSinkBuffer,
                                                audio::CircularBufferSinkType& sink,
                                                audio::MemoryPoolType& memoryPool,
                                                int32_t frameCount) {
    ptrCircularBufferSinkBuffer.AlignUp(audio::MemoryPoolType::AddressAlignment);

    size_t bufferSize{
        audio::GetRequiredBufferSizeForCircularBufferSink(&m_AudioRendererParameter,
                                                          GetChannelCountMax(), frameCount,
                                                          audio::SampleFormat_PcmInt16),
    };
    const size_t granularitySize{
        util::align_up(bufferSize, audio::MemoryPoolType::AddressAlignment),
    };
    void* buffer{ptrCircularBufferSinkBuffer.Get()};
    ptrCircularBufferSinkBuffer += granularitySize;

    audio::AcquireMemoryPool(&m_Config, &memoryPool, buffer, granularitySize);
    audio::RequestAttachMemoryPool(&memoryPool);

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    return audio::AddCircularBufferSink(&m_Config, &sink, &m_FinalMix, m_AudioChannelIndexSettings,
                                        GetChannelCountMax(), buffer, bufferSize,
                                        audio::SampleFormat_PcmInt16);
#else
    return audio::AddCircularBufferSink(&m_Config, &sink, &m_FinalMix,
                                        m_FinalMixChannelIndexSettings, GetChannelCountMax(),
                                        buffer, bufferSize, audio::SampleFormat_PcmInt16);
#endif
}
#endif

#if NN_WARE_VER >= NN_MAKE_VER(5, 0, 0)
void HardwareManager::SetEndUserOutputMode(OutputMode mode) {
    m_EndUserOutputMode[OutputDevice_Main] = mode;
}
#endif

void HardwareManager::UpdateEndUserOutputMode() {}

void HardwareManager::Finalize() {
    if (!m_IsInitialized)
        return;

    m_LowLevelVoiceAllocator.Finalize();
    audio::StopAudioRenderer(m_RendererHandle);

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    if (m_IsInitializedEffect) {
        if (m_IsPresetSubMixEnabled) {
            for (int bus{0}; bus < m_SubMix[SubMixMainBusIndex].GetBusCount(); ++bus)
                m_SubMix[SubMixMainBusIndex].ClearEffectImpl(bus);

            if (m_IsAdditionalEffectEnabled) {
                for (int bus{0}; bus < m_SubMix[1].GetBusCount(); ++bus)
                    m_SubMix[1].ClearEffectImpl(bus);
            }

            if (m_IsAdditionalSubMixEnabled)
                m_AdditionalSubMix.ClearEffectImpl(SubMixMainBusIndex);

            m_IsInitializedEffect = false;
        }

        m_FinalMix.ClearEffectImpl(0);
    }

    for (int i{0}; i < SubMixCountMax; ++i)
        m_SubMix[i].Finalize();

    m_AdditionalSubMix.Finalize();
    m_SubMixList.clear();
#endif

    NN_ABORT_IF_FAIL(RequestUpdateAudioRenderer())

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    m_FinalMix.Finalize(&m_Config);
#endif

    audio::CloseAudioRenderer(m_RendererHandle);
    os::DestroySystemEvent(m_SystemEvent.GetBase());

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (m_IsRecordingEnabled)
        m_IsRecordingEnabled = false;
#else
    if (m_RecordingCircularBufferSinkState != CircularBufferSinkState_Invalid)
        m_RecordingCircularBufferSinkState = CircularBufferSinkState_Invalid;
#endif

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    if (m_IsInitializedEffect) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        for (int subMixIndex{0}; subMixIndex < SubMixCountMax; ++subMixIndex) {
            for (int bus{0}; bus < AuxBus_Count; ++bus) {
                FinalizeEffect(static_cast<AuxBus>(bus), OutputDevice_Main, subMixIndex);
                FinalizeAuxEffect(static_cast<AuxBus>(bus), OutputDevice_Main, subMixIndex);
            }
        }
#else
        for (int bus{0}; bus < AuxBus_Count; ++bus) {
            FinalizeEffect(static_cast<AuxBus>(bus), OutputDevice_Main, 0);
            FinalizeAuxEffect(static_cast<AuxBus>(bus), OutputDevice_Main, 0);
        }

        for (int bus{0}; bus < AuxBusCountForAdditionalEffect; ++bus) {
            FinalizeEffect(static_cast<AuxBus>(bus), OutputDevice_Main, 1);
            FinalizeAuxEffect(static_cast<AuxBus>(bus), OutputDevice_Main, 1);
        }
#endif

        FinalizeAuxEffectForFinalMix();
        FinalizeAuxEffectForAdditionalSubMix();
        m_IsInitializedEffect = false;
    }
#endif

    ResetParameters();

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    m_IsCircularBufferSinkEnabled = false;
#else
    m_UserCircularBufferSinkState = CircularBufferSinkState_Invalid;
#endif
    m_IsInitializedSoundThread = true;
    m_IsInitialized = false;
    m_IsPresetSubMixEnabled = true;
    m_IsAdditionalEffectEnabled = false;
    m_IsAdditionalSubMixEnabled = false;
    m_IsStereoModeEnabled = false;
    m_IsPreviousSdkVersionLowPassFilterCompatible = false;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_IsUnusedEffectChannelMutingEnabled = false;
#endif
    m_IsCompatibleBusVolumeEnabled = false;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_IsSubMixVolumeEnabled = false;
    m_IsAdditionalSubMixVolumeEnabled = false;
#endif
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    m_IsMemoryPoolAttachCheckEnabled = false;
#endif
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    m_IsUserThreadRenderingEnabled = false;
#endif
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void HardwareManager::FinalizeEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex) {
    EffectList& list{GetEffectList(bus, device, subMixIndex)};
    for (auto itr{list.begin()}, end{list.end()}; itr != end; ++itr)
        itr->RemoveEffect(&m_Config, &m_SubMix[subMixIndex]);

    m_EffectList[device][bus][subMixIndex].clear();
}

void HardwareManager::FinalizeAuxEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex) {
    EffectAuxListScopedLock lock;
    EffectAuxList& list{GetEffectAuxList(bus, device, subMixIndex)};
    for (auto itr{list.begin()}, end{list.end()}; itr != end; ++itr) {
        itr->RemoveEffect(&m_Config, &m_SubMix[subMixIndex]);
        itr->Finalize();
    }

    list.clear();
}

void HardwareManager::FinalizeAuxEffectForFinalMix() {
    EffectAuxListForFinalMixScopedLock lock;
    EffectAuxList& list{m_EffectAuxListForFinalMix};
    for (auto itr{list.begin()}, end{list.end()}; itr != end; ++itr) {
        itr->RemoveEffect(&m_Config, &m_FinalMix);
        itr->Finalize();
    }

    list.clear();
}

void HardwareManager::FinalizeAuxEffectForAdditionalSubMix() {
    EffectAuxListForAdditionalSubMixScopedLock lock;
    EffectAuxList& list{m_EffectAuxListForAdditionalSubMix};
    for (auto itr{list.begin()}, end{list.end()}; itr != end; ++itr) {
        itr->RemoveEffect(&m_Config, &m_AdditionalSubMix);
        itr->Finalize();
    }

    list.clear();
}
#endif

void HardwareManager::Update() {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_UpdateHardwareManagerLock};
    if (m_IsInitializedEffect) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        for (int bus{0}; bus < AuxBus_Count; ++bus) {
            const AuxBus auxBus{static_cast<AuxBus>(bus)};
            const int subMixIndex{SubMixMainBusIndex};
            bool isMute{false};
            if (m_IsCompatibleBusVolumeEnabled &&
                GetEffectList(auxBus, OutputDevice_Main, subMixIndex).empty()) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                isMute = true;
#else
                isMute = GetEffectAuxList(auxBus, OutputDevice_Main, subMixIndex).empty();
#endif
            }

            if (!m_AuxUserVolume[bus].IsFinished()) {
                m_AuxUserVolume[bus].Update();
                UpdateAuxBusMixVolume(auxBus, subMixIndex, isMute);
            } else {
                if (isMute)
                    UpdateAuxBusMixVolume(auxBus, subMixIndex, true);
                else if (m_IsSubMixVolumeEnabled)
                    UpdateAuxBusMixVolume(auxBus, subMixIndex, false);
            }
            m_IsSubMixVolumeEnabled = isMute;
        }

        if (m_IsAdditionalEffectEnabled) {
            for (int bus{0}; bus < AuxBusCountForAdditionalEffect; ++bus) {
                const AuxBus auxBus{static_cast<AuxBus>(bus)};
                const int subMixIndex{1};
                bool isMute{false};
                if (m_IsCompatibleBusVolumeEnabled &&
                    GetEffectList(auxBus, OutputDevice_Main, subMixIndex).empty()) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                    isMute = true;
#else
                    isMute = GetEffectAuxList(auxBus, OutputDevice_Main, subMixIndex).empty();
#endif
                }

                if (!m_AuxUserVolumeForAdditionalEffect[bus].IsFinished()) {
                    m_AuxUserVolumeForAdditionalEffect[bus].Update();
                    UpdateAuxBusMixVolume(auxBus, subMixIndex, isMute);
                } else {
                    if (isMute)
                        UpdateAuxBusMixVolume(auxBus, subMixIndex, true);
                    else if (m_IsAdditionalSubMixVolumeEnabled)
                        UpdateAuxBusMixVolume(auxBus, subMixIndex, false);
                }
                m_IsAdditionalSubMixVolumeEnabled = isMute;
            }
        }
#else
        if (IsPresetSubMixEnabled() && m_IsCompatibleBusVolumeEnabled) {
            for (int bus{0}; bus < AuxBus_Count; ++bus) {
                const AuxBus auxBus{AuxBus_A};
                const int busIdx{1};
                m_SubMix[auxBus].SetBusMute(bus + busIdx,
                                            !m_SubMix[auxBus].HasEffect(bus + busIdx));
            }

            if (m_IsAdditionalEffectEnabled) {
                for (int bus{0}; bus < AuxBusCountForAdditionalEffect; ++bus) {
                    const AuxBus auxBus{AuxBus_A};
                    const int busIdx{1};
                    m_SubMix[auxBus + 1].SetBusMute(bus + busIdx,
                                                    !m_SubMix[auxBus + 1].HasEffect(bus + busIdx));
                }
            }
        }
#endif
    }

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    {
        SubMixListScopedLock subMixListlock;
        for (auto itr{m_SubMixList.begin()}; itr != m_SubMixList.end(); ++itr)
            itr->Update();
    }
#endif

    if (!m_MasterVolume.IsFinished()) {
        m_MasterVolume.Update();
        MultiVoiceManager::GetInstance().UpdateAllVoicesSync(MultiVoice::UpdateVe);
    }

    if (!m_VolumeForReset.IsFinished()) {
        m_VolumeForReset.Update();
        MultiVoiceManager::GetInstance().UpdateAllVoicesSync(MultiVoice::UpdateVe);
    }
}

void HardwareManager::UpdateEffect() {
    if (!m_IsInitializedEffect)
        return;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    for (int device{0}; device < OutputDevice_Count; ++device) {
        for (int bus{0}; bus < AuxBus_Count; ++bus) {
            EffectAuxListScopedLock lock;
            for (auto itr{m_EffectAuxList[device][bus][SubMixMainBusIndex].begin()};
                 itr != m_EffectAuxList[device][bus][SubMixMainBusIndex].end(); ++itr) {
                itr->Update();
            }
        }

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        for (int bus{0}; bus < AuxBus_Count; ++bus)
#else
        for (int bus{0}; bus < AuxBusCountForAdditionalEffect; ++bus)
#endif
        {
            EffectAuxListScopedLock lock;
            for (auto itr{m_EffectAuxList[device][bus][1].begin()};
                 itr != m_EffectAuxList[device][bus][1].end(); ++itr) {
                itr->Update();
            }
        }
    }

    {
        EffectAuxListForFinalMixScopedLock lock;
        for (auto itr{m_EffectAuxListForFinalMix.begin()}; itr != m_EffectAuxListForFinalMix.end();
             ++itr) {
            itr->Update();
        }
    }

    {
        EffectAuxListForAdditionalSubMixScopedLock lock;
        for (auto itr{m_EffectAuxListForAdditionalSubMix.begin()};
             itr != m_EffectAuxListForAdditionalSubMix.end(); ++itr) {
            itr->Update();
        }
    }
#else
    {
        SubMixListScopedLock lock;
        for (auto itr{m_SubMixList.begin()}; itr != m_SubMixList.end(); ++itr)
            itr->UpdateEffectAux();
    }

    m_FinalMix.UpdateEffectAux();
#endif
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void HardwareManager::UpdateAuxBusMixVolume(AuxBus bus, int32_t subMixIndex) {
    UpdateAuxBusMixVolume(bus, subMixIndex, false);
}

void HardwareManager::UpdateAuxBusMixVolume(AuxBus bus, int32_t subMixIndex, bool isVolumeMute) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    UpdateAudioRendererScopedLock lock;
#endif
    uint32_t busIndex{bus};
    if (subMixIndex == SubMixMainBusIndex) {
        if (!m_IsAdditionalSubMixEnabled) {
            audio::SubMixType* subMix{&m_SubMix[subMixIndex]};
            audio::FinalMixType* receiverMix{&m_FinalMix};
            for (int ch{0}; ch < ChannelCountMax; ++ch) {
                const float volume{
                    isVolumeMute ?
                        0.0f :
                        m_AuxUserVolume[busIndex].GetValue() * m_AuxBusChannelVolume[bus][ch],
                };
                const int srcIdx{m_AuxBusMixBufferIndices[bus][ch]};
                const int dstIdx{m_SubMixChannelIndexSettings[ch]};
                audio::SetSubMixMixVolume(subMix, receiverMix, volume, srcIdx, dstIdx);
            }
            return;
        }

        audio::SubMixType* subMix{&m_SubMix[subMixIndex]};
        audio::SubMixType* receiverMix{&m_AdditionalSubMix};
        for (int ch{0}; ch < ChannelCountMax; ++ch) {
            const float volume{
                isVolumeMute ?
                    0.0f :
                    m_AuxUserVolume[busIndex].GetValue() * m_AuxBusChannelVolume[bus][ch],
            };
            const int srcIdx{m_AuxBusMixBufferIndices[bus][ch]};
            const int dstIdx{m_AdditionalMixChannelIndexSettings[ch]};
            audio::SetSubMixMixVolume(subMix, receiverMix, volume, srcIdx, dstIdx);
        }
        return;
    }

    audio::SubMixType* subMix{&m_SubMix[subMixIndex]};
    audio::FinalMixType* receiverMix{&m_FinalMix};
    for (int ch{0}; ch < ChannelCountForAdditionalEffect; ++ch) {
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
        for (int i{0}; i < ChannelCountMax; ++i)
#endif
        {
            const float volume{
                isVolumeMute ? 0.0f :
                               m_AuxUserVolumeForAdditionalEffect[bus].GetValue() *
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                                   1.0f,
#else
                                   m_AuxBusChannelVolumeForAdditionalEffect[bus][ch][i],
#endif
            };
            const int srcIdx{m_AuxBusMixBufferIndicesForAdditionalEffect[bus][ch]};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
            const int dstIdx{m_SubMixChannelIndexSettings[ch]};
#else
            const int dstIdx{m_SubMixChannelIndexSettings[i]};
#endif
            audio::SetSubMixMixVolume(subMix, receiverMix, volume, srcIdx, dstIdx);
        }
    }
}
#endif

void HardwareManager::SuspendAudioRenderer() {
    UpdateAudioRendererScopedLock lock;
    if (m_AudioRendererSuspendCount == 0)
        audio::StopAudioRenderer(m_RendererHandle);
    ++m_AudioRendererSuspendCount;
}

void HardwareManager::ResumeAudioRenderer() {
    if (m_AudioRendererSuspendCount == 0)
        return;

    UpdateAudioRendererScopedLock lock;
    --m_AudioRendererSuspendCount;
    if (m_AudioRendererSuspendCount == 0)
        NN_ABORT_IF_FAIL(audio::StartAudioRenderer(m_RendererHandle))
}

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
void HardwareManager::ExecuteAudioRendererRendering(){
    NN_ABORT_IF_FAIL(audio::ExecuteAudioRendererRendering(m_RendererHandle))

}
#endif

Result HardwareManager::RequestUpdateAudioRenderer() {
    UpdateAudioRendererScopedLock lock;
    Result result{audio::RequestUpdateAudioRenderer(m_RendererHandle, &m_Config)};
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    ++m_AudioRendererUpdateCount;
#endif

    if (!result.IsSuccess()) {
        if (result.GetModule() != 153)
            return result;

        if (!result::detail::ErrorRange<153, 42, 43>::Includes(result)) {
            if (result::detail::ErrorRange<153, 41, 42>::Includes(result))
                NN_ABORT;

            return result;
        }

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        if (m_IsMemoryPoolAttachCheckEnabled)
            NN_ABORT;
#endif

        result = nn::ResultSuccess();
    }

    return result;
}

void HardwareManager::WaitAudioRendererEvent() {
    m_SystemEvent.Wait();
}

bool HardwareManager::TimedWaitAudioRendererEvent(TimeSpan timeout) {
    return m_SystemEvent.TimedWait(timeout);
}

Result HardwareManager::SetAudioRendererRenderingTimeLimit(int32_t limitPercent) {
    UpdateAudioRendererScopedLock lock;
    return audio::SetAudioRendererRenderingTimeLimit(m_RendererHandle, limitPercent);
}

int32_t HardwareManager::GetAudioRendererRenderingTimeLimit() {
    UpdateAudioRendererScopedLock lock;
    return audio::GetAudioRendererRenderingTimeLimit(m_RendererHandle);
}

void HardwareManager::PrepareReset() {
    m_VolumeForReset.SetTarget(0.0f, MixerCount);
}

bool HardwareManager::IsResetReady() const {
    return true;
}

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
void HardwareManager::AddSubMix(SubMix* pSubMix) {
    SubMixListScopedLock lock;
    m_SubMixList.push_back(*pSubMix);
}

void HardwareManager::RemoveSubMix(SubMix* pSubMix) {
    SubMixListScopedLock lock;
    for (auto itr{m_SubMixList.begin()}; itr != m_SubMixList.end(); ++itr) {
        if (pSubMix == &*itr) {
            m_SubMixList.erase(itr);
            break;
        }
    }
}

SubMix& HardwareManager::GetSubMix(int32_t subMixNumber) {
    if (!IsPresetSubMixEnabled()) {
        SubMixListScopedLock lock;
        int32_t index{0};
        for (auto itr{m_SubMixList.begin()}; itr != m_SubMixList.end(); ++itr) {
            if (index == subMixNumber)
                return *itr;
            ++index;
        }
    }

    return m_SubMix[subMixNumber];
}

const SubMix& HardwareManager::GetSubMix(int32_t subMixNumber) const {
    if (!IsPresetSubMixEnabled()) {
        SubMixListScopedLock lock;
        int32_t index{0};
        for (auto itr{m_SubMixList.begin()}; itr != m_SubMixList.end(); ++itr) {
            if (index == subMixNumber)
                return *itr;
            ++index;
        }
    }

    return m_SubMix[subMixNumber];
}

int32_t HardwareManager::GetSubMixCount() const {
    return m_SubMixList.size();
}
#endif

int32_t HardwareManager::GetChannelCount() const {
    switch (GetInstance().GetOutputMode(OutputDevice_Main)) {
    case OutputMode_Monaural:
        return 1;
    case OutputMode_Stereo:
        return 2;
    case OutputMode_Surround:
        return IsStereoModeEnabled() ? 2 : 6;
    default:
        return 2;
    }
}

int32_t HardwareManager::GetChannelCountMax() const {
    return IsStereoModeEnabled() ? WaveChannelMax : ChannelCountMax;
}

void HardwareManager::SetOutputMode(OutputMode mode, OutputDevice device) {
    if (m_OutputMode[device] == mode)
        return;

    m_OutputMode[device] = mode;
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<DriverCommandAllVoicesSync>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_AllVoicesSync;
        command->syncFlag = MultiVoice::UpdateMix;

        cmdmgr.PushCommand(command);
    }

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    for (int i{0}; i < OutputDevice_Count; ++i) {
        for (int bus{0}; bus < AuxBus_Count; ++bus) {
            EffectAuxListScopedLock lock;
            for (auto itr{m_EffectAuxList[i][bus][SubMixMainBusIndex].begin()};
                 itr != m_EffectAuxList[i][bus][SubMixMainBusIndex].end(); ++itr) {
                itr->OnChangeOutputMode();
            }
        }

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        for (int bus{0}; bus < AuxBus_Count; ++bus)
#else
        for (int bus{0}; bus < AuxBusCountForAdditionalEffect; ++bus)
#endif
        {
            EffectAuxListScopedLock lock;
            for (auto itr{m_EffectAuxList[i][bus][1].begin()};
                 itr != m_EffectAuxList[i][bus][1].end(); ++itr) {
                itr->OnChangeOutputMode();
            }
        }
    }

    {
        EffectAuxListForFinalMixScopedLock lock;
        for (auto itr{m_EffectAuxListForFinalMix.begin()}; itr != m_EffectAuxListForFinalMix.end();
             ++itr) {
            itr->OnChangeOutputMode();
        }
    }

    {
        EffectAuxListForAdditionalSubMixScopedLock lock;
        for (auto itr{m_EffectAuxListForAdditionalSubMix.begin()};
             itr != m_EffectAuxListForAdditionalSubMix.end(); ++itr) {
            itr->OnChangeOutputMode();
        }
    }
#else
    if (!m_IsInitializedEffect)
        return;

    {
        SubMixListScopedLock lock;
        for (auto itr{m_SubMixList.begin()}; itr != m_SubMixList.end(); ++itr)
            itr->OnChangeOutputMode();
    }

    m_FinalMix.OnChangeOutputMode();
#endif
}

float HardwareManager::GetOutputVolume() const {
    float volume{m_MasterVolume.GetValue()};
    volume *= m_VolumeForReset.GetValue();

    return volume;
}

void HardwareManager::SetOutputDeviceFlag(uint32_t outputLineIndex, uint8_t outputDeviceFlag) {
    if (outputLineIndex - 1 >= OutputLineIndex_Max - 1)
        return;

    if (m_OutputDeviceFlag[outputLineIndex] == outputDeviceFlag)
        return;

    m_OutputDeviceFlag[outputLineIndex] = outputDeviceFlag;
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<DriverCommandAllVoicesSync>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_AllVoicesSync;
        command->syncFlag = MultiVoice::UpdateMix;

        cmdmgr.PushCommand(command);
    }
}

void HardwareManager::SetMasterVolume(float volume, int32_t fadeTimes) {
    volume = volume < 0.0f ? 0.0f : volume;

    m_MasterVolume.SetTarget(volume, (fadeTimes + 4u) / 5);
    if (fadeTimes == 0) {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<DriverCommandAllVoicesSync>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_AllVoicesSync;
        command->syncFlag = MultiVoice::UpdateVe;

        cmdmgr.PushCommand(command);
    }
}

void HardwareManager::SetSrcType(SampleRateConverterType type) {
    if (m_SrcType == type)
        return;

    m_SrcType = type;
    {
        DriverCommand& cmdmgr{DriverCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<DriverCommandAllVoicesSync>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return;
#endif
        command->id = DriverCommandId_AllVoicesSync;
        command->syncFlag = MultiVoice::UpdateSrc;

        cmdmgr.PushCommand(command);
    }
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
bool HardwareManager::AppendEffect(AuxBus bus, EffectBase* pEffect, void* buffer, size_t bufferSize,
                                   OutputDevice device, int32_t subMixIndex) {
    if (!m_IsInitialized)
        return false;

    const audio::AudioRendererParameter& param{GetAudioRendererParameter()};
    if (param.sampleRate != 32000 || pEffect->GetSampleRate() != EffectBase::SampleRate_32000) {
        if (param.sampleRate != 48000 || pEffect->GetSampleRate() != EffectBase::SampleRate_48000) {
            return false;
        }
    }

    pEffect->SetEffectBuffer(buffer, bufferSize);
    const bool result{pEffect->AddEffect(&m_Config, &m_SubMix[subMixIndex])};
    if (!result)
        return false;

    if (subMixIndex == 0) {
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
        if (m_IsUnusedEffectChannelMutingEnabled)
#else
        if (m_IsPresetSubMixEnabled && m_IsUnusedEffectChannelMutingEnabled)
#endif
        {
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
            if (!m_IsPresetSubMixEnabled || !m_IsAdditionalSubMixEnabled)
#else
            if (!m_IsAdditionalSubMixEnabled)
#endif
            {
                audio::SubMixType* subMix{&m_SubMix[0]};
                audio::FinalMixType* receiverMix{&m_FinalMix};

                const uint32_t channelCount{static_cast<uint32_t>(GetChannelCountMax())};
                ChannelIndex channelSetting[ChannelIndex_Count];
                InitializeChannelSetting(channelSetting);

                pEffect->GetChannelIndex(channelSetting, pEffect->GetChannelSettingCountMax());
                for (int32_t srcChannel{0}; static_cast<uint32_t>(srcChannel) < channelCount;
                     ++srcChannel) {
                    bool isSameSetting{false};
                    for (int dstChannel{0}; dstChannel < pEffect->GetChannelSettingCountMax();
                         ++dstChannel) {
                        if (srcChannel == channelSetting[dstChannel]) {
                            isSameSetting = true;
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
                            break;
#endif
                        }
                    }

                    if (isSameSetting)
                        continue;

                    const int32_t srcBus{bus};
                    const int32_t channelBase{(srcBus + 1) * static_cast<int32_t>(channelCount)};
                    m_AuxBusChannelVolume[srcBus][srcChannel] = 0.0f;

                    const int32_t srcIdx{srcChannel + channelBase};
                    const int32_t dstIdx{srcChannel};
                    audio::SetSubMixMixVolume(subMix, receiverMix, 0.0f, srcIdx, dstIdx);
                }
            } else {
                audio::SubMixType* subMix{&m_SubMix[0]};
                audio::SubMixType* receiverMix{&m_AdditionalSubMix};

                const uint32_t channelCount{static_cast<uint32_t>(GetChannelCountMax())};
                ChannelIndex channelSetting[ChannelIndex_Count];
                InitializeChannelSetting(channelSetting);

                pEffect->GetChannelIndex(channelSetting, pEffect->GetChannelSettingCountMax());
                for (int srcChannel{0}; static_cast<uint32_t>(srcChannel) < channelCount;
                     ++srcChannel) {
                    bool isSameSetting{false};
                    for (int dstChannel{0}; dstChannel < pEffect->GetChannelSettingCountMax();
                         ++dstChannel) {
                        if (srcChannel == channelSetting[dstChannel])
                            isSameSetting = true;
                    }

                    if (isSameSetting)
                        continue;

                    const int32_t srcBus{bus};
                    const int32_t channelBase{(srcBus + 1) * static_cast<int32_t>(channelCount)};
                    m_AuxBusChannelVolume[srcBus][srcChannel] = 0.0f;

                    const int32_t srcIdx{srcChannel + channelBase};
                    const int32_t dstIdx{srcChannel};
                    audio::SetSubMixMixVolume(subMix, receiverMix, 0.0f, srcIdx, dstIdx);
                }
            }
        }

        pEffect->SetEffectInputOutput(m_AuxBusMixBufferIndices[bus], m_AuxBusMixBufferIndices[bus],
                                      GetChannelCountMax(), GetChannelCountMax());
    } else {
        pEffect->SetEffectInputOutput(m_AuxBusMixBufferIndicesForAdditionalEffect[bus],
                                      m_AuxBusMixBufferIndicesForAdditionalEffect[bus],
                                      WaveChannelMax, WaveChannelMax);
    }

    GetEffectList(bus, device, subMixIndex).push_back(*pEffect);
    return true;
}

bool HardwareManager::AppendEffect(AuxBus bus, EffectAux* pEffect, void* buffer, size_t bufferSize,
                                   OutputDevice device, int32_t subMixIndex) {
    if (!m_IsInitialized)
        return false;

    if (!pEffect->Initialize())
        return false;

    pEffect->SetEffectBuffer(buffer, bufferSize);
    const bool result{
        pEffect->AddEffect(&m_Config, m_AudioRendererParameter, &m_SubMix[subMixIndex]),
    };
    if (!result)
        return false;

    if (subMixIndex == 0) {
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
        if (m_IsPresetSubMixEnabled && m_IsUnusedEffectChannelMutingEnabled) {
            if (!m_IsAdditionalSubMixEnabled) {
                audio::SubMixType* subMix{&m_SubMix[0]};
                audio::FinalMixType* receiverMix{&m_FinalMix};

                const uint32_t channelCount{static_cast<uint32_t>(GetChannelCountMax())};
                ChannelIndex channelSetting[ChannelIndex_Count];
                InitializeChannelSetting(channelSetting);

                pEffect->GetChannelIndex(channelSetting, ChannelIndex_Count);
                for (int srcChannel{0}; static_cast<uint32_t>(srcChannel) < channelCount;
                     ++srcChannel) {
                    bool isSameSetting{false};
                    for (int dstChannel{0}; dstChannel < ChannelIndex_Count; ++dstChannel) {
                        if (srcChannel == channelSetting[dstChannel])
                            isSameSetting = true;
                    }
                    if (isSameSetting)
                        continue;

                    const int32_t srcBus{bus};
                    const int channelBase{static_cast<int>(channelCount * (srcBus + 1))};
                    m_AuxBusChannelVolume[srcBus][srcChannel] = 0.0f;

                    const int32_t srcIdx{srcChannel + channelBase};
                    const int32_t dstIdx{srcChannel};
                    audio::SetSubMixMixVolume(subMix, receiverMix, 0.0f, srcIdx, dstIdx);
                }
            } else {
                audio::SubMixType* subMix{&m_SubMix[0]};
                audio::SubMixType* receiverMix{&m_AdditionalSubMix};

                const uint32_t channelCount{static_cast<uint32_t>(GetChannelCountMax())};
                ChannelIndex channelSetting[ChannelIndex_Count];
                InitializeChannelSetting(channelSetting);

                pEffect->GetChannelIndex(channelSetting, ChannelIndex_Count);
                for (int srcChannel{0}; static_cast<uint32_t>(srcChannel) < channelCount;
                     ++srcChannel) {
                    bool isSameSetting{false};
                    for (int dstChannel{0}; dstChannel < ChannelIndex_Count; ++dstChannel) {
                        if (srcChannel == channelSetting[dstChannel])
                            isSameSetting = true;
                    }
                    if (isSameSetting)
                        continue;

                    const int32_t srcBus{bus};
                    const int32_t channelBase{(srcBus + 1) * static_cast<int32_t>(channelCount)};
                    m_AuxBusChannelVolume[srcBus][srcChannel] = 0.0f;

                    const int32_t srcIdx{srcChannel + channelBase};
                    const int32_t dstIdx{srcChannel};
                    audio::SetSubMixMixVolume(subMix, receiverMix, 0.0f, srcIdx, dstIdx);
                }
            }
        }
#endif

        pEffect->SetEffectInputOutput(m_AuxBusMixBufferIndices[bus], m_AuxBusMixBufferIndices[bus],
                                      GetChannelCountMax(), GetChannelCountMax());
    } else {
        pEffect->SetEffectInputOutput(m_AuxBusMixBufferIndicesForAdditionalEffect[bus],
                                      m_AuxBusMixBufferIndicesForAdditionalEffect[bus],
                                      WaveChannelMax, WaveChannelMax);
    }

    EffectAuxListScopedLock lock;
    GetEffectAuxList(bus, device, subMixIndex).push_back(*pEffect);
    return true;
}

bool HardwareManager::AppendEffectToFinalMix(EffectAux* pEffect, void* buffer, size_t bufferSize) {
    if (!m_IsInitialized)
        return false;

    if (!pEffect->Initialize())
        return false;

    pEffect->SetEffectBuffer(buffer, bufferSize);
    audio::AudioRendererConfig& config{GetAudioRendererConfig()};
    const bool result{pEffect->AddEffect(&config, m_AudioRendererParameter, &m_FinalMix)};
    if (!result)
        return false;

    pEffect->SetEffectInputOutput(m_SubMixChannelIndexSettings, m_SubMixChannelIndexSettings,
                                  GetChannelCountMax(), GetChannelCountMax());
    {
        EffectAuxListForFinalMixScopedLock lock;
        m_EffectAuxListForFinalMix.push_back(*pEffect);
    }
    return true;
}

bool HardwareManager::AppendEffectToAdditionalSubMix(EffectAux* pEffect, void* buffer,
                                                     size_t bufferSize) {
    if (!m_IsInitialized)
        return false;

    if (!pEffect->Initialize())
        return false;

    pEffect->SetEffectBuffer(buffer, bufferSize);
    audio::AudioRendererConfig& config{GetAudioRendererConfig()};
    const bool result{pEffect->AddEffect(&config, m_AudioRendererParameter, &m_AdditionalSubMix)};
    if (!result)
        return false;

    pEffect->SetEffectInputOutput(m_AdditionalMixChannelIndexSettings,
                                  m_AdditionalMixChannelIndexSettings, GetChannelCountMax(),
                                  GetChannelCountMax());
    {
        EffectAuxListForAdditionalSubMixScopedLock lock;
        m_EffectAuxListForAdditionalSubMix.push_back(*pEffect);
    }
    return true;
}

void HardwareManager::RemoveEffect(AuxBus bus, EffectBase* pEffect, OutputDevice device,
                                   int32_t subMixIndex) {
    for (auto itr{GetEffectList(bus, device, subMixIndex).begin()};
         itr != GetEffectList(bus, device, subMixIndex).end(); ++itr) {
        if (pEffect == &*itr) {
            itr->RemoveEffect(&m_Config, &m_SubMix[subMixIndex]);
            GetEffectList(bus, device, subMixIndex).erase(itr);
            break;
        }
    }
}

void HardwareManager::RemoveEffect(AuxBus bus, EffectAux* pEffect, OutputDevice device,
                                   int32_t subMixIndex) {
    EffectAuxListScopedLock lock;
    for (auto itr{GetEffectAuxList(bus, device, subMixIndex).begin()};
         itr != GetEffectAuxList(bus, device, subMixIndex).end(); ++itr) {
        if (pEffect == &*itr) {
            itr->RemoveEffect(&m_Config, &m_SubMix[subMixIndex]);
            itr->Finalize();
            GetEffectAuxList(bus, device, subMixIndex).erase(itr);
            break;
        }
    }
}

void HardwareManager::RemoveEffectFromFinalMix(EffectAux* pEffect) {
    EffectAuxListForFinalMixScopedLock lock;
    for (auto itr{GetEffectAuxListForFinalMix().begin()};
         itr != GetEffectAuxListForFinalMix().end(); ++itr) {
        if (pEffect == &*itr) {
            itr->RemoveEffect(&m_Config, &m_FinalMix);
            itr->Finalize();
            GetEffectAuxListForFinalMix().erase(itr);
            break;
        }
    }
}

void HardwareManager::RemoveEffectFromAdditionalSubMix(EffectAux* pEffect) {
    EffectAuxListForAdditionalSubMixScopedLock lock;
    for (auto itr{GetEffectAuxListForAdditionalSubMix().begin()};
         itr != GetEffectAuxListForAdditionalSubMix().end(); ++itr) {
        if (pEffect == &*itr) {
            itr->RemoveEffect(&m_Config, &m_AdditionalSubMix);
            itr->Finalize();
            GetEffectAuxListForAdditionalSubMix().erase(itr);
            break;
        }
    }
}

void HardwareManager::ClearEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex) {
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    if (m_IsUnusedEffectChannelMutingEnabled && subMixIndex == 0) {
        if (!m_IsPresetSubMixEnabled || !m_IsAdditionalSubMixEnabled)
#else
    if (subMixIndex == 0 && m_IsPresetSubMixEnabled && m_IsUnusedEffectChannelMutingEnabled) {
        if (!m_IsAdditionalSubMixEnabled)
#endif
        {
            audio::SubMixType* subMix{&m_SubMix[0]};
            audio::FinalMixType* receiverMix{&m_FinalMix};
            const uint32_t channelCount{IsStereoModeEnabled() ? WaveChannelMax : ChannelCountMax};
            for (int srcBus{0}; srcBus < BusCount; ++srcBus) {
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
                for (int32_t srcChannel{0}; static_cast<uint32_t>(srcChannel) != channelCount;
                     ++srcChannel)
#else
                for (int32_t srcChannel{0}; static_cast<uint32_t>(srcChannel) < channelCount;
                     ++srcChannel)
#endif
                {
                    m_AuxBusChannelVolume[srcBus][srcChannel] = 1.0f;
                    const int32_t srcIdx{static_cast<int32_t>(srcChannel + srcBus * channelCount)};
                    const int32_t dstIdx{srcChannel};
                    audio::SetSubMixMixVolume(subMix, receiverMix, 1.0f, srcIdx, dstIdx);
                }
            }
        } else {
            audio::SubMixType* subMix{&m_SubMix[0]};
            audio::SubMixType* receiverMix{&m_AdditionalSubMix};
            const uint32_t channelCount{IsStereoModeEnabled() ? WaveChannelMax : ChannelCountMax};
            for (int srcBus{0}; srcBus < BusCount; ++srcBus) {
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
                for (int32_t srcChannel{0}; static_cast<uint32_t>(srcChannel) != channelCount;
                     ++srcChannel)
#else
                for (int32_t srcChannel{0}; static_cast<uint32_t>(srcChannel) < channelCount;
                     ++srcChannel)
#endif
                {
                    m_AuxBusChannelVolume[srcBus][srcChannel] = 1.0f;
                    const int32_t srcIdx{static_cast<int32_t>(srcChannel + srcBus * channelCount)};
                    const int32_t dstIdx{srcChannel};
                    audio::SetSubMixMixVolume(subMix, receiverMix, 1.0f, srcIdx, dstIdx);
                }
            }
        }
    }

    if (!IsFinishedClearEffect(bus, device, subMixIndex)) {
        FinalizeEffect(bus, device, subMixIndex);
        FinalizeAuxEffect(bus, device, subMixIndex);
    }
}

void HardwareManager::ClearEffectFromFinalMix() {
    if (IsFinishedClearEffectFromFinalMix())
        return;

    FinalizeAuxEffectForFinalMix();
}

void HardwareManager::ClearEffectFromAdditionalSubMix() {
    if (IsFinishedClearEffectFromAdditionalSubMix())
        return;

    FinalizeAuxEffectForAdditionalSubMix();
}

bool HardwareManager::IsFinishedClearEffect(AuxBus bus, OutputDevice device,
                                            int32_t subMixIndex) const {
    const EffectList& effectList{GetEffectList(bus, device, subMixIndex)};
    EffectAuxListScopedLock lock;
    const EffectAuxList& effectAuxList{GetEffectAuxList(bus, device, subMixIndex)};
    if (effectList.empty()) {
        if (effectAuxList.empty())
            return true;
    }
    return false;
}

bool HardwareManager::IsFinishedClearEffectFromFinalMix() const {
    EffectAuxListForFinalMixScopedLock lock;
    return m_EffectAuxListForFinalMix.empty();
}

bool HardwareManager::IsFinishedClearEffectFromAdditionalSubMix() const {
    EffectAuxListForAdditionalSubMixScopedLock lock;
    return m_EffectAuxListForAdditionalSubMix.empty();
}

HardwareManager::EffectList& HardwareManager::GetEffectList(AuxBus bus, OutputDevice device,
                                                            int32_t subMixIndex) {
    return m_EffectList[device][bus][subMixIndex];
}

const HardwareManager::EffectList& HardwareManager::GetEffectList(AuxBus bus, OutputDevice device,
                                                                  int32_t subMixIndex) const {
    return m_EffectList[device][bus][subMixIndex];
}

HardwareManager::EffectAuxList& HardwareManager::GetEffectAuxList(AuxBus bus, OutputDevice device,
                                                                  int32_t subMixIndex) {
    return m_EffectAuxList[device][bus][subMixIndex];
}

const HardwareManager::EffectAuxList&
HardwareManager::GetEffectAuxList(AuxBus bus, OutputDevice device, int32_t subMixIndex) const {
    return m_EffectAuxList[device][bus][subMixIndex];
}

HardwareManager::EffectAuxList& HardwareManager::GetEffectAuxListForFinalMix() {
    return m_EffectAuxListForFinalMix;
}

const HardwareManager::EffectAuxList& HardwareManager::GetEffectAuxListForFinalMix() const {
    return m_EffectAuxListForFinalMix;
}

HardwareManager::EffectAuxList& HardwareManager::GetEffectAuxListForAdditionalSubMix() {
    return m_EffectAuxListForAdditionalSubMix;
}

const HardwareManager::EffectAuxList& HardwareManager::GetEffectAuxListForAdditionalSubMix() const {
    return m_EffectAuxListForAdditionalSubMix;
}
#endif

size_t HardwareManager::GetRequiredEffectAuxBufferSize(const EffectAux* pEffect) const {
    return pEffect->GetRequiredMemSize(m_AudioRendererParameter);
}

void HardwareManager::SetAuxBusVolume(AuxBus bus, float volume, int32_t fadeFrames,
                                      int32_t subMixIndex) {
    float clampedVolume{fnd::Clamp(volume, 0.0f, 128.0f)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    if (subMixIndex == SubMixMainBusIndex)
        m_AuxUserVolume[bus].SetTarget(clampedVolume, fadeFrames);
    else
        m_AuxUserVolumeForAdditionalEffect[bus].SetTarget(clampedVolume, fadeFrames);

    if (fadeFrames == 0)
        UpdateAuxBusMixVolume(bus, subMixIndex, false);
#else
    if (subMixIndex == SubMixMainBusIndex)
        m_SubMix[0].SetBusVolume(ConvertAuxBusIndexToSubMixBusIndex(bus), clampedVolume,
                                 fadeFrames);
    else
        m_SubMix[1].SetBusVolume(ConvertAuxBusIndexToSubMixBusIndex(bus), clampedVolume,
                                 fadeFrames);

    if (fadeFrames == 0)
        m_SubMix[subMixIndex].UpdateBusMixVolume(ConvertAuxBusIndexToSubMixBusIndex(bus));
#endif
}

float HardwareManager::GetAuxBusVolume(AuxBus bus, int32_t subMixIndex) const {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_UpdateHardwareManagerLock};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    if (subMixIndex == 0)
        return m_AuxUserVolume[bus].GetValue();

    return m_AuxUserVolumeForAdditionalEffect[bus].GetValue();
#else
    return m_SubMix[subMixIndex != 0].GetBusVolume(ConvertAuxBusIndexToSubMixBusIndex(bus));
#endif
}

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
void HardwareManager::SetMainBusChannelVolumeForAdditionalEffect(float volume,
                                                                 int32_t srcChannelIndex,
                                                                 int32_t destChannelIndex) {
    float clampedVolume{fnd::Clamp(volume, 0.0f, 128.0f)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_MainBusChannelVolumeForAdditionalEffect[srcChannelIndex][destChannelIndex] = clampedVolume;
    audio::SetSubMixMixVolume(&m_SubMix[1], &m_FinalMix, clampedVolume,
                              m_MainBusMixBufferIndicesForAdditionalEffect[srcChannelIndex],
                              m_SubMixChannelIndexSettings[destChannelIndex]);
#else
    m_SubMix[1].SetSendImpl(SubMixMainBusIndex, srcChannelIndex, SubMixMainBusIndex,
                            destChannelIndex, clampedVolume);
#endif
}

float HardwareManager::GetMainBusChannelVolumeForAdditionalEffect(int32_t srcChannelIndex,
                                                                  int32_t destChannelIndex) const {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    return m_MainBusChannelVolumeForAdditionalEffect[srcChannelIndex][destChannelIndex];
#else
    return m_SubMix[1].GetSendImpl(SubMixMainBusIndex, srcChannelIndex, SubMixMainBusIndex,
                                   destChannelIndex);
#endif
}

void HardwareManager::SetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus, float volume,
                                                                int32_t srcChannelIndex,
                                                                int32_t destChannelIndex) {
    float clampedVolume{fnd::Clamp(volume, 0.0f, 128.0f)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_AuxBusChannelVolumeForAdditionalEffect[bus][srcChannelIndex][destChannelIndex] =
        clampedVolume;
    UpdateAuxBusMixVolume(bus, 1, false);
#else
    m_SubMix[1].SetSendImpl(ConvertAuxBusIndexToSubMixBusIndex(bus), srcChannelIndex,
                            SubMixMainBusIndex, destChannelIndex, clampedVolume);
#endif
}

float HardwareManager::GetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus,
                                                                 int32_t srcChannelIndex,
                                                                 int32_t destChannelIndex) const {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    return m_AuxBusChannelVolumeForAdditionalEffect[bus][srcChannelIndex][destChannelIndex];
#else
    return m_SubMix[1].GetSendImpl(ConvertAuxBusIndexToSubMixBusIndex(bus), srcChannelIndex, 0,
                                   destChannelIndex);
#endif
}
#endif

void HardwareManager::SetBiquadFilterCallback(int32_t type, const BiquadFilterCallback* cb) {
    if (type <= BiquadFilterType_None)
        return;

    m_BiquadFilterCallbackTable[type] = cb;
}

void HardwareManager::FlushDataCache([[maybe_unused]] void* address,
                                     [[maybe_unused]] size_t length) {}
}  // namespace nn::atk::detail::driver
