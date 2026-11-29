#pragma once

#include <nn/atk/atk_CommandManager.h>
#include <nn/atk/atk_EffectAux.h>
#include <nn/atk/atk_EffectBase.h>
#include <nn/atk/atk_SequenceSoundPlayer.h>
#include <nn/atk/atk_StreamSoundPlayer.h>
#include <nn/atk/atk_WaveSoundPlayer.h>
#include <nn/atk/detail/atk_AdvancedWaveSoundPlayer.h>

namespace nn::atk::detail {

enum DriverCommandId {
    DriverCommandId_Dummy,
    DriverCommandId_Debug,
    DriverCommandId_Reply,
    DriverCommandId_PlayerInit,
    DriverCommandId_PlayerPanmode,
    DriverCommandId_PlayerPancurve,
    DriverCommandId_PlayerFinalize,
    DriverCommandId_PlayerStart,
    DriverCommandId_PlayerStop,
    DriverCommandId_PlayerPause,
    DriverCommandId_PlayerParam,
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    DriverCommandId_PlayerAdditionalSend,
    DriverCommandId_PlayerBusMixVolumeUsed,
    DriverCommandId_PlayerBusMixVolume,
    DriverCommandId_PlayerBusMixVolumeEnabled,
    DriverCommandId_PlayerBinaryVolume,
    DriverCommandId_PlayerVolumeThroughModeUsed,
    DriverCommandId_PlayerVolumeThroughMode,
#endif
    DriverCommandId_PlayerClearResourceFlag,
    DriverCommandId_SeqSetup,
    DriverCommandId_SeqLoad,
    DriverCommandId_SeqPrepare,
    DriverCommandId_SeqSkip,
    DriverCommandId_SeqTempoRatio,
    DriverCommandId_SeqChannelPrio,
    DriverCommandId_SeqSetVar,
    DriverCommandId_SeqSetGvar,
    DriverCommandId_SeqSetTvar,
    DriverCommandId_SeqTrackMute,
    DriverCommandId_SeqTrackSilence,
    DriverCommandId_SeqTrackVolume,
    DriverCommandId_SeqTrackPitch,
    DriverCommandId_SeqTrackLpf,
    DriverCommandId_SeqTrackBiquad,
    DriverCommandId_SeqTrackBankIndex,
    DriverCommandId_SeqTrackTranspose,
    DriverCommandId_SeqTrackVelocityRange,
    DriverCommandId_SeqTrackOutputline,
    DriverCommandId_SeqTrackOutputlineReset,
    DriverCommandId_SeqTrackTvVolume,
    DriverCommandId_SeqTrackTvMixParameter,
    DriverCommandId_SeqTrackTvPan,
    DriverCommandId_SeqTrackTvSpan,
    DriverCommandId_SeqTrackTvMainSend,
    DriverCommandId_SeqTrackTvFxSend,
    DriverCommandId_WsdPrepare,
    DriverCommandId_WsdLoad,
    DriverCommandId_WsdChannelPrio,
    DriverCommandId_WsdChannelParam,
    DriverCommandId_AwsdPrepare,
    DriverCommandId_StrmSetup,
    DriverCommandId_StrmPrepare,
    DriverCommandId_StrmPreparePrefetch,
    DriverCommandId_StrmLoadHeader,
    DriverCommandId_StrmLoadData,
    DriverCommandId_StrmForceFinish,
    DriverCommandId_StrmTrackVolume,
    DriverCommandId_StrmTrackInitialVolume,
    DriverCommandId_StrmTrackOutputline,
    DriverCommandId_StrmTrackOutputlineReset,
    DriverCommandId_StrmTrackTvVolume,
    DriverCommandId_StrmTrackTvMixParameter,
    DriverCommandId_StrmTrackTvPan,
    DriverCommandId_StrmTrackTvSpan,
    DriverCommandId_StrmTrackTvMainSend,
    DriverCommandId_StrmTrackTvFxSend,
    DriverCommandId_InvalidateData,
    DriverCommandId_RegistDisposeCallback,
    DriverCommandId_UnregistDisposeCallback,
    DriverCommandId_AppendEffect,
    DriverCommandId_AppendEffectAux,
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    DriverCommandId_AppendEffectAuxToFinalMix,
    DriverCommandId_AppendEffectAuxToAdditionalSubMix,
#endif
    DriverCommandId_RemoveEffect,
    DriverCommandId_RemoveEffectAux,
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    DriverCommandId_RemoveEffectAuxFromFinalMix,
    DriverCommandId_RemoveEffectAuxFromAdditionalSubMix,
#endif
    DriverCommandId_ClearEffect,
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    DriverCommandId_ClearEffectFromFinalMix,
    DriverCommandId_ClearEffectFromAdditionalSubMix,
#endif
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    DriverCommandId_SubMixApplyDestination,
    DriverCommandId_SubMixUpdateMixVolume,
#endif
    DriverCommandId_AuxBusVolume,
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0) && NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    DriverCommandId_MainBusVolumeForAdditionalEffect,
    DriverCommandId_AuxBusVolumeForAdditionalEffect,
#endif
    DriverCommandId_AllVoicesSync,
    DriverCommandId_VoicePlay,
    DriverCommandId_VoiceWaveInfo,
    DriverCommandId_VoiceAdpcmParam,
    DriverCommandId_VoiceAppendWaveBuffer,
    DriverCommandId_VoicePriority,
    DriverCommandId_VoiceVolume,
    DriverCommandId_VoicePitch,
    DriverCommandId_VoicePanMode,
    DriverCommandId_VoicePanCurve,
    DriverCommandId_VoicePan,
    DriverCommandId_VoiceSpan,
    DriverCommandId_VoiceLpf,
    DriverCommandId_VoiceBiquad,
    DriverCommandId_VoiceOutputLine,
    DriverCommandId_VoiceMainOutVolume,
    DriverCommandId_VoiceMainSend,
    DriverCommandId_VoiceFxSend,
};

