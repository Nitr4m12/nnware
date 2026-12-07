#include <nn/atk/atk_SoundThread.h>

#include <nn/audio.h>
#include <nn/diag.h>

#include <nn/atk/atk_ChannelManager.h>
#include <nn/atk/atk_DriverCommand.h>
#include <nn/atk/atk_MultiVoiceManager.h>
#include <nn/atk/atk_VoiceCommand.h>
#include <nn/atk/fnd/os/atkfnd_ScopedLock.h>

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
namespace {

void GetTick(nn::os::Tick* pVariable) {
    *pVariable = nn::os::GetSystemTick();
}

void DoNothing([[maybe_unused]] nn::os::Tick* pVariable) {}

}  // anonymous namespace
#endif

namespace nn::atk::detail::driver {

SoundThread::SoundThread() = default;

SoundThread& SoundThread::GetInstance() {
    static SoundThread instance;
    return instance;
}

SoundThread::~SoundThread() = default;

bool SoundThread::CreateSoundThread(int32_t threadPriority, void* stackBase, size_t stackSize,
                                    int32_t idealCoreNumber, uint32_t affinityMask) {
    m_SoundThreadAffinityMask = affinityMask;

    fnd::Thread::RunArgs args;
    args.name = "nn::atk::detail::driver::SoundThread";
    args.stack = stackBase;
    args.stackSize = stackSize;
    args.idealCoreNumber = idealCoreNumber;
    args.affinityMask = static_cast<fnd::Thread::AffinityMask>(affinityMask);
    args.priority = threadPriority;
    args.param = nullptr;
    args.handler = this;

    m_CreateFlag = m_Thread.Run(args);

    return m_CreateFlag;
}

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
void SoundThread::Initialize(void* performanceFrameBuffer, size_t performanceFrameBufferSize,
                             bool isProfilingEnabled)
#elif NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void SoundThread::Initialize(void* performanceFrameBuffer, size_t performanceFrameBufferSize,
                             bool isProfilingEnabled, bool isUserThreadRenderingEnabled)
#else
void SoundThread::Initialize(void* performanceFrameBuffer, size_t performanceFrameBufferSize,
                             bool isProfilingEnabled, bool isDetailSoundThreadProfilerEnabled,
                             bool isUserThreadRenderingEnabled)
#endif
{
    uintptr_t ptr{reinterpret_cast<uintptr_t>(performanceFrameBuffer)};

    m_pAudioRendererPerformanceReader = nullptr;
    m_CurrentPerformanceFrameBufferIndex = 0;
    m_IsProfilingEnabled = isProfilingEnabled;
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    m_pSoundThreadProfileFunc = isDetailSoundThreadProfilerEnabled ? GetTick : DoNothing;
#endif
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    m_IsUserThreadRenderingEnabled = isUserThreadRenderingEnabled;
#endif
    m_RendererEventWaitTimeMilliSeconds = 0;

    const size_t bufferSize{performanceFrameBufferSize / MaxPerformanceBufferCount};
    m_PerformanceFrameUpdateBufferSize = bufferSize;

    for (int i{0}; i < 3; ++i) {
        m_pPerformanceFrameUpdateBuffer[i] = reinterpret_cast<void*>(ptr);
        ptr += bufferSize;
    }

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    VirtualVoiceManager::GetInstance().Initialize();
#endif
}

void SoundThread::Destroy() {
    if (!m_CreateFlag)
        return;

    m_BlockingQueue.Jam(Message_Shutdown);

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    if (m_IsUserThreadRenderingEnabled)
        HardwareManager::GetInstance().ExecuteAudioRendererRendering();
#endif

    m_Thread.WaitForExit();
    m_Thread.Release();

    m_SoundThreadAffinityMask = fnd::Thread::AffinityMask_CoreDefault;
    m_CreateFlag = false;
}

void SoundThread::Finalize() {
    for (auto itr{m_PlayerCallbackList.begin()}; itr != m_PlayerCallbackList.end();) {
        auto curItr{itr++};
        curItr->OnShutdownSoundThread();
    }

    m_pAudioRendererPerformanceReader = nullptr;
    m_CurrentPerformanceFrameBufferIndex = 0;
    m_PerformanceFrameUpdateBufferSize = 0;

    for (int i{0}; i < 3; ++i)
        m_pPerformanceFrameUpdateBuffer[i] = nullptr;
}

