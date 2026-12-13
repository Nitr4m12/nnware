#pragma once

#include <atomic>

#include <nn/os.h>

#include <nn/audio.h>
#include <nn/audio/audio_MemoryPoolTypes.h>
#include <nn/audio/audio_SinkTypes.h>

#include <nn/atk/atk_BiquadFilterCallback.h>
#include <nn/atk/atk_DeviceOutRecorder.h>
#include <nn/atk/atk_FinalMix.h>
#include <nn/atk/atk_LowLevelVoice.h>
#include <nn/atk/atk_SubMix.h>
#include <nn/atk/atk_Util.h>

namespace nn::atk::detail::driver {

class HardwareManager : public Util::Singleton<HardwareManager> {
public:
    class HardwareManagerParameter {
    public:
        HardwareManagerParameter() = default;

        int32_t GetRendererSampleRate() const { return m_RendererSampleRate; }
        void SetRendererSampleRate(int32_t rendererSampleRate) {
            m_RendererSampleRate = rendererSampleRate;
        }

        int32_t GetUserEffectCount() const { return m_UserEffectCount; }
        void SetUserEffectCount(int32_t userEffectCount) { m_UserEffectCount = userEffectCount; }

        bool IsProfilerEnabled() const { return m_IsProfilerEnabled; }
        void SetProfilerEnabled(bool isProfilerEnabled) { m_IsProfilerEnabled = isProfilerEnabled; }

        int32_t GetVoiceCount() const { return m_VoiceCount; }
        void SetVoiceCount(int32_t voiceCount) { m_VoiceCount = voiceCount; }

        bool IsAdditionalEffectBusEnabled() const { return m_IsAdditionalEffectBusEnabled; }
        void SetAdditionalEffectBusEnabled(bool isAdditionalEffectBusEnabled) {
            m_IsAdditionalEffectBusEnabled = isAdditionalEffectBusEnabled;
        }

        bool IsAdditionalSubMixEnabled() const { return m_IsAdditionalSubMixEnabled; }
        void SetAdditionalSubMixEnabled(bool isAdditionalSubMixEnabled) {
            m_IsAdditionalSubMixEnabled = isAdditionalSubMixEnabled;
        }

        bool IsEffectEnabled() const { return m_IsEffectEnabled; }
        void SetEffectEnabled(bool isEffectEnabled) { m_IsEffectEnabled = isEffectEnabled; }

        bool IsRecordingEnabled() const { return m_IsRecordingEnabled; }
        void SetRecordingEnabled(bool isRecordingEnabled) {
            m_IsRecordingEnabled = isRecordingEnabled;
        }

        int32_t GetRecordingAudioFrameCount() const { return m_RecordingAudioFrameCount; }
        void SetRecordingAudioFrameCount(int32_t recordingAudioFrameCount) {
            m_RecordingAudioFrameCount = recordingAudioFrameCount;
        }

        bool IsUserCircularBufferSinkEnabled() const { return m_IsUserCircularBufferSinkEnabled; }
        void SetUserCircularBufferSinkEnabled(bool isUserCircularBufferSinkEnabled) {
            m_IsUserCircularBufferSinkEnabled = isUserCircularBufferSinkEnabled;
        }

        bool IsPresetSubMixEnabled() const { return m_IsPresetSubMixEnabled; }
        void SetPresetSubMixEnabled(bool isPresetSubMixEnabled) {
            m_IsPresetSubMixEnabled = isPresetSubMixEnabled;
        }

        bool IsStereoModeEnabled() const { return m_IsStereoModeEnabled; }
        void SetStereoModeEnabled(bool isStereoModeEnabled) {
            m_IsStereoModeEnabled = isStereoModeEnabled;
        }

        bool IsSoundThreadEnabled() const { return m_IsSoundThreadEnabled; }
        void SetSoundThreadEnabled(bool isSoundThreadEnabled) {
            m_IsSoundThreadEnabled = isSoundThreadEnabled;
        }

