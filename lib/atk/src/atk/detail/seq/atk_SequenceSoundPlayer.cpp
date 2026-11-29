#include <nn/atk/atk_SequenceSoundPlayer.h>

#include <nn/atk/atk_DisposeCallbackManager.h>
#include <nn/atk/atk_SequenceSoundFileReader.h>
#include <nn/atk/atk_SoundPlayer.h>
#include <nn/atk/atk_TaskManager.h>

namespace {

const uint32_t IntervalMsecNumerator{5 << 16};
const uint32_t IntervalMsecDenominator{1 << 16};

}  // anonymous namespace

namespace nn::atk::detail::driver {

volatile int32_t SequenceSoundPlayer::m_SkipIntervalTickPerFrame{768};

void SequenceSoundPlayer::InitSequenceSoundPlayer() {
    for (int variableNo{0}; variableNo < GlobalVariableCount; ++variableNo)
        m_GlobalVariable[variableNo] = VariableDefaultValue;
}

SequenceSoundPlayer::SequenceSoundPlayer() {
    for (int varNo{0}; varNo < PlayerVariableCount; ++varNo)
        m_LocalVariable[varNo] = VariableDefaultValue;

    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo)
        m_pTracks[trackNo] = nullptr;
}

SequenceSoundPlayer::~SequenceSoundPlayer() {
    // NOLINTNEXTLINE(clang-analyzer-optin.cplusplus.VirtualCall)
    Finalize();
}

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
void SequenceSoundPlayer::Initialize()
#else
void SequenceSoundPlayer::Initialize(OutputReceiver* pOutputReceiver)
#endif
{
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    BasicSoundPlayer::Initialize();
#else
    BasicSoundPlayer::Initialize(pOutputReceiver);
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    SetPauseFlag(false);
    m_ReleasePriorityFixFlag = false;
#endif

    SetStartedFlag(false);
    SetActiveFlag(false);
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    SetPauseFlag(false);
    m_ReleasePriorityFixFlag = false;
#endif

    m_TickFraction = 0.0f;
    m_SkipTickCounter = 0;
    m_SkipTimeCounter = 0.0f;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_DelayCount = 0;
#endif

    m_PanRange = 1.0f;
    m_TempoRatio = 1.0f;

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    m_DelayCount = 0;
#endif
    m_TickCounter = 0;

    m_UpdateType = UpdateType_AudioFrame;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_SubMixIndex = 0;
#endif

    m_SequenceUserprocCallback = nullptr;
    m_pSequenceUserprocCallbackArg = nullptr;

    m_ParserParam.tempo = DefaultTempo;
    m_ParserParam.timebase = DefaultTimebase;
    m_ParserParam.volume.InitValue(127);
    m_ParserParam.priority = 64;
    m_ParserParam.callback = nullptr;

    for (int varNo{0}; varNo < PlayerVariableCount; ++varNo)
        m_LocalVariable[varNo] = VariableDefaultValue;

    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo)
        m_pTracks[trackNo] = nullptr;

    m_IsInitialized = true;
    m_IsRegisterPlayerCallback = false;
}

void SequenceSoundPlayer::Finalize() {
    SetFinishFlag(true);
    FinishPlayer();

    if (IsActive()) {
        DisposeCallbackManager::GetInstance().UnregisterDisposeCallback(this);
        SetActiveFlag(false);
    }

    for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
        m_BankFileReader[i].Finalize();
        m_WarcFileReader[i].Finalize();
    }

    if (m_IsInitialized) {
        BasicSoundPlayer::Finalize();
        m_IsInitialized = false;
    }

    FreeLoader();
}

void SequenceSoundPlayer::FinishPlayer() {
    if (m_IsRegisterPlayerCallback) {
        SoundThread::GetInstance().UnregisterPlayerCallback(this);
        m_IsRegisterPlayerCallback = false;
    }

    if (IsStarted())
        SetStartedFlag(false);

    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo)
        CloseTrack(trackNo);
}

void SequenceSoundPlayer::FreeLoader() {
    if (m_pLoader != nullptr) {
        m_pLoaderManager->Free(m_pLoader);
        m_pLoader = nullptr;
    }
}

