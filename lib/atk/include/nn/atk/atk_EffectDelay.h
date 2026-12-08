#pragma once

#include <atomic>

#include <nn/nn_TimeSpan.h>

#include <nn/atk/atk_EffectBase.h>

namespace nn::atk {

class EffectDelay : public EffectBase {
public:
    static const int32_t ChannelSettingCountMax{ChannelIndex_Count};
    static const float InGainMin;
    static const float InGainMax;
    static const float FeedbackGainMin;
    static const float FeedbackGainMax;
    static const float DryGainMin;
    static const float DryGainMax;
    static const float LowPassAmountMin;
    static const float LowPassAmountMax;
    static const float ChannelSpreadMin;
    static const float ChannelSpreadMax;

    static const uint64_t DefaultDelayTimeMaxMilliSeconds{2000};
    static const uint64_t DefaultDelayTimeMilliSeconds{160};
    static const float DefaultInGain;
    static const float DefaultFeedbackGain;
    static const float DefaultDryGain;
    static const float DefaultLowPassAmount;
    static const float DefaultChannelSpread;

    class DelayParam {
    public:
        DelayParam();

        TimeSpan GetDelayTimeMax() const { return m_DelayTimeMax; }
        void SetDelayTimeMax(TimeSpan delayTimeMax) { m_DelayTimeMax = delayTimeMax; }

        TimeSpan GetDelayTime() const { return m_DelayTime; }
        void SetDelayTime(TimeSpan delayTime) { m_DelayTime = delayTime; }

        float GetInGain() const { return m_InGain; }
        void SetInGain(float inGain) { m_InGain = inGain; }

        float GetFeedbackGain() const { return m_FeedbackGain; }
        void SetFeedbackGain(float feedbackGain) { m_FeedbackGain = feedbackGain; }

        float GetDryGain() const { return m_DryGain; }
        void SetDryGain(float dryGain) { m_DryGain = dryGain; }

        float GetLowPassAmount() const { return m_LowPassAmount; }
        void SetLowPassAmount(float lowPassAmount) { m_LowPassAmount = lowPassAmount; }

        float GetChannelSpread() const { return m_ChannelSpread; }
        void SetChannelSpread(float channelSpread) { m_ChannelSpread = channelSpread; }

        bool IsEnabled() const { return m_IsEnabled; }
        void SetEnabled(bool isEnabled) { m_IsEnabled = isEnabled; }

    private:
        TimeSpan m_DelayTimeMax{TimeSpan::FromMilliSeconds(DefaultDelayTimeMaxMilliSeconds)};
        TimeSpan m_DelayTime{TimeSpan::FromMilliSeconds(DefaultDelayTimeMilliSeconds)};
        float m_InGain{DefaultInGain};
        float m_FeedbackGain{DefaultFeedbackGain};
        float m_DryGain{DefaultDryGain};
        float m_LowPassAmount{DefaultLowPassAmount};
        float m_ChannelSpread{DefaultChannelSpread};
        bool m_IsEnabled{false};
    };
    static_assert(sizeof(DelayParam) == 0x28);

    EffectDelay();
    ~EffectDelay() override;

    size_t GetRequiredMemSize() const override;

    TimeSpan GetDefaultDelayTimeMax();
    TimeSpan GetDefaultDelayTime();

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    bool AddEffect(audio::AudioRendererConfig* pConfig, audio::FinalMixType* pFinalMix) override;
    bool AddEffect(audio::AudioRendererConfig* pConfig, audio::SubMixType* pSubMix) override;
#else
    bool AddEffect(audio::AudioRendererConfig* pConfig, OutputMixer* pOutputMixer) override;
#endif

    void SetEffectInputOutput(const int8_t* input, const int8_t* output, int32_t inputCount,
                              int32_t outputCount) override;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    void RemoveEffect(audio::AudioRendererConfig* pConfig, audio::FinalMixType* pFinalMix) override;
    void RemoveEffect(audio::AudioRendererConfig* pConfig, audio::SubMixType* pSubMix) override;
#else
    void RemoveEffect(audio::AudioRendererConfig* pConfig, OutputMixer* pOutputMixer) override;
#endif

    bool IsRemovable() const override;
    bool IsClearable();

    int32_t GetChannelSettingCountMax() const override { return ChannelSettingCountMax; }

    bool SetChannelMode(ChannelMode mode);
    ChannelMode GetChannelMode() const;

    bool SetChannelIndex(const ChannelIndex* channelIndex, ChannelMode mode);
    void GetChannelIndex(ChannelIndex* pChannel, int32_t channelCount) const override;
    void ResetChannelIndex();

    TimeSpan GetDelayTimeMax() const;
    bool SetDelayTimeMax(TimeSpan delayTimeMax);

    TimeSpan GetDelayTime() const;
    void SetDelayTime(TimeSpan delayTime);

    float GetInGain() const;
    void SetInGain(float gain);

    float GetFeedbackGain() const;
    void SetFeedbackGain(float gain);

    float GetDryGain() const;
    void SetDryGain(float gain);

    float GetLowPassAmount() const;
    void SetLowPassAmount(float lowPassAmount);

    float GetChannelSpread() const;
    void SetChannelSpread(float spread);

    bool IsEnabled() const;
    void SetEnabled(bool isEnabled);

private:
    DelayParam m_DelayParam;
    std::atomic_uint64_t m_RendererUpdateCount{0};
    audio::DelayType m_DelayType;
    ChannelMode m_ChannelMode{ChannelMode_4Ch};
    ChannelIndex m_ChannelIndex[ChannelSettingCountMax];
};

}  // namespace nn::atk