        bool IsVoiceDropEnabled() const { return m_IsVoiceDropEnabled; }
        void SetVoiceDropEnabled(bool isVoiceDropEnabled) {
            m_IsVoiceDropEnabled = isVoiceDropEnabled;
        }

        bool IsCompatibleDownMixSettingEnabled() const {
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
            return false;
#else
            return m_IsCompatibleDownMixSettingEnabled;
#endif
        }
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
        void SetCompatibleDownMixSettingEnabled(bool isCompatibleDownMixSettingEnabled) {
            m_IsCompatibleDownMixSettingEnabled = isCompatibleDownMixSettingEnabled;
        }
#endif

        bool IsPreviousSdkVersionLowPassFilterCompatible() const {
            return m_IsPreviousSdkVersionLowPassFilterCompatible;
        }
        void SetPreviousSdkVersionLowPassFilterCompatible(
            bool isPreviousSdkVersionLowPassFilterCompatible) {
            m_IsPreviousSdkVersionLowPassFilterCompatible =
                isPreviousSdkVersionLowPassFilterCompatible;
        }

        bool IsUnusedEffectChannelMutingEnabled() const {
            return m_IsUnusedEffectChannelMutingEnabled;
        }
        void SetUnusedEffectChannelMutingEnabled(bool isUnusedEffectChannelMutingEnabled) {
            m_IsUnusedEffectChannelMutingEnabled = isUnusedEffectChannelMutingEnabled;
        }

        bool IsCompatibleBusVolumeEnabled() const { return m_IsCompatibleBusVolumeEnabled; }
        void SetCompatibleBusVolumeEnabled(bool isCompatibleBusVolumeEnabled) {
            m_IsCompatibleBusVolumeEnabled = isCompatibleBusVolumeEnabled;
        }

        bool IsUserThreadRenderingEnabled() const {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
            return false;
#else
            return m_IsUserThreadRenderingEnabled;
#endif
        }

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
        void SetUserThreadRenderingEnabled(bool isUserThreadRenderingEnabled) {
            m_IsUserThreadRenderingEnabled = isUserThreadRenderingEnabled;
        }
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        int32_t IsCustomSubMixEnabled() const { return m_IsCustomSubMixEnabled; }

        int32_t GetSubMixCount() const { return m_SubMixCount; }
        int32_t GetMixBufferCount() const { return m_MixBufferCount; }

        void SetSubMixParameter(bool isStereoModeEnabled, bool isEffectEnabled,
                                bool isSubMixEnabled, bool isAdditionalEffectBusEnabled,
                                bool isAdditionalSubMixEnabled, bool isCustomSubMixEnabled,
                                int32_t customSubMixCount, int32_t customMixTotalChannelCount);

        bool IsMemoryPoolAttachCheckEnabled() const { return m_IsMemoryPoolAttachCheckEnabled; }
        void SetMemoryPoolAttachCheckEnabled(bool isMemoryPoolAttachCheckEnabled) {
            m_IsMemoryPoolAttachCheckEnabled = isMemoryPoolAttachCheckEnabled;
        }
#endif

