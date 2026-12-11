#pragma once

#include <nn/util.h>

#include <nn/atk/atk_Adpcm.h>
#include <nn/atk/atk_Config.h>

namespace nn::atk {

using SoundFrameUserCallback = void (*)(uintptr_t);
using SoundThreadUserCallback = void (*)(uintptr_t);
using SoundStopCallback = void (*)();

enum OutputMode {
    OutputMode_Monaural,
    OutputMode_Stereo,
    OutputMode_Surround,
    OutputMode_Dpl2,
    OutputMode_Count,
};

static const uint32_t InvalidSoundId{0xffffffff};

// DWARF shows this initialized as 18446744073709551615
static const int InvalidStreamJumpRegionIndex{-1};

static const int RegionNameLengthMax{63};

static const int PlayerPriorityMin{0};
static const int PlayerPriorityMax{127};

enum OutputDeviceIndex {
    OutputDeviceIndex_Main,
    OutputDeviceIndex_Count,
};

enum OutputLineIndex {
    OutputLineIndex_Main = 0,
    OutputLineIndex_ReservedMax = 1,

    OutputLineIndex_User0 = 16,
    OutputLineIndex_User1 = 17,
    OutputLineIndex_User2 = 18,
    OutputLineIndex_User3 = 19,

    OutputLineIndex_Max = 32,
};

enum OutputLine {
    OutputLine_Main = 1 << OutputLineIndex_Main,
    OutputLine_ReservedMax = 1 << OutputLineIndex_ReservedMax,

    OutputLine_User0 = 1 << OutputLineIndex_User0,
    OutputLine_User1 = 1 << OutputLineIndex_User1,
    OutputLine_User2 = 1 << OutputLineIndex_User2,
    OutputLine_User3 = 1 << OutputLineIndex_User3,
};

enum AuxBus {
    AuxBus_A,
    AuxBus_B,
    AuxBus_C,
    AuxBus_Count,
};

enum SampleFormat {
    SampleFormat_PcmS8,
    SampleFormat_PcmS16,
    SampleFormat_DspAdpcm,
    SampleFormat_PcmS32,
};

enum SequenceMute {
    SequenceMute_Off,
    SequenceMute_NoStop,
    SequenceMute_Release,
    SequenceMute_Stop,
};

enum OutputDevice {
    OutputDevice_Main,
    OutputDevice_Count,
};

enum ChannelIndex {
    ChannelIndex_FrontLeft,
    ChannelIndex_FrontRight,
    ChannelIndex_RearLeft,
    ChannelIndex_RearRight,
    ChannelIndex_FrontCenter,
    ChannelIndex_Lfe,
    ChannelIndex_Count,
};

static const uint32_t WaveChannelMax{2};

static const uint32_t SeqBankMax{4};

enum PanMode {
    PanMode_Dual,
    PanMode_Balance,
    PanMode_Invalid,
};

enum PanCurve {
    PanCurve_Sqrt,
    PanCurve_Sqrt0Db,
    PanCurve_Sqrt0DbClamp,
    PanCurve_Sincos,
    PanCurve_Sincos0Db,
    PanCurve_Sincos0DbClamp,
    PanCurve_Linear,
    PanCurve_Linear0Db,
    PanCurve_Linear0DbClamp,
    PanCurve_Invalid,
};

// NOLINTNEXTLINE(readability-enum-initial-value)
enum SinglePlayType {
    SinglePlayType_None,
    SinglePlayType_PrioritizeOldest,
    SinglePlayType_PrioritizeOldestEffectiveDuration,
    SinglePlayType_PrioritizeOldestWithDuration = SinglePlayType_PrioritizeOldestEffectiveDuration,