void SequenceSoundPlayer::Setup(const SetupArg& arg) {
    m_ParserParam.callback = arg.callback;

    {
        int trackCount{0};
        for (uint32_t trackBitMask{arg.allocTracks}; trackBitMask != 0; trackBitMask >>= 1)
            trackCount += trackBitMask & 1;

        int allocatableCount{arg.trackAllocator->GetAllocatableTrackCount()};

        if (trackCount > allocatableCount) {
            Finalize();
            return;
        }
    }

    {
        uint32_t trackBitMask{arg.allocTracks};
        for (int trackNo{0}; trackBitMask != 0; ++trackNo, trackBitMask >>= 1) {
            if (trackBitMask & 1) {
                SequenceTrack* track{arg.trackAllocator->AllocTrack(this)};
                SetPlayerTrack(trackNo, track);
            }
        }
    }

    m_pSequenceTrackAllocator = arg.trackAllocator;
}

void SequenceSoundPlayer::SetPlayerTrack(int32_t trackNo, SequenceTrack* track) {
    if (trackNo >= TrackCountPerPlayer)
        return;

    m_pTracks[trackNo] = track;
    track->SetPlayerTrackNo(trackNo);
}

// NOT_CHECKED
void SequenceSoundPlayer::ForceTrackMute(uint32_t trackMask) {
    for (int trackNo{0}; trackMask != 0; ++trackNo, trackMask >>= 1) {
        if (trackNo >= TrackCountPerPlayer)
            return;

        if (trackMask & 1) {
            SequenceTrack* track{GetPlayerTrack(trackNo)};
            if (track != nullptr)
                track->ForceMute();
        }
    }
}

void SequenceSoundPlayer::Start() {
    SetStartedFlag(true);
}

void SequenceSoundPlayer::Stop() {
    FinishPlayer();
}

void SequenceSoundPlayer::Pause(bool flag) {
    SetPauseFlag(flag);

    SequenceTrack* track;

    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo) {
        track = GetPlayerTrack(trackNo);

        if (track != nullptr)
            track->PauseAllChannel(flag);
    }
}

SequenceTrack* SequenceSoundPlayer::GetPlayerTrack(int32_t trackNo) {
    if (trackNo >= TrackCountPerPlayer)
        return nullptr;

    return m_pTracks[trackNo];
}

void SequenceSoundPlayer::Skip(StartOffsetType offsetType, int32_t offset) {
    if (!IsActive())
        return;

    switch (offsetType) {
    case StartOffsetType_Tick:
        m_SkipTickCounter += offset;
        break;
    case StartOffsetType_Millisec:
        m_SkipTimeCounter += offset;
        break;
    }
}

void SequenceSoundPlayer::SetTempoRatio(float tempoRatio) {
    m_TempoRatio = tempoRatio;
}

void SequenceSoundPlayer::SetPanRange(float panRange) {
    m_PanRange = panRange;
}

void SequenceSoundPlayer::SetChannelPriority(int priority) {
    m_ParserParam.priority = priority;
}

void SequenceSoundPlayer::SetReleasePriorityFix(bool fix) {
    m_ReleasePriorityFixFlag = fix;
}

void SequenceSoundPlayer::SetSequenceUserprocCallback(SequenceUserProcCallback callback,
                                                      void* arg) {
    m_SequenceUserprocCallback = callback;
    m_pSequenceUserprocCallbackArg = arg;
}

void SequenceSoundPlayer::CallSequenceUserprocCallback(uint16_t procId, SequenceTrack* track) {
    if (m_SequenceUserprocCallback == nullptr)
        return;

    SequenceTrack::ParserTrackParam& trackParam{track->GetParserTrackParam()};

    SequenceUserProcCallbackParam param;
    param.localVariable = GetVariablePtr(0);
    param.globalVariable = GetVariablePtr(16);
    param.trackVariable = track->GetVariablePtr(0);
    param.cmpFlag = trackParam.cmpFlag;

    m_SequenceUserprocCallback(procId, &param, m_pSequenceUserprocCallbackArg);

    trackParam.cmpFlag = param.cmpFlag;
}

volatile int16_t* SequenceSoundPlayer::GetVariablePtr(int32_t varNo) {
    if (varNo < PlayerVariableCount)
        return &m_LocalVariable[varNo];

    if (varNo < PlayerVariableCount + GlobalVariableCount)
        return &m_GlobalVariable[varNo - GlobalVariableCount];

    return nullptr;
}