    private:
        int32_t m_RendererSampleRate{DefaultRendererSampleRate};
        int32_t m_UserEffectCount{DefaultRendererUserEffectCount};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        bool m_IsProfilerEnabled{false};
        int32_t m_VoiceCount{DefaultRendererVoiceCountMax};
        bool m_IsAdditionalEffectBusEnabled{false};
        bool m_IsAdditionalSubMixEnabled{false};
        bool m_IsEffectEnabled{true};
        bool m_IsRecordingEnabled{false};
        int32_t m_RecordingAudioFrameCount{DefaultRecordingAudioFrameCount};
#else
        int32_t m_VoiceCount{DefaultRendererVoiceCountMax};
        int32_t m_RecordingAudioFrameCount{DefaultRecordingAudioFrameCount};
        int32_t m_SubMixCount{DefaultRendererSubMixCount};
        int32_t m_MixBufferCount{DefaultRendererMixBufferCount};
        bool m_IsProfilerEnabled{false};
        bool m_IsAdditionalEffectBusEnabled{false};
        bool m_IsAdditionalSubMixEnabled{false};
        bool m_IsEffectEnabled{true};
        bool m_IsRecordingEnabled{false};
#endif
        bool m_IsUserCircularBufferSinkEnabled{false};
        bool m_IsPresetSubMixEnabled{true};
        bool m_IsStereoModeEnabled{false};
        bool m_IsSoundThreadEnabled{true};
        bool m_IsVoiceDropEnabled{false};
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
        bool m_IsCompatibleDownMixSettingEnabled{false};
#endif
        bool m_IsPreviousSdkVersionLowPassFilterCompatible{false};
        bool m_IsUnusedEffectChannelMutingEnabled{false};
        bool m_IsCompatibleBusVolumeEnabled{false};
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
        bool m_IsUserThreadRenderingEnabled{false};
#endif
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        bool m_IsCustomSubMixEnabled{false};
        bool m_IsMemoryPoolAttachCheckEnabled{false};
#endif
    };
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    static_assert(sizeof(HardwareManagerParameter) == 0x20);
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    static_assert(sizeof(HardwareManagerParameter) == 0x24);
#else
    static_assert(sizeof(HardwareManagerParameter) == 0x2c);
#endif

    class EffectAuxListScopedLock {
    public:
        EffectAuxListScopedLock();
        ~EffectAuxListScopedLock();

    private:
        NN_NO_COPY(EffectAuxListScopedLock);
    };

    class EffectAuxListForFinalMixScopedLock {
    public:
        EffectAuxListForFinalMixScopedLock();
        ~EffectAuxListForFinalMixScopedLock();

    private:
        NN_NO_COPY(EffectAuxListForFinalMixScopedLock);
    };

    class EffectAuxListForAdditionalSubMixScopedLock {
    public:
        EffectAuxListForAdditionalSubMixScopedLock();
        ~EffectAuxListForAdditionalSubMixScopedLock();

    private:
        NN_NO_COPY(EffectAuxListForAdditionalSubMixScopedLock);
    };

    class SubMixListScopedLock {
    public:
        SubMixListScopedLock();
        ~SubMixListScopedLock();

    private:
        NN_NO_COPY(SubMixListScopedLock);
    };

    class UpdateAudioRendererScopedLock {
    public:
        UpdateAudioRendererScopedLock() {
            HardwareManager::GetInstance().LockUpdateAudioRenderer();
        }

        ~UpdateAudioRendererScopedLock() {
            HardwareManager::GetInstance().UnlockUpdateAudioRenderer();
        }

    private:
        NN_NO_COPY(UpdateAudioRendererScopedLock);
    };

    static const uint32_t SoundFrameIntervalMsec{5};
    static const uint32_t SoundFrameIntervalUsec{5000};

    static const int32_t DefaultRendererSampleRate{48000};
    static const int32_t DefaultRendererUserEffectCount{10};
    static const int32_t DefaultRendererVoiceCountMax{96};
    static const int32_t DefaultRecordingAudioFrameCount{8};

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    static const int32_t AtkVoiceCountMax{192};
#endif

    HardwareManager();

    void SetupAudioRendererParameter(audio::AudioRendererParameter* pOutValue,
                                     const HardwareManagerParameter& parameter) const;
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    Result SetupCircularBufferSink(util::BytePtr& ptrCircularBufferSinkBuffer,
                                   audio::CircularBufferSinkType& sink,
                                   audio::MemoryPoolType& memoryPool, int32_t frameCount);
#endif

    size_t GetRequiredMemSize(const HardwareManagerParameter& hardwareManagerParameter) const;
    size_t GetRequiredMemSizeForMemoryPool(int32_t voiceCount) const;
    size_t GetRequiredRecorderWorkBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;
    size_t GetRequiredCircularBufferSinkWithMemoryPoolBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;
    size_t GetRequiredCircularBufferSinkBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;
    size_t GetRequiredPerformanceFramesBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;

