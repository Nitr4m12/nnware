#include <nn/atk/atk_SoundSystem.h>

#include <nn/diag.h>

#include <nn/atk/atk_ChannelManager.h>
#include <nn/atk/atk_DriverCommand.h>
#include <nn/atk/atk_TaskThread.h>
#include <nn/atk/atk_VoiceCommand.h>
#include <nn/atk/fnd/basis/atkfnd_Inlines.h>

NN_MIDDLEWARE(g_MiddlewareInfo, "Nintendo", "NintendoWare_Atk" NN_SDK_BUILD_STR);

namespace {

size_t GetRequiredDriverCommandManagerMemSize(const nn::atk::SoundSystem::SoundSystemParam& param) {
    size_t result{0};
    result += param.soundThreadCommandBufferSize;
    result += param.taskThreadCommandBufferSize;
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    result += param.voiceCommandBufferSize * 2;
#endif

    return result;
}

static void SetupHardwareManagerParameter(
    nn::atk::detail::driver::HardwareManager::HardwareManagerParameter* pOutValue,
    const nn::atk::SoundSystem::SoundSystemParam& parameter) {
    pOutValue->SetRendererSampleRate(parameter.rendererSampleRate);
    pOutValue->SetUserEffectCount(parameter.effectCount);
    pOutValue->SetProfilerEnabled(parameter.enableProfiler);
    pOutValue->SetVoiceCount(parameter.voiceCountMax);
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    pOutValue->SetAdditionalSubMixEnabled(parameter.enableAdditionalEffectBus);
    pOutValue->SetAdditionalEffectBusEnabled(parameter.enableAdditionalSubMix);
#endif
    pOutValue->SetEffectEnabled(parameter.enableEffect);
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    pOutValue->SetPresetSubMixEnabled(parameter.enableSubMix);
#endif
    pOutValue->SetStereoModeEnabled(parameter.enableStereoMode);
    pOutValue->SetRecordingEnabled(parameter.enableRecordingFinalOutputs);
    pOutValue->SetRecordingAudioFrameCount(parameter.recordingAudioFrameCount);
    pOutValue->SetUserCircularBufferSinkEnabled(parameter.enableCircularBufferSink);
    pOutValue->SetSoundThreadEnabled(parameter.enableSoundThread);
    pOutValue->SetVoiceDropEnabled(parameter.enableVoiceDrop);
    pOutValue->SetCompatibleDownMixSettingEnabled(parameter.enableCompatibleDownMixSetting);
    pOutValue->SetPreviousSdkVersionLowPassFilterCompatible(
        parameter.enableCompatibleLowPassFilter);
    pOutValue->SetUnusedEffectChannelMutingEnabled(parameter.enableUnusedEffectChannelMuting);
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    pOutValue->SetMemoryPoolAttachCheckEnabled(parameter.enableMemoryPoolAttachCheck);
#else
    pOutValue->SetCompatibleBusVolumeEnabled(parameter.enableCompatibleBusVolume);
#endif
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    pOutValue->SetUserThreadRenderingEnabled(parameter.enableUserThreadRendering);
#endif
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    pOutValue->SetMemoryPoolAttachCheckEnabled(parameter.enableMemoryPoolAttachCheck);
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0) && NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
    const int32_t subMixTotalChannelCount{parameter.subMixTotalChannelCount};
#elif NN_WARE_VER >= NN_MAKE_VER(5, 0, 0)
    const int32_t subMixTotalChannelCount{
        parameter.mixBufferCount != nn::atk::SoundSystem::SoundSystemParam::InvalidMixBufferCount ?
            parameter.mixBufferCount :
            parameter.subMixTotalChannelCount,
    };
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    pOutValue->SetSubMixParameter(parameter.enableStereoMode, parameter.enableEffect,
                                  parameter.enableSubMix, parameter.enableAdditionalEffectBus,
                                  parameter.enableAdditionalSubMix, parameter.enableCustomSubMix,
                                  parameter.subMixCount, subMixTotalChannelCount);
#endif
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
size_t GetRequiredSoundSystemMemSize(const nn::atk::SoundSystem::SoundSystemParam& param)
#else
size_t GetRequiredSoundSystemMemSize(const nn::atk::SoundSystem::SoundSystemParam& param,
                                     const nn::atk::detail::SoundInstanceConfig& config)
#endif
{
    size_t result{0};
    result += param.taskThreadStackSize;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    result += nn::atk::detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(
        param.voiceCountMax);
#else
    result += nn::atk::detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(
        param.voiceCountMax, config);
#endif

    result += param.soundThreadStackSize;

    nn::atk::detail::driver::HardwareManager::HardwareManagerParameter hardwareManagerParameter;
    SetupHardwareManagerParameter(&hardwareManagerParameter, param);

    if (param.enableProfiler) {
        result += nn::atk::detail::driver::HardwareManager::GetInstance()
                      .GetRequiredPerformanceFramesBufferSize(hardwareManagerParameter) *
                  3;
        result += 0x1040;
    } else {
        result += 0x1000;
    }

    if (param.enableRecordingFinalOutputs)
        result += nn::atk::detail::driver::HardwareManager::GetInstance()
                      .GetRequiredRecorderWorkBufferSize(hardwareManagerParameter);

    result += nn::atk::detail::driver::HardwareManager::GetInstance().GetRequiredMemSize(
        hardwareManagerParameter);

    return result;
}

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
int32_t GetChannelCount(int32_t voiceCount) {
    return voiceCount * nn::atk::WaveChannelMax;
}
#endif

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
size_t
GetRequiredSoundSystemMemSizeForMemoryPool(const nn::atk::SoundSystem::SoundSystemParam& param)
#else
size_t
GetRequiredSoundSystemMemSizeForMemoryPool(const nn::atk::SoundSystem::SoundSystemParam& param,
                                           const nn::atk::detail::SoundInstanceConfig& config)
#endif
{
    size_t result{0};

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    result += nn::atk::detail::driver::ChannelManager::GetInstance().GetRequiredMemSize(
        param.voiceCountMax);
#else
    result += nn::atk::detail::driver::ChannelManager::GetInstance().GetRequiredMemSize(
        GetChannelCount(param.voiceCountMax), config);
#endif

    result +=
        nn::atk::detail::driver::HardwareManager::GetInstance().GetRequiredMemSizeForMemoryPool(
            param.voiceCountMax);
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    result += nn::atk::detail::LowLevelVoiceCommand::GetRequiredWaveBufferMemSize(
        param.voiceCommandWaveBufferPacketCount);
#endif

    return result;
}

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
const int32_t AdditionalSubMixBusIndex{0};

int32_t ClampBusCountMax(int32_t busCountMax) {
    return nn::atk::detail::fnd::Clamp(busCountMax, 1, nn::atk::OutputMix::ChannelCountMax);
}

int32_t ConvertAuxBusIndexToSubMixBusIndex(nn::atk::AuxBus bus) {
    return static_cast<int32_t>(bus) + nn::atk::OutputDevice_Count;
}
#endif

}  // anonymous namespace