struct DriverCommandReply : Command {
    bool* ptr;
};
static_assert(sizeof(DriverCommandReply) == 0x20);

struct DriverCommandPlayer : Command {
    driver::BasicSoundPlayer* player;
    bool flag;
    uint8_t padding[3];
};
static_assert(sizeof(DriverCommandPlayer) == 0x28);

struct DriverCommandPlayerInit : Command {
    driver::BasicSoundPlayer* player;
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
    OutputReceiver* pOutputReceiver;
#endif
    bool* availableFlagPtr;
};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
static_assert(sizeof(DriverCommandPlayerInit) == 0x28);
#else
static_assert(sizeof(DriverCommandPlayerInit) == 0x30);
#endif

struct DriverCommandPlayerPanParam : Command {
    driver::BasicSoundPlayer* player;
    uint8_t panMode;
    uint8_t panCurve;
    uint8_t padding[2];
};
static_assert(sizeof(DriverCommandPlayerPanParam) == 0x28);

struct DriverCommandPlayerParam : Command {
    driver::BasicSoundPlayer* player;
    float volume;
    float pitch;
    float lpfFreq;
    int biquadFilterType;
    float biquadFilterValue;
    uint32_t outputLineFlag;
    OutputParam tvParam;
};
static_assert(sizeof(DriverCommandPlayerParam) == 0x88);

struct DriverCommandPlayerBusMixVolumeUsed : Command {
    driver::BasicSoundPlayer* player;
    bool isUsed;
};
static_assert(sizeof(DriverCommandPlayerBusMixVolumeUsed) == 0x28);

struct DriverCommandPlayerBusMixVolume : Command {
    driver::BasicSoundPlayer* player;
    OutputBusMixVolume tvBusMixVolume;
};
static_assert(sizeof(DriverCommandPlayerBusMixVolume) == 0xe0);

struct DriverCommandPlayerBusMixVolumeEnabled : Command {
    driver::BasicSoundPlayer* player;
    int bus;
    bool isEnabled;
};
static_assert(sizeof(DriverCommandPlayerBusMixVolumeEnabled) == 0x28);

struct DriverCommandPlayerAdditionalSend : Command {
    driver::BasicSoundPlayer* player;
    int bus;
    float send;
};
static_assert(sizeof(DriverCommandPlayerAdditionalSend) == 0x28);

struct DriverCommandPlayerBinaryVolume : Command {
    driver::BasicSoundPlayer* player;
    float volume;
};
static_assert(sizeof(DriverCommandPlayerBinaryVolume) == 0x28);

struct DriverCommandPlayerVolumeThroughModeUsed : Command {
    driver::BasicSoundPlayer* player;
    bool isVolumeThroughModeUsed;
};
static_assert(sizeof(DriverCommandPlayerVolumeThroughModeUsed) == 0x28);