    SinglePlayType_PrioritizeNewest,
    SinglePlayType_PrioritizeNewestEffectiveDuration,
    SinglePlayType_PrioritizeNewestWithDuration = SinglePlayType_PrioritizeNewestEffectiveDuration,
};

enum WaveType {
    WaveType_Invalid = -1,
    WaveType_Nwwav,
    WaveType_Dspadpcm,
};

struct DspAdpcmParam {
    uint16_t coef[8][2];
    uint16_t predScale;
    uint16_t yn1;
    uint16_t yn2;
};
static_assert(sizeof(DspAdpcmParam) == 0x26);

class AdshrCurve {
public:
    AdshrCurve(uint8_t a, uint8_t d, uint8_t s, uint8_t h, uint8_t r)
        : m_Attack{a}, m_Decay{d}, m_Sustain{s}, m_Hold{h}, m_Release{r} {}

    uint8_t GetAttack() const { return m_Attack; }

    void SetAttack(uint8_t attack) { m_Attack = attack; }

    uint8_t GetDecay() const { return m_Decay; }

    void SetDecay(uint8_t decay) { m_Decay = decay; }

    uint8_t GetSustain() const { return m_Sustain; }

    void SetSustain(uint8_t sustain) { m_Sustain = sustain; }

    uint8_t GetHold() const { return m_Hold; }

    void SetHold(uint8_t hold) { m_Hold = hold; }

    uint8_t GetRelease() const { return m_Release; }

    void SetRelease(uint8_t release) { m_Release = release; }

private:
    uint8_t m_Attack;
    uint8_t m_Decay;
    uint8_t m_Sustain;
    uint8_t m_Hold;
    uint8_t m_Release;
};
static_assert(sizeof(AdshrCurve) == 0x5);

// NOLINTNEXTLINE(readability-enum-initial-value)
enum BiquadFilterType {
    BiquadFilterType_Inherit = -1,

    BiquadFilterType_None = 0,
    BiquadFilterType_LowPassFilter,
    BiquadFilterType_HighPassFilter,
    BiquadFilterType_BandPassFilter512,
    BiquadFilterType_BandPassFilter1024,
    BiquadFilterType_BandPassFilter2048,
    BiquadFilterType_LowPassFilterNw4fCompatible48k,
    BiquadFilterType_HighPassFilterNw4fCompatible48k,
    BiquadFilterType_BandPassFilter512Nw4fCompatible48k,
    BiquadFilterType_BandPassFilter1024Nw4fCompatible48k,
    BiquadFilterType_BandPassFilter2048Nw4fCompatible48k,

    BiquadFilterType_UserMin = 64,

    BiquadFilterType_User0 = BiquadFilterType_UserMin,
    BiquadFilterType_User1,
    BiquadFilterType_User2,
    BiquadFilterType_User3,
    BiquadFilterType_User4,
    BiquadFilterType_User5,
    BiquadFilterType_User6,
    BiquadFilterType_User7,
    BiquadFilterType_User8,
    BiquadFilterType_User9,
    BiquadFilterType_User10,
    BiquadFilterType_User11,
    BiquadFilterType_User12,
    BiquadFilterType_User13,
    BiquadFilterType_User14,
    BiquadFilterType_User15,
    BiquadFilterType_User16,
    BiquadFilterType_User17,
    BiquadFilterType_User18,
    BiquadFilterType_User19,
    BiquadFilterType_User20,
    BiquadFilterType_User21,
    BiquadFilterType_User22,
    BiquadFilterType_User23,
    BiquadFilterType_User24,
    BiquadFilterType_User25,
    BiquadFilterType_User26,
    BiquadFilterType_User27,
    BiquadFilterType_User28,
    BiquadFilterType_User29,
    BiquadFilterType_User30,
    BiquadFilterType_User31,
    BiquadFilterType_User32,
    BiquadFilterType_User33,
    BiquadFilterType_User34,
    BiquadFilterType_User35,
    BiquadFilterType_User36,
    BiquadFilterType_User37,
    BiquadFilterType_User38,
    BiquadFilterType_User39,
    BiquadFilterType_User40,
    BiquadFilterType_User41,
    BiquadFilterType_User42,
    BiquadFilterType_User43,
    BiquadFilterType_User44,
    BiquadFilterType_User45,
    BiquadFilterType_User46,
    BiquadFilterType_User47,
    BiquadFilterType_User48,
    BiquadFilterType_User49,
    BiquadFilterType_User50,
    BiquadFilterType_User51,
    BiquadFilterType_User52,
    BiquadFilterType_User53,
    BiquadFilterType_User54,
    BiquadFilterType_User55,
    BiquadFilterType_User56,
    BiquadFilterType_User57,
    BiquadFilterType_User58,
    BiquadFilterType_User59,
    BiquadFilterType_User60,
    BiquadFilterType_User61,
    BiquadFilterType_User62,
    BiquadFilterType_User63,

