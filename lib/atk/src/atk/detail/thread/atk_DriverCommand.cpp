#include <nn/atk/atk_DriverCommand.h>

#include <nn/atk/atk_DisposeCallbackManager.h>
#include <nn/atk/atk_HardwareManager.h>
#include <nn/atk/atk_MultiVoiceManager.h>

namespace nn::atk::detail {

void DriverCommand::ProcessCommandList(Command* commandList) {
    Command* command{commandList};
    while (command != nullptr) {
        switch (command->id) {
        case DriverCommandId_Reply: {
            auto* c{static_cast<DriverCommandReply*>(command)};
            *c->ptr = true;
            break;
        }
        case DriverCommandId_PlayerInit: {
            auto* c{static_cast<DriverCommandPlayerInit*>(command)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            c->player->Initialize();
#else
            c->player->Initialize(c->pOutputReceiver);
#endif
            *c->availableFlagPtr = true;
            break;
        }
        case DriverCommandId_PlayerPanmode: {
            auto* c{static_cast<DriverCommandPlayerPanParam*>(command)};
            c->player->SetPanMode(static_cast<PanMode>(c->panMode));
            break;
        }
        case DriverCommandId_PlayerPancurve: {
            auto* c{static_cast<DriverCommandPlayerPanParam*>(command)};
            c->player->SetPanCurve(static_cast<PanCurve>(c->panCurve));
            break;
        }
        case DriverCommandId_PlayerFinalize: {
            auto* c{static_cast<DriverCommandPlayer*>(command)};
            c->player->Finalize();
            break;
        }
        case DriverCommandId_PlayerStart: {
            auto* c{static_cast<DriverCommandPlayer*>(command)};
            c->player->Start();
            break;
        }
        case DriverCommandId_PlayerStop: {
            auto* c{static_cast<DriverCommandPlayer*>(command)};
            if (c->flag)
                c->player->SetVolume(0.0f);
            c->player->Stop();
            break;
        }
        case DriverCommandId_PlayerPause: {
            auto* c{static_cast<DriverCommandPlayer*>(command)};
            c->player->Pause(c->flag);
            break;
        }
        case DriverCommandId_PlayerParam: {
            auto* c{static_cast<DriverCommandPlayerParam*>(command)};
            c->player->SetVolume(c->volume);
            c->player->SetPitch(c->pitch);
            c->player->SetLpfFreq(c->lpfFreq);
            c->player->SetBiquadFilter(c->biquadFilterType, c->biquadFilterValue);
            c->player->SetOutputLine(c->outputLineFlag);
            c->player->SetTvParam(c->tvParam);
            break;
        }
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        case DriverCommandId_PlayerAdditionalSend: {
            auto* c{static_cast<DriverCommandPlayerAdditionalSend*>(command)};
            c->player->SetTvAdditionalSend(c->bus, c->send);
            break;
        }
        case DriverCommandId_PlayerBusMixVolumeUsed: {
            auto* c{static_cast<DriverCommandPlayerBusMixVolumeUsed*>(command)};
            c->player->SetTvBusMixVolumeUsed(c->isUsed);
            break;
        }
        case DriverCommandId_PlayerBusMixVolume: {
            auto* c{static_cast<DriverCommandPlayerBusMixVolume*>(command)};
            c->player->SetTvBusMixVolume(c->tvBusMixVolume);
            break;
        }
        case DriverCommandId_PlayerBusMixVolumeEnabled: {
            auto* c{static_cast<DriverCommandPlayerBusMixVolumeEnabled*>(command)};
            c->player->SetTvBusMixVolumeEnabled(c->bus, c->isEnabled);
            break;
        }
        case DriverCommandId_PlayerBinaryVolume: {
            auto* c{static_cast<DriverCommandPlayerBinaryVolume*>(command)};
            c->player->SetTvBinaryVolume(c->volume);
            break;
        }
        case DriverCommandId_PlayerVolumeThroughModeUsed: {
            auto* c{static_cast<DriverCommandPlayerVolumeThroughModeUsed*>(command)};
            c->player->SetTvVolumeThroughModeUsed(c->isVolumeThroughModeUsed);
            break;
        }
        case DriverCommandId_PlayerVolumeThroughMode: {
            auto* c{static_cast<DriverCommandPlayerVolumeThroughMode*>(command)};
            c->player->SetTvVolumeThroughMode(c->bus, c->volumeThroughMode);
            break;
        }
#endif
        case DriverCommandId_PlayerClearResourceFlag: {
            auto* c{static_cast<DriverCommandPlayerClearResourceFlag*>(command)};
            c->player->ClearIsFinalizedForCannotAllocatedResourceFlag();
            break;
        }
        case DriverCommandId_SeqSetup: {
            auto* c{static_cast<DriverCommandSequenceSoundSetup*>(command)};
            c->player->Setup(c->arg);
            c->player->SetChannelPriority(c->channelPriority);
            c->player->SetReleasePriorityFix(c->isReleasePriorityFix);
            c->player->SetSequenceUserprocCallback(
                reinterpret_cast<SequenceUserProcCallback>(c->userproc), c->userprocArg);
            break;
        }
        case DriverCommandId_SeqLoad: {
            auto* c{static_cast<DriverCommandSequenceSoundLoad*>(command)};
            c->player->RequestLoad(c->startInfo, c->arg);
            break;
        }
        case DriverCommandId_SeqPrepare: {
            auto* c{static_cast<DriverCommandSequenceSoundPrepare*>(command)};
            c->player->Prepare(c->arg);
            break;
        }
        case DriverCommandId_SeqSkip: {
            auto* c{static_cast<DriverCommandSequenceSoundSkip*>(command)};
            c->player->Skip(
                static_cast<driver::SequenceSoundPlayer::StartOffsetType>(c->offsetType),
                c->offset);
            break;
        }
        case DriverCommandId_SeqTempoRatio: {
            auto* c{static_cast<DriverCommandSequenceSoundTempoRatio*>(command)};
            c->player->SetTempoRatio(c->tempoRatio);
            break;
        }
        case DriverCommandId_SeqChannelPrio: {
            auto* c{static_cast<DriverCommandSequenceSoundChannelPrio*>(command)};
            c->player->SetChannelPriority(c->priority);
            break;
        }
        case DriverCommandId_SeqSetVar: {
            auto* c{static_cast<DriverCommandSequenceSoundSetVar*>(command)};
            c->player->SetLocalVariable(c->varNo, c->var);
            break;
        }
        case DriverCommandId_SeqSetGvar: {
            auto* c{static_cast<DriverCommandSequenceSoundSetVar*>(command)};
            c->player->SetGlobalVariable(c->varNo, c->var);
            break;
        }
        case DriverCommandId_SeqSetTvar: {
            auto* c{static_cast<DriverCommandSequenceSoundSetVar*>(command)};

            driver::SequenceTrack* track{c->player->GetPlayerTrack(c->trackNo)};
            if (track != nullptr)
                track->SetTrackVariable(c->varNo, c->var);
            break;
        }
        case DriverCommandId_SeqTrackMute: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackMute*>(command)};
            c->player->SetTrackMute(c->trackBitFlag, static_cast<SequenceMute>(c->mute));
            break;
        }
        case DriverCommandId_SeqTrackSilence: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackSilence*>(command)};
            c->player->SetTrackSilence(c->trackBitFlag, c->silenceFlag, c->fadeFrames);
            break;
        }
        case DriverCommandId_SeqTrackVolume: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackVolume(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_SeqTrackPitch: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackPitch(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_SeqTrackLpf: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackLpfFreq(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_SeqTrackBiquad: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackBiquad*>(command)};
            c->player->SetTrackBiquadFilter(c->trackBitFlag, c->type, c->value);
            break;
        }
        case DriverCommandId_SeqTrackBankIndex: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackBankIndex*>(command)};
            c->player->SetTrackBankIndex(c->trackBitFlag, c->bankIndex);
            break;
        }
        case DriverCommandId_SeqTrackTranspose: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackTranspose*>(command)};
            c->player->SetTrackTranspose(c->trackBitFlag, c->transpose);
            break;
        }
        case DriverCommandId_SeqTrackVelocityRange: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackVelocityRange*>(command)};
            c->player->SetTrackVelocityRange(c->trackBitFlag, c->range);
            break;
        }
        case DriverCommandId_SeqTrackOutputline: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackOutputLine*>(command)};
            c->player->SetTrackOutputLine(c->trackBitFlag, c->outputLine);
            break;
        }
        case DriverCommandId_SeqTrackOutputlineReset: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackOutputLine*>(command)};
            c->player->ResetTrackOutputLine(c->trackBitFlag);
            break;
        }
        case DriverCommandId_SeqTrackTvVolume: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackTvVolume(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_SeqTrackTvMixParameter: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackMixParameter*>(command)};
            c->player->SetTrackChannelTvMixParameter(c->trackBitFlag, c->srcChNo, c->param);
            break;
        }
        case DriverCommandId_SeqTrackTvPan: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackTvPan(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_SeqTrackTvSpan: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackTvSurroundPan(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_SeqTrackTvMainSend: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackTvMainSend(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_SeqTrackTvFxSend: {
            auto* c{static_cast<DriverCommandSequenceSoundTrackParam*>(command)};
            c->player->SetTrackTvFxSend(c->trackBitFlag, static_cast<AuxBus>(c->uint32Value),
                                        c->value);
            break;
        }
        case DriverCommandId_WsdPrepare: {
            auto* c{static_cast<DriverCommandWaveSoundPrepare*>(command)};
            c->player->Prepare(c->startInfo, c->arg);
            break;
        }
        case DriverCommandId_WsdLoad: {
            auto* c{static_cast<DriverCommandWaveSoundLoad*>(command)};
            c->player->RequestLoad(c->startInfo, c->arg);
            break;
        }
        case DriverCommandId_WsdChannelPrio: {
            auto* c{static_cast<DriverCommandWaveSoundChannelPrio*>(command)};
            c->player->SetChannelPriority(c->priority);
            break;
        }
        case DriverCommandId_WsdChannelParam: {
            auto* c{static_cast<DriverCommandWaveSoundChannelParam*>(command)};
            c->player->SetChannelPriority(c->priority);
            c->player->SetReleasePriorityFix(c->isReleasePriorityFix);
            break;
        }
        case DriverCommandId_AwsdPrepare: {
            auto* c{static_cast<DriverCommandAdvancedWaveSoundPrepare*>(command)};
            c->player->Prepare(c->parameter);
            break;
        }
        case DriverCommandId_StrmSetup: {
            auto* c{static_cast<DriverCommandStreamSoundSetup*>(command)};
            c->player->Setup(c->arg);
            break;
        }
        case DriverCommandId_StrmPrepare: {
            auto* c{static_cast<DriverCommandStreamSoundPrepare*>(command)};
            c->player->Prepare(c->arg);
            break;
        }
        case DriverCommandId_StrmPreparePrefetch: {
            auto* c{static_cast<DriverCommandStreamSoundPreparePrefetch*>(command)};
            c->player->PreparePrefetch(c->arg);
            break;
        }
        case DriverCommandId_StrmLoadHeader: {
            auto* c{static_cast<DriverCommandStreamSoundLoadHeader*>(command)};
            c->player->LoadHeader(c->result, c->adpcmParam, c->assignNumber);
            break;
        }
        case DriverCommandId_StrmLoadData: {
            auto* c{static_cast<DriverCommandStreamSoundLoadData*>(command)};
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
            c->player->LoadStreamData(c->result, c->loadDataParam);
#else
            c->player->LoadStreamData(c->result, c->loadDataParam, c->assignNumber);
#endif
            break;
        }
        case DriverCommandId_StrmForceFinish: {
            auto* c{static_cast<DriverCommandStreamSoundForceFinish*>(command)};
            c->player->ForceFinish();
            break;
        }
        case DriverCommandId_StrmTrackVolume: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->SetTrackVolume(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_StrmTrackInitialVolume: {
            auto* c{static_cast<DriverCommandStreamSoundTrackInitialVolume*>(command)};
            c->player->SetTrackInitialVolume(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_StrmTrackOutputline: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->SetTrackOutputLine(c->trackBitFlag, c->uint32Value);
            break;
        }
        case DriverCommandId_StrmTrackOutputlineReset: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->ResetTrackOutputLine(c->trackBitFlag);
            break;
        }
        case DriverCommandId_StrmTrackTvVolume: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->SetTrackTvVolume(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_StrmTrackTvMixParameter: {
            auto* c{static_cast<DriverCommandStreamSoundTrackMixParameter*>(command)};
            c->player->SetTrackChannelTvMixParameter(c->trackBitFlag, c->srcChNo, c->param);
            break;
        }
        case DriverCommandId_StrmTrackTvPan: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->SetTrackTvPan(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_StrmTrackTvSpan: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->SetTrackTvSurroundPan(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_StrmTrackTvMainSend: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->SetTrackTvMainSend(c->trackBitFlag, c->value);
            break;
        }
        case DriverCommandId_StrmTrackTvFxSend: {
            auto* c{static_cast<DriverCommandStreamSoundTrackParam*>(command)};
            c->player->SetTrackTvFxSend(c->trackBitFlag, static_cast<AuxBus>(c->uint32Value),
                                        c->value);
            break;
        }
        case DriverCommandId_InvalidateData: {
            auto* c{static_cast<DriverCommandInvalidateData*>(command)};
            driver::DisposeCallbackManager::GetInstance().Dispose(c->mem, c->size);
            break;
        }
        case DriverCommandId_RegistDisposeCallback: {
            auto* c{static_cast<DriverCommandDisposeCallback*>(command)};
            driver::DisposeCallbackManager::GetInstance().RegisterDisposeCallback(c->callback);
            break;
        }
        case DriverCommandId_UnregistDisposeCallback: {
            auto* c{static_cast<DriverCommandDisposeCallback*>(command)};
            driver::DisposeCallbackManager::GetInstance().UnregisterDisposeCallback(c->callback);
            break;
        }
        case DriverCommandId_AppendEffect: {
            auto* c{static_cast<DriverCommandEffect*>(command)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            driver::HardwareManager::GetInstance().AppendEffect(
                static_cast<AuxBus>(c->bus), c->effect, c->effectBuffer, c->effectBufferSize,
                c->device, c->subMixIndex);
#else
            c->pOutputMixer->AppendEffectImpl(c->effect, c->bus, c->effectBuffer,
                                              c->effectBufferSize);
#endif
            break;
        }
        case DriverCommandId_AppendEffectAux: {
            auto* c{static_cast<DriverCommandEffectAux*>(command)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            driver::HardwareManager::GetInstance().AppendEffect(
                static_cast<AuxBus>(c->bus), c->effect, c->effectBuffer, c->effectBufferSize,
                c->device, c->subMixIndex);
#else
            c->pOutputMixer->AppendEffectImpl(c->effect, c->bus, c->effectBuffer,
                                              c->effectBufferSize);
#endif
            break;
        }
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        case DriverCommandId_AppendEffectAuxToFinalMix: {
            auto* c{static_cast<DriverCommandEffectForMix*>(command)};
            driver::HardwareManager::GetInstance().AppendEffectToFinalMix(
                c->effect, c->effectBuffer, c->effectBufferSize);
            break;
        }
        case DriverCommandId_AppendEffectAuxToAdditionalSubMix: {
            auto* c{static_cast<DriverCommandEffectForMix*>(command)};
            driver::HardwareManager::GetInstance().AppendEffectToAdditionalSubMix(
                c->effect, c->effectBuffer, c->effectBufferSize);
            break;
        }
#endif
        case DriverCommandId_RemoveEffect: {
            auto* c{static_cast<DriverCommandEffect*>(command)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            driver::HardwareManager::GetInstance().RemoveEffect(
                static_cast<AuxBus>(c->bus), c->effect, c->device, c->subMixIndex);
#else
            c->pOutputMixer->RemoveEffectImpl(c->effect, c->bus);
#endif
            break;
        }
        case DriverCommandId_RemoveEffectAux: {
            auto* c{static_cast<DriverCommandEffectAux*>(command)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            driver::HardwareManager::GetInstance().RemoveEffect(
                static_cast<AuxBus>(c->bus), c->effect, c->device, c->subMixIndex);
#else
            c->pOutputMixer->RemoveEffectImpl(c->effect, c->bus);
#endif
            break;
        }
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        case DriverCommandId_RemoveEffectAuxFromFinalMix: {
            auto* c{static_cast<DriverCommandEffectForMix*>(command)};
            driver::HardwareManager::GetInstance().RemoveEffectFromFinalMix(c->effect);
            break;
        }
        case DriverCommandId_RemoveEffectAuxFromAdditionalSubMix: {
            auto* c{static_cast<DriverCommandEffectForMix*>(command)};
            driver::HardwareManager::GetInstance().RemoveEffectFromAdditionalSubMix(c->effect);
            break;
        }
#endif
        case DriverCommandId_ClearEffect: {
            auto* c{static_cast<DriverCommandEffect*>(command)};
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
            driver::HardwareManager::GetInstance().ClearEffect(static_cast<AuxBus>(c->bus),
                                                               c->device, c->subMixIndex);
#else
            c->pOutputMixer->ClearEffectImpl(c->bus);
#endif
            break;
        }
#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        case DriverCommandId_ClearEffectFromFinalMix: {
            driver::HardwareManager::GetInstance().ClearEffectFromFinalMix();
            break;
        }
        case DriverCommandId_ClearEffectFromAdditionalSubMix: {
            driver::HardwareManager::GetInstance().ClearEffectFromAdditionalSubMix();
            break;
        }
#endif
#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
        case DriverCommandId_SubMixApplyDestination: {
            auto* c{static_cast<DriverCommandSubMixApplyDestination*>(command)};
            switch (c->pReceiver->GetReceiverType()) {
            case OutputReceiver::ReceiverType::ReceiverType_SubMix: {
                SubMix* pSubMix{static_cast<SubMix*>(c->pReceiver)};
                pSubMix->ApplyDestination();
                pSubMix->AddReferenceCount(-1);
                break;
            }
            default:
                NN_UNEXPECTED_DEFAULT;
            }
            break;
        }
        case DriverCommandId_SubMixUpdateMixVolume: {
            auto* c{static_cast<DriverCommandSubMixUpdateMixVolume*>(command)};
            switch (c->pReceiver->GetReceiverType()) {
            case OutputReceiver::ReceiverType::ReceiverType_SubMix: {
                SubMix* pSubMix{static_cast<SubMix*>(c->pReceiver)};
                pSubMix->UpdateMixVolume(c->srcBus, c->srcChannel, c->dstBus, c->dstChannel);
                pSubMix->AddReferenceCount(-1);
                break;
            }
            default:
                NN_UNEXPECTED_DEFAULT;
            }
            break;
        }
#endif
        case DriverCommandId_AuxBusVolume: {
            auto* c{static_cast<DriverCommandAuxBusVolume*>(command)};
            driver::HardwareManager::GetInstance().SetAuxBusVolume(c->bus, c->volume, c->fadeFrames,
                                                                   c->subMixIndex);
            break;
        }
#if NN_WARE_VER >= NN_MAKE_VER(3, 0, 0) && NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
        case DriverCommandId_MainBusVolumeForAdditionalEffect: {
            auto* c{static_cast<DriverCommandMainBusVolumeForAdditionalEffect*>(command)};
            driver::HardwareManager::GetInstance().SetMainBusChannelVolumeForAdditionalEffect(
                c->volume, c->srcChannelIndex, c->destChannelIndex);
            break;
        }
        case DriverCommandId_AuxBusVolumeForAdditionalEffect: {
            auto* c{static_cast<DriverCommandAuxBusVolumeForAdditionalEffect*>(command)};
            driver::HardwareManager::GetInstance().SetAuxBusChannelVolumeForAdditionalEffect(
                c->bus, c->volume, c->srcChannelIndex, c->destChannelIndex);
            break;
        }
#endif
        case DriverCommandId_AllVoicesSync: {
            auto* c{static_cast<DriverCommandAllVoicesSync*>(command)};
            driver::MultiVoiceManager::GetInstance().UpdateAllVoicesSync(c->syncFlag);
            break;
        }
        case DriverCommandId_VoicePlay: {
            auto* c{static_cast<DriverCommandVoicePlay*>(command)};
            switch (c->state) {
            case DriverCommandVoicePlay::State_Start:
                c->voice->Start();
                break;
            case DriverCommandVoicePlay::State_Stop:
                c->voice->Stop();
                c->voice->Free();
                break;
            case DriverCommandVoicePlay::State_PauseOn:
                c->voice->Pause(true);
                break;
            case DriverCommandVoicePlay::State_PauseOff:
                c->voice->Pause(false);
                break;
            }
            break;
        }
        case DriverCommandId_VoiceWaveInfo: {
            auto* c{static_cast<DriverCommandVoiceWaveInfo*>(command)};

            driver::MultiVoice* voice{c->voice};
            voice->SetSampleFormat(c->format);
            voice->SetSampleRate(c->sampleRate);
            voice->SetInterpolationType(c->interpolationType);
            break;
        }
        case DriverCommandId_VoiceAdpcmParam: {
            auto* c{static_cast<DriverCommandVoiceAdpcmParam*>(command)};
            c->voice->SetAdpcmParam(c->channel, *c->param);
            break;
        }
        default:
            break;
        }
        command = command->next;
    }
}

DriverCommand& DriverCommand::GetInstance() {
    static DriverCommand instance;
    return instance;
}

DriverCommand& DriverCommand::GetInstanceForTaskThread() {
    static DriverCommand instance;
    return instance;
}

DriverCommand::DriverCommand() = default;

void DriverCommand::Initialize(void* commandBuffer, size_t commandBufferSize) {
    CommandManager::Initialize(commandBuffer, commandBufferSize, ProcessCommandList);
    SetRequestProcessCommandFunc(RequestProcessCommand);
}

void DriverCommand::RequestProcessCommand() {
    driver::SoundThread::GetInstance().ForceWakeup();
}

}  // namespace nn::atk::detail