void SoundThread::UpdateLowLevelVoices() {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    LowLevelVoiceCommand::GetInstance().ProcessCommand();
#endif
    OutputMode outputMode{HardwareManager::GetInstance().GetOutputMode(OutputDevice_Main)};
    HardwareManager::GetInstance().GetLowLevelVoiceAllocator().UpdateAllVoiceState(outputMode);
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    VirtualVoiceManager::GetInstance().UpdateVoiceInfo();
#endif
}

void SoundThread::ForceWakeup() {
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
    m_BlockingQueue.TrySend(Message_ForceWakeup);
#endif
}

void SoundThread::RegisterSoundFrameUserCallback(SoundFrameUserCallback callback, uintptr_t arg) {
    SoundThreadLock lock{};

    m_UserCallbackArg = arg;
    m_UserCallback = callback;
}

void SoundThread::ClearSoundFrameUserCallback() {
    SoundThreadLock lock{};

    m_UserCallback = nullptr;
    m_UserCallbackArg = 0;
}

void SoundThread::RegisterThreadBeginUserCallback(SoundThreadUserCallback callback, uintptr_t arg) {
    SoundThreadLock lock{};

    m_ThreadBeginUserCallbackArg = arg;
    m_ThreadBeginUserCallback = callback;
}

void SoundThread::ClearThreadBeginUserCallback() {
    SoundThreadLock lock{};

    m_ThreadBeginUserCallback = nullptr;
    m_ThreadBeginUserCallbackArg = 0;
}

void SoundThread::RegisterThreadEndUserCallback(SoundThreadUserCallback callback, uintptr_t arg) {
    SoundThreadLock lock{};

    m_ThreadEndUserCallbackArg = arg;
    m_ThreadEndUserCallback = callback;
}

void SoundThread::ClearThreadEndUserCallback() {
    SoundThreadLock lock{};

    m_ThreadEndUserCallback = nullptr;
    m_ThreadEndUserCallbackArg = 0;
}

void SoundThread::RegisterSoundFrameCallback(SoundFrameCallback* callback) {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_CriticalSection};

    m_SoundFrameCallbackList.push_back(*callback);
}

void SoundThread::UnregisterSoundFrameCallback(SoundFrameCallback* callback) {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_CriticalSection};

    m_SoundFrameCallbackList.erase(m_SoundFrameCallbackList.iterator_to(*callback));
}

void SoundThread::RegisterPlayerCallback(PlayerCallback* callback) {
    m_PlayerCallbackList.push_back(*callback);
}

void SoundThread::UnregisterPlayerCallback(PlayerCallback* callback) {
    m_PlayerCallbackList.erase(m_PlayerCallbackList.iterator_to(*callback));
}

void SoundThread::LockAtkStateAndParameterUpdate() {
    m_UpdateAtkStateAndParameterSection.Lock();
}

void SoundThread::UnlockAtkStateAndParameterUpdate() {
    m_UpdateAtkStateAndParameterSection.Unlock();
}

void SoundThread::RegisterAudioRendererPerformanceReader(
    AudioRendererPerformanceReader& performanceReader) {
    m_pAudioRendererPerformanceReader = &performanceReader;
}

void SoundThread::RegisterSoundThreadUpdateProfileReader(
    SoundThreadUpdateProfileReader& profileReader) {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_LockUpdateProfile};

    m_UpdateProfileReaderList.push_back(profileReader);
}

void SoundThread::UnregisterSoundThreadUpdateProfileReader(
    SoundThreadUpdateProfileReader& profileReader) {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_LockUpdateProfile};

    m_UpdateProfileReaderList.erase(m_UpdateProfileReaderList.iterator_to(profileReader));
}

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
void SoundThread::RegisterSoundThreadInfoRecorder(ThreadInfoRecorder& recorder) {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_LockRecordInfo};

    m_InfoRecorderList.push_back(recorder);
}

void SoundThread::UnregisterSoundThreadInfoRecorder(ThreadInfoRecorder& recorder) {
    fnd::ScopedLock<fnd::CriticalSection> lock{m_LockRecordInfo};

    m_InfoRecorderList.erase(m_InfoRecorderList.iterator_to(recorder));
}
#endif