namespace nn::atk {

bool SoundSystem::g_IsStreamOpenFailureHalt{true};
bool SoundSystem::g_IsTaskThreadEnabled{true};
bool SoundSystem::g_IsManagingMemoryPool{true};

int32_t SoundSystem::g_VoiceCountMax{96};
int32_t SoundSystem::g_UserEffectCount{10};

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
bool SoundSystem::g_IsSubMixEnabled{true};
bool SoundSystem::g_IsPresetSubMixEnabled{true};
bool SoundSystem::g_IsStereoModeEnabled{true};
#endif

bool SoundSystem::g_IsSoundThreadEnabled{true};

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
int32_t SoundSystem::g_BusCountMax{detail::DefaultBusCount};
#endif

SoundSystem::SoundSystemParam::SoundSystemParam() = default;

size_t SoundSystem::GetRequiredMemSize(const SoundSystemParam& param) {
    size_t result{0};

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    result += GetRequiredSoundSystemMemSize(param);
#else
    result += GetRequiredSoundSystemMemSize(param, GetSoundInstanceConfig(param));
#endif

    result += GetRequiredDriverCommandManagerMemSize(param);
    result += 0x1000;

    if (param.enableCircularBufferSink && param.enableCircularBufferSinkBufferManagement)
        result += GetRequiredMemSizeForCircularBufferSink(param);

    if (param.enableMemoryPoolManagement) {
        const size_t memoryPoolMemSize{GetRequiredMemSizeForMemoryPool(param)};

        result += util::align_up(memoryPoolMemSize, nn::audio::MemoryPoolType::AddressAlignment);
        result += 0x1000;
    }

    return result;
}

size_t SoundSystem::GetRequiredMemSizeForMemoryPool(const SoundSystemParam& param) {
    size_t result{0};

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    result += GetRequiredSoundSystemMemSizeForMemoryPool(param);
#else
    result += GetRequiredSoundSystemMemSizeForMemoryPool(param, GetSoundInstanceConfig(param));
#endif

    return result;
}

size_t SoundSystem::GetRequiredMemSizeForCircularBufferSink(const SoundSystemParam& param) {
    nn::atk::detail::driver::HardwareManager::HardwareManagerParameter hardwareManagerParameter;

    SetupHardwareManagerParameter(&hardwareManagerParameter, param);

    return nn::atk::detail::driver::HardwareManager::GetInstance()
        .GetRequiredCircularBufferSinkWithMemoryPoolBufferSize(hardwareManagerParameter);
}

bool SoundSystem::detail_InitializeSoundSystem(Result* pOutResult, const SoundSystemParam& param,
                                               InitializeBufferSet& bufferSet) {
    nn::util::ReferSymbol(g_MiddlewareInfo);

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    detail::SoundInstanceConfig config{GetSoundInstanceConfig(param)};
#endif

    if (g_IsInitialized) {
        if (pOutResult != nullptr)
            *pOutResult = nn::ResultSuccess();

        return true;
    }

    bool result{false};

    uintptr_t ptr{bufferSet.workMem};
    uintptr_t ptrMemoryPool{bufferSet.memoryPoolMem};
    uintptr_t ptrCircularBufferSink{bufferSet.circularBufferSinkMem};

    if (!g_IsInitializedDriverCommandManager) {
        size_t workMemSizeForDriverCommandManager{GetRequiredDriverCommandManagerMemSize(param)};

        size_t workMemSizeForDriverCommandManagerForMemoryPool{0};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        workMemSizeForDriverCommandManagerForMemoryPool =
            detail::LowLevelVoiceCommand::GetRequiredWaveBufferMemSize(
                param.voiceCommandWaveBufferPacketCount);
#endif

        detail_InitializeDriverCommandManager(param, ptr, workMemSizeForDriverCommandManager,
                                              ptrMemoryPool,
                                              workMemSizeForDriverCommandManagerForMemoryPool);
        ptr += workMemSizeForDriverCommandManager;
        ptrMemoryPool += workMemSizeForDriverCommandManagerForMemoryPool;
    }

    ptr = util::align_up(ptr, 4096);

    {
        detail::driver::HardwareManager::HardwareManagerParameter hardwareManagerParameter;
        SetupHardwareManagerParameter(&hardwareManagerParameter, param);
        g_VoiceCountMax = param.voiceCountMax;

        {
            void* workBuffer{reinterpret_cast<void*>(ptr)};
            void* memoryPoolBuffer{reinterpret_cast<void*>(ptrMemoryPool)};
            void* circularBufferSinkBuffer{};
            size_t workBufferSize{
                detail::driver::HardwareManager::GetInstance().GetRequiredMemSize(
                    hardwareManagerParameter),
            };
            size_t memoryPoolBufferSize{
                detail::driver::HardwareManager::GetInstance().GetRequiredMemSizeForMemoryPool(
                    g_VoiceCountMax),
            };
            size_t circularBufferSinkBufferSize{0};

            if (param.enableRecordingFinalOutputs)
                workBufferSize += detail::driver::HardwareManager::GetInstance()
                                      .GetRequiredRecorderWorkBufferSize(hardwareManagerParameter);

            if (param.enableCircularBufferSink) {
                circularBufferSinkBuffer = reinterpret_cast<void*>(ptrCircularBufferSink);
                circularBufferSinkBufferSize =
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                    detail::driver::HardwareManager::GetInstance()
                        .GetRequiredCircularBufferSinkWithMemoryPoolBufferSize(
                            hardwareManagerParameter);
#else
                    detail::driver::HardwareManager::GetInstance()
                        .GetRequiredCircularBufferSinkBufferSize(hardwareManagerParameter);
#endif
            }

            nn::Result hardwareManagerResult{
                detail::driver::HardwareManager::GetInstance().Initialize(
                    workBuffer, workBufferSize, memoryPoolBuffer, memoryPoolBufferSize,
                    circularBufferSinkBuffer, circularBufferSinkBufferSize,
                    hardwareManagerParameter),
            };

            if (pOutResult != nullptr)
                *pOutResult = hardwareManagerResult;

            if (hardwareManagerResult.IsFailure()) {
                if (g_IsInitializedDriverCommandManager) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                    detail::LowLevelVoiceCommand::GetInstance().Finalize();
                    detail::VoiceReplyCommand::GetInstance().Finalize();
                    g_VoiceCommandBufferSize = 0;
#endif

                    detail::DriverCommand::GetInstance().Finalize();
                    detail::DriverCommand::GetInstanceForTaskThread().Finalize();
                    g_SoundThreadCommandBufferSize = 0;
                    g_TaskThreadCommandBufferSize = 0;
                }

                return false;
            }

            ptr += workBufferSize;
            ptrMemoryPool += memoryPoolBufferSize;
        }

        {
            uintptr_t performanceFrameBuffer{0};
            size_t performanceFrameBufferSize{0};
            if (param.enableProfiler) {
                ptr = util::align_up(ptr, 64);
                performanceFrameBuffer = ptr;
                performanceFrameBufferSize =
                    detail::driver::HardwareManager::GetInstance()
                        .GetRequiredPerformanceFramesBufferSize(hardwareManagerParameter);
                ptr += performanceFrameBufferSize * 3;
            }

            g_PerformanceFrameBuffer = reinterpret_cast<void*>(performanceFrameBuffer);
            g_PerformanceFrameBufferSize = performanceFrameBufferSize * 3;
        }

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0) && NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
        const int32_t subMixTotalChannelCount{param.subMixTotalChannelCount};
#elif NN_WARE_VER >= NN_MAKE_VER(5, 0, 0)
        const int32_t subMixTotalChannelCount{
            param.mixBufferCount == SoundSystemParam::InvalidMixBufferCount ?
                param.subMixTotalChannelCount :
                param.mixBufferCount,
        };
#endif