    Result Initialize(void* buffer, size_t bufferSize, void* memoryPoolBuffer,
                      size_t memoryPoolBufferSize, void* circularBufferSinkBuffer,
                      size_t circularBufferSinkBufferSize,
                      const HardwareManagerParameter& parameter);
    bool IsInitialized() const { return m_IsInitialized; }
    void Finalize();

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    void FinalizeEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex);
    void FinalizeAuxEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex);
    void FinalizeAuxEffectForFinalMix();
    void FinalizeAuxEffectForAdditionalSubMix();
#endif

    void Update();
    void UpdateEffect();

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    void UpdateAuxBusMixVolume(AuxBus bus, int32_t subMixIndex);
    void UpdateAuxBusMixVolume(AuxBus bus, int32_t subMixIndex, bool isVolumeMute);
#endif

    void SuspendAudioRenderer();
    void ResumeAudioRenderer();
    void ExecuteAudioRendererRendering();
    Result RequestUpdateAudioRenderer();

    void WaitAudioRendererEvent();
    bool TimedWaitAudioRendererEvent(TimeSpan timeout);

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    uint64_t GetAudioRendererUpdateCount() const { return m_AudioRendererUpdateCount; }
#endif

    Result SetAudioRendererRenderingTimeLimit(int32_t limitPercent);
    int32_t GetAudioRendererRenderingTimeLimit();

    static void FlushDataCache(void* address, size_t length);

    void SetOutputMode(OutputMode mode, OutputDevice device);
    OutputMode GetOutputMode(OutputDevice device) const { return m_OutputMode[device]; }

    OutputMode GetEndUserOutputMode(OutputDevice device) const {
        return m_EndUserOutputMode[device];
    }

#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
    void SetEndUserOutputMode(OutputMode mode) { m_EndUserOutputMode[OutputDevice_Main] = mode; }
#else
    void SetEndUserOutputMode(OutputMode mode);