    BiquadFilterType_UserMax = 127,

    BiquadFilterType_DataMin = 0,
    BiquadFilterType_Min = BiquadFilterType_Inherit,

    BiquadFilterType_Max = BiquadFilterType_UserMax,
};

enum SampleRateConverterType {
    SampleRateConverterType_None,
    SampleRateConverterType_Linear,
    SampleRateConverterType_4Tap,
};

struct OutputMix {
    static const int ChannelCountMax{24};

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    float mainChannelGain[ChannelIndex_Count];
    float auxChannelGain[AuxBus_Count][ChannelIndex_Count];
#else
    float channelGain[ChannelCountMax];
#endif

    void Initialize() {
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        for (int i{0}; i < ChannelIndex_Count; ++i) {
            mainChannelGain[i] = 0.0f;
            for (int j{0}; j < AuxBus_Count; ++j) {
                auxChannelGain[j][i] = 0.0f;
            }
        }
#else
        for (int i{0}; i < ChannelCountMax; ++i)
            channelGain[i] = 0;
#endif
    }
};
static_assert(sizeof(OutputMix) == 0x60);

struct WaveBuffer {
    enum Status {
        Status_Free,
        Status_Wait,
        Status_Play,
        Status_Done,
    };

    const void* bufferAddress;
    size_t bufferSize;
    position_t sampleLength;
    position_t sampleOffset;
    const AdpcmContext* pAdpcmContext;
    void* userParam;
    bool loopFlag;
    Status status;
    WaveBuffer* next;

    WaveBuffer() { Initialize(); }
    ~WaveBuffer() = default;

    void Initialize() {
        bufferAddress = nullptr;
        bufferSize = 0;
        sampleLength = 0;
        sampleOffset = 0;
        pAdpcmContext = nullptr;
        userParam = nullptr;
        loopFlag = false;
        status = Status_Free;
        next = nullptr;
    }

    void Dump();
};
static_assert(sizeof(WaveBuffer) == 0x40);

struct BiquadFilterCoefficients {
    int16_t b0;
    int16_t b1;
    int16_t b2;
    int16_t a1;
    int16_t a2;
};
static_assert(sizeof(BiquadFilterCoefficients) == 0xa);

enum MixMode {
    MixMode_Pan = 0,
    MixMode_MixVolume = 1,
    MixMode_Mixparameter = 1,
    MixMode_Count = 2,
};

struct MixVolume {
    union {
        struct {
            float frontLeft;
            float frontRight;
            float rearLeft;
            float rearRight;
            float frontCenter;
            float lowFrequencyEffect;
        };
        float channel[ChannelIndex_Count];
    };
};
static_assert(sizeof(MixVolume) == 0x18);

struct MixParameter {
    union {
        struct {
            float fL;
            float fR;
            float rL;
            float rR;
            float fC;
            float lfe;
        };
        float ch[ChannelIndex_Count];
    };

    MixParameter() { fL = fR = rL = rR = fC = lfe = 1.0f; }

    MixParameter(float _fL, float _fR, float _rL, float _rR, float _fC, float _lfe)
        : fL{_fL}, fR{_fR}, rL{_rL}, rR{_rR}, fC{_fC}, lfe{_lfe} {}
};
static_assert(sizeof(MixParameter) == 0x18);

enum UpdateType {
    UpdateType_AudioFrame,
    UpdateType_GameFrame,
};

// NOLINTNEXTLINE(readability-enum-initial-value)
enum PauseMode {
    PauseMode_Default = 0,