        g_RendererSampleRate = param.rendererSampleRate;
        g_UserEffectCount = param.effectCount;
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        g_CustomSubMixSubMixCount = param.subMixCount;
        g_CustomSubMixMixBufferCount = subMixTotalChannelCount;
#endif
        g_IsProfilerEnabled = param.enableProfiler;
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        g_IsDetailSoundThreadProfilerEnabled = param.enableDetailSoundThreadProfile;
#endif
        g_IsAdditionalEffectBusEnabled = param.enableAdditionalEffectBus;
        g_IsAdditionalSubMixEnabled = param.enableAdditionalSubMix;
        g_IsEffectEnabled = param.enableEffect;
        g_IsRecordingEnabled = param.enableRecordingFinalOutputs;
        g_IsCircularBufferSinkEnabled = param.enableCircularBufferSink;
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        g_IsSubMixEnabled = param.enableSubMix;
        g_IsPresetSubMixEnabled = hardwareManagerParameter.IsPresetSubMixEnabled();
        g_IsStereoModeEnabled = param.enableStereoMode;
#endif
        g_IsSoundThreadEnabled = param.enableSoundThread;
        g_IsVoiceDropEnabled = param.enableVoiceDrop;
        g_IsPreviousSdkVersionLowPassFilterCompatible = param.enableCompatibleLowPassFilter;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        g_IsUnusedEffectChannelMutingEnabled = param.enableUnusedEffectChannelMuting;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
        g_IsUserThreadRenderingEnabled = param.enableUserThreadRendering;
#endif
#else
        g_IsUserThreadRenderingEnabled = param.enableUserThreadRendering;
        g_IsUnusedEffectChannelMutingEnabled = param.enableUnusedEffectChannelMuting;
        g_IsCustomSubMixEnabled = param.enableCustomSubMix;
        g_IsMemoryPoolAttachCheckEnabled = param.enableMemoryPoolAttachCheck;
        g_IsBusMixVolumeEnabled = param.enableBusMixVolume;
        g_IsVolumeThroughModeEnabled = param.enableVolumeThroughMode;
        g_BusCountMax = ClampBusCountMax(param.busCountMax);
#endif
    }

    ptr = util::align_up(ptr, 4096);
    {
        uintptr_t soundThreadStackPtr{ptr};
        ptr += param.soundThreadStackSize;

        g_SoundThreadStackPtr = reinterpret_cast<void*>(soundThreadStackPtr);
        g_SoundThreadStackSize = param.soundThreadStackSize;
    }

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    detail::driver::SoundThread::GetInstance().Initialize(
        g_PerformanceFrameBuffer, g_PerformanceFrameBufferSize, g_IsProfilerEnabled);
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::driver::SoundThread::GetInstance().Initialize(
        g_PerformanceFrameBuffer, g_PerformanceFrameBufferSize, g_IsProfilerEnabled,
        g_IsUserThreadRenderingEnabled);
#else
    detail::driver::SoundThread::GetInstance().Initialize(
        g_PerformanceFrameBuffer, g_PerformanceFrameBufferSize, g_IsProfilerEnabled,
        g_IsDetailSoundThreadProfilerEnabled, g_IsUserThreadRenderingEnabled);
#endif

    {
        uintptr_t loadThreadStackPtr{ptr};
        ptr += param.taskThreadStackSize;

        detail::TaskManager::GetInstance().Initialize(param.enableProfiler);

        g_LoadThreadStackPtr = reinterpret_cast<void*>(loadThreadStackPtr);
        g_LoadThreadStackSize = param.taskThreadStackSize;
#if NN_WARE_VER >= NN_MAKE_VER(5, 0, 0)
        g_TaskThreadFsPriority = param.taskThreadFsPriority;
#endif
    }

    {
        uintptr_t voiceWork{ptr};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(g_VoiceCountMax);
        detail::driver::MultiVoiceManager::GetInstance().Initialize(
            reinterpret_cast<void*>(voiceWork),
            detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(g_VoiceCountMax));
#else
        detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(g_VoiceCountMax,
                                                                            config);
        detail::driver::MultiVoiceManager::GetInstance().Initialize(
            reinterpret_cast<void*>(voiceWork),
            detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(g_VoiceCountMax,
                                                                                config),
            config);
#endif
    }

    {
        void* mem{reinterpret_cast<void*>(ptrMemoryPool)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        const size_t memSize{
            detail::driver::ChannelManager::GetInstance().GetRequiredMemSize(g_VoiceCountMax),
        };
        detail::driver::ChannelManager::GetInstance().Initialize(mem, memSize);
#else
        const size_t memSize{
            detail::driver::ChannelManager::GetInstance().GetRequiredMemSize(
                GetChannelCount(g_VoiceCountMax), config),
        };
        detail::driver::ChannelManager::GetInstance().Initialize(
            mem, memSize, GetChannelCount(g_VoiceCountMax), config);
#endif
    }

    uint16_t attribute{0};
    detail::driver::SequenceSoundPlayer::InitSequenceSoundPlayer();
    if (param.enableTaskThread) {
#if NN_WARE_VER < NN_MAKE_VER(5, 0, 0)
        detail::TaskThread::GetInstance().Create(param.taskThreadPriority, g_LoadThreadStackPtr,
                                                 g_LoadThreadStackSize, param.taskThreadCoreNumber,
                                                 attribute);
#else
        detail::TaskThread::GetInstance().Create(param.taskThreadPriority, g_LoadThreadStackPtr,
                                                 g_LoadThreadStackSize, param.taskThreadCoreNumber,
                                                 attribute, g_TaskThreadFsPriority);
#endif
        g_IsTaskThreadEnabled = true;
    } else {
        g_IsTaskThreadEnabled = false;
    }

#if NN_WARE_VER > NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand::GetInstance().FlushCommand(false);
#endif

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (g_IsSoundThreadEnabled) {
        detail::driver::SoundThread::GetInstance().CreateSoundThread(
            param.soundThreadPriority, g_SoundThreadStackPtr, g_SoundThreadStackSize,
            param.soundThreadCoreNumber, attribute);
    }

    detail::CurveLfo::InitializeCurveTable();
    result = true;
    g_IsInitialized = true;

    return result;

#else
    if (g_IsSoundThreadEnabled) {
        detail::driver::SoundThread::GetInstance().CreateSoundThread(
            param.soundThreadPriority, g_SoundThreadStackPtr, g_SoundThreadStackSize,
            param.soundThreadCoreNumber, attribute);

        detail::CurveLfo::InitializeCurveTable();
        result = true;
        g_IsInitialized = true;

        return result;
    }
#endif

    NN_ABORT;
}

