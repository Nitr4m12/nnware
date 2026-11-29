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
    using EffectList =
        util::IntrusiveList<EffectBase,
                            util::IntrusiveListMemberNodeTraits<EffectBase, &EffectBase::m_Link>>;
    using EffectAuxList = util::IntrusiveList<
        EffectAux, util::IntrusiveListMemberNodeTraits<EffectAux, &EffectAux::m_AuxLinkNode>>;
    using SubMixList =
        util::IntrusiveList<SubMix, util::IntrusiveListMemberNodeTraits<SubMix, &SubMix::m_Link>>;
    constexpr static uint32_t SoundFrameIntervalMsec = 5;
    constexpr static uint32_t SoundFrameIntervalUsec = 5000;

    constexpr static uint32_t DefaultRendererSampleRate = 48000;
    constexpr static uint32_t DefaultRendererUserEffectCount = 10;
    constexpr static uint32_t DefaultRendererVoiceCountMax = 96;

    constexpr static uint32_t DefaultRecordingAudioFrameCount = 8;

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    constexpr static uint32_t AtkVoiceCountMax = 192;
#endif
    constexpr static uint32_t MixerCount = 3;
    constexpr static uint32_t ChannelCountMax = 6;
    constexpr static uint32_t BusCount = 4;

    constexpr static uint32_t DefaultRendererSampleCount = 140;
    constexpr static uint32_t DefaultRendererMixBufferCount = 30;
    constexpr static uint32_t DefaultRendererSubMixCount = 1;
    constexpr static uint32_t DefaultRendererSinkCount = 1;
    constexpr static uint32_t DefaultRendererPerformanceFrameCount = 0;
    constexpr static uint32_t DefaultRendererSystemEffectCount = 4;

    constexpr static uint32_t SubMixCountMax = 2;

    constexpr static uint32_t SubMixCountForAdditionalEffect = 1;
    constexpr static uint32_t ChannelCountForAdditionalEffect = 2;
    constexpr static uint32_t AuxBusCountForAdditionalEffect = 2;
    constexpr static uint32_t MixBufferCountForAdditionalEffect = 6;

    constexpr static bool DefaultRendererIsVoiceDropEnabled = false;

    class EffectAuxListScopedLock {
    public:
        EffectAuxListScopedLock();
        ~EffectAuxListScopedLock();
    };
    void LockEffectAuxList();
    void UnlockEffectAuxList();

    class EffectAuxListForFinalMixScopedLock {
    public:
        EffectAuxListForFinalMixScopedLock();
        ~EffectAuxListForFinalMixScopedLock();
    };
    void LockEffectAuxListForFinalMix();
    void UnlockEffectAuxListForFinalMix();

    class EffectAuxListForAdditionalSubMixScopedLock {
    public:
        EffectAuxListForAdditionalSubMixScopedLock();
        ~EffectAuxListForAdditionalSubMixScopedLock();
    };
    void LockEffectAuxListForAdditionalSubMix();
    void UnlockEffectAuxListForAdditionalSubMix();

    class SubMixListScopedLock {
    public:
        SubMixListScopedLock();
        ~SubMixListScopedLock();
    };
    void LockSubMixList();
    void UnlockSubMixList();

    class UpdateAudioRendererScopedLock {
    public:
        UpdateAudioRendererScopedLock() {
            HardwareManager::GetInstance().LockUpdateAudioRenderer();
        }

        ~UpdateAudioRendererScopedLock() {
            HardwareManager::GetInstance().UnlockUpdateAudioRenderer();
        }
    };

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
            return m_IsCompatibleDownMixSettingEnabled;
        }
        void SetCompatibleDownMixSettingEnabled(bool isCompatibleDownMixSettingEnabled) {
            m_IsCompatibleDownMixSettingEnabled = isCompatibleDownMixSettingEnabled;
        }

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

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        bool IsCompatibleBusVolumeEnabled() const { return m_IsCompatibleBusVolumeEnabled; }
        void SetCompatibleBusVolumeEnabled(bool isCompatibleBusVolumeEnabled) {
            m_IsCompatibleBusVolumeEnabled = isCompatibleBusVolumeEnabled;
        }