#endif
    void UpdateEndUserOutputMode();

    void SetOutputDeviceFlag(uint32_t outputLineIndex, uint8_t outputDeviceFlag);
    uint8_t GetOutputDeviceFlag(uint32_t outputLineIndex) {
        return m_OutputDeviceFlag[outputLineIndex];
    }

    size_t GetRequiredEffectAuxBufferSize(const EffectAux* pEffect) const;

    void SetAuxBusVolume(AuxBus bus, float volume, int32_t fadeFrames, int32_t subMixIndex);
    float GetAuxBusVolume(AuxBus bus, int32_t subMixIndex) const;

    void SetMainBusChannelVolumeForAdditionalEffect(float volume, int32_t srcChannelIndex,
                                                    int32_t destChannelIndex);
    float GetMainBusChannelVolumeForAdditionalEffect(int32_t srcChannelIndex,
                                                     int32_t destChannelIndex) const;

    void SetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus, float volume,
                                                   int32_t srcChannelIndex,
                                                   int32_t destChannelIndex);
    float GetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus, int32_t srcChannelIndex,
                                                    int32_t destChannelIndex) const;

    float GetOutputVolume() const;

    void SetMasterVolume(float volume, int32_t fadeTimes);
    float GetMasterVolume() const { return m_MasterVolume.GetValue(); }

    void SetSrcType(SampleRateConverterType type);
    SampleRateConverterType GetSrcType() const { return m_SrcType; }

    void SetBiquadFilterCallback(int32_t type, const BiquadFilterCallback* cb);
    const BiquadFilterCallback* GetBiquadFilterCallback(int32_t type) {
        return m_BiquadFilterCallbackTable[type];
    }

    void PrepareReset();
    bool IsResetReady() const;

    audio::AudioRendererConfig& GetAudioRendererConfig() { return m_Config; }

    const audio::AudioRendererParameter& GetAudioRendererParameter() const {
        return m_AudioRendererParameter;
    }

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    audio::FinalMixType& GetFinalMix() { return m_FinalMix; }

    using EffectList =
        util::IntrusiveList<EffectBase,
                            util::IntrusiveListMemberNodeTraits<EffectBase, &EffectBase::m_Link>>;
    using EffectAuxList = util::IntrusiveList<
        EffectAux, util::IntrusiveListMemberNodeTraits<EffectAux, &EffectAux::m_AuxLinkNode>>;

    audio::SubMixType& GetSubMix(int32_t subMixNumber) { return m_SubMix[subMixNumber]; }

    const audio::SubMixType& GetSubMix(int32_t subMixNumber) const {
        return m_SubMix[subMixNumber];
    }

    bool AppendEffect(AuxBus bus, EffectBase* pEffect, void* buffer, size_t bufferSize,
                      OutputDevice device, int32_t subMixIndex);
    bool AppendEffect(AuxBus bus, EffectAux* pEffect, void* buffer, size_t bufferSize,
                      OutputDevice device, int32_t subMixIndex);
    bool AppendEffectToFinalMix(EffectAux* pEffect, void* buffer, size_t bufferSize);
    bool AppendEffectToAdditionalSubMix(EffectAux* pEffect, void* buffer, size_t bufferSize);

    void RemoveEffect(AuxBus bus, EffectBase* pEffect, OutputDevice device, int32_t subMixIndex);
    void RemoveEffect(AuxBus bus, EffectAux* pEffect, OutputDevice device, int32_t subMixIndex);
    void RemoveEffectFromFinalMix(EffectAux* pEffect);
    void RemoveEffectFromAdditionalSubMix(EffectAux* pEffect);

    void ClearEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex);
    void ClearEffectFromFinalMix();
    void ClearEffectFromAdditionalSubMix();

    bool IsFinishedClearEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex) const;
    bool IsFinishedClearEffectFromFinalMix() const;
    bool IsFinishedClearEffectFromAdditionalSubMix() const;

    EffectList& GetEffectList(AuxBus bus, OutputDevice device, int32_t subMixIndex);
    const EffectList& GetEffectList(AuxBus bus, OutputDevice device, int32_t subMixIndex) const;

    EffectAuxList& GetEffectAuxList(AuxBus bus, OutputDevice device, int32_t subMixIndex);
    const EffectAuxList& GetEffectAuxList(AuxBus bus, OutputDevice device,
                                          int32_t subMixIndex) const;

    EffectAuxList& GetEffectAuxListForFinalMix();
    const EffectAuxList& GetEffectAuxListForFinalMix() const;

    EffectAuxList& GetEffectAuxListForAdditionalSubMix();
    const EffectAuxList& GetEffectAuxListForAdditionalSubMix() const;
#else
    FinalMix& GetFinalMix() { return m_FinalMix; }

    using SubMixList =
        util::IntrusiveList<SubMix, util::IntrusiveListMemberNodeTraits<SubMix, &SubMix::m_Link>>;

    void AddSubMix(SubMix* pSubMix);
    void RemoveSubMix(SubMix* pSubMix);

    SubMix& GetSubMix(int32_t subMixNumber);
    const SubMix& GetSubMix(int32_t subMixNumber) const;

    SubMix& GetAdditionalSubMix() { return m_AdditionalSubMix; }
    const SubMix& GetAdditionalSubMix() const { return m_AdditionalSubMix; }

    int32_t GetSubMixCount() const;
#endif

    audio::DeviceSinkType& GetDeviceSink() { return m_Sink; }
    const audio::DeviceSinkType& GetDeviceSink() const { return m_Sink; }

    LowLevelVoiceAllocator& GetLowLevelVoiceAllocator() { return m_LowLevelVoiceAllocator; }

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    int8_t* GetMainBusMixBufferIndices() { return m_MainBusMixBufferIndices; }

    int8_t* GetAuxBusMixBufferIndices(int bus) { return m_AuxBusMixBufferIndices[bus]; }

    int8_t* GetMainBusMixBufferIndicesForAdditionalEffect() {
        return m_MainBusMixBufferIndicesForAdditionalEffect;
    }

    int8_t* GetAuxBusMixBufferIndicesForAdditionalEffect(int bus) {
        return m_AuxBusMixBufferIndicesForAdditionalEffect[bus];
    }