void SoundSystem::detail_InitializeDriverCommandManager(const SoundSystemParam& param,
                                                        uintptr_t workMem,
                                                        [[maybe_unused]] size_t workMemSize,
                                                        [[maybe_unused]] uintptr_t memoryPoolMem,
                                                        [[maybe_unused]] size_t memoryPoolMemSize) {
    if (g_IsInitializedDriverCommandManager)
        return;

    uintptr_t ptr{workMem};
    uintptr_t soundThreadCommandBufferPtr{ptr};
    ptr += param.soundThreadCommandBufferSize;
    uintptr_t taskThreadCommandBufferPtr{ptr};
    ptr += param.taskThreadCommandBufferSize;

    detail::DriverCommand::GetInstance().Initialize(
        reinterpret_cast<void*>(soundThreadCommandBufferPtr), param.soundThreadCommandBufferSize);

    detail::DriverCommand::GetInstanceForTaskThread().Initialize(
        reinterpret_cast<void*>(taskThreadCommandBufferPtr), param.taskThreadCommandBufferSize);

    g_SoundThreadCommandBufferSize = param.soundThreadCommandBufferSize;
    g_TaskThreadCommandBufferSize = param.taskThreadCommandBufferSize;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    uintptr_t lowLevelVoiceCommandBufferPtr{ptr};
    ptr += param.voiceCommandBufferSize;
    detail::LowLevelVoiceCommand::GetInstance().Initialize(
        reinterpret_cast<void*>(lowLevelVoiceCommandBufferPtr), param.voiceCommandBufferSize,
        reinterpret_cast<void*>(memoryPoolMem), memoryPoolMemSize,
        param.voiceCommandWaveBufferPacketCount);

    uintptr_t voiceReplyCommandBufferPtr{ptr};
    detail::VoiceReplyCommand::GetInstance().Initialize(
        reinterpret_cast<void*>(voiceReplyCommandBufferPtr), param.voiceCommandBufferSize);

    g_VoiceCommandBufferSize = param.voiceCommandBufferSize;
#endif

    g_IsInitializedDriverCommandManager = true;
}

bool SoundSystem::Initialize(const SoundSystemParam& param, uintptr_t workMem, size_t workMemSize) {
    return Initialize(nullptr, param, workMem, workMemSize);
}

bool SoundSystem::Initialize(nn::Result* pOutResult, const SoundSystemParam& param,
                             uintptr_t workMem, size_t workMemSize) {
    InitializeBufferSet bufferSet;
    bufferSet.workMem = workMem;
    bufferSet.workMemSize = workMemSize;
    bufferSet.memoryPoolMem = 0;
    bufferSet.memoryPoolMemSize = 0;
    bufferSet.circularBufferSinkMem = 0;
    bufferSet.circularBufferSinkMemSize = 0;

    InitializeBufferSet setupBufferSet;
    SetupInitializeBufferSet(&setupBufferSet, param, bufferSet);

    const bool result{detail_InitializeSoundSystem(pOutResult, param, setupBufferSet)};
    if (result) {
        detail::driver::HardwareManager::GetInstance().AttachMemoryPool(
            &g_MemoryPoolForSoundSystem, reinterpret_cast<void*>(setupBufferSet.memoryPoolMem),
            setupBufferSet.memoryPoolMemSize, true);
    }

    return result;
}

bool SoundSystem::Initialize(const SoundSystemParam& param, uintptr_t workMem, size_t workMemSize,
                             uintptr_t memoryPoolMem, size_t memoryPoolMemSize) {
    return Initialize(nullptr, param, workMem, workMemSize, memoryPoolMem, memoryPoolMemSize);
}

bool SoundSystem::Initialize(Result* pOutResult, const SoundSystemParam& param, uintptr_t workMem,
                             size_t workMemSize, uintptr_t memoryPoolMem,
                             size_t memoryPoolMemSize) {
    InitializeBufferSet bufferSet;
    bufferSet.workMem = workMem;
    bufferSet.workMemSize = workMemSize;
    bufferSet.memoryPoolMem = memoryPoolMem;
    bufferSet.memoryPoolMemSize = memoryPoolMemSize;
    bufferSet.circularBufferSinkMemSize = 0;
    bufferSet.circularBufferSinkMem = 0;

    InitializeBufferSet setupBufferSet;
    SetupInitializeBufferSet(&setupBufferSet, param, bufferSet);

    const bool result{detail_InitializeSoundSystem(pOutResult, param, setupBufferSet)};

    return result;
}

bool SoundSystem::Initialize(const SoundSystemParam& param, InitializeBufferSet& bufferSet) {
    return Initialize(nullptr, param, bufferSet);
}

bool SoundSystem::Initialize(Result* pOutResult, const SoundSystemParam& param,
                             InitializeBufferSet& bufferSet) {
    InitializeBufferSet setupBufferSet;
    SetupInitializeBufferSet(&setupBufferSet, param, bufferSet);

    const bool result{detail_InitializeSoundSystem(pOutResult, param, setupBufferSet)};
    if (result && param.enableMemoryPoolManagement) {
        detail::driver::HardwareManager::GetInstance().AttachMemoryPool(
            &g_MemoryPoolForSoundSystem, reinterpret_cast<void*>(setupBufferSet.memoryPoolMem),
            setupBufferSet.memoryPoolMemSize, true);
    }

    return result;
}

void SoundSystem::SetupInitializeBufferSet(InitializeBufferSet* pOutValue,
                                           const SoundSystemParam& param,
                                           const InitializeBufferSet& bufferSet) {
    g_IsManagingMemoryPool = param.enableMemoryPoolManagement;
    if (g_IsManagingMemoryPool) {
        const uintptr_t workMemEnd{bufferSet.workMem + bufferSet.workMemSize};

        const size_t memoryPoolMemSize{
            util::align_up(GetRequiredMemSizeForMemoryPool(param),
                           audio::MemoryPoolType::AddressAlignment),
        };
        const uintptr_t memoryPoolMem{
            util::align_up(bufferSet.workMem, audio::MemoryPoolType::AddressAlignment),
        };

        pOutValue->workMem = memoryPoolMem + memoryPoolMemSize;
        pOutValue->workMemSize = workMemEnd - pOutValue->workMem;
        pOutValue->memoryPoolMem = memoryPoolMem;
        pOutValue->memoryPoolMemSize = memoryPoolMemSize;
    } else {
        pOutValue->workMem = bufferSet.workMem;
        pOutValue->workMemSize = bufferSet.workMemSize;
        pOutValue->memoryPoolMem = bufferSet.memoryPoolMem;
        pOutValue->memoryPoolMemSize = bufferSet.memoryPoolMemSize;
    }

    if (!param.enableCircularBufferSinkBufferManagement) {
        pOutValue->circularBufferSinkMem = bufferSet.circularBufferSinkMem;
        pOutValue->circularBufferSinkMemSize = bufferSet.circularBufferSinkMemSize;
    } else if (!param.enableCircularBufferSink) {
        pOutValue->circularBufferSinkMem = 0;
        pOutValue->circularBufferSinkMemSize = 0;
    } else {
        const size_t circularBufferSinkMemSize{GetRequiredMemSizeForCircularBufferSink(param)};
        const uintptr_t circularBufferSinkMem{pOutValue->workMem};

        pOutValue->workMem = circularBufferSinkMem + circularBufferSinkMemSize;
        pOutValue->workMemSize -= circularBufferSinkMemSize;
        pOutValue->circularBufferSinkMem = circularBufferSinkMem;
        pOutValue->circularBufferSinkMemSize = circularBufferSinkMemSize;
    }
}