int16_t SequenceSoundPlayer::GetLocalVariable(int32_t varNo) const {
    return m_LocalVariable[varNo];
}

int16_t SequenceSoundPlayer::GetGlobalVariable(int32_t varNo) {
    return m_GlobalVariable[varNo];
}

void SequenceSoundPlayer::SetLocalVariable(int32_t varNo, int16_t var) {
    m_LocalVariable[varNo] = var;
}

void SequenceSoundPlayer::SetGlobalVariable(int32_t varNo, int16_t var) {
    m_GlobalVariable[varNo] = var;
}

void SequenceSoundPlayer::SetTrackMute(uint32_t trackBitFlag, SequenceMute mute) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetMute, mute);
}

void SequenceSoundPlayer::SetTrackSilence(uint64_t trackBitFlag, bool silenceFlag,
                                          int32_t fadeTimes) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetSilence, silenceFlag, fadeTimes);
}

void SequenceSoundPlayer::SetTrackVolume(uint32_t trackBitFlag, float volume) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetVolume, volume);
}

void SequenceSoundPlayer::SetTrackPitch(uint32_t trackBitFlag, float pitch) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetPitch, pitch);
}

void SequenceSoundPlayer::SetTrackLpfFreq(uint32_t trackBitFlag, float lpfFreq) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetLpfFreq, lpfFreq);
}

void SequenceSoundPlayer::SetTrackBiquadFilter(uint32_t trackBitFlag, int32_t type, float value) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetBiquadFilter, type, value);
}

bool SequenceSoundPlayer::SetTrackBankIndex(uint32_t trackBitFlag, int32_t bankIndex) {
    if (!m_BankFileReader[bankIndex].IsInitialized())
        return false;

    SetTrackParam(trackBitFlag, &SequenceTrack::SetBankIndex, bankIndex);
    return true;
}

void SequenceSoundPlayer::SetTrackTranspose(uint32_t trackBitFlag, int8_t transpose) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetTranspose, transpose);
}

void SequenceSoundPlayer::SetTrackVelocityRange(uint32_t trackBitFlag, uint8_t range) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetVelocityRange, range);
}

void SequenceSoundPlayer::SetTrackOutputLine(uint32_t trackBitFlag, uint32_t outputLine) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetOutputLine, static_cast<int32_t>(outputLine));
}

void SequenceSoundPlayer::ResetTrackOutputLine(uint32_t trackBitFlag) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetOutputLine, -1);
}

void SequenceSoundPlayer::SetTrackTvVolume(uint32_t trackBitFlag, float volume) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetTvVolume, volume);
}

void SequenceSoundPlayer::SetTrackChannelTvMixParameter(uint32_t trackBitFlag, uint32_t srcChNo,
                                                        const MixParameter& param) {
    for (int32_t ch{0}; ch < ChannelIndex_Count; ++ch)
        SetTrackParam(trackBitFlag, &SequenceTrack::SetTvMixParameter, srcChNo, ch, param.ch[ch]);
}

void SequenceSoundPlayer::SetTrackTvPan(uint32_t trackBitFlag, float pan) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetTvPan, pan);
}

void SequenceSoundPlayer::SetTrackTvSurroundPan(uint32_t trackBitFlag, float surroundPan) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetTvSurroundPan, surroundPan);
}

void SequenceSoundPlayer::SetTrackTvMainSend(uint32_t trackBitFlag, float send) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetTvMainSend, send);
}

void SequenceSoundPlayer::SetTrackTvFxSend(uint32_t trackBitFlag, AuxBus bus, float send) {
    SetTrackParam(trackBitFlag, &SequenceTrack::SetTvFxSend, bus, send);
}

void SequenceSoundPlayer::InvalidateData(const void* start, const void* end) {
    if (!IsActive())
        return;

    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo) {
        SequenceTrack* track{GetPlayerTrack(trackNo)};

        if (track != nullptr) {
            const uint8_t* cur{track->GetParserTrackParam().baseAddr};

            if (start <= cur && cur <= end) {
                Finalize();
                break;
            }
        }
    }

    for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
        const void* cur{m_BankFileReader[i].GetBankFileAddress()};

        if (start <= cur && cur <= end)
            m_BankFileReader[i].Finalize();
    }
}