struct DriverCommandPlayerVolumeThroughMode : Command {
    driver::BasicSoundPlayer* player;
    int bus;
    uint8_t volumeThroughMode;
};
static_assert(sizeof(DriverCommandPlayerVolumeThroughMode) == 0x28);

struct DriverCommandPlayerClearResourceFlag : Command {
    driver::BasicSoundPlayer* player;
};
static_assert(sizeof(DriverCommandPlayerClearResourceFlag) == 0x20);

struct DriverCommandSequenceSoundSetup : Command {
    driver::SequenceSoundPlayer* player;
    driver::SequenceSoundPlayer::SetupArg arg;
    uint8_t channelPriority;
    bool isReleasePriorityFix;
    uintptr_t userproc;
    void* userprocArg;
};
static_assert(sizeof(DriverCommandSequenceSoundSetup) == 0x50);

struct DriverCommandSequenceSoundLoad : Command {
    driver::SequenceSoundPlayer* player;
    driver::SequenceSoundPlayer::StartInfo startInfo;
    driver::SequenceSoundLoader::Arg arg;
};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
static_assert(sizeof(DriverCommandSequenceSoundLoad) == 0xa8);
#else
static_assert(sizeof(DriverCommandSequenceSoundLoad) == 0xa0);
#endif

struct DriverCommandSequenceSoundPrepare : Command {
    driver::SequenceSoundPlayer* player;
    driver::SequenceSoundPlayer::PrepareArg arg;
};
static_assert(sizeof(DriverCommandSequenceSoundPrepare) == 0x80);

struct DriverCommandSequenceSoundSkip : Command {
    driver::SequenceSoundPlayer* player;
    int offsetType;
    int offset;
};
static_assert(sizeof(DriverCommandSequenceSoundSkip) == 0x28);

struct DriverCommandSequenceSoundTempoRatio : Command {
    driver::SequenceSoundPlayer* player;
    float tempoRatio;
};
static_assert(sizeof(DriverCommandSequenceSoundTempoRatio) == 0x28);

struct DriverCommandSequenceSoundChannelPrio : Command {
    driver::SequenceSoundPlayer* player;
    uint8_t priority;
    uint8_t padding[3];
};
static_assert(sizeof(DriverCommandSequenceSoundChannelPrio) == 0x28);

struct DriverCommandSequenceSoundSetVar : Command {
    driver::SequenceSoundPlayer* player;
    int trackNo;
    int varNo;
    int32_t var;
};
static_assert(sizeof(DriverCommandSequenceSoundSetVar) == 0x30);

struct DriverCommandSequenceSoundTrack : Command {
    driver::SequenceSoundPlayer* player;
    uint32_t trackBitFlag;
};
static_assert(sizeof(DriverCommandSequenceSoundTrack) == 0x28);

struct DriverCommandSequenceSoundTrackMute : DriverCommandSequenceSoundTrack {
    int mute;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackMute) == 0x28);

struct DriverCommandSequenceSoundTrackSilence : DriverCommandSequenceSoundTrack {
    bool silenceFlag;
    int fadeFrames;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackSilence) == 0x30);

struct DriverCommandSequenceSoundTrackParam : DriverCommandSequenceSoundTrack {
    float value;
    uint32_t uint32Value;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackParam) == 0x30);

struct DriverCommandSequenceSoundTrackBiquad : DriverCommandSequenceSoundTrack {
    int type;
    float value;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackBiquad) == 0x30);

struct DriverCommandSequenceSoundTrackBankIndex : DriverCommandSequenceSoundTrack {
    int bankIndex;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackBankIndex) == 0x28);

struct DriverCommandSequenceSoundTrackTranspose : DriverCommandSequenceSoundTrack {
    int8_t transpose;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackTranspose) == 0x28);

struct DriverCommandSequenceSoundTrackVelocityRange : DriverCommandSequenceSoundTrack {
    uint8_t range;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackVelocityRange) == 0x28);

struct DriverCommandSequenceSoundTrackOutputLine : DriverCommandSequenceSoundTrack {
    uint32_t outputLine;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackOutputLine) == 0x28);

struct DriverCommandSequenceSoundTrackMixParameter : DriverCommandSequenceSoundTrack {
    uint32_t trackBitFlag;
    uint32_t srcChNo;
    MixParameter param;
    uint32_t drcIndex;
};
static_assert(sizeof(DriverCommandSequenceSoundTrackMixParameter) == 0x48);