#endif

    int32_t GetChannelCount() const;
    int32_t GetChannelCountMax() const;

    int32_t GetAuxBusTypeCount() { return MixerCount; }
    int32_t GetAuxBusTypeCountForAdditionalEffect() { return AuxBusCountForAdditionalEffect; }
    int32_t GetChannelCountForAdditionalEffect() { return ChannelCountForAdditionalEffect; }

    int32_t GetRendererSampleCount() { return m_AudioRendererParameter.sampleCount; }
    int32_t GetRendererSampleRate() { return m_AudioRendererParameter.sampleRate; }

    bool IsEffectInitialized() const { return m_IsInitializedEffect; }
    bool IsPresetSubMixEnabled() const { return m_IsPresetSubMixEnabled; }
    bool IsAdditionalEffectEnabled() const { return m_IsAdditionalEffectEnabled; }
    bool IsStereoModeEnabled() const { return m_IsStereoModeEnabled; }
    bool IsSoundThreadInitialized() const { return m_IsInitializedSoundThread; }
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    bool IsCircularBufferSinkEnabled() const { return m_IsCircularBufferSinkEnabled; }
#endif
    bool IsPreviousSdkVersionLowPassFilterCompatible() const {
        return m_IsPreviousSdkVersionLowPassFilterCompatible;
    }
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    bool IsCompatibleBusVolumeEnabled() const { return m_IsCompatibleBusVolumeEnabled; }
#endif
    bool IsUserThreadRenderingEnabled() const {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        return false;
#else
        return m_IsUserThreadRenderingEnabled;
#endif
    }

    bool RegisterRecorder(DeviceOutRecorder* pRecorder);
    void UnregisterRecorder(DeviceOutRecorder* pRecorder);
    void UpdateRecorder();

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    audio::CircularBufferSinkType* AllocateRecordingSink();
#else
    audio::CircularBufferSinkType* AllocateRecordingCircularBufferSink();
#endif
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    void FreeRecordingSink(audio::CircularBufferSinkType* pSink);
#else
    void FreeRecordingCircularBufferSink(audio::CircularBufferSinkType* pSink);
    void StartRecordingCircularBufferSink();
    size_t ReadRecordingCircularBufferSink(void* pOutBuffer, size_t bufferSize);
#endif

    audio::CircularBufferSinkType& GetUserCircularBufferSink() { return m_UserCircularBufferSink; }
    const audio::CircularBufferSinkType& GetUserCircularBufferSink() const {
        return m_UserCircularBufferSink;
    }

    size_t GetUserCircularBufferSinkBufferSize() {
        return m_IsInitialized ? m_UserCircularBufferSinkBufferSize : 0;
    }

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    CircularBufferSinkState GetUserCircularBufferSinkState() const {
        return m_UserCircularBufferSinkState;
    }
#endif

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    static size_t ReadUserCircularBufferSink(void* pOutBuffer, size_t bufferSize) {
        UpdateAudioRendererScopedLock lock;
        return audio::ReadCircularBufferSink(&GetInstance().GetUserCircularBufferSink(), pOutBuffer,
                                             bufferSize);
    }
#else
    void StopUserCircularBufferSink();
    void StartUserCircularBufferSink(bool isForceStartMode);
    size_t ReadUserCircularBufferSink(void* pOutBuffer, size_t bufferSize);