const SequenceTrack* SequenceSoundPlayer::GetPlayerTrack(int32_t trackNo) const {
    if (trackNo >= TrackCountPerPlayer)
        return nullptr;

    return m_pTracks[trackNo];
}

void SequenceSoundPlayer::CloseTrack(int32_t trackNo) {
    SequenceTrack* track{GetPlayerTrack(trackNo)};

    if (track != nullptr) {
        m_pTracks[trackNo]->Close();
        m_pSequenceTrackAllocator->FreeTrack(m_pTracks[trackNo]);
        m_pTracks[trackNo] = nullptr;
    }
}

void SequenceSoundPlayer::UpdateChannelParam() {
    SequenceTrack* track;

    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo) {
        track = GetPlayerTrack(trackNo);

        if (track != nullptr)
            track->UpdateChannelParam();
    }
}

int32_t SequenceSoundPlayer::ParseNextTick(bool doNoteOn) {
    m_ParserParam.volume.Update();

    bool activeFlag{false};

    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo) {
        SequenceTrack* track{GetPlayerTrack(trackNo)};

        if (track != nullptr) {
            track->UpdateChannelLength();
            if (track->ParseNextTick(doNoteOn) < 0)
                CloseTrack(trackNo);

            if (track->IsOpened())
                activeFlag = true;
        }
    }

    return !activeFlag;
}

void SequenceSoundPlayer::Update() {
    switch (m_ResState) {
    case ResState_RecvLoadReq:
        if (!TryAllocLoader())
            return;

        m_pLoader->Initialize(m_LoaderArg);
    case ResState_AppendLoadTask: {
        if (!m_pLoader->TryWait())
            return;

        if (!m_pLoader->IsLoadSuccess()) {
            SetFinishFlag(true);
            FinishPlayer();
            return;
        }

        const SequenceSoundLoader::Data& data{m_pLoader->GetData()};
        PrepareArg arg;
        arg.seqFile = data.seqFile;
        arg.seqOffset = m_StartInfo.seqOffset;
        arg.delayTime = m_StartInfo.delayTime;
        arg.delayCount = m_StartInfo.delayCount;
        arg.updateType = m_StartInfo.updateType;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        arg.subMixIndex = m_StartInfo.subMixIndex;
#endif

        for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
            arg.bankFiles[i] = data.bankFiles[i];
            arg.warcFiles[i] = data.warcFiles[i];
            arg.warcIsIndividuals[i] = data.warcIsIndividuals[i];
        }

        PrepareForPlayerHeap(arg);

        Skip(m_StartInfo.startOffsetType, m_StartInfo.startOffset);
    }
    default:
        if (m_DelayCount > 0) {
            --m_DelayCount;
        } else {
            if (IsActive() && IsStarted()) {
                if (m_SkipTickCounter != 0 || m_SkipTimeCounter > 0.0f)
                    SkipTick();
                else if (!IsPause())
                    UpdateTick();
                UpdateChannelParam();
            }
        }
    }
}

bool SequenceSoundPlayer::TryAllocLoader() {
    if (m_pLoaderManager == nullptr)
        return false;

    SequenceSoundLoader* loader{m_pLoaderManager->Alloc()};
    if (loader == nullptr)
        return false;

    m_pLoader = loader;
    m_ResState = ResState_AppendLoadTask;
    return true;
}

void SequenceSoundLoader::Initialize(const Arg& arg) {
    m_Task.Wait();
    m_FreePlayerHeapTask.Wait();

    m_Task.Initialize();
    m_Task.m_Arg = arg;
    m_Task.m_pPlayerHeap = nullptr;
    m_Task.m_pPlayerHeapDataManager = &m_PlayerHeapDataManager;

    m_FreePlayerHeapTask.Initialize();
    m_FreePlayerHeapTask.m_Arg = arg;
    m_FreePlayerHeapTask.m_pPlayerHeap = nullptr;
    m_FreePlayerHeapTask.m_pPlayerHeapDataManager = &m_PlayerHeapDataManager;
}

bool SequenceSoundLoader::TryWait() {
    if (!m_Task.TryAllocPlayerHeap())
        return false;

    Task::Status status{m_Task.GetStatus()};

    switch (status) {
    case Task::Status_Free:
        TaskManager::GetInstance().AppendTask(&m_Task, TaskManager::TaskPriority_Middle);
        break;
    case Task::Status_Append:
    case Task::Status_Execute:
        break;
    case Task::Status_Done:
    case Task::Status_Cancel:
        return true;
    }

    return false;
}