void SoundSystem::Finalize() {
    if (!g_IsInitialized)
        return;

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    if (g_IsPresetSubMixEnabled) {
        const uint32_t tag{detail::DriverCommand::GetInstance().FlushCommand(true)};
        if (g_IsUserThreadRenderingEnabled)
            detail::driver::SoundThread::GetInstance().FrameProcess(UpdateType_AudioFrame);
        detail::DriverCommand::GetInstance().WaitCommandReply(tag);
    }
#endif

    if (g_IsTaskThreadEnabled) {
        detail::TaskManager::GetInstance().CancelAllTask();
        detail::TaskThread::GetInstance().Destroy();
        detail::TaskManager::GetInstance().Finalize();
    } else {
        g_IsTaskThreadEnabled = true;
    }

    if (g_IsSoundThreadEnabled)
        detail::driver::SoundThread::GetInstance().Destroy();
    else
        g_IsSoundThreadEnabled = true;

    detail::driver::ChannelManager::GetInstance().Finalize();

    if (g_IsManagingMemoryPool)
        detail::driver::HardwareManager::GetInstance().DetachMemoryPool(&g_MemoryPoolForSoundSystem,
                                                                        false);
    else
        g_IsManagingMemoryPool = true;

    detail::driver::MultiVoiceManager::GetInstance().Finalize();
    detail::driver::HardwareManager::GetInstance().Finalize();
    detail::driver::SoundThread::GetInstance().Finalize();

    if (g_IsInitializedDriverCommandManager) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        detail::LowLevelVoiceCommand::GetInstance().Finalize();
        detail::VoiceReplyCommand::GetInstance().Finalize();
        g_VoiceCommandBufferSize = 0;
#endif

        detail::DriverCommand::GetInstance().Finalize();
        detail::DriverCommand::GetInstanceForTaskThread().Finalize();
        g_SoundThreadCommandBufferSize = 0;
        g_TaskThreadCommandBufferSize = 0;
        g_IsInitializedDriverCommandManager = false;
    }

    g_IsCircularBufferSinkEnabled = false;
    g_IsCircularBufferSinkWarningDisplayed = false;
    g_IsInitialized = false;
}

void SoundSystem::SetSoundThreadBeginUserCallback(SoundThreadUserCallback callback, uintptr_t arg) {
    detail::driver::SoundThread::GetInstance().RegisterThreadBeginUserCallback(callback, arg);
}

void SoundSystem::ClearSoundThreadBeginUserCallback() {
    detail::driver::SoundThread::GetInstance().ClearThreadBeginUserCallback();
}

void SoundSystem::SetSoundThreadEndUserCallback(SoundThreadUserCallback callback, uintptr_t arg) {
    detail::driver::SoundThread::GetInstance().RegisterThreadEndUserCallback(callback, arg);
}

void SoundSystem::ClearSoundThreadEndUserCallback() {
    detail::driver::SoundThread::GetInstance().ClearThreadEndUserCallback();
}

bool SoundSystem::IsInitialized() {
    return g_IsInitialized;
}

void SoundSystem::SuspendAudioRenderer([[maybe_unused]] TimeSpan fadeTimes) {
    detail::driver::HardwareManager::GetInstance().SuspendAudioRenderer();
}

void SoundSystem::ResumeAudioRenderer([[maybe_unused]] TimeSpan fadeTimes) {
    detail::driver::HardwareManager::GetInstance().ResumeAudioRenderer();
}

void SoundSystem::ExecuteRendering() {
    detail::driver::HardwareManager::GetInstance().ExecuteAudioRendererRendering();
}

int32_t SoundSystem::GetAudioRendererRenderingTimeLimit() {
    return detail::driver::HardwareManager::GetInstance().GetAudioRendererRenderingTimeLimit();
}

void SoundSystem::SetAudioRendererRenderingTimeLimit(int32_t limitPercent) {
    detail::driver::HardwareManager::GetInstance().SetAudioRendererRenderingTimeLimit(limitPercent);
    NN_ABORT_IF_FAIL(nn::ResultSuccess());
}

void SoundSystem::AttachMemoryPool(audio::MemoryPoolType* pMemoryPool, void* address, size_t size) {
    detail::driver::HardwareManager::GetInstance().AttachMemoryPool(pMemoryPool, address, size,
                                                                    true);
}

void SoundSystem::DetachMemoryPool(audio::MemoryPoolType* pMemoryPool) {
    detail::driver::HardwareManager::GetInstance().DetachMemoryPool(pMemoryPool, true);
}

void SoundSystem::DumpMemory() {}

size_t SoundSystem::GetAudioRendererBufferSize() {
    detail::driver::HardwareManager::HardwareManagerParameter parameter;
    SetupHardwareManagerParameterFromCurrentSetting(&parameter);

    if (!IsInitialized())
        return 0;

    return detail::driver::HardwareManager::GetInstance().GetRequiredMemSize(parameter);
}

size_t SoundSystem::GetRecorderBufferSize() {
    detail::driver::HardwareManager::HardwareManagerParameter parameter;
    SetupHardwareManagerParameterFromCurrentSetting(&parameter);

    size_t bufferSize{0};
    if (IsInitialized() && g_IsRecordingEnabled) {
        bufferSize =
            detail::driver::HardwareManager::GetInstance().GetRequiredRecorderWorkBufferSize(
                parameter);
    }

    return bufferSize;
}

size_t SoundSystem::GetUserCircularBufferSinkBufferSize() {
    detail::driver::HardwareManager::HardwareManagerParameter parameter;
    SetupHardwareManagerParameterFromCurrentSetting(&parameter);

    size_t bufferSize{0};
    if (IsInitialized() && g_IsCircularBufferSinkEnabled) {
        bufferSize = detail::driver::HardwareManager::GetInstance()
                         .GetRequiredCircularBufferSinkWithMemoryPoolBufferSize(parameter);
    }

    return bufferSize;
}

size_t SoundSystem::GetLowLevelVoiceAllocatorBufferSize() {
    if (!IsInitialized())
        return 0;

    return detail::driver::HardwareManager::GetInstance().GetRequiredMemSizeForMemoryPool(
        g_VoiceCountMax);
}

size_t SoundSystem::GetMultiVoiceManagerBufferSize() {
    if (!IsInitialized())
        return 0;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    return detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(g_VoiceCountMax);
#else
    return detail::driver::MultiVoiceManager::GetInstance().GetRequiredMemSize(
        g_VoiceCountMax, GetSoundInstanceConfig());
#endif
}

size_t SoundSystem::GetChannelManagerBufferSize() {
    if (!IsInitialized())
        return 0;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    return detail::driver::ChannelManager::GetInstance().GetRequiredMemSize(g_VoiceCountMax);
#else
    return detail::driver::ChannelManager::GetInstance().GetRequiredMemSize(
        GetChannelCount(g_VoiceCountMax), GetSoundInstanceConfig());
#endif
}

size_t SoundSystem::GetDriverCommandBufferSize() {
    return detail::DriverCommand::GetInstance().GetCommandBufferSize();
}

size_t SoundSystem::GetAllocatableDriverCommandSize() {
    return detail::DriverCommand::GetInstance().GetAllocatableCommandSize();
}

size_t SoundSystem::GetAllocatedDriverCommandBufferSize() {
    return detail::DriverCommand::GetInstance().GetAllocatedCommandBufferSize();
}

int32_t SoundSystem::GetAllocatedDriverCommandCount() {
    return detail::DriverCommand::GetInstance().GetAllocatedCommandCount();
}

#if NN_WARE_VER >= NN_MAKE_VER(5, 0, 0)
detail::SoundInstanceConfig SoundSystem::GetSoundInstanceConfig() {
    detail::SoundInstanceConfig config;
    config.isBusMixVolumeEnabled = g_IsBusMixVolumeEnabled;
    config.isVolumeThroughModeEnabled = g_IsVolumeThroughModeEnabled;
    config.busCount = g_BusCountMax;

    return config;
}