void SoundThread::FrameProcess(UpdateType updateType) {
    m_CriticalSection.Lock();

    audio::AudioRendererConfig& config{HardwareManager::GetInstance().GetAudioRendererConfig()};
    void* performanceFrameBuffer{};

    if (m_IsProfilingEnabled) {
        {
            HardwareManager::UpdateAudioRendererScopedLock lock{};
            performanceFrameBuffer = audio::SetPerformanceFrameBuffer(
                &config, m_pPerformanceFrameUpdateBuffer[m_CurrentPerformanceFrameBufferIndex],
                m_PerformanceFrameUpdateBufferSize);
        }

        ++m_CurrentPerformanceFrameBufferIndex;
        if (m_CurrentPerformanceFrameBufferIndex > 2)
            m_CurrentPerformanceFrameBufferIndex = 0;
    }

    os::Tick beginTick{os::GetSystemTick()};

    m_UpdateAtkStateAndParameterSection.Lock();

    for (auto itr{m_SoundFrameCallbackList.begin()}; itr != m_SoundFrameCallbackList.end();) {
        auto curItr{itr++};
        curItr->OnBeginSoundFrame();
    }

    uint32_t nwVoiceCount{0};

    if (updateType == UpdateType_AudioFrame)
        MultiVoiceManager::GetInstance().UpdateAudioFrameVoiceStatus();
    else
        MultiVoiceManager::GetInstance().UpdateAllVoiceStatus();

    while (DriverCommand::GetInstanceForTaskThread().ProcessCommand()) {
    };
    while (DriverCommand::GetInstance().ProcessCommand()) {
    };

    for (auto itr{m_PlayerCallbackList.begin()}; itr != m_PlayerCallbackList.end();) {
        auto curItr{itr++};
        if (updateType == UpdateType_AudioFrame)
            curItr->OnUpdateFrameSoundThreadWithAudioFrameFrequency();
        else
            curItr->OnUpdateFrameSoundThread();
    }

    if (updateType == UpdateType_AudioFrame) {
        ChannelManager::GetInstance().UpdateAudioFrameChannel();
        MultiVoiceManager::GetInstance().UpdateAudioFrameVoices();
    } else {
        ChannelManager::GetInstance().UpdateAllChannel();
        MultiVoiceManager::GetInstance().UpdateAllVoices();
    }

    m_UpdateAtkStateAndParameterSection.Unlock();

    HardwareManager::GetInstance().Update();
    Util::CalcRandom();

    m_UpdateAtkStateAndParameterSection.Lock();

    for (auto itr{m_SoundFrameCallbackList.begin()}; itr != m_SoundFrameCallbackList.end();) {
        auto curItr{itr++};
        curItr->OnEndSoundFrame();
    }

    m_UpdateAtkStateAndParameterSection.Unlock();

    if (m_UserCallback != nullptr)
        m_UserCallback(m_UserCallbackArg);

    HardwareManager::GetInstance().UpdateRecorder();

    m_CriticalSection.Unlock();

    os::Tick endTick{os::GetSystemTick()};

    if (performanceFrameBuffer != nullptr && m_IsProfilingEnabled) {
        audio::PerformanceInfo performanceInfo;

        if (performanceInfo.SetBuffer(performanceFrameBuffer, m_PerformanceFrameUpdateBufferSize)) {
            do {
                RecordPerformanceInfo(performanceInfo, m_LastPerformanceFrameBegin,
                                      m_LastPerformanceFrameEnd, nwVoiceCount);
            } while (performanceInfo.MoveToNextFrame());
        }

        if (m_pAudioRendererPerformanceReader != nullptr)
            m_pAudioRendererPerformanceReader->Record(
                performanceFrameBuffer, m_PerformanceFrameUpdateBufferSize, beginTick);
    }

    m_LastPerformanceFrameBegin = beginTick;
    m_LastPerformanceFrameEnd = endTick;
}