void SequenceSoundPlayer::PrepareForPlayerHeap(const PrepareArg& arg) {
    if (IsActive())
        FinishPlayer();

    SequenceTrack* seqTrack{GetPlayerTrack(0)};
    if (seqTrack == nullptr) {
        Finalize();
        return;
    }

    {
        SequenceSoundFileReader reader{arg.seqFile};
        const void* seqData{reader.GetSequenceData()};
        seqTrack->SetSeqData(seqData, arg.seqOffset);
    }

    seqTrack->Open();
    for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
        m_BankFileReader[i].Initialize(arg.bankFiles[i]);
        m_WarcFileReader[i].Initialize(arg.warcFiles[i], arg.warcIsIndividuals[i]);
    }

    m_ResState = ResState_Assigned;
    m_DelayCount = arg.delayCount != 0 ? arg.delayCount : ToDelayCount(arg.delayTime);

    SetActiveFlag(true);

    DisposeCallbackManager::GetInstance().RegisterDisposeCallback(this);
    m_IsRegisterPlayerCallback = true;

    m_UpdateType = arg.updateType;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_SubMixIndex = arg.subMixIndex;
#endif
}

void SequenceSoundPlayer::SkipTick() {
    for (int trackNo{0}; trackNo < TrackCountPerPlayer; ++trackNo) {
        SequenceTrack* track{GetPlayerTrack(trackNo)};

        if (track != nullptr) {
            track->ReleaseAllChannel(SequenceTrack::MaxEnvelopeValue);
            track->FreeAllChannel();
        }
    }

    int skipCount{0};
    while (m_SkipTickCounter != 0 || m_SkipTimeCounter * CalcTickPerMsec() >= 1.0f) {
        if (skipCount >= m_SkipIntervalTickPerFrame)
            return;

        if (m_SkipTickCounter != 0) {
            --m_SkipTickCounter;
        } else {
            float tickPerMsec{CalcTickPerMsec()};
            float msecPerTick{1.0f / tickPerMsec};

            m_SkipTimeCounter -= msecPerTick;
        }

        if (ParseNextTick(false) != 0) {
            FinishPlayer();
            SetFinishFlag(true);
            return;
        }

        ++skipCount;
        m_TickCounter += 1;
    }

    m_SkipTimeCounter = 0.0f;
}

void SequenceSoundPlayer::UpdateTick() {
    float tickPerMsec{CalcTickPerMsec()};
    if (tickPerMsec == 0.0f)
        return;

    uint64_t restMsec{IntervalMsecNumerator};
    uint64_t nextMsec{
        static_cast<uint64_t>((m_TickFraction * IntervalMsecDenominator) / tickPerMsec),
    };

    while (nextMsec < restMsec) {
        restMsec -= nextMsec;

        bool result{ParseNextTick(true) == 0};

        if (!result) {
            FinishPlayer();
            SetFinishFlag(true);
            return;
        }

        m_TickCounter += 1;
        tickPerMsec = CalcTickPerMsec();
        if (tickPerMsec == 0.0f)
            return;

        nextMsec = IntervalMsecDenominator / tickPerMsec;
    }

    m_TickFraction =
        tickPerMsec * static_cast<float>(nextMsec - restMsec) / IntervalMsecDenominator;
}

Channel* SequenceSoundPlayer::NoteOn(uint8_t bankIndex, const NoteOnInfo& noteOnInfo) {
    Channel* channel{m_ParserParam.callback->NoteOn(this, bankIndex, noteOnInfo)};
    return channel;
}

void SequenceSoundPlayer::Prepare(const PrepareArg& arg) {
    if (IsActive())
        FinishPlayer();

    SequenceTrack* seqTrack{GetPlayerTrack(0)};
    if (seqTrack == nullptr) {
        Finalize();
        return;
    }

    {
        SequenceSoundFileReader reader{arg.seqFile};
        const void* seqData{reader.GetSequenceData()};
        seqTrack->SetSeqData(seqData, arg.seqOffset);
    }

    seqTrack->Open();
    for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
        m_BankFileReader[i].Initialize(arg.bankFiles[i]);
        m_WarcFileReader[i].Initialize(arg.warcFiles[i], arg.warcIsIndividuals[i]);
    }

    m_ResState = ResState_Assigned;
    m_DelayCount = arg.delayCount != 0 ? arg.delayCount : ToDelayCount(arg.delayTime);

    SetActiveFlag(true);

    DisposeCallbackManager::GetInstance().RegisterDisposeCallback(this);
    SoundThread::GetInstance().RegisterPlayerCallback(this);

    m_IsRegisterPlayerCallback = true;

    m_UpdateType = arg.updateType;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    m_SubMixIndex = arg.subMixIndex;