#endif

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
        bool IsUserThreadRenderingEnabled() const { return m_IsUserThreadRenderingEnabled; }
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
#endif

        bool IsMemoryPoolAttachCheckEnabled() const { return m_IsMemoryPoolAttachCheckEnabled; }
        void SetMemoryPoolAttachCheckEnabled(bool isMemoryPoolAttachCheckEnabled) {
            m_IsMemoryPoolAttachCheckEnabled = isMemoryPoolAttachCheckEnabled;
        }

    private:
        int32_t m_RendererSampleRate{DefaultRendererSampleRate};
        int32_t m_UserEffectCount{DefaultRendererUserEffectCount};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        bool m_IsProfilerEnabled{false};
        int32_t m_VoiceCount{DefaultRendererVoiceCountMax};
        bool m_IsAdditionalSubMixEnabled{false};
        bool m_IsAdditionalEffectBusEnabled{false};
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
        bool m_IsCompatibleDownMixSettingEnabled{false};
        bool m_IsPreviousSdkVersionLowPassFilterCompatible{false};
        bool m_IsUnusedEffectChannelMutingEnabled{false};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        bool m_IsMemoryPoolAttachCheckEnabled{false};
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
        bool m_IsUserThreadRenderingEnabled{false};
#endif
#else
        bool m_IsCompatibleBusVolumeEnabled{false};
        bool m_IsUserThreadRenderingEnabled{false};
        bool m_IsCustomSubMixEnabled{false};
        bool m_IsMemoryPoolAttachCheckEnabled{false};
#endif
    };
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    static_assert(sizeof(HardwareManagerParameter) == 0x24);
#else
    static_assert(sizeof(HardwareManagerParameter) == 0x2c);
#endif

    HardwareManager();
    ~HardwareManager();

    void ResetParameters();

    audio::MemoryPoolState GetMemoryPoolState(audio::MemoryPoolType* pPool);

    void
    SetupAudioRendererParameter(audio::AudioRendererParameter* audioRendererParameter,
                                const HardwareManagerParameter& hardwareManagerParameter) const;

    size_t GetRequiredMemSize(const HardwareManagerParameter& hardwareManagerParameter) const;
    size_t GetRequiredMemSizeForMemoryPool(int32_t voiceCount) const;
    size_t GetRequiredRecorderWorkBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;
    size_t GetRequiredCircularBufferSinkWithMemoryPoolBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;
    size_t GetRequiredCircularBufferSinkBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;

    int32_t GetChannelCountMax() const;

    bool RegisterRecorder(DeviceOutRecorder* pRecorder);
    bool UnregisterRecorder(DeviceOutRecorder* pRecorder);
    void UpdateRecorder();

    uint64_t ReadRecordingCircularBufferSink(void* buffer, size_t bufferSize);
    audio::CircularBufferSinkType* AllocateRecordingCircularBufferSink();
    void FreeRecordingCircularBufferSink(audio::CircularBufferSinkType* circularBufferSink);
    void StartRecordingCircularBufferSink();

    void StopUserCircularBufferSink();
    void StartUserCircularBufferSink(bool isForceStartMode);

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    static size_t ReadUserCircularBufferSink(void* pOutBuffer, size_t bufferSize) {
        UpdateAudioRendererScopedLock lock;
        return audio::ReadCircularBufferSink(&GetInstance().GetUserCircularBufferSink(), pOutBuffer,
                                             bufferSize);
    }
#else
    size_t ReadUserCircularBufferSink(void* pOutBuffer, size_t bufferSize);
#endif

    void AttachMemoryPool(audio::MemoryPoolType* pPool, void* buffer, size_t bufferSize,
                          bool isSoundThreadEnabled);

    Result RequestUpdateAudioRenderer();

    void DetachMemoryPool(audio::MemoryPoolType* pPool, bool isSoundThreadEnabled);

    void LockUpdateAudioRenderer() { m_UpdateAudioRendererLock.Lock(); }

    void UnlockUpdateAudioRenderer() { m_UpdateAudioRendererLock.Unlock(); }

    void ExecuteAudioRendererRendering();

    void WaitAudioRendererEvent();

    int32_t GetDroppedLowLevelVoiceCount() const;

    size_t GetRequiredPerformanceFramesBufferSize(
        const HardwareManagerParameter& hardwareManagerParameter) const;

    Result Initialize(void* buffer, size_t bufferSize, void* memoryPoolBuffer,
                      size_t memoryPoolBufferSize, void* circularBufferSinkBuffer,
                      size_t circularBufferSinkBufferSize,
                      const HardwareManagerParameter& parameter);

    void SetBiquadFilterCallback(int32_t, const BiquadFilterCallback* callback);
    void SetOutputMode(OutputMode mode, OutputDevice device);

    void UpdateEndUserOutputMode();

    void Finalize();

    void Update();
    void UpdateEffect();

    void SuspendAudioRenderer();
    void ResumeAudioRenderer();

    bool TimedWaitAudioRendererEvent(TimeSpan timeout);

    uint64_t GetAudioRendererUpdateCount() const { return m_AudioRendererUpdateCount; }

    void SetAudioRendererRenderingTimeLimit(int32_t timeLimit);
    int32_t GetAudioRendererRenderingTimeLimit();

    void PrepareReset();

    bool IsResetReady() const;

    audio::AudioRendererConfig& GetAudioRendererConfig() { return m_Config; }

    void AddSubMix(SubMix* pSubMix);
    void RemoveSubMix(SubMix* pSubMix);

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    audio::FinalMixType& GetFinalMix() { return m_FinalMix; }

    audio::SubMixType& GetSubMix(int32_t subMixNumber) { return m_SubMix[subMixNumber]; }

    const audio::SubMixType& GetSubMix(int32_t subMixNumber) const {
        return m_SubMix[subMixNumber];
    }

