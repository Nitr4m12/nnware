#include <nn/atk/atk_EffectAux.h>

#include <nn/audio.h>
#include <nn/util.h>

#include <nn/atk/atk_HardwareManager.h>
#include <nn/atk/atk_SoundSystem.h>

namespace nn::atk {

EffectAux::EffectAux() {
    ResetChannelIndex();
}

void EffectAux::ResetChannelIndex() {
    for (int i{0}; i < ChannelCountMax; ++i)
        m_ChannelSetting[i] = static_cast<ChannelIndex>(i);
}

EffectAux::~EffectAux() = default;

bool EffectAux::Initialize() {
    return true;
}

void EffectAux::Finalize() {}

void EffectAux::OnChangeOutputMode() {}

size_t EffectAux::GetRequiredMemSize(const audio::AudioRendererParameter& parameter) const {
    size_t bufferSize{
        audio::GetRequiredBufferSizeForAuxSendReturnBuffer(&parameter, m_AudioFrameCount,
                                                           m_ChannelCount),
    };
    return bufferSize * 3;
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
bool EffectAux::AddEffect(audio::AudioRendererConfig* pConfig,
                          const audio::AudioRendererParameter& parameter,
                          audio::FinalMixType* pFinalMix) {
    if (m_IsActive)
        return false;

    BufferSet bufferSet;
    size_t sendReturnBufferSize{
        audio::GetRequiredBufferSizeForAuxSendReturnBuffer(&parameter, m_AudioFrameCount,
                                                           m_ChannelCount),
    };

    SplitEffectBuffer(&bufferSet, m_EffectBuffer, sendReturnBufferSize);
    m_AuxReadBuffer = static_cast<int32_t*>(bufferSet.readBuffer);
    {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        detail::driver::HardwareManager::UpdateAudioRendererScopedLock lock;
#endif
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
        m_AudioRendererUpdateCountWhenAddedAux =
            detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount();
#endif
        nn::Result result;
        result = audio::AddAux(pConfig, &m_AuxType, pFinalMix, bufferSet.sendBuffer,
                               bufferSet.returnBuffer, sendReturnBufferSize);

        if (!result.IsSuccess())
            return false;
    }

    audio::SetAuxEnabled(&m_AuxType, m_IsEnabled);
    m_IsActive = true;
    return true;
}

void EffectAux::SplitEffectBuffer(BufferSet* pOutBufferSet, void* effectBuffer,
                                  size_t sendReturnBufferSize) {
    util::BytePtr bytePtr{effectBuffer};
    bytePtr.AlignUp(64);

    pOutBufferSet->sendBuffer = bytePtr.Get();
    bytePtr.Advance(sendReturnBufferSize).AlignUp(64);

    pOutBufferSet->returnBuffer = bytePtr.Get();
    bytePtr.Advance(sendReturnBufferSize).AlignUp(64);

    pOutBufferSet->readBuffer = bytePtr.Get();
}

bool EffectAux::AddEffect(audio::AudioRendererConfig* pConfig,
                          const audio::AudioRendererParameter& parameter,
                          audio::SubMixType* pSubMix) {
    if (m_IsActive)
        return false;

    BufferSet bufferSet;
    size_t sendReturnBufferSize{
        audio::GetRequiredBufferSizeForAuxSendReturnBuffer(&parameter, m_AudioFrameCount,
                                                           m_ChannelCount),
    };

    SplitEffectBuffer(&bufferSet, m_EffectBuffer, sendReturnBufferSize);
    m_AuxReadBuffer = static_cast<int32_t*>(bufferSet.readBuffer);
    {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        detail::driver::HardwareManager::UpdateAudioRendererScopedLock lock;
#endif
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
        m_AudioRendererUpdateCountWhenAddedAux =
            detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount();
#endif
        nn::Result result;
        result = audio::AddAux(pConfig, &m_AuxType, pSubMix, bufferSet.sendBuffer,
                               bufferSet.returnBuffer, sendReturnBufferSize);

        if (!result.IsSuccess())
            return false;
    }

    audio::SetAuxEnabled(&m_AuxType, m_IsEnabled);
    m_IsActive = true;
    return true;
}
#else
bool EffectAux::AddEffect(audio::AudioRendererConfig* pConfig,
                          const audio::AudioRendererParameter& parameter,
                          OutputMixer* pOutputMixer) {
    if (m_IsActive)
        return false;

    BufferSet bufferSet;
    size_t sendReturnBufferSize{
        audio::GetRequiredBufferSizeForAuxSendReturnBuffer(&parameter, m_AudioFrameCount,
                                                           m_ChannelCount),
    };

    SplitEffectBuffer(&bufferSet, m_EffectBuffer, sendReturnBufferSize);
    m_AuxReadBuffer = static_cast<int32_t*>(bufferSet.readBuffer);
    {
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
        m_AudioRendererUpdateCountWhenAddedAux =
            detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount();
#endif
        nn::Result result;
        switch (pOutputMixer->GetReceiverType()) {
        case OutputReceiver::ReceiverType::ReceiverType_SubMix:
            result = audio::AddAux(
                pConfig, &m_AuxType, static_cast<SubMix*>(pOutputMixer)->GetAudioSubMixInstance(),
                bufferSet.sendBuffer, bufferSet.returnBuffer, sendReturnBufferSize);
            break;
        case OutputReceiver::ReceiverType::ReceiverType_FinalMix:
            result =
                audio::AddAux(pConfig, &m_AuxType,
                              static_cast<FinalMix*>(pOutputMixer)->GetAudioFinalMixInstance(),
                              bufferSet.sendBuffer, bufferSet.returnBuffer, sendReturnBufferSize);
            break;
        default:
            NN_UNEXPECTED_DEFAULT;
        }

        if (!result.IsSuccess())
            return false;
    }

    audio::SetAuxEnabled(&m_AuxType, m_IsEnabled);
    m_IsActive = true;
    return true;
}

void EffectAux::SplitEffectBuffer(BufferSet* pOutBufferSet, void* effectBuffer,
                                  size_t sendReturnBufferSize) {
    util::BytePtr bytePtr{effectBuffer};
    bytePtr.AlignUp(64);

    pOutBufferSet->sendBuffer = bytePtr.Get();
    bytePtr.Advance(sendReturnBufferSize).AlignUp(64);

    pOutBufferSet->returnBuffer = bytePtr.Get();
    bytePtr.Advance(sendReturnBufferSize).AlignUp(64);

    pOutBufferSet->readBuffer = bytePtr.Get();
}
#endif

void EffectAux::SetEffectInputOutput(const int8_t* input, [[maybe_unused]] const int8_t* output,
                                     [[maybe_unused]] int32_t inputCount,
                                     [[maybe_unused]] int32_t outputCount) {
    int8_t channelBus[ChannelCountMax];
    for (int i{0}; i < m_ChannelCount; ++i)
        channelBus[i] = input[m_ChannelSetting[i]];

    audio::SetAuxInputOutput(&m_AuxType, channelBus, channelBus, m_ChannelCount);
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void EffectAux::RemoveEffect(audio::AudioRendererConfig* pConfig, audio::FinalMixType* pFinalMix) {
    if (!m_IsActive)
        return;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    detail::driver::HardwareManager::UpdateAudioRendererScopedLock lock;
#endif

    audio::RemoveAux(pConfig, &m_AuxType, pFinalMix);

    m_IsActive = false;
}

void EffectAux::RemoveEffect(audio::AudioRendererConfig* pConfig, audio::SubMixType* pSubMix) {
    if (!m_IsActive)
        return;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    detail::driver::HardwareManager::UpdateAudioRendererScopedLock lock;
#endif

    audio::RemoveAux(pConfig, &m_AuxType, pSubMix);

    m_IsActive = false;
}
#else
void EffectAux::RemoveEffect(audio::AudioRendererConfig* pConfig, OutputMixer* pOutputMixer) {
    if (!m_IsActive)
        return;

    switch (pOutputMixer->GetReceiverType()) {
    case OutputReceiver::ReceiverType::ReceiverType_SubMix:
        audio::RemoveAux(pConfig, &m_AuxType,
                         static_cast<SubMix*>(pOutputMixer)->GetAudioSubMixInstance());
        break;
    case OutputReceiver::ReceiverType::ReceiverType_FinalMix:
        audio::RemoveAux(pConfig, &m_AuxType,
                         static_cast<FinalMix*>(pOutputMixer)->GetAudioFinalMixInstance());
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

    m_IsActive = false;
}
#endif

bool EffectAux::SetChannelCount(int32_t channelCount) {
    ResetChannelIndex();
    return SetChannelIndex(m_ChannelSetting, channelCount);
}

bool EffectAux::SetChannelIndex(const ChannelIndex* pChannel, int32_t channelCount) {
    if (m_IsActive)
        return false;

    /// XXX: There's some sort of loop here according to DWARF
    // for (int i {0};;)
    // for (int j{0};;)

    m_ChannelCount = channelCount;
    for (int i{0}; i < channelCount; ++i)
        m_ChannelSetting[i] = pChannel[i];

    return true;
}

int32_t EffectAux::GetChannelCount() const {
    return m_ChannelCount;
}

void EffectAux::GetChannelIndex(ChannelIndex* pChannel,
                                [[maybe_unused]] int32_t channelCount) const {
    for (int i{0}; i < m_ChannelCount; ++i)
        pChannel[i] = m_ChannelSetting[i];
}

bool EffectAux::SetAudioFrameCount(int32_t audioFrameCount) {
    if (m_IsActive)
        return false;

    m_AudioFrameCount = audioFrameCount;
    return true;
}

int32_t EffectAux::GetAudioFrameCount() const {
    return m_AudioFrameCount;
}

bool EffectAux::IsRemovable() const {
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    if (!m_IsActive)
        return false;
#endif

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    if (m_AudioRendererUpdateCountWhenAddedAux >=
        detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount())
        return false;
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    detail::driver::HardwareManager::UpdateAudioRendererScopedLock lock;
#endif

    if (!audio::IsAuxRemovable(&m_AuxType))
        return false;

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    return true;
#else
    return m_AudioRendererUpdateCountWhenAddedAux <
           detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount();
#endif
}

bool EffectAux::IsClearable() {
    return IsRemovable();
}

bool EffectAux::IsEnabled() const {
    return m_IsEnabled;
}

void EffectAux::SetEnabled(bool isEnabled) {
    m_IsEnabled = isEnabled;

    if (m_IsActive) {
        detail::driver::HardwareManager::UpdateAudioRendererScopedLock lock;
        audio::SetAuxEnabled(&m_AuxType, isEnabled);
    }
}

void EffectAux::SetEffectBuffer(void* effectBuffer, size_t effectBufferSize) {
    m_EffectBuffer = effectBuffer;
    m_EffectBufferSize = effectBufferSize;
}

void EffectAux::Update() {
    if (m_IsActive) {
        int32_t sampleCount{audio::GetAuxSampleCount(&m_AuxType)};

        UpdateSamplesArg arg;
        arg.sampleCountPerAudioFrame = sampleCount / (m_AudioFrameCount * m_ChannelCount);
        arg.sampleRate = audio::GetAuxSampleRate(&m_AuxType);
        arg.audioFrameCount = m_AudioFrameCount;
        arg.channelCount = m_ChannelCount;
        arg.outputMode = SoundSystem::GetOutputMode(OutputDevice_Main);

        int readSampleCount{audio::ReadAuxSendBuffer(&m_AuxType, m_AuxReadBuffer, sampleCount)};
        arg.readSampleCount = readSampleCount;

        UpdateSamples(m_AuxReadBuffer, arg);

        audio::WriteAuxReturnBuffer(&m_AuxType, m_AuxReadBuffer, readSampleCount);
    }
}

}  // namespace nn::atk