detail::SoundInstanceConfig SoundSystem::GetSoundInstanceConfig(const SoundSystemParam& param) {
    detail::SoundInstanceConfig config;
    config.isBusMixVolumeEnabled = param.enableBusMixVolume;
    config.isVolumeThroughModeEnabled = param.enableVolumeThroughMode;
    config.busCount = ClampBusCountMax(param.busCountMax);

    return config;
}
#endif

void SoundSystem::RegisterAudioRendererPerformanceReader(
    AudioRendererPerformanceReader& performanceReader) {
    detail::driver::SoundThread::GetInstance().RegisterAudioRendererPerformanceReader(
        performanceReader);
}

bool SoundSystem::AppendEffect(AuxBus bus, EffectBase* pEffect, void* effectBuffer,
                               size_t effectBufferSize) {
    return AppendEffect(bus, pEffect, effectBuffer, effectBufferSize, OutputDevice_Main);
}

bool SoundSystem::AppendEffect(AuxBus bus, EffectBase* pEffect, void* effectBuffer,
                               size_t effectBufferSize, OutputDevice device) {
    return AppendEffect(bus, pEffect, effectBuffer, effectBufferSize, device, 0);
}

bool SoundSystem::AppendEffect(AuxBus bus, EffectBase* pEffect, void* effectBuffer,
                               size_t effectBufferSize, [[maybe_unused]] OutputDevice device,
                               int32_t subMixIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    switch (pEffect->GetSampleRate()) {
    default:
        NN_UNEXPECTED_DEFAULT;
    case EffectBase::SampleRate_32000:
    case EffectBase::SampleRate_48000: {
        detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
        auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffect>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (command == nullptr)
            return false;
#endif
        command->id = detail::DriverCommandId_AppendEffect;
        command->bus = bus;
        command->effect = pEffect;
        command->effectBuffer = effectBuffer;
        command->effectBufferSize = effectBufferSize;
        command->device = device;
        command->subMixIndex = subMixIndex;

        cmdmgr.PushCommand(command);
        return true;
    }
    }
#else
    return detail::driver::HardwareManager::GetInstance()
        .GetSubMix(subMixIndex)
        .AppendEffect(pEffect, ConvertAuxBusIndexToSubMixBusIndex(bus), effectBuffer,
                      effectBufferSize);
#endif
}

bool SoundSystem::AppendEffect(AuxBus bus, EffectAux* pEffect, void* effectBuffer,
                               size_t effectBufferSize) {
    return AppendEffect(bus, pEffect, effectBuffer, effectBufferSize, OutputDevice_Main);
}

bool SoundSystem::AppendEffect(AuxBus bus, EffectAux* pEffect, void* effectBuffer,
                               size_t effectBufferSize, OutputDevice device) {
    return AppendEffect(bus, pEffect, effectBuffer, effectBufferSize, device, 0);
}

bool SoundSystem::AppendEffect(AuxBus bus, EffectAux* pEffect, void* effectBuffer,
                               size_t effectBufferSize, [[maybe_unused]] OutputDevice device,
                               int32_t subMixIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectAux>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return false;
#endif
    command->id = detail::DriverCommandId_AppendEffectAux;
    command->bus = bus;
    command->effectBuffer = effectBuffer;
    command->effect = pEffect;
    command->effectBufferSize = effectBufferSize;
    command->device = device;
    command->subMixIndex = subMixIndex;

    cmdmgr.PushCommand(command);
    return true;
#else
    return detail::driver::HardwareManager::GetInstance()
        .GetSubMix(subMixIndex)
        .AppendEffect(pEffect, ConvertAuxBusIndexToSubMixBusIndex(bus), effectBuffer,
                      effectBufferSize);
#endif
}

bool SoundSystem::AppendEffectToFinalMix(EffectAux* pEffect, void* effectBuffer,
                                         size_t effectBufferSize) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectForMix>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return false;
#endif
    command->id = detail::DriverCommandId_AppendEffectAuxToFinalMix;
    command->effect = pEffect;
    command->effectBuffer = effectBuffer;
    command->effectBufferSize = effectBufferSize;

    cmdmgr.PushCommand(command);
    return true;
#else
    return detail::driver::HardwareManager::GetInstance().GetFinalMix().AppendEffect(
        pEffect, effectBuffer, effectBufferSize);
#endif
}

bool SoundSystem::AppendEffectToAdditionalSubMix(EffectAux* pEffect, void* effectBuffer,
                                                 size_t effectBufferSize) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectForMix>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return false;
#endif
    command->id = detail::DriverCommandId_AppendEffectAuxToAdditionalSubMix;
    command->effect = pEffect;
    command->effectBuffer = effectBuffer;
    command->effectBufferSize = effectBufferSize;

    cmdmgr.PushCommand(command);
    return true;
#else
    return detail::driver::HardwareManager::GetInstance().GetAdditionalSubMix().AppendEffect(
        pEffect, AdditionalSubMixBusIndex, effectBuffer, effectBufferSize);
#endif
}

size_t SoundSystem::GetRequiredEffectAuxBufferSize(const EffectAux* pEffect) {
    return detail::driver::HardwareManager::GetInstance().GetRequiredEffectAuxBufferSize(pEffect);
}

void SoundSystem::RemoveEffect(AuxBus bus, EffectBase* pEffect) {
    RemoveEffect(bus, pEffect, OutputDevice_Main);
}

void SoundSystem::RemoveEffect(AuxBus bus, EffectBase* pEffect, OutputDevice device) {
    RemoveEffect(bus, pEffect, device, 0);
}

void SoundSystem::RemoveEffect(AuxBus bus, EffectBase* pEffect,
                               [[maybe_unused]] OutputDevice device, int32_t subMixIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffect>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_RemoveEffect;
    command->effect = pEffect;
    command->bus = bus;
    command->device = device;
    command->subMixIndex = subMixIndex;

    cmdmgr.PushCommand(command);
    uint32_t tag{cmdmgr.FlushCommand(true)};
    cmdmgr.WaitCommandReply(tag);
#else
    detail::driver::HardwareManager::GetInstance()
        .GetSubMix(subMixIndex)
        .RemoveEffect(pEffect, ConvertAuxBusIndexToSubMixBusIndex(bus));
#endif
}

void SoundSystem::RemoveEffect(AuxBus bus, EffectAux* pEffect) {
    RemoveEffect(bus, pEffect, OutputDevice_Main);
}

void SoundSystem::RemoveEffect(AuxBus bus, EffectAux* pEffect, OutputDevice device) {
    RemoveEffect(bus, pEffect, device, 0);
}

void SoundSystem::RemoveEffect(AuxBus bus, EffectAux* pEffect, [[maybe_unused]] OutputDevice device,
                               int32_t subMixIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectAux>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_RemoveEffectAux;
    command->effect = pEffect;
    command->bus = bus;
    command->device = device;
    command->subMixIndex = subMixIndex;

    cmdmgr.PushCommand(command);
    uint32_t tag{cmdmgr.FlushCommand(true)};
    cmdmgr.WaitCommandReply(tag);
#else
    detail::driver::HardwareManager::GetInstance()
        .GetSubMix(subMixIndex)
        .RemoveEffect(pEffect, ConvertAuxBusIndexToSubMixBusIndex(bus));
#endif
}