#else
    FinalMix& GetFinalMix() { return m_FinalMix; }
    const FinalMix& GetFinalMix() const { return m_FinalMix; }

    SubMix& GetSubMix(int32_t subMixNumber);
    const SubMix& GetSubMix(int32_t subMixNumber) const;

    SubMix& GetAdditionalSubMix() { return m_AdditionalSubMix; }
    const SubMix& GetAdditionalSubMix() const { return m_AdditionalSubMix; }
#endif

    int32_t GetSubMixCount() const;
    int32_t GetChannelCount() const;
    float GetOutputVolume() const;

    void SetOutputDeviceFlag(int32_t, uint8_t);
    uint8_t GetOutputDeviceFlag(uint32_t outputLineIndex) {
        return m_OutputDeviceFlag[outputLineIndex];
    }

    void SetMasterVolume(float volume, int32_t fadeFrames);
    void SetSrcType(SampleRateConverterType sampleRateConverter);

    size_t GetRequiredEffectAuxBufferSize(const EffectAux* pEffect) const;

    void SetAuxBusVolume(AuxBus bus, float volume, int32_t fadeFrames, int32_t subMixIndex);
    float GetAuxBusVolume(AuxBus bus, int32_t subMixIndex) const;

    void SetMainBusChannelVolumeForAdditionalEffect(float volume, int32_t srcChannel,
                                                    int32_t dstChannel);
    float GetMainBusChannelVolumeForAdditionalEffect(int32_t srcChannel, int32_t dstChannel) const;

    void SetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus, float volume, int32_t srcChannel,
                                                   int32_t dstChannel);
    float GetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus, int32_t srcChannel,
                                                    int32_t dstChannel) const;

    static void FlushDataCache(void* address, size_t length);

    SampleRateConverterType GetSrcType() const { return m_SrcType; }

    bool IsEffectInitialized() const { return m_IsInitializedEffect; }
    bool IsPresetSubMixEnabled() const { return m_IsPresetSubMixEnabled; }
    bool IsAdditionalEffectEnabled() const { return m_IsAdditionalEffectEnabled; }
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    bool IsCircularBufferSinkEnabled() const { return m_IsCircularBufferSinkEnabled; }
#endif
    bool IsPreviousSdkVersionLowPassFilterCompatible() const {
        return m_IsPreviousSdkVersionLowPassFilterCompatible;
    }

    OutputMode GetOutputMode(OutputDevice device) const { return m_OutputMode[device]; }

    LowLevelVoiceAllocator& GetLowLevelVoiceAllocator() { return m_LowLevelVoiceAllocator; }

    int32_t GetRendererSampleCount() { return m_AudioRendererParameter.sampleCount; }
    int32_t GetRendererSampleRate() { return m_AudioRendererParameter.sampleRate; }

    const BiquadFilterCallback* GetBiquadFilterCallback(int type) {
        return m_BiquadFilterCallbackTable[type];
    }

    OutputMode GetEndUserOutputMode(OutputDevice device) const {
        return m_EndUserOutputMode[device];
    }

    const audio::AudioRendererParameter& GetAudioRendererParameter() const {
        return m_AudioRendererParameter;
    }

    float GetMasterVolume() const { return m_MasterVolume.GetValue(); }

    bool IsFinishedClearEffect(AuxBus bus, OutputDevice device, int32_t subMixIndex) const;
    bool IsFinishedClearEffectFromFinalMix() const;
    bool IsFinishedClearEffectFromAdditionalSubMix() const;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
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
#endif

    size_t GetUserCircularBufferSinkBufferSize() {
        if (!m_IsInitialized)
            return 0;

        return m_UserCircularBufferSinkBufferSize;
    }

    audio::CircularBufferSinkType& GetUserCircularBufferSink() { return m_UserCircularBufferSink; }

    const audio::CircularBufferSinkType& GetUserCircularBufferSink() const {
        return m_UserCircularBufferSink;
    }

    CircularBufferSinkState GetUserCircularBufferSinkState() const {
        return m_UserCircularBufferSinkState;
    }

    const audio::DeviceSinkType& GetDeviceSink() const { return m_Sink; }