#endif

    void AttachMemoryPool(audio::MemoryPoolType* pPool, void* buffer, size_t bufferSize,
                          bool isSoundThreadEnabled);
    void DetachMemoryPool(audio::MemoryPoolType* pPool, bool isSoundThreadEnabled);

    void LockUpdateAudioRenderer() { m_UpdateAudioRendererLock.Lock(); }
    void UnlockUpdateAudioRenderer() { m_UpdateAudioRendererLock.Unlock(); }

    void LockEffectAuxList();
    void UnlockEffectAuxList();

    void LockEffectAuxListForFinalMix();
    void UnlockEffectAuxListForFinalMix();

    void LockEffectAuxListForAdditionalSubMix();
    void UnlockEffectAuxListForAdditionalSubMix();

    void LockSubMixList();
    void UnlockSubMixList();

    int32_t GetDroppedLowLevelVoiceCount() const;

private:
    void ResetParameters();

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    void SetupMixBufferIndices(int32_t channelCount);
#endif

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    audio::MemoryPoolType::State GetMemoryPoolState(audio::MemoryPoolType* pPool) {
        return audio::GetMemoryPoolState(pPool);
    }
#else
    audio::MemoryPoolType::State GetMemoryPoolState(audio::MemoryPoolType* pPool);
#endif

    static const int32_t MixerCount{3};
    static const int32_t ChannelCountMax{6};
    static const int32_t BusCount{4};

    static const int32_t DefaultRendererSampleCount{240};
    static const int32_t DefaultRendererMixBufferCount{30};
    static const int32_t DefaultRendererSubMixCount{1};
    static const int32_t DefaultRendererSinkCount{1};
    static const int32_t DefaultRendererPerformanceFrameCount{0};
    static const int32_t DefaultRendererSystemEffectCount{4};
    static const bool DefaultRendererIsVoiceDropEnabled{false};

    static const int32_t SubMixCountMax{2};
    static const int32_t SubMixCountForAdditionalEffect{1};
    static const int32_t ChannelCountForAdditionalEffect{2};
    static const int32_t AuxBusCountForAdditionalEffect{2};
    static const int32_t MixBufferCountForAdditionalEffect{6};

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    static const int32_t MaxRendererPerformanceFrameCount{15};
#else
    static const int32_t MaxRendererPerformanceFrameCount{3};
#endif

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    static const int8_t ChannelIndexSettings[ChannelCountMax];
#endif

    bool m_IsInitialized{false};
    audio::AudioRendererHandle m_RendererHandle;
    audio::AudioRendererConfig m_Config;
    os::SystemEvent m_SystemEvent;
    int32_t m_AudioRendererSuspendCount;
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    std::atomic_uint64_t m_AudioRendererUpdateCount;
#endif
    void* m_pAudioRendererWorkBuffer;
    void* m_pAudioRendererConfigWorkBuffer;
    OutputMode m_OutputMode[OutputDevice_Count];
    OutputMode m_EndUserOutputMode[OutputDevice_Count];
    SampleRateConverterType m_SrcType;
    MoveValue<float, int32_t> m_MasterVolume;
    MoveValue<float, int32_t> m_VolumeForReset;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    EffectList m_EffectList[OutputDevice_Count][AuxBus_Count][SubMixCountMax];
    EffectAuxList m_EffectAuxList[OutputDevice_Count][AuxBus_Count][SubMixCountMax];
    EffectAuxList m_EffectAuxListForFinalMix;
    EffectAuxList m_EffectAuxListForAdditionalSubMix;
#endif
    const BiquadFilterCallback* m_BiquadFilterCallbackTable[BiquadFilterType_Max + 1];
    uint8_t m_OutputDeviceFlag[OutputLineIndex_Max];
    LowLevelVoiceAllocator m_LowLevelVoiceAllocator;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    audio::FinalMixType m_FinalMix;
    audio::SubMixType m_SubMix[SubMixCountMax];
    audio::SubMixType m_AdditionalSubMix;
#else
    FinalMix m_FinalMix;
    SubMix m_SubMix[SubMixCountMax];
    SubMix m_AdditionalSubMix;
    SubMixList m_SubMixList;
    fnd::CriticalSection m_SubMixListLock;