void SoundSystem::RemoveEffectFromFinalMix(EffectAux* pEffect) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectForMix>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_RemoveEffectAuxFromFinalMix;
    command->effect = pEffect;

    cmdmgr.PushCommand(command);
    uint32_t tag{cmdmgr.FlushCommand(true)};
    cmdmgr.WaitCommandReply(tag);
#else
    detail::driver::HardwareManager::GetInstance().GetFinalMix().RemoveEffect(pEffect);
#endif
}

void SoundSystem::RemoveEffectFromAdditionalSubMix(EffectAux* pEffect) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectForMix>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_RemoveEffectAuxFromAdditionalSubMix;
    command->effect = pEffect;

    cmdmgr.PushCommand(command);
    uint32_t tag{cmdmgr.FlushCommand(true)};
    cmdmgr.WaitCommandReply(tag);
#else
    detail::driver::HardwareManager::GetInstance().GetAdditionalSubMix().RemoveEffect(
        pEffect, AdditionalSubMixBusIndex);
#endif
}

void SoundSystem::ClearEffect(AuxBus bus) {
    ClearEffect(bus, OutputDevice_Main);
}

void SoundSystem::ClearEffect(AuxBus bus, OutputDevice device) {
    ClearEffect(bus, device, 0);
}

void SoundSystem::ClearEffect(AuxBus bus, [[maybe_unused]] OutputDevice device,
                              int32_t subMixIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffect>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_ClearEffect;
    command->bus = bus;
    command->device = device;
    command->subMixIndex = subMixIndex;

    cmdmgr.PushCommand(command);
    uint32_t tag{cmdmgr.FlushCommand(true)};
    cmdmgr.WaitCommandReply(tag);
#else
    detail::driver::HardwareManager::GetInstance().GetSubMix(subMixIndex).ClearEffect(bus);
#endif
}

void SoundSystem::ClearEffectFromFinalMix() {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectForMix>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_ClearEffectFromFinalMix;

    cmdmgr.PushCommand(command);
    uint32_t tag{cmdmgr.FlushCommand(true)};
    cmdmgr.WaitCommandReply(tag);
#else
    detail::driver::HardwareManager::GetInstance().GetFinalMix().ClearEffect();
#endif
}

void SoundSystem::ClearEffectFromAdditionalSubMix() {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandEffectForMix>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_ClearEffectFromAdditionalSubMix;

    cmdmgr.PushCommand(command);
    uint32_t tag{cmdmgr.FlushCommand(true)};
    cmdmgr.WaitCommandReply(tag);
#else
    detail::driver::HardwareManager::GetInstance().GetAdditionalSubMix().ClearEffect(
        AdditionalSubMixBusIndex);
#endif
}

bool SoundSystem::IsClearEffectFinished(AuxBus bus) {
    return IsClearEffectFinished(bus, OutputDevice_Main);
}

bool SoundSystem::IsClearEffectFinished(AuxBus bus, OutputDevice device) {
    return IsClearEffectFinished(bus, device, 0);
}

bool SoundSystem::IsClearEffectFinished(AuxBus bus, [[maybe_unused]] OutputDevice device,
                                        int32_t subMixIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    return detail::driver::HardwareManager::GetInstance().IsFinishedClearEffect(bus, device,
                                                                                subMixIndex);
#else
    return !detail::driver::HardwareManager::GetInstance()
                .GetSubMix(subMixIndex)
                .HasEffect(ConvertAuxBusIndexToSubMixBusIndex(bus));
#endif
}

bool SoundSystem::IsClearEffectFromFinalMixFinished() {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    return detail::driver::HardwareManager::GetInstance().IsFinishedClearEffectFromFinalMix();
#else
    return !detail::driver::HardwareManager::GetInstance().GetFinalMix().HasEffect(0);
#endif
}

bool SoundSystem::IsClearEffectFromAdditionalSubMixFinished() {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    return detail::driver::HardwareManager::GetInstance()
        .IsFinishedClearEffectFromAdditionalSubMix();
#else
    return !detail::driver::HardwareManager::GetInstance().GetAdditionalSubMix().HasEffect(
        AdditionalSubMixBusIndex);
#endif
}

void SoundSystem::SetAuxBusVolume(AuxBus bus, float volume, TimeSpan fadeTimes) {
    return SetAuxBusVolume(bus, volume, fadeTimes, 0);
}

void SoundSystem::SetAuxBusVolume(AuxBus bus, float volume, TimeSpan fadeTimes,
                                  int32_t subMixIndex) {
    const int FadeTimesMsec{static_cast<int>(fadeTimes.GetMilliSeconds())};
    const int SoundFrameIntervalMsec{5};
    const int FadeFrames{(FadeTimesMsec + 4) / SoundFrameIntervalMsec};

    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandAuxBusVolume>()};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (command == nullptr)
        return;
#endif
    command->id = detail::DriverCommandId_AuxBusVolume;
    command->bus = bus;
    command->subMixIndex = subMixIndex;
    command->volume = volume;
    command->fadeFrames = FadeFrames;

    cmdmgr.PushCommand(command);
}

float SoundSystem::GetAuxBusVolume(AuxBus bus) {
    return GetAuxBusVolume(bus, 0);
}

float SoundSystem::GetAuxBusVolume(AuxBus bus, int32_t subMixIndex) {
    return detail::driver::HardwareManager::GetInstance().GetAuxBusVolume(bus, subMixIndex);
}

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
void SoundSystem::SetMainBusChannelVolumeForAdditionalEffect(float volume, int32_t srcChannelIndex,
                                                             int32_t destChannelIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandMainBusVolumeForAdditionalEffect>()};
    command->id = detail::DriverCommandId_MainBusVolumeForAdditionalEffect;
    command->volume = volume;
    command->srcChannelIndex = srcChannelIndex;
    command->destChannelIndex = destChannelIndex;

    cmdmgr.PushCommand(command);
#else
    detail::driver::HardwareManager::GetInstance().SetMainBusChannelVolumeForAdditionalEffect(
        volume, srcChannelIndex, destChannelIndex);
#endif
}

float SoundSystem::GetMainBusChannelVolumeForAdditionalEffect(int32_t srcChannelIndex,
                                                              int32_t destChannelIndex) {
    return detail::driver::HardwareManager::GetInstance()
        .GetMainBusChannelVolumeForAdditionalEffect(srcChannelIndex, destChannelIndex);
}

void SoundSystem::SetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus, float volume,
                                                            int32_t srcChannelIndex,
                                                            int32_t destChannelIndex) {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    detail::DriverCommand& cmdmgr{detail::DriverCommand::GetInstance()};
    auto* command{cmdmgr.AllocCommand<detail::DriverCommandAuxBusVolumeForAdditionalEffect>()};
    command->id = detail::DriverCommandId_AuxBusVolumeForAdditionalEffect;
    command->bus = bus;
    command->volume = volume;
    command->srcChannelIndex = srcChannelIndex;
    command->destChannelIndex = destChannelIndex;

    cmdmgr.PushCommand(command);
#else
    detail::driver::HardwareManager::GetInstance().SetAuxBusChannelVolumeForAdditionalEffect(
        bus, volume, srcChannelIndex, destChannelIndex);
#endif
}

float SoundSystem::GetAuxBusChannelVolumeForAdditionalEffect(AuxBus bus, int32_t srcChannelIndex,
                                                             int32_t destChannelIndex) {
    return detail::driver::HardwareManager::GetInstance().GetAuxBusChannelVolumeForAdditionalEffect(
        bus, srcChannelIndex, destChannelIndex);
}