#endif
}

void SequenceSoundPlayer::RequestLoad(const StartInfo& info, const SequenceSoundLoader::Arg& arg) {
    m_StartInfo = info;
    m_LoaderArg = arg;
    m_ResState = ResState_RecvLoadReq;
    m_DelayCount = 0;
    SoundThread::GetInstance().RegisterPlayerCallback(this);
    m_IsRegisterPlayerCallback = true;
}

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
os::Tick SequenceSoundPlayer::GetProcessTick(SoundProfile& profile)
#else
os::Tick SequenceSoundPlayer::GetProcessTick(const SoundProfile& profile)
#endif
{
    os::Tick totalTick{0};
    for (int trackIndex{0}; trackIndex < TrackCountPerPlayer; ++trackIndex) {
        SequenceTrack* pTrack{m_pTracks[trackIndex]};

        if (pTrack != nullptr)
            totalTick += pTrack->GetProcessTick(profile);
    }

    return totalTick;
}

void SequenceSoundPlayer::PrepareForMidi(const void** banks, const void** warcs,
                                         bool* warcIsIndividuals) {
    for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
        m_BankFileReader[i].Initialize(banks[i]);
        m_WarcFileReader[i].Initialize(warcs[i], warcIsIndividuals[i]);
    }

    m_ResState = ResState_Assigned;

    if (IsActive())
        return;

    DisposeCallbackManager::GetInstance().RegisterDisposeCallback(this);
    m_IsRegisterPlayerCallback = true;

    SetActiveFlag(true);

    SoundThread::GetInstance().RegisterPlayerCallback(this);
}

void SequenceSoundPlayer::SetSkipIntervalTick(int32_t intervalTick) {
    m_SkipIntervalTickPerFrame = intervalTick;
}

int32_t SequenceSoundPlayer::GetSkipIntervalTick() {
    return m_SkipIntervalTickPerFrame;
}

SequenceSoundLoader::LoadInfo::LoadInfo(const SoundArchive* arc, const SoundDataManager* mgr,
                                        LoadItemInfo* seq, LoadItemInfo* banks, SoundPlayer* player)
    : soundArchive{arc}, soundDataManager{mgr}, loadInfoSeq{seq}, soundPlayer{player} {
    for (int i{0}; i < static_cast<int>(SeqBankMax); ++i)
        loadInfoBanks[i] = &banks[i];
}

SequenceSoundLoader::~SequenceSoundLoader() {
    m_Task.Wait();
    m_FreePlayerHeapTask.Wait();
}

void SequenceSoundLoader::DataLoadTask::Initialize() {
    InitializeStatus();
    m_Data.Initialize();
    m_IsLoadSuccess = false;
}

void SequenceSoundLoader::FreePlayerHeapTask::Initialize() {
    InitializeStatus();
}

void SequenceSoundLoader::Finalize() {
    m_FreePlayerHeapTask.m_pPlayerHeap = m_Task.m_pPlayerHeap;
    TaskManager::GetInstance().AppendTask(&m_FreePlayerHeapTask, TaskManager::TaskPriority_Middle);
}

bool SequenceSoundLoader::DataLoadTask::TryAllocPlayerHeap() {
    if (m_pPlayerHeap == nullptr) {
        m_pPlayerHeap = m_Arg.soundPlayer->detail_AllocPlayerHeap();
        if (m_pPlayerHeap == nullptr)
            return false;
    }

    return true;
}

bool SequenceSoundLoader::IsInUse() {
    return !m_Task.TryWait() || !m_FreePlayerHeapTask.TryWait();
}