void SoundThread::RecordPerformanceInfo(audio::PerformanceInfo& src, os::Tick beginTick,
                                        os::Tick endTick, uint32_t nwVoiceCount) {
    if (m_ProfileReaderList.empty())
        return;

    SoundProfile dst;
    int32_t numVoices{0};
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    int32_t totalVoiceProcessingTime{0};
#endif
    int32_t performanceEntryCount{0};
    const audio::PerformanceEntry* performanceEntries{src.GetEntries(&performanceEntryCount)};

    dst.rendererFrameProcess.begin = 0;
    dst.rendererFrameProcess.end = TimeSpan::FromMicroSeconds(src.GetTotalProcessingTime());

    dst.voiceProcess.begin = 0;
    for (int i{0}; i < performanceEntryCount; ++i) {
        const audio::PerformanceEntry& performanceEntry{performanceEntries[i]};

        TimeRange time;
        time.begin = TimeSpan::FromMicroSeconds(performanceEntry.startTime);
        time.end = TimeSpan::FromMicroSeconds(performanceEntry.startTime +
                                              performanceEntry.processingTime);

        switch (static_cast<uint8_t>(performanceEntry.entryType)) {
        case audio::PerformanceEntryType_Voice:
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
            dst.voiceProcess.end += TimeSpan::FromMicroSeconds(performanceEntry.processingTime);
#else
            totalVoiceProcessingTime += performanceEntry.processingTime;
#endif
            dst._voiceIdTable[numVoices] = performanceEntry.id;
            dst._voiceProcessTable[numVoices] = time;
            ++numVoices;
            break;
        case audio::PerformanceEntryType_SubMix: {
            const HardwareManager& hardwareManager{HardwareManager::GetInstance()};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            if (hardwareManager.IsPresetSubMixEnabled() &&
                audio::GetSubMixNodeId(&hardwareManager.GetSubMix(0)) == performanceEntry.id) {
                dst.mainMixProcess = time;
                break;
            }

            if (hardwareManager.IsAdditionalEffectEnabled() &&
                audio::GetSubMixNodeId(&hardwareManager.GetSubMix(1)) == performanceEntry.id) {
                dst._additionalSubMixProcess = time;
                break;
            }
#else
            if (hardwareManager.IsPresetSubMixEnabled()) {
                if (audio::GetSubMixNodeId(hardwareManager.GetSubMix(0).GetAudioSubMixInstance()) ==
                    performanceEntry.id) {
                    dst.mainMixProcess = time;
                    break;
                }

                if (hardwareManager.IsAdditionalEffectEnabled() &&
                    audio::GetSubMixNodeId(hardwareManager.GetSubMix(1).GetAudioSubMixInstance()) ==
                        performanceEntry.id) {
                    dst._additionalSubMixProcess = time;
                    break;
                }

                break;
            }

            if (audio::GetSubMixNodeId(hardwareManager.GetSubMix(0).GetAudioSubMixInstance()) ==
                performanceEntry.id) {
                dst.mainMixProcess = time;
                break;
            }

            if (hardwareManager.GetSubMixCount() > 1) {
                if (audio::GetSubMixNodeId(hardwareManager.GetSubMix(1).GetAudioSubMixInstance()) ==
                    performanceEntry.id) {
                    dst._additionalSubMixProcess = time;
                    break;
                }
            }
#endif
            break;
        }
        case audio::PerformanceEntryType_FinalMix:
            dst.finalMixProcess = time;
            break;
        case audio::PerformanceEntryType_Sink: {
            const HardwareManager& hardwareManager{HardwareManager::GetInstance()};
            if (
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
                !m_IsUserThreadRenderingEnabled &&
#endif
                audio::GetSinkNodeId(&hardwareManager.GetDeviceSink()) == performanceEntry.id) {
                dst.sinkProcess = time;
                break;
            }

            if (
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
                hardwareManager.IsCircularBufferSinkEnabled() &&
#else
                hardwareManager.GetUserCircularBufferSinkState() !=
                    CircularBufferSinkState_Invalid &&
#endif
                audio::GetSinkNodeId(&hardwareManager.GetUserCircularBufferSink()) ==
                    performanceEntry.id) {
                dst.circularBufferSinkProcess = time;
                break;
            }

            break;
        }
        default:
            break;
        }
    }

    dst.nwFrameProcess.begin = beginTick;
    dst.nwFrameProcess.end = endTick;
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    dst.voiceProcess.end = TimeSpan::FromMicroSeconds(totalVoiceProcessingTime);
#endif
    dst.rendererVoiceCount = numVoices;
    dst.nwVoiceCount = nwVoiceCount;
    dst.totalVoiceCount = numVoices + nwVoiceCount;
    dst.nwFrameProcessTick = (dst.nwFrameProcess.end - dst.nwFrameProcess.begin).GetInt64Value();

    for (auto it{m_ProfileReaderList.begin()}; it != m_ProfileReaderList.end(); ++it)
        it->Record(dst);
}