private:
    bool m_IsInitialized;
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    audio::AudioRendererHandle* m_RendererHandle;
#else
    audio::AudioRendererHandle m_RendererHandle;
#endif
    audio::AudioRendererConfig m_Config;
    os::SystemEvent m_SystemEvent;
    int32_t m_AudioRendererSuspendCount;
    std::atomic_ulong m_AudioRendererUpdateCount;
    void* m_pAudioRendererWorkBuffer;
    void* m_pAudioRendererConfigWorkBuffer;
    OutputMode m_OutputMode[OutputDevice_Count];
    OutputMode m_EndUserOutputMode[OutputDevice_Count];
    SampleRateConverterType m_SrcType;
    MoveValue<float, int32_t> m_MasterVolume;
    MoveValue<float, int32_t> m_VolumeForReset;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    EffectList m_EffectList[OutputDevice_Count][AuxBus_Count][WaveChannelMax];
    EffectAuxList m_EffectAuxList[OutputDevice_Count][AuxBus_Count][WaveChannelMax];
    EffectAuxList m_EffectAuxListForFinalMix;
    EffectAuxList m_EffectAuxListForAdditionalSubMix;
#endif
    BiquadFilterCallback* m_BiquadFilterCallbackTable[BiquadFilterType_Max + 1];
    uint8_t m_OutputDeviceFlag[OutputLineIndex_Max];
    LowLevelVoiceAllocator m_LowLevelVoiceAllocator;  // SMO: 0x608 = 1544, BTD5: 0x528 = 1320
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
    MoveValue<float, int32_t> m_AuxUserVolume[MixerCount];  // SMO: 0x708 = 1800, BTD5: 0x8f8 = 2296
    MoveValue<float, int32_t> m_AuxUserVolumeForAdditionalEffect[AuxBusCountForAdditionalEffect];  // SMO: 0x740 = 1856, // BTD5: 0x928 = 2344
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    uint8_t _0[128];
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    uint8_t _0[272];
#endif
    bool m_IsInitializedEffect;  // SMO: 0x7f0 = 2032, BTD5: 0x948 = 2376
    bool m_IsPresetSubMixEnabled;
    bool m_IsAdditionalEffectEnabled;
    bool m_IsAdditionalSubMixEnabled;
    bool m_IsStereoModeEnabled;
    bool m_IsInitializedSoundThread;
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    bool m_IsCircularBufferSinkEnabled;
#endif
    bool m_IsPreviousSdkVersionLowPassFilterCompatible;
    bool m_IsMemoryPoolAttachCheckEnabled;
    fnd::CriticalSection m_UpdateAudioRendererLock;  // SMO: 0x7f8 = 2040, BTD5: 0x950 = 2384
    fnd::CriticalSection m_UpdateHardwareManagerLock;
    fnd::CriticalSection m_EffectAuxListLock;
    fnd::CriticalSection m_EffectAuxListForFinalMixLock;
    fnd::CriticalSection m_EffectAuxListForAdditionalSubMixLock;
    audio::CircularBufferSinkType m_RecordingCircularBufferSink;
    CircularBufferSinkState m_RecordingCircularBufferSinkState;
    audio::MemoryPoolType m_RecordingCircularBufferSinkMemoryPool;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    void* m_RecordingCircularBufferSinkBuffer;
    bool m_IsRecordingCircularBufferSinkAllocated;
#endif
    void* m_RecordingBuffer;
    size_t m_RecordingBufferSize;
    DeviceOutRecorder* m_pRecorder;
    audio::CircularBufferSinkType m_UserCircularBufferSink;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    audio::MemoryPoolType m_UserCircularBufferSinkMemoryPool;
#endif
    void* m_UserCircularBufferSinkBuffer;
    size_t m_UserCircularBufferSinkBufferSize;
    CircularBufferSinkState m_UserCircularBufferSinkState;
    bool m_IsCompatibleBusVolumeEnabled;
    bool m_IsUserThreadRenderingEnabled;
};
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
static_assert(sizeof(HardwareManager) == 0xa58);
#endif

}  // namespace nn::atk::detail::driver