struct DriverCommandWaveSoundPrepare : Command {
    driver::WaveSoundPlayer* player;
    driver::WaveSoundPlayer::StartInfo startInfo;
    driver::WaveSoundPlayer::PrepareArg arg;
};
static_assert(sizeof(DriverCommandWaveSoundPrepare) == 0x60);

struct DriverCommandWaveSoundLoad : Command {
    driver::WaveSoundPlayer* player;
    driver::WaveSoundPlayer::StartInfo startInfo;
    driver::WaveSoundLoader::Arg arg;
};
static_assert(sizeof(DriverCommandWaveSoundLoad) == 0x78);

struct DriverCommandWaveSoundChannelPrio : Command {
    driver::WaveSoundPlayer* player;
    uint8_t priority;
    uint8_t padding[3];
};
static_assert(sizeof(DriverCommandWaveSoundChannelPrio) == 0x28);

struct DriverCommandWaveSoundChannelParam : Command {
    driver::WaveSoundPlayer* player;
    uint8_t priority;
    bool isReleasePriorityFix;
    uint8_t padding[2];
};
static_assert(sizeof(DriverCommandWaveSoundChannelParam) == 0x28);

struct DriverCommandAdvancedWaveSoundPrepare : Command {
    driver::AdvancedWaveSoundPlayer* player;
    driver::AdvancedWaveSoundPlayer::PrepareParameter parameter;
};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
static_assert(sizeof(DriverCommandAdvancedWaveSoundPrepare) == 0x40);
#else
static_assert(sizeof(DriverCommandAdvancedWaveSoundPrepare) == 0x38);
#endif

struct DriverCommandStreamSoundSetup : Command {
    driver::StreamSoundPlayer* player;
    driver::StreamSoundPlayer::SetupArg arg;
};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
static_assert(sizeof(DriverCommandStreamSoundSetup) == 0xb8);
#else
static_assert(sizeof(DriverCommandStreamSoundSetup) == 0xc0);
#endif

struct DriverCommandStreamSoundPrepare : Command {
    driver::StreamSoundPlayer* player;
    driver::StreamSoundPlayer::PrepareArg arg;
};
static_assert(sizeof(DriverCommandStreamSoundPrepare) == 0x300);

struct DriverCommandStreamSoundPreparePrefetch : Command {
    driver::StreamSoundPlayer* player;
    driver::StreamSoundPlayer::PreparePrefetchArg arg;
};
static_assert(sizeof(DriverCommandStreamSoundPreparePrefetch) == 0x2f8);

struct DriverCommandStreamSoundLoadHeader : Command {
    driver::StreamSoundPlayer* player;
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    bool result;
    AdpcmParam* adpcmParam[16];
#else
    AdpcmParam* adpcmParam[16];
    bool result;
#endif
    uint16_t assignNumber;
};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
static_assert(sizeof(DriverCommandStreamSoundLoadHeader) == 0xb0);
#else
static_assert(sizeof(DriverCommandStreamSoundLoadHeader) == 0xa8);
#endif

struct DriverCommandStreamSoundLoadData : Command {
    driver::StreamSoundPlayer* player;
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    bool result;
    LoadDataParam loadDataParam;
#else
    LoadDataParam loadDataParam;
    bool result;
    uint16_t assignNumber;
#endif
};
static_assert(sizeof(DriverCommandStreamSoundLoadData) == 0xc0);

struct DriverCommandStreamSoundForceFinish : Command {
    driver::StreamSoundPlayer* player;
};
static_assert(sizeof(DriverCommandStreamSoundForceFinish) == 0x20);

struct DriverCommandStreamSoundTrackParam : Command {
    driver::StreamSoundPlayer* player;
    uint32_t trackBitFlag;
    float value;
    uint32_t uint32Value;
    uint32_t drcIndex;
};
static_assert(sizeof(DriverCommandStreamSoundTrackParam) == 0x30);

struct DriverCommandStreamSoundTrackInitialVolume : Command {
    driver::StreamSoundPlayer* player;
    uint32_t trackBitFlag;
    uint32_t value;
};
static_assert(sizeof(DriverCommandStreamSoundTrackInitialVolume) == 0x28);