#endif
    audio::AudioRendererParameter m_AudioRendererParameter;
    audio::DeviceSinkType m_Sink;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    int8_t m_SubMixChannelIndexSettings[ChannelCountMax];
    int8_t m_AudioChannelIndexSettings[ChannelCountMax];
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    int8_t m_FinalMixChannelIndexSettings[ChannelCountMax];
#endif
    int8_t m_AdditionalMixChannelIndexSettings[ChannelCountMax];
    int8_t m_MainBusMixBufferIndices[ChannelCountMax];
    int8_t m_AuxBusMixBufferIndices[MixerCount][ChannelCountMax];
    float m_MainBusChannelVolume[MixerCount][ChannelCountMax];
#endif
    MoveValue<float, int32_t> m_AuxUserVolume[MixerCount];
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    int8_t m_MainBusMixBufferIndicesForAdditionalEffect[ChannelCountForAdditionalEffect];
    int8_t m_AuxBusMixBufferIndicesForAdditionalEffect[MixerCount][ChannelCountForAdditionalEffect];
#endif
    MoveValue<float, int32_t> m_AuxUserVolumeForAdditionalEffect[AuxBusCountForAdditionalEffect];
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0) && NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    float m_MainBusChannelVolumeForAdditionalEffect[ChannelCountForAdditionalEffect]
                                                   [ChannelCountMax];
    float m_AuxBusChannelVolumeForAdditionalEffect[AuxBusCountForAdditionalEffect]
                                                  [ChannelCountForAdditionalEffect]
                                                  [ChannelCountMax];
#endif
    bool m_IsInitializedEffect{false};
    bool m_IsPresetSubMixEnabled{true};
    bool m_IsAdditionalEffectEnabled{false};
    bool m_IsAdditionalSubMixEnabled{false};
    bool m_IsStereoModeEnabled{false};
    bool m_IsInitializedSoundThread{true};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    bool m_IsCircularBufferSinkEnabled{false};
#endif
    bool m_IsPreviousSdkVersionLowPassFilterCompatible{false};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    bool m_IsUnusedEffectChannelMutingEnabled{false};
#else
    bool m_IsMemoryPoolAttachCheckEnabled{false};
#endif
    fnd::CriticalSection m_UpdateAudioRendererLock;
    mutable fnd::CriticalSection m_UpdateHardwareManagerLock;
    fnd::CriticalSection m_EffectAuxListLock;
    fnd::CriticalSection m_EffectAuxListForFinalMixLock;
    fnd::CriticalSection m_EffectAuxListForAdditionalSubMixLock;
    audio::CircularBufferSinkType m_RecordingCircularBufferSink;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    CircularBufferSinkState m_RecordingCircularBufferSinkState{CircularBufferSinkState_Invalid};
#endif
    audio::MemoryPoolType m_RecordingCircularBufferSinkMemoryPool;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    void* m_RecordingCircularBufferSinkBuffer;
    bool m_IsRecordingCircularBufferSinkAllocated{false};
#endif
    void* m_RecordingBuffer;
    size_t m_RecordingBufferSize;
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    bool m_IsRecordingEnabled{false};
    bool m_IsRecordingCircularBufferSinkAllocated{false};
#endif
    DeviceOutRecorder* m_pRecorder{};
    audio::CircularBufferSinkType m_UserCircularBufferSink;
    audio::MemoryPoolType m_UserCircularBufferSinkMemoryPool;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    void* m_UserCircularBufferSinkBuffer;
#endif
    size_t m_UserCircularBufferSinkBufferSize;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    CircularBufferSinkState m_UserCircularBufferSinkState{CircularBufferSinkState_Invalid};
#endif
    bool m_IsCompatibleBusVolumeEnabled;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    bool m_IsSubMixVolumeEnabled{false};
    bool m_IsAdditionalSubMixVolumeEnabled{false};
#endif
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    bool m_IsUserThreadRenderingEnabled{false};
#endif
};
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
static_assert(sizeof(HardwareManager) == 0xa58);
#endif

}  // namespace nn::atk::detail::driver