    PauseMode_Nw4fSndCompatible = PauseMode_Default,
    PauseMode_PauseImmediately,
};

enum CircularBufferSinkState {
    CircularBufferSinkState_Invalid,
    CircularBufferSinkState_Started,
    CircularBufferSinkState_Stopped,
};

enum FsPriority {
    FsPriority_RealTime,
    FsPriority_Normal,
    FsPriority_Low,
};

enum VolumeThroughModeBitFlag {
    VolumeThroughMode_Binary = 1,
};

namespace detail {

struct DspAdpcmLoopParam {
    uint16_t loopPredScale;
    uint16_t loopYn1;
    uint16_t loopYn2;
};
static_assert(sizeof(DspAdpcmLoopParam) == 0x6);

struct WaveInfo {
    struct ChannelParam {
        const void* dataAddress;
        int dataSize;
        DspAdpcmParam adpcmParam;
        DspAdpcmLoopParam adpcmLoopParam;
    };
    static_assert(sizeof(ChannelParam) == 0x38);

    SampleFormat sampleFormat;
    bool loopFlag;
    int channelCount;
    int sampleRate;
    position_t loopStartFrame;
    position_t loopEndFrame;
    position_t originalLoopStartFrame;
    size_t dataSize;
    ChannelParam channelParam[WaveChannelMax];

    void Dump();
};
static_assert(sizeof(WaveInfo) == 0xa0);

static const int DefaultBusCount{4};

struct OutputParam {
    float volume;
    uint32_t mixMode;
    MixParameter mixParameter[WaveChannelMax];
    float pan;
    float span;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    float mainSend;
    float fxSend[AuxBus_Count];
#else
    float send[DefaultBusCount];
#endif

    void Initialize() {
        volume = 1.0f;
        mixMode = MixMode_Pan;
        pan = 0.0f;
        span = 0.0f;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        mainSend = 0.0f;
        for (int i{0}; i < AuxBus_Count; ++i)
            fxSend[i] = 0.0f;
#else
        for (int i{0}; i < DefaultBusCount; ++i)
            send[i] = 0.0f;
#endif
    }
};
static_assert(sizeof(OutputParam) == 0x50);

struct OutputBusMixVolume {
    float volume[WaveChannelMax][OutputMix::ChannelCountMax];

    void Initialize() {
        for (int i{0}; i < static_cast<int32_t>(WaveChannelMax); ++i) {
            for (int j{0}; j < OutputMix::ChannelCountMax; ++j)
                volume[i][j] = 1.0f;
        }
    }
};
static_assert(sizeof(OutputBusMixVolume) == 0xc0);

enum DecodeMode {
    DecodeMode_Invalid = -1,
    DecodeMode_Default,
    DecodeMode_Cpu,
    DecodeMode_Accelerator,
};

static const int MaxPerformanceBufferCount{3};

struct SoundInstanceConfig {
    bool isBusMixVolumeEnabled;
    bool isVolumeThroughModeEnabled;
    int busCount;
};
static_assert(sizeof(SoundInstanceConfig) == 0x8);

enum StreamFileType {
    StreamFileType_Bfstm,
    StreamFileType_Opus,
};

enum VoiceState {
    VoiceState_Play,
    VoiceState_Stop,
    VoiceState_Pause,
};

struct VoiceParam {
    float m_Volume;
    float m_Pitch;
    OutputMix m_TvMix;
    bool m_MonoFilterFlag;
    bool m_BiquadFilterFlag;
    BiquadFilterCoefficients m_BiquadFilterCoefficients;
    uint16_t m_MonoFilterCutoff;
    uint8_t m_InterpolationType;

    void Initialize();
};
static_assert(sizeof(VoiceParam) == 0x78);

struct VoiceInfo {
    VoiceState voiceState;
    WaveBuffer::Status waveBufferStatus;
    void* waveBufferTag;
    uint32_t playPosition;
    void* userId;
};
static_assert(sizeof(VoiceInfo) == 0x20);

static const int FilePathMax{639};
static const int PpcIoBufferAlign{64};

static const int StreamBlockCountMin{2};

}  // namespace detail

}  // namespace nn::atk