struct DriverCommandStreamSoundTrackMixParameter : Command {
    driver::StreamSoundPlayer* player;
    uint32_t trackBitFlag;
    uint32_t srcChNo;
    MixParameter param;
    uint32_t drcIndex;
};
static_assert(sizeof(DriverCommandStreamSoundTrackMixParameter) == 0x48);

struct DriverCommandInvalidateData : Command {
    const void* mem;
    size_t size;
};
static_assert(sizeof(DriverCommandInvalidateData) == 0x28);

struct DriverCommandDisposeCallback : Command {
    driver::DisposeCallback* callback;
};
static_assert(sizeof(DriverCommandDisposeCallback) == 0x20);

struct DriverCommandEffect : Command {
    int bus;
    EffectBase* effect;
    void* effectBuffer;
    size_t effectBufferSize;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    OutputDevice device;
    int32_t subMixIndex;
#else
    OutputMixer* pOutputMixer;
#endif
};
static_assert(sizeof(DriverCommandEffect) == 0x40);

struct DriverCommandEffectAux : Command {
    int bus;
    EffectAux* effect;
    void* effectBuffer;
    size_t effectBufferSize;
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    OutputDevice device;
    int32_t subMixIndex;
#else
    OutputMixer* pOutputMixer;
#endif
};
static_assert(sizeof(DriverCommandEffectAux) == 0x40);

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
struct DriverCommandEffectForMix : Command {
    EffectAux* effect;
    void* effectBuffer;
    size_t effectBufferSize;
};
static_assert(sizeof(DriverCommandEffectForMix) == 0x30);
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
struct DriverCommandSubMixApplyDestination : Command {
    OutputReceiver* pReceiver;
};
static_assert(sizeof(DriverCommandSubMixApplyDestination) == 0x20);
#endif

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
struct DriverCommandSubMixUpdateMixVolume : Command {
    OutputReceiver* pReceiver;
    int srcBus;
    int srcChannel;
    int dstBus;
    int dstChannel;
};
static_assert(sizeof(DriverCommandSubMixUpdateMixVolume) == 0x30);
#endif

struct DriverCommandAuxBusVolume : Command {
    AuxBus bus;
    int subMixIndex;
    float volume;
    int fadeFrames;
};
static_assert(sizeof(DriverCommandAuxBusVolume) == 0x28);

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
struct DriverCommandMainBusVolumeForAdditionalEffect : Command {
    float volume;
    int32_t srcChannelIndex;
    int32_t destChannelIndex;
};
static_assert(sizeof(DriverCommandMainBusVolumeForAdditionalEffect) == 0x28);

struct DriverCommandAuxBusVolumeForAdditionalEffect : Command {
    AuxBus bus;
    float volume;
    int32_t srcChannelIndex;
    int32_t destChannelIndex;
};
static_assert(sizeof(DriverCommandAuxBusVolumeForAdditionalEffect) == 0x28);
#endif

struct DriverCommandAllVoicesSync : Command {
    uint32_t syncFlag;
};
static_assert(sizeof(DriverCommandAllVoicesSync) == 0x20);

struct DriverCommandVoice : Command {
    driver::MultiVoice* voice;
};
static_assert(sizeof(DriverCommandVoice) == 0x20);

struct DriverCommandVoicePlay : DriverCommandVoice {
    enum State {
        State_Start,
        State_Stop,
        State_PauseOn,
        State_PauseOff,
    };

    State state;
};
static_assert(sizeof(DriverCommandVoicePlay) == 0x28);

struct DriverCommandVoiceWaveInfo : DriverCommandVoice {
    SampleFormat format;
    int sampleRate;
    int interpolationType;
};
static_assert(sizeof(DriverCommandVoiceWaveInfo) == 0x30);

struct DriverCommandVoiceAdpcmParam : DriverCommandVoice {
    int channel;
    int voiceOut;
    AdpcmParam* param;
};
static_assert(sizeof(DriverCommandVoiceAdpcmParam) == 0x30);

class DriverCommand : public CommandManager {
public:
    static DriverCommand& GetInstance();
    static DriverCommand& GetInstanceForTaskThread();

    void Initialize(void* commandBuffer, size_t commandBufferSize);

    DriverCommand();

    static void ProcessCommandList(Command* commandList);
    static void RequestProcessCommand();
};
static_assert(sizeof(DriverCommand) == 0x310);

}  // namespace nn::atk::detail