void SoundSystem::SetAllAuxBusChannelVolumeForAdditionalEffect(float volume,
                                                               int32_t srcChannelIndex,
                                                               int32_t destChannelIndex) {
    detail::driver::HardwareManager::GetInstance();
    const int32_t auxBusCountForAdditionalEffect{2};
    for (int i{0}; i < auxBusCountForAdditionalEffect; ++i)
        SetAuxBusChannelVolumeForAdditionalEffect(static_cast<AuxBus>(i), volume, srcChannelIndex,
                                                  destChannelIndex);
}

void SoundSystem::SetAllBusChannelVolumeForAdditionalEffect(float volume, int32_t srcChannelIndex,
                                                            int32_t destChannelIndex) {
    SetMainBusChannelVolumeForAdditionalEffect(volume, srcChannelIndex, destChannelIndex);
    SetAllAuxBusChannelVolumeForAdditionalEffect(volume, srcChannelIndex, destChannelIndex);
}
#endif

void SoundSystem::VoiceCommandProcess(UpdateType updateType, uint32_t frameCount) {
    if (!g_IsInitialized)
        return;

    detail::driver::SoundThread& soundThread{detail::driver::SoundThread::GetInstance()};
    detail::LowLevelVoiceCommand& lowLevelVoiceCommand{detail::LowLevelVoiceCommand::GetInstance()};

    while (lowLevelVoiceCommand.GetCommandListCount() < frameCount) {
        soundThread.FrameProcess(updateType);
        lowLevelVoiceCommand.RecvCommandReply();
        lowLevelVoiceCommand.FlushCommand(true, false);
    }
}

void SoundSystem::VoiceCommandProcess(uint32_t frameCount) {
    VoiceCommandProcess(UpdateType_AudioFrame, frameCount);
}

void SoundSystem::VoiceCommandUpdate() {
    if (g_IsSoundThreadEnabled)
        return;

    detail::driver::SoundThread::GetInstance().UpdateLowLevelVoices();
    detail::driver::SoundThread::GetInstance().EffectFrameProcess();
    detail::driver::HardwareManager::GetInstance().RequestUpdateAudioRenderer();
}

size_t SoundSystem::GetPerformanceFrameBufferSize() {
    return g_PerformanceFrameBufferSize / detail::MaxPerformanceBufferCount;
}

int32_t SoundSystem::GetDroppedLowLevelVoiceCount() {
    return detail::driver::HardwareManager::GetInstance().GetDroppedLowLevelVoiceCount();
}

void SoundSystem::RegisterSoundThreadUpdateProfileReader(
    SoundThreadUpdateProfileReader& profileReader) {
    detail::driver::SoundThread::GetInstance().RegisterSoundThreadUpdateProfileReader(
        profileReader);
}

void SoundSystem::UnregisterSoundThreadUpdateProfileReader(
    SoundThreadUpdateProfileReader& profileReader) {
    detail::driver::SoundThread::GetInstance().UnregisterSoundThreadUpdateProfileReader(
        profileReader);
}

void SoundSystem::RegisterSoundThreadInfoRecorder(SoundThreadInfoRecorder& recorder) {
    detail::driver::SoundThread::GetInstance().RegisterSoundThreadInfoRecorder(recorder);
}

void SoundSystem::UnregisterSoundThreadInfoRecorder(SoundThreadInfoRecorder& recorder) {
    detail::driver::SoundThread::GetInstance().UnregisterSoundThreadInfoRecorder(recorder);
}

size_t SoundSystem::ReadCircularBufferSink(void* pOutBuffer, size_t bufferSize) {
    if (!g_IsCircularBufferSinkEnabled) {
        if (!g_IsCircularBufferSinkWarningDisplayed)
            g_IsCircularBufferSinkWarningDisplayed = true;

        return 0;
    }

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    return detail::driver::HardwareManager::ReadUserCircularBufferSink(pOutBuffer, bufferSize);
#else
    return detail::driver::HardwareManager::GetInstance().ReadUserCircularBufferSink(pOutBuffer,
                                                                                     bufferSize);
#endif
}

// NON_MATCHING on SMO specifically
size_t SoundSystem::GetCircularBufferSinkBufferSize() {
    return detail::driver::HardwareManager::GetInstance().GetUserCircularBufferSinkBufferSize();
}

int32_t SoundSystem::GetRendererSampleCount() {
    return detail::driver::HardwareManager::GetInstance().GetRendererSampleCount();
}

int32_t SoundSystem::GetRendererChannelCountMax() {
    return detail::driver::HardwareManager::GetInstance().GetChannelCountMax();
}

void SoundSystem::StopCircularBufferSink() {
    detail::driver::HardwareManager& manager{detail::driver::HardwareManager::GetInstance()};
    if (manager.GetUserCircularBufferSinkState() != CircularBufferSinkState_Invalid)
        manager.StopUserCircularBufferSink();
}

void SoundSystem::StartCircularBufferSink() {
    detail::driver::HardwareManager& manager{detail::driver::HardwareManager::GetInstance()};
    if (manager.GetUserCircularBufferSinkState() != CircularBufferSinkState_Invalid)
        manager.StartUserCircularBufferSink(false);
}

CircularBufferSinkState SoundSystem::GetCircularBufferSinkState() {
    return detail::driver::HardwareManager::GetInstance().GetUserCircularBufferSinkState();
}

void SoundSystem::SetupHardwareManagerParameterFromCurrentSetting(
    detail::driver::HardwareManager::HardwareManagerParameter* pOutValue) {
    pOutValue->SetRendererSampleRate(g_RendererSampleRate);
    pOutValue->SetUserEffectCount(g_UserEffectCount);
    pOutValue->SetProfilerEnabled(g_IsProfilerEnabled);
    pOutValue->SetVoiceCount(g_VoiceCountMax);
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    pOutValue->SetAdditionalSubMixEnabled(g_IsAdditionalSubMixEnabled);
#endif
    pOutValue->SetEffectEnabled(g_IsEffectEnabled);
    pOutValue->SetRecordingEnabled(g_IsRecordingEnabled);
    pOutValue->SetUserCircularBufferSinkEnabled(g_IsCircularBufferSinkEnabled);
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    pOutValue->SetStereoModeEnabled(g_IsStereoModeEnabled);
#endif
    pOutValue->SetSoundThreadEnabled(g_IsSoundThreadEnabled);
    pOutValue->SetVoiceDropEnabled(g_IsVoiceDropEnabled);
    pOutValue->SetPreviousSdkVersionLowPassFilterCompatible(
        g_IsPreviousSdkVersionLowPassFilterCompatible);
    pOutValue->SetUnusedEffectChannelMutingEnabled(g_IsUnusedEffectChannelMutingEnabled);
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    pOutValue->SetUserThreadRenderingEnabled(g_IsUserThreadRenderingEnabled);
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    pOutValue->SetSubMixParameter(g_IsStereoModeEnabled, g_IsEffectEnabled, g_IsSubMixEnabled,
                                  g_IsAdditionalEffectBusEnabled, g_IsAdditionalSubMixEnabled,
                                  g_IsCustomSubMixEnabled, g_CustomSubMixSubMixCount,
                                  g_CustomSubMixMixBufferCount);

    pOutValue->SetMemoryPoolAttachCheckEnabled(g_IsMemoryPoolAttachCheckEnabled);
#endif
}

}  // namespace nn::atk