void SequenceSoundLoader::DataLoadTask::Execute([[maybe_unused]] TaskProfileLogger& logger) {
    m_pPlayerHeapDataManager->Initialize(m_Arg.soundArchive);
    if (m_Arg.loadInfoSeq.address == nullptr) {
        SoundArchive::ItemId soundId{m_Arg.loadInfoSeq.itemId};
        if (soundId != SoundArchive::InvalidId) {
            if (!m_pPlayerHeapDataManager->LoadData(soundId, m_pPlayerHeap,
                                                    SoundArchiveLoader::LoadFlag_Seq, 0)) {
                m_pPlayerHeap->SetState(PlayerHeap::State_TaskFinished);
                m_IsLoadSuccess = false;
                return;
            }

            m_Arg.loadInfoSeq.address =
                m_pPlayerHeapDataManager->detail_GetFileAddressByItemId(soundId);
        }
    }

    LoadItemInfo warcInfos[SeqBankMax];
    bool isLoadIndividuals[SeqBankMax]{};

    for (int i{0}; static_cast<uint32_t>(i) < SeqBankMax; ++i) {
        if (m_Arg.loadInfoBanks[i].address == nullptr) {
            SoundArchive::ItemId bankId{m_Arg.loadInfoBanks[i].itemId};
            if (bankId != SoundArchive::InvalidId) {
                if (!m_pPlayerHeapDataManager->LoadData(bankId, m_pPlayerHeap,
                                                        SoundArchiveLoader::LoadFlag_Bank, 0)) {
                    m_pPlayerHeap->SetState(PlayerHeap::State_TaskFinished);
                    m_IsLoadSuccess = false;
                    return;
                }

                m_Arg.loadInfoBanks[i].address =
                    m_pPlayerHeapDataManager->detail_GetFileAddressByItemId(bankId);
            }
        }

        if (m_Arg.loadInfoBanks[i].itemId != SoundArchive::InvalidId &&
            m_Arg.loadInfoBanks[i].address != nullptr) {
            Util::WaveArchiveLoadStatus status{
                Util::GetWaveArchiveOfBank(warcInfos[i], isLoadIndividuals[i],
                                           m_Arg.loadInfoBanks[i].address, *m_Arg.soundArchive,
                                           *m_Arg.soundDataManager),
            };
            switch (status) {
            case Util::WaveArchiveLoadStatus_NotYet:
            case Util::WaveArchiveLoadStatus_Partly:
                if (!m_pPlayerHeapDataManager->detail_LoadWaveArchiveByBankFile(
                        m_Arg.loadInfoBanks[i].address, m_pPlayerHeap)) {
                    m_pPlayerHeap->SetState(PlayerHeap::State_TaskFinished);
                    m_IsLoadSuccess = false;
                    return;
                }
                Util::GetWaveArchiveOfBank(warcInfos[i], isLoadIndividuals[i],
                                           m_Arg.loadInfoBanks[i].address, *m_Arg.soundArchive,
                                           *m_pPlayerHeapDataManager);
                break;
            default:
                break;
            }
        }
    }

    m_Data.seqFile = m_Arg.loadInfoSeq.address;
    for (int i{0}; i < static_cast<int>(SeqBankMax); ++i) {
        m_Data.bankFiles[i] = m_Arg.loadInfoBanks[i].address;
        m_Data.warcFiles[i] = warcInfos[i].address;
        m_Data.warcIsIndividuals[i] = isLoadIndividuals[i];
    }

    m_pPlayerHeap->SetState(PlayerHeap::State_TaskFinished);
    m_IsLoadSuccess = true;
}

void SequenceSoundLoader::FreePlayerHeapTask::Execute([[maybe_unused]] TaskProfileLogger& logger) {
    if (m_pPlayerHeap != nullptr) {
        m_pPlayerHeap->Clear();
        m_Arg.soundPlayer->detail_FreePlayerHeap(m_pPlayerHeap);
    }

    m_pPlayerHeapDataManager->Finalize();
}

void SequenceSoundPlayer::ChannelCallback([[maybe_unused]] Channel* channel) {}

void SequenceSoundPlayer::OnUpdateFrameSoundThread() {
    Update();
}

void SequenceSoundPlayer::OnUpdateFrameSoundThreadWithAudioFrameFrequency() {
    if (m_UpdateType == UpdateType_AudioFrame)
        Update();
}

void SequenceSoundPlayer::OnShutdownSoundThread() {
    Stop();
}

}  // namespace nn::atk::detail::driver