void SoundThread::EffectFrameProcess() {
    HardwareManager::GetInstance().UpdateEffect();
}

void SoundThread::RecordUpdateProfile(const SoundThreadUpdateProfile& updateProfile) {
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    if (m_UpdateProfileReaderList.empty())
        return;
#endif

    {
        fnd::ScopedLock<fnd::CriticalSection> lock{m_LockUpdateProfile};

        for (auto itr{m_UpdateProfileReaderList.begin()}; itr != m_UpdateProfileReaderList.end();
             ++itr) {
            itr->Record(updateProfile);
        }
    }
}

uint32_t SoundThread::Run([[maybe_unused]] void* param) {
    while (true) {
        if (m_PauseFlag) {
            os::SleepThread(TimeSpan::FromMilliSeconds(HardwareManager::SoundFrameIntervalMsec));
            continue;
        }

        if (m_ThreadBeginUserCallback != nullptr)
            m_ThreadBeginUserCallback(m_ThreadBeginUserCallbackArg);

        m_LastUpdateProfile.soundThreadProcess.begin = os::GetSystemTick();

        uintptr_t msgBuf;
        bool result{m_BlockingQueue.TryReceive(&msgBuf)};
        Message msg{result ? static_cast<Message>(msgBuf & 0xf0000000) : static_cast<Message>(0)};

        switch (msg) {
        case Message_Shutdown:
            return 0;
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
        case Message_ForceWakeup:
            while (DriverCommand::GetInstance().ProcessCommand()) {
            }
            while (DriverCommand::GetInstanceForTaskThread().ProcessCommand()) {
            }
            break;
#endif
        default:
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
            m_pSoundThreadProfileFunc(&m_LastUpdateProfile._updateLowLevelVoiceProcess.begin);
#endif
            UpdateLowLevelVoices();
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
            m_pSoundThreadProfileFunc(&m_LastUpdateProfile._updateLowLevelVoiceProcess.end);
#endif

#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0)
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
            m_pSoundThreadProfileFunc(&m_LastUpdateProfile._frameProcess.begin);
#endif
            FrameProcess(UpdateType_AudioFrame);
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
            m_pSoundThreadProfileFunc(&m_LastUpdateProfile._frameProcess.end);
#endif
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
            m_pSoundThreadProfileFunc(&m_LastUpdateProfile._userEffectFrameProcess.begin);
#endif
            EffectFrameProcess();
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
            m_pSoundThreadProfileFunc(&m_LastUpdateProfile._userEffectFrameProcess.end);
#endif
            break;
        }

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        m_pSoundThreadProfileFunc(&m_LastUpdateProfile._updateRendererProcess.begin);
#endif
        NN_ABORT_IF_FAIL(HardwareManager::GetInstance().RequestUpdateAudioRenderer())
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        m_pSoundThreadProfileFunc(&m_LastUpdateProfile._updateRendererProcess.end);
#endif

        m_LastUpdateProfile.soundThreadProcess.end = os::GetSystemTick();

        if (m_ThreadEndUserCallback != nullptr)
            m_ThreadEndUserCallback(m_ThreadEndUserCallbackArg);

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        m_pSoundThreadProfileFunc(&m_LastUpdateProfile._waitRendererEventProcess.begin);
#endif
        while (!HardwareManager::GetInstance().TimedWaitAudioRendererEvent(
            TimeSpan::FromMilliSeconds(RendererEventWaitTimeoutMilliSeconds))) {
            m_RendererEventWaitTimeMilliSeconds += RendererEventWaitTimeoutMilliSeconds;
        }
        m_RendererEventWaitTimeMilliSeconds = 0;
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        m_pSoundThreadProfileFunc(&m_LastUpdateProfile._waitRendererEventProcess.end);
#endif

        RecordUpdateProfile(m_LastUpdateProfile);
    }
}

}  // namespace nn::atk::detail::driver
