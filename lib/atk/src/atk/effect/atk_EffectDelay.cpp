#include <nn/atk/atk_EffectDelay.h>

#include <nn/atk/atk_HardwareManager.h>
#include <nn/atk/fnd/basis/atkfnd_Inlines.h>

namespace nn::atk {

const float EffectDelay::InGainMin{0.0f};
const float EffectDelay::InGainMax{1.0f};
const float EffectDelay::FeedbackGainMin{0.0f};
const float EffectDelay::FeedbackGainMax{1.0f};
const float EffectDelay::DryGainMin{0.0f};
const float EffectDelay::DryGainMax{1.0f};
const float EffectDelay::LowPassAmountMin{0.0f};
const float EffectDelay::LowPassAmountMax{1.0f};
const float EffectDelay::ChannelSpreadMin{0.0f};
const float EffectDelay::ChannelSpreadMax{1.0f};

const float EffectDelay::DefaultInGain{0.5f};
const float EffectDelay::DefaultFeedbackGain{0.4f};
const float EffectDelay::DefaultDryGain{0.5f};
const float EffectDelay::DefaultLowPassAmount{0.8f};
const float EffectDelay::DefaultChannelSpread{0.3f};

EffectDelay::EffectDelay() {
    ResetChannelIndex();
}

EffectDelay::~EffectDelay() = default;

size_t EffectDelay::GetRequiredMemSize() const {
    int32_t channelCount;
    switch (m_ChannelMode) {
    case ChannelMode_1Ch:
        channelCount = 1;
        break;
    case ChannelMode_2Ch:
        channelCount = 2;
        break;
    case ChannelMode_4Ch:
        channelCount = 4;
        break;
    case ChannelMode_6Ch:
        channelCount = 6;
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

    int32_t sampleRate;
    switch (m_SampleRate) {
    case SampleRate_32000:
        sampleRate = 32000;
        break;
    case SampleRate_48000:
        sampleRate = 48000;
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

    return audio::GetRequiredBufferSizeForDelay(m_DelayParam.GetDelayTimeMax(), sampleRate,
                                                channelCount);
}

TimeSpan EffectDelay::GetDefaultDelayTimeMax() {
    return TimeSpan::FromMilliSeconds(DefaultDelayTimeMaxMilliSeconds);
}

TimeSpan EffectDelay::GetDefaultDelayTime() {
    return TimeSpan::FromMilliSeconds(DefaultDelayTimeMilliSeconds);
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
bool EffectDelay::AddEffect(audio::AudioRendererConfig* pConfig, audio::FinalMixType* pFinalMix) {
    if (m_IsActive)
        return false;

    int32_t channelCount;
    switch (m_ChannelMode) {
    case ChannelMode_1Ch:
        channelCount = 1;
        break;
    case ChannelMode_2Ch:
        channelCount = 2;
        break;
    case ChannelMode_4Ch:
        channelCount = 4;
        break;
    case ChannelMode_6Ch:
        channelCount = 6;
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

    switch (m_SampleRate) {
    case SampleRate_32000:
    case SampleRate_48000:
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    m_RendererUpdateCount =
        detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount();
#endif
    Result result{
        audio::AddDelay(pConfig, &m_DelayType, m_EffectBuffer, m_EffectBufferSize, pFinalMix,
                        m_DelayParam.GetDelayTimeMax(), channelCount),
    };
    if (result.IsFailure())
        return false;

    m_IsActive = true;
    audio::SetDelayTime(&m_DelayType, m_DelayParam.GetDelayTime());
    audio::SetDelayInGain(&m_DelayType, m_DelayParam.GetInGain());
    audio::SetDelayFeedbackGain(&m_DelayType, m_DelayParam.GetFeedbackGain());
    audio::SetDelayDryGain(&m_DelayType, m_DelayParam.GetDryGain());
    audio::SetDelayLowPassAmount(&m_DelayType, m_DelayParam.GetLowPassAmount());
    audio::SetDelayChannelSpread(&m_DelayType, m_DelayParam.GetChannelSpread());
    audio::SetDelayEnabled(&m_DelayType, m_DelayParam.IsEnabled());
    return true;
}

bool EffectDelay::AddEffect(audio::AudioRendererConfig* pConfig, audio::SubMixType* pSubMix) {
    if (m_IsActive)
        return false;

    int32_t channelCount;
    switch (m_ChannelMode) {
    case ChannelMode_1Ch:
        channelCount = 1;
        break;
    case ChannelMode_2Ch:
        channelCount = 2;
        break;
    case ChannelMode_4Ch:
        channelCount = 4;
        break;
    case ChannelMode_6Ch:
        channelCount = 6;
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

    switch (m_SampleRate) {
    case SampleRate_32000:
    case SampleRate_48000:
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    m_RendererUpdateCount =
        detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount();
#endif
    Result result{
        audio::AddDelay(pConfig, &m_DelayType, m_EffectBuffer, m_EffectBufferSize, pSubMix,
                        m_DelayParam.GetDelayTimeMax(), channelCount),
    };
    if (result.IsFailure())
        return false;

    m_IsActive = true;
    audio::SetDelayTime(&m_DelayType, m_DelayParam.GetDelayTime());
    audio::SetDelayInGain(&m_DelayType, m_DelayParam.GetInGain());
    audio::SetDelayFeedbackGain(&m_DelayType, m_DelayParam.GetFeedbackGain());
    audio::SetDelayDryGain(&m_DelayType, m_DelayParam.GetDryGain());
    audio::SetDelayLowPassAmount(&m_DelayType, m_DelayParam.GetLowPassAmount());
    audio::SetDelayChannelSpread(&m_DelayType, m_DelayParam.GetChannelSpread());
    audio::SetDelayEnabled(&m_DelayType, m_DelayParam.IsEnabled());
    return true;
}
#else
// bool EffectDelay::AddEffect(audio::AudioRendererConfig* pConfig, OutputMixer* pOutputMixer)
#endif

void EffectDelay::SetEffectInputOutput(const int8_t* input, [[maybe_unused]] const int8_t* output,
                                       [[maybe_unused]] int32_t inputCount,
                                       [[maybe_unused]] int32_t outputCount) {
    int32_t channelCount;
    switch (m_ChannelMode) {
    case ChannelMode_1Ch:
        channelCount = 1;
        break;
    case ChannelMode_2Ch:
        channelCount = 2;
        break;
    case ChannelMode_4Ch:
        channelCount = 4;
        break;
    case ChannelMode_6Ch:
        channelCount = 6;
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

    int8_t inputOutputChannel[ChannelIndex_Count];
    for (int ch{0}; ch < channelCount; ++ch)
        inputOutputChannel[ch] = input[m_ChannelIndex[ch]];

    audio::SetDelayInputOutput(&m_DelayType, inputOutputChannel, inputOutputChannel, channelCount);
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void EffectDelay::RemoveEffect(audio::AudioRendererConfig* pConfig,
                               audio::FinalMixType* pFinalMix) {
    if (!m_IsActive)
        return;

    audio::RemoveDelay(pConfig, &m_DelayType, pFinalMix);
    m_IsActive = false;
}

void EffectDelay::RemoveEffect(audio::AudioRendererConfig* pConfig, audio::SubMixType* pSubMix) {
    if (!m_IsActive)
        return;

    audio::RemoveDelay(pConfig, &m_DelayType, pSubMix);
    m_IsActive = false;
}
#else
// void EffectDelay::RemoveEffect(audio::AudioRendererConfig* pConfig, OutputMixer* pOutputMixer)
#endif

bool EffectDelay::IsRemovable() const {
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    if (m_RendererUpdateCount >=
        detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount())
        return false;
#endif

    if (!audio::IsDelayRemovable(&m_DelayType))
        return false;

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    return true;
#else
    return m_RendererUpdateCount <
           detail::driver::HardwareManager::GetInstance().GetAudioRendererUpdateCount();
#endif
}

bool EffectDelay::IsClearable() {
    return IsRemovable();
}

EffectBase::ChannelMode EffectDelay::GetChannelMode() const {
    return m_ChannelMode;
}

bool EffectDelay::SetChannelMode(ChannelMode mode) {
    ChannelIndex inputChannelIndex[ChannelIndex_Count];
    for (int ch{0}; ch < ChannelIndex_Count; ++ch)
        inputChannelIndex[ch] = static_cast<ChannelIndex>(ch);

    return SetChannelIndex(inputChannelIndex, mode);
}

bool EffectDelay::SetChannelIndex(const ChannelIndex* channelIndex, ChannelMode mode) {
    int32_t channelCount{ConvertChannelModeToInt(mode)};
    if (m_IsActive)
        return false;

    switch (mode) {
    case ChannelMode_1Ch:
    case ChannelMode_2Ch:
    case ChannelMode_4Ch:
    case ChannelMode_6Ch:
        break;
    default:
        return false;
    }

    m_ChannelMode = mode;
    for (int ch{0}; ch < channelCount; ++ch)
        m_ChannelIndex[ch] = channelIndex[ch];
    return true;
}

void EffectDelay::GetChannelIndex(ChannelIndex* pChannel,
                                  [[maybe_unused]] int32_t channelCount) const {
    int32_t outputChannelCount;
    switch (m_ChannelMode) {
    case ChannelMode_1Ch:
        outputChannelCount = 1;
        break;
    case ChannelMode_2Ch:
        outputChannelCount = 2;
        break;
    case ChannelMode_4Ch:
        outputChannelCount = 4;
        break;
    case ChannelMode_6Ch:
        outputChannelCount = 6;
        break;
    default:
        NN_UNEXPECTED_DEFAULT;
    }

    for (int ch{0}; ch < outputChannelCount; ++ch)
        pChannel[ch] = m_ChannelIndex[ch];
}

void EffectDelay::ResetChannelIndex() {
    for (int ch{0}; ch < ChannelSettingCountMax; ++ch)
        m_ChannelIndex[ch] = static_cast<ChannelIndex>(ch);
}

TimeSpan EffectDelay::GetDelayTimeMax() const {
    return m_DelayParam.GetDelayTimeMax();
}

bool EffectDelay::SetDelayTimeMax(TimeSpan delayTimeMax) {
    if (m_IsActive)
        return false;

    m_DelayParam.SetDelayTimeMax(delayTimeMax);
    return true;
}

TimeSpan EffectDelay::GetDelayTime() const {
    return m_DelayParam.GetDelayTime();
}

void EffectDelay::SetDelayTime(TimeSpan delayTime) {
    m_DelayParam.SetDelayTime(detail::fnd::Clamp(delayTime, TimeSpan::FromNanoSeconds(0),
                                                 m_DelayParam.GetDelayTimeMax()));
    if (!m_IsActive)
        return;

    audio::SetDelayTime(&m_DelayType, m_DelayParam.GetDelayTime());
}

float EffectDelay::GetInGain() const {
    return m_DelayParam.GetInGain();
}

void EffectDelay::SetInGain(float gain) {
    m_DelayParam.SetInGain(detail::fnd::Clamp(gain, InGainMin, InGainMax));
    if (!m_IsActive)
        return;

    audio::SetDelayInGain(&m_DelayType, m_DelayParam.GetInGain());
}

float EffectDelay::GetFeedbackGain() const {
    return m_DelayParam.GetFeedbackGain();
}

void EffectDelay::SetFeedbackGain(float gain) {
    m_DelayParam.SetFeedbackGain(detail::fnd::Clamp(gain, FeedbackGainMin, FeedbackGainMax));
    if (!m_IsActive)
        return;

    audio::SetDelayFeedbackGain(&m_DelayType, m_DelayParam.GetFeedbackGain());
}

float EffectDelay::GetDryGain() const {
    return m_DelayParam.GetDryGain();
}

void EffectDelay::SetDryGain(float gain) {
    m_DelayParam.SetDryGain(detail::fnd::Clamp(gain, DryGainMin, DryGainMax));
    if (!m_IsActive)
        return;

    audio::SetDelayDryGain(&m_DelayType, m_DelayParam.GetDryGain());
}

float EffectDelay::GetLowPassAmount() const {
    return m_DelayParam.GetLowPassAmount();
}

void EffectDelay::SetLowPassAmount(float lowPassAmount) {
    m_DelayParam.SetLowPassAmount(
        detail::fnd::Clamp(lowPassAmount, LowPassAmountMin, LowPassAmountMax));
    if (!m_IsActive)
        return;

    audio::SetDelayLowPassAmount(&m_DelayType, m_DelayParam.GetLowPassAmount());
}

float EffectDelay::GetChannelSpread() const {
    return m_DelayParam.GetChannelSpread();
}

void EffectDelay::SetChannelSpread(float spread) {
    m_DelayParam.SetChannelSpread(detail::fnd::Clamp(spread, ChannelSpreadMin, ChannelSpreadMax));
    if (!m_IsActive)
        return;

    audio::SetDelayChannelSpread(&m_DelayType, m_DelayParam.GetChannelSpread());
}

bool EffectDelay::IsEnabled() const {
    return m_DelayParam.IsEnabled();
}

void EffectDelay::SetEnabled(bool isEnabled) {
    m_DelayParam.SetEnabled(isEnabled);
    if (!m_IsActive)
        return;

    detail::driver::HardwareManager::UpdateAudioRendererScopedLock lock;
    audio::SetDelayEnabled(&m_DelayType, m_DelayParam.IsEnabled());
}

EffectDelay::DelayParam::DelayParam() = default;

}  // namespace nn::atk
