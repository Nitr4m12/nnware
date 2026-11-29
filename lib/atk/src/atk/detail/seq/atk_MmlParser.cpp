#include <nn/atk/atk_MmlParser.h>

#include <nn/atk/atk_MmlCommand.h>
#include <nn/atk/atk_SequenceSoundPlayer.h>
#include <nn/atk/fnd/basis/atkfnd_Inlines.h>

namespace nn::atk::detail::driver {

namespace {

const float ModSpeedBase{1 / 2.56};

}  // anonymous namespace

SequenceTrack::ParseResult MmlParser::Parse(MmlSequenceTrack* track, bool doNoteOn) const {
    SequenceSoundPlayer* player{track->GetSequenceSoundPlayer()};

    SequenceTrack::ParserTrackParam& trackParam{track->GetParserTrackParam()};
    SeqArgType argType{SeqArgType_None};
    SeqArgType argType2{SeqArgType_None};
    bool useArgType{false};
    bool doExecCommand{true};

    uint32_t cmd{ReadByte(&trackParam.currentAddr)};
    if (cmd == MmlCommand::Mml_If) {
        cmd = ReadByte(&trackParam.currentAddr);
        doExecCommand = trackParam.cmpFlag;
    }

    switch (cmd) {
    case MmlCommand::Mml_Time:
        cmd = ReadByte(&trackParam.currentAddr);
        argType2 = SeqArgType_S16;
        break;
    case MmlCommand::Mml_TimeRandom:
        cmd = ReadByte(&trackParam.currentAddr);
        argType2 = SeqArgType_Random;
        break;
    case MmlCommand::Mml_TimeVariable:
        cmd = ReadByte(&trackParam.currentAddr);
        argType2 = SeqArgType_Variable;
        break;
    default:
        break;
    }

    switch (cmd) {
    case MmlCommand::Mml_Random:
        cmd = ReadByte(&trackParam.currentAddr);
        argType = SeqArgType_Random;
        useArgType = true;
        break;
    case MmlCommand::Mml_Variable:
        cmd = ReadByte(&trackParam.currentAddr);
        argType = SeqArgType_Variable;
        useArgType = true;
        break;
    default:
        break;
    }

    if ((cmd & 0b10000000) == 0) {
        const uint8_t velocity{ReadByte(&trackParam.currentAddr)};
        const int32_t length{
            ReadArg(&trackParam.currentAddr, player, track,
                    useArgType ? argType : SeqArgType_Vmidi),
        };
        int32_t key{static_cast<int32_t>(cmd) + trackParam.transpose};

        if (doExecCommand) {
            key = fnd::Clamp(key, 0, 127);
            if (!trackParam.muteFlag && doNoteOn)
                NoteOnCommandProc(track, key, velocity, length > 0 ? length : -1,
                                  trackParam.tieFlag);

            if (trackParam.noteWaitFlag) {
                trackParam.wait = length;
                if (trackParam.wait == 0)
                    trackParam.noteFinishWait = true;
            }
        }
    } else {
        int32_t commandArg1{0};
        int32_t commandArg2{0};
        switch (cmd & 0b11110000) {
        case 0b10000000: {
            switch (cmd) {
            case MmlCommand::Mml_Wait: {
                int32_t arg{
                    ReadArg(&trackParam.currentAddr, player, track,
                            useArgType ? argType : SeqArgType_Vmidi),
                };
                if (doExecCommand)
                    trackParam.wait = arg;
                break;
            }
            case MmlCommand::Mml_Prg: {
                commandArg1 = ReadArg(&trackParam.currentAddr, player, track,
                                      useArgType ? argType : SeqArgType_Vmidi);
                if (doExecCommand)
                    CommandProc(track, cmd, commandArg1, commandArg2);
                break;
            }
            case MmlCommand::Mml_OpenTrack: {
                uint8_t trackNo{ReadByte(&trackParam.currentAddr)};
                uint32_t offset{Read24(&trackParam.currentAddr)};
                if (doExecCommand) {
                    commandArg1 = trackNo;
                    commandArg2 = static_cast<position_t>(offset);
                    CommandProc(track, cmd, commandArg1, commandArg2);
                }
                break;
            }
            case MmlCommand::Mml_Jump: {
                uint32_t offset{Read24(&trackParam.currentAddr)};
                if (doExecCommand) {
                    commandArg1 = static_cast<position_t>(offset);
                    CommandProc(track, cmd, commandArg1, commandArg2);
                }
                break;
            }
            case MmlCommand::Mml_Call: {
                uint32_t offset{Read24(&trackParam.currentAddr)};
                if (doExecCommand) {
                    commandArg1 = static_cast<position_t>(offset);
                    CommandProc(track, cmd, commandArg1, commandArg2);
                }
                break;
            }
            default:
                break;
            }
            break;
        }
        case 0b10110000:
        case 0b11000000:
        case 0b11010000: {
            uint8_t arg{
                static_cast<uint8_t>(ReadArg(&trackParam.currentAddr, player, track,
                                             useArgType ? argType : SeqArgType_U8)),
            };
            if (argType2 != SeqArgType_None)
                commandArg2 = ReadArg(&trackParam.currentAddr, player, track, argType2);

            if (doExecCommand) {
                switch (cmd) {
                case MmlCommand::Mml_Transpose:
                case MmlCommand::Mml_PitchBend:
                    // NOLINTNEXTLINE(bugprone-signed-char-misuse)
                    commandArg1 = *reinterpret_cast<int8_t*>(&arg);
                    break;
                default:
                    commandArg1 = arg;
                    break;
                }

                CommandProc(track, cmd, commandArg1, commandArg2);
            }
            break;
        }

        case 0b10010000: {
            if (doExecCommand)
                CommandProc(track, cmd, commandArg1, commandArg2);
            break;
        }
        case 0b11100000: {
            commandArg1 = static_cast<int16_t>(ReadArg(&trackParam.currentAddr, player, track,
                                                       useArgType ? argType : SeqArgType_S16));
            if (doExecCommand)
                CommandProc(track, cmd, commandArg1, commandArg2);
            break;
        }
        case 0b11110000: {
            switch (cmd) {
            case MmlCommand::Mml_AllocTrack: {
                Read16(&trackParam.currentAddr);
                break;
            }
            case MmlCommand::Mml_Fin: {
                if (doExecCommand)
                    return SequenceTrack::ParseResult_Finish;
                break;
            }
            case MmlCommand::Mml_ExCommand: {
                uint32_t cmdex{ReadByte(&trackParam.currentAddr)};
                switch (cmdex & 0b11110000) {
                case 0b10100000:
                case 0b10110000: {
                    commandArg1 = ReadByte(&trackParam.currentAddr);
                    if (doExecCommand)
                        CommandProc(track, (cmd << 8) + cmdex, commandArg1, commandArg2);
                    break;
                }
                case 0b11100000: {
                    commandArg1 =
                        static_cast<uint16_t>(ReadArg(&trackParam.currentAddr, player, track,
                                                      useArgType ? argType : SeqArgType_S16));
                    if (doExecCommand)
                        CommandProc(track, (cmd << 8) + cmdex, commandArg1, commandArg2);
                    break;
                }
                case 0b10010000:
                case 0b10000000: {
                    commandArg1 = ReadByte(&trackParam.currentAddr);
                    commandArg2 =
                        static_cast<int16_t>(ReadArg(&trackParam.currentAddr, player, track,
                                                     useArgType ? argType : SeqArgType_S16));

                    if (doExecCommand)
                        CommandProc(track, (cmd << 8) + cmdex, commandArg1, commandArg2);
                    break;
                }
                default:
                    break;
                }
                break;
            }
            default: {
                if (doExecCommand)
                    CommandProc(track, cmd, commandArg1, commandArg2);
                break;
            }
            }
            break;
        }
        default:
            break;
        }
    }

    return SequenceTrack::ParseResult_Continue;
}

void MmlParser::CommandProc(MmlSequenceTrack* track, uint32_t command, int32_t commandArg1,
                            int32_t commandArg2) const {
    SequenceSoundPlayer* player{track->GetSequenceSoundPlayer()};

    SequenceTrack::ParserTrackParam& trackParam{track->GetParserTrackParam()};
    SequenceSoundPlayer::ParserPlayerParam& playerParam{player->GetParserPlayerParam()};

    if (command <= UINT8_MAX) {
        switch (command) {
        case MmlCommand::Mml_Prg:
            if (commandArg1 <= UINT16_MAX) {
                trackParam.prgNo = static_cast<uint16_t>(commandArg1);
            }
            break;
        case MmlCommand::Mml_OpenTrack: {
            SequenceTrack* newTrack{player->GetPlayerTrack(commandArg1)};
            if (newTrack != nullptr && newTrack != track) {
                newTrack->Close();
                newTrack->SetSeqData(trackParam.baseAddr, commandArg2);
                newTrack->Open();
            }
            break;
        }
        case MmlCommand::Mml_Jump:
            trackParam.currentAddr = trackParam.baseAddr + commandArg1;
            break;
        case MmlCommand::Mml_Call: {
            if (trackParam.callStackDepth >= SequenceTrack::CallStackDepth)
                break;

            SequenceTrack::ParserTrackParam::CallStack* callStack{
                &trackParam.callStack[trackParam.callStackDepth],
            };
            callStack->address = trackParam.currentAddr;
            callStack->loopFlag = false;
            ++trackParam.callStackDepth;
            trackParam.currentAddr = trackParam.baseAddr + commandArg1;
            break;
        }
        case MmlCommand::Mml_Timebase:
            playerParam.timebase = commandArg1;
            break;
        case MmlCommand::Mml_EnvHold:
            trackParam.envHold = static_cast<uint8_t>(commandArg1);
            break;
        case MmlCommand::Mml_Monophonic:
            trackParam.monophonicFlag = commandArg1 != 0;
            if (trackParam.monophonicFlag) {
                track->ReleaseAllChannel(-1);
                track->FreeAllChannel();
            }
            break;
        case MmlCommand::Mml_VelocityRange:
            trackParam.velocityRange = commandArg1;
            break;
        case MmlCommand::Mml_BiquadType:
            trackParam.biquadType = commandArg1;
            break;
        case MmlCommand::Mml_BiquadValue:
            trackParam.biquadValue = commandArg1 / 127.0f;
            break;
        case MmlCommand::Mml_BankSelect:
            trackParam.bankIndex = commandArg1;
            break;
        case MmlCommand::Mml_ModPhase:
            trackParam.lfoParam[0].phase = commandArg1;
            break;
        case MmlCommand::Mml_ModCurve:
            trackParam.lfoParam[0].curve = commandArg1;
            break;
        case MmlCommand::Mml_FrontBypass:
            trackParam.frontBypassFlag = commandArg1 != 0;
            break;
        case MmlCommand::Mml_Pan:
            trackParam.pan.SetTarget(commandArg1 - PanCenter, commandArg2);
            break;
        case MmlCommand::Mml_Volume:
            trackParam.volume.SetTarget(commandArg1, commandArg2);
            break;
        case MmlCommand::Mml_MainVolume:
            playerParam.volume.SetTarget(commandArg1, commandArg2);
            break;
        case MmlCommand::Mml_Transpose:
            trackParam.transpose = commandArg1;
            break;
        case MmlCommand::Mml_PitchBend:
            trackParam.pitchBend.SetTarget(commandArg1, commandArg2);
            break;
        case MmlCommand::Mml_BendRange:
            trackParam.bendRange = commandArg1;
            break;
        case MmlCommand::Mml_Prio:
            trackParam.priority = commandArg1;
            break;
        case MmlCommand::Mml_NoteWait:
            trackParam.noteWaitFlag = commandArg1 != 0;
            break;
        case MmlCommand::Mml_Tie:
            trackParam.tieFlag = commandArg1 != 0;
            track->ReleaseAllChannel(-1);
            track->FreeAllChannel();
            break;
        case MmlCommand::Mml_Porta:
            trackParam.portaKey = trackParam.transpose + static_cast<uint8_t>(commandArg1);
            trackParam.portaFlag = true;
            break;
        case MmlCommand::Mml_ModDepth:
            trackParam.lfoParam[0].depth = static_cast<uint8_t>(commandArg1) / 128.0f;
            break;
        case MmlCommand::Mml_ModSpeed:
            trackParam.lfoParam[0].speed = static_cast<uint8_t>(commandArg1) * ModSpeedBase;
            break;
        case MmlCommand::Mml_ModType:
            trackParam.lfoTarget[0] = commandArg1;
            break;
        case MmlCommand::Mml_ModRange:
            trackParam.lfoParam[0].range = commandArg1;
            break;
        case MmlCommand::Mml_PortaSw:
            trackParam.portaFlag = commandArg1 != 0;
            break;
        case MmlCommand::Mml_PortaTime:
            trackParam.portaTime = commandArg1;
            break;
        case MmlCommand::Mml_Attack:
            trackParam.attack = commandArg1;
            break;
        case MmlCommand::Mml_Decay:
            trackParam.decay = commandArg1;
            break;
        case MmlCommand::Mml_Sustain:
            trackParam.sustain = commandArg1;
            break;
        case MmlCommand::Mml_Release:
            trackParam.release = commandArg1;
            break;
        case MmlCommand::Mml_LoopStart: {
            if (trackParam.callStackDepth >= SequenceTrack::CallStackDepth)
                break;

            SequenceTrack::ParserTrackParam::CallStack* callStack{
                &trackParam.callStack[trackParam.callStackDepth],
            };
            callStack->address = trackParam.currentAddr;
            callStack->loopFlag = true;
            callStack->loopCount = commandArg1;
            ++trackParam.callStackDepth;
            break;
        }
        case MmlCommand::Mml_Volume2:
            trackParam.volume2.SetTarget(commandArg1, commandArg2);
            break;
        case MmlCommand::Mml_Printvar:
            if (mPrintVarEnabledFlag) {
                [[maybe_unused]] const volatile int16_t* const varPtr{
                    GetVariablePtr(player, track, commandArg1),
                };
            }
            break;
        case MmlCommand::Mml_SurroundPan:
            trackParam.surroundPan.SetTarget(commandArg1, commandArg2);
            break;
        case MmlCommand::Mml_LpfCutoff:
            trackParam.lpfFreq = static_cast<float>(commandArg1 - 64) / 64.0f;
            break;
        case MmlCommand::Mml_FxsendA:
            trackParam.fxSend[AuxBus_A] = commandArg1;
            break;
        case MmlCommand::Mml_FxsendB:
            trackParam.fxSend[AuxBus_B] = commandArg1;
            break;
        case MmlCommand::Mml_Mainsend:
            trackParam.mainSend = commandArg1;
            break;
        case MmlCommand::Mml_InitPan:
            trackParam.initPan = commandArg1 - PanCenter;
            break;
        case MmlCommand::Mml_Mute:
            track->SetMute(static_cast<SequenceMute>(commandArg1));
            break;
        case MmlCommand::Mml_FxsendC:
            trackParam.fxSend[AuxBus_C] = commandArg1;
            break;
        case MmlCommand::Mml_Damper:
            trackParam.damperFlag = static_cast<uint8_t>(commandArg1) >= 64;
            break;
        case MmlCommand::Mml_ModDelay:
            trackParam.lfoParam[0].delay = commandArg1 * 5;
            break;
        case MmlCommand::Mml_Tempo:
            playerParam.tempo = fnd::Clamp(commandArg1, TempoMin, TempoMax);
            break;
        case MmlCommand::Mml_SweepPitch:
            trackParam.sweepPitch = commandArg1 / 64.0f;
            break;
        case MmlCommand::Mml_ModPeriod: {
            int16_t arg{static_cast<int16_t>(commandArg1)};
            if (arg == 0)
                trackParam.lfoParam[0].speed = 0.0f;
            else
                trackParam.lfoParam[0].speed = 100.0f / arg;
            break;
        }
        case MmlCommand::Mml_EnvReset:
            trackParam.attack = 0xff;
            trackParam.decay = 0xff;
            trackParam.sustain = 0xff;
            trackParam.release = 0xff;
            trackParam.envHold = 0xff;
            break;
        case MmlCommand::Mml_LoopEnd: {
            if (trackParam.callStackDepth == 0)
                break;

            SequenceTrack::ParserTrackParam::CallStack* callStack{
                &trackParam.callStack[trackParam.callStackDepth - 1],
            };
            if (!callStack->loopFlag)
                break;

            uint8_t loop_count{callStack->loopCount};

            if (loop_count > 0) {
                --loop_count;
                if (loop_count == 0) {
                    --trackParam.callStackDepth;
                    break;
                }
            }

            callStack->loopCount = loop_count;
            trackParam.currentAddr = callStack->address;
            break;
        }
        case MmlCommand::Mml_Ret: {
            SequenceTrack::ParserTrackParam::CallStack* callStack{};
            while (trackParam.callStackDepth > 0) {
                --trackParam.callStackDepth;
                if (!trackParam.callStack[trackParam.callStackDepth].loopFlag) {
                    callStack = &trackParam.callStack[trackParam.callStackDepth];
                    break;
                }
            }
            if (callStack == nullptr)
                break;

            trackParam.currentAddr = callStack->address;
            break;
        }
        default:
            break;
        }
    } else if (command <= UINT16_MAX) {
        uint32_t cmdex{command & 0xff};

        volatile int16_t* varPtr{};
        if (((cmdex & 0xf0) == 0x80) || ((cmdex & 0xf0) == 0x90)) {
            varPtr = GetVariablePtr(player, track, commandArg1);
            if (varPtr == nullptr)
                return;
        }

        switch (cmdex) {
        case MmlCommand::MmlEx_SetVar:
            *varPtr = static_cast<int16_t>(commandArg2);
            break;
        case MmlCommand::MmlEx_AddVar:
            *varPtr += static_cast<int16_t>(commandArg2);
            break;
        case MmlCommand::MmlEx_SubVar:
            *varPtr -= static_cast<int16_t>(commandArg2);
            break;
        case MmlCommand::MmlEx_MulVar:
            *varPtr *= static_cast<int16_t>(commandArg2);
            break;
        case MmlCommand::MmlEx_DivVar:
            if (commandArg2 != 0)
                *varPtr /= static_cast<int16_t>(commandArg2);
            break;
        case MmlCommand::MmlEx_ShiftVar:
            if (commandArg2 >= 0)
                *varPtr <<= commandArg2;
            else
                *varPtr >>= -commandArg2;
            break;
        case MmlCommand::MmlEx_RandVar: {
            bool minus_flag{false};
            int32_t rand;
            if (commandArg2 < 0) {
                minus_flag = true;
                commandArg2 = static_cast<int16_t>(-commandArg2);
            }

            rand = Util::CalcRandom();
            rand *= commandArg2 + 1;
            rand >>= 16;
            if (minus_flag)
                rand = -rand;
            *varPtr = static_cast<int16_t>(rand);
            break;
        }
        case MmlCommand::MmlEx_AndVar:
            *varPtr &= commandArg2;
            break;
        case MmlCommand::MmlEx_OrVar:
            *varPtr |= commandArg2;
            break;
        case MmlCommand::MmlEx_XorVar:
            *varPtr ^= commandArg2;
            break;
        case MmlCommand::MmlEx_NotVar:
            *varPtr = ~static_cast<int16_t>(commandArg2);
            break;
        case MmlCommand::MmlEx_ModVar:
            if (commandArg2 != 0)
                *varPtr %= commandArg2;
            break;
        case MmlCommand::MmlEx_CmpVarEq:
            trackParam.cmpFlag = *varPtr == commandArg2;
            break;
        case MmlCommand::MmlEx_CmpVarGe:
            trackParam.cmpFlag = *varPtr >= commandArg2;
            break;
        case MmlCommand::MmlEx_CmpVarGt:
            trackParam.cmpFlag = *varPtr > commandArg2;
            break;
        case MmlCommand::MmlEx_CmpVarLe:
            trackParam.cmpFlag = *varPtr <= commandArg2;
            break;
        case MmlCommand::MmlEx_CmpVarLt:
            trackParam.cmpFlag = *varPtr < commandArg2;
            break;
        case MmlCommand::MmlEx_CmpVarNe:
            trackParam.cmpFlag = *varPtr != commandArg2;
            break;
        case MmlCommand::MmlEx_Mod2Curve:
            trackParam.lfoParam[1].curve = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod2Phase:
            trackParam.lfoParam[1].phase = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod2Depth:
            trackParam.lfoParam[1].depth = static_cast<uint8_t>(commandArg1) / 128.0f;
            break;
        case MmlCommand::MmlEx_Mod2Speed:
            trackParam.lfoParam[1].speed = static_cast<uint8_t>(commandArg1) * ModSpeedBase;
            break;
        case MmlCommand::MmlEx_Mod2Type:
            trackParam.lfoTarget[1] = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod2Range:
            trackParam.lfoParam[1].range = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod2Delay:
            trackParam.lfoParam[1].delay = commandArg1 * 5;
            break;
        case MmlCommand::MmlEx_Mod2Period: {
            int16_t arg{static_cast<int16_t>(commandArg1)};
            if (arg == 0)
                trackParam.lfoParam[1].speed = 0.0f;
            else
                trackParam.lfoParam[1].speed = 100.0f / arg;
            break;
        }
        case MmlCommand::MmlEx_Mod3Curve:
            trackParam.lfoParam[2].curve = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod3Phase:
            trackParam.lfoParam[2].phase = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod3Depth:
            trackParam.lfoParam[2].depth = static_cast<uint8_t>(commandArg1) / 128.0f;
            break;
        case MmlCommand::MmlEx_Mod3Speed:
            trackParam.lfoParam[2].speed = static_cast<uint8_t>(commandArg1) * ModSpeedBase;
            break;
        case MmlCommand::MmlEx_Mod3Type:
            trackParam.lfoTarget[2] = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod3Range:
            trackParam.lfoParam[2].range = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod3Delay:
            trackParam.lfoParam[2].delay = commandArg1 * 5;
            break;
        case MmlCommand::MmlEx_Mod3Period: {
            int16_t arg{static_cast<int16_t>(commandArg1)};
            if (arg == 0)
                trackParam.lfoParam[2].speed = 0.0f;
            else
                trackParam.lfoParam[2].speed = 100.0f / arg;
            break;
        }
        case MmlCommand::MmlEx_Mod4Curve:
            trackParam.lfoParam[3].curve = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod4Phase:
            trackParam.lfoParam[3].phase = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod4Depth:
            trackParam.lfoParam[3].depth = static_cast<uint8_t>(commandArg1) / 128.0f;
            break;
        case MmlCommand::MmlEx_Mod4Speed:
            trackParam.lfoParam[3].speed = static_cast<uint8_t>(commandArg1) * ModSpeedBase;
            break;
        case MmlCommand::MmlEx_Mod4Type:
            trackParam.lfoTarget[3] = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod4Range:
            trackParam.lfoParam[3].range = commandArg1;
            break;
        case MmlCommand::MmlEx_Mod4Delay:
            trackParam.lfoParam[3].delay = commandArg1 * 5;
            break;
        case MmlCommand::MmlEx_Mod4Period: {
            int16_t arg{static_cast<int16_t>(commandArg1)};
            if (arg == 0)
                trackParam.lfoParam[3].speed = 0.0f;
            else
                trackParam.lfoParam[3].speed = 100.0f / arg;
            break;
        }
        case MmlCommand::MmlEx_CallSeqUserProc:
            player->CallSequenceUserprocCallback(commandArg1, track);
            break;
        default:
            break;
        }
    }
}

int32_t MmlParser::ReadArg(const uint8_t** ptr, SequenceSoundPlayer* player, SequenceTrack* track,
                           SeqArgType argType) const {
    int32_t var{0};

    switch (argType) {
    case SeqArgType_U8:
        var = ReadByte(ptr);
        break;
    case SeqArgType_S16:
        var = Read16(ptr);
        break;
    case SeqArgType_Vmidi:
        var = ReadVar(ptr);
        break;
    case SeqArgType_Random: {
        int32_t rand;
        int16_t min;
        int16_t max;

        min = Read16(ptr);
        max = Read16(ptr);

        rand = Util::CalcRandom();

        var = min + ((((1 - min) + max) * rand) >> 0x10);
        break;
    }
    case SeqArgType_Variable: {
        uint8_t varNo{ReadByte(ptr)};
        const volatile int16_t* varPtr{GetVariablePtr(player, track, varNo)};

        if (varPtr != nullptr)
            var = *varPtr;
        break;
    }
    case SeqArgType_None:
        break;
    }
    return var;
}

uint32_t MmlParser::Read24(const uint8_t** ptr) const {
    uint32_t ret{ReadByte(ptr)};
    ret |= ReadByte(ptr) << 8;
    ret |= ReadByte(ptr) << 16;
    return ret;
}

uint16_t MmlParser::Read16(const uint8_t** ptr) const {
    uint16_t ret{ReadByte(ptr)};
    ret |= ReadByte(ptr) << 8;
    return ret;
}

volatile int16_t* MmlParser::GetVariablePtr(SequenceSoundPlayer* player, SequenceTrack* track,
                                            int32_t varNo) const {
    if (varNo < 32)
        return player->GetVariablePtr(varNo);

    if (varNo < 48)
        return track->GetVariablePtr(varNo - 32);

    return nullptr;
}

void MmlParser::NoteOnCommandProc(MmlSequenceTrack* track, int32_t key, int32_t velocity,
                                  int32_t length, bool tieFlag) const {
    track->NoteOn(key, velocity, length, tieFlag);
}

int32_t MmlParser::ReadVar(const uint8_t** ptr) const {
    int32_t ret{0};
    uint8_t b;
    [[maybe_unused]] int i{0};

    while (true) {
        b = ReadByte(ptr);
        ret <<= 7;
        ret |= b & 0x7f;
        ++i;

        if (!(b & 0x80))
            break;
    }

    return ret;
}

uint32_t MmlParser::ParseAllocTrack(const void* baseAddress, uint32_t seqOffset,
                                    uint32_t* allocTrack) {
    const uint8_t* ptr{util::ConstBytePtr(baseAddress, seqOffset).Get<uint8_t>()};

    if (ptr[0] != 0xfe) {
        *allocTrack = 1;
        return seqOffset;
    }

    *allocTrack = (ptr[1] << 8) | ptr[2] | 1;
    return seqOffset + 3;
}

}  // namespace nn::atk::detail::driver
