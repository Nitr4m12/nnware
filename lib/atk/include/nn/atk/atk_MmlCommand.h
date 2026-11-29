#pragma once

namespace nn::atk::detail::driver {

class MmlCommand {
public:
    // NOLINTNEXTLINE(readability-enum-initial-value)
    enum Mml {
        Mml_Wait = 128,
        Mml_Prg,

        Mml_OpenTrack = 136,
        Mml_Jump,
        Mml_Call,

        Mml_Random = 160,
        Mml_Variable,
        Mml_If,
        Mml_Time,
        Mml_TimeRandom,
        Mml_TimeVariable,

        Mml_Timebase = 176,
        Mml_EnvHold,
        Mml_Monophonic,
        Mml_VelocityRange,
        Mml_BiquadType,
        Mml_BiquadValue,
        Mml_BankSelect,

        Mml_ModPhase = 189,
        Mml_ModCurve,
        Mml_FrontBypass,
        Mml_Pan,
        Mml_Volume,
        Mml_MainVolume,
        Mml_Transpose,
        Mml_PitchBend,
        Mml_BendRange,
        Mml_Prio,
        Mml_NoteWait,
        Mml_Tie,
        Mml_Porta,
        Mml_ModDepth,
        Mml_ModSpeed,
        Mml_ModType,
        Mml_ModRange,
        Mml_PortaSw,
        Mml_PortaTime,
        Mml_Attack,
        Mml_Decay,
        Mml_Sustain,
        Mml_Release,
        Mml_LoopStart,
        Mml_Volume2,
        Mml_Printvar,
        Mml_SurroundPan,
        Mml_LpfCutoff,
        Mml_FxsendA,
        Mml_FxsendB,
        Mml_Mainsend,
        Mml_InitPan,
        Mml_Mute,
        Mml_FxsendC,
        Mml_Damper,
        Mml_ModDelay,
        Mml_Tempo,

        Mml_SweepPitch = 227,
        Mml_ModPeriod,

        Mml_ExCommand = 240,

        Mml_EnvReset = 251,
        Mml_LoopEnd,
        Mml_Ret,
        Mml_AllocTrack,
        Mml_Fin,
    };

    // NOLINTNEXTLINE(readability-enum-initial-value)
    enum MmlEx {
        MmlEx_SetVar = 128,
        MmlEx_AddVar,
        MmlEx_SubVar,
        MmlEx_MulVar,
        MmlEx_DivVar,
        MmlEx_ShiftVar,
        MmlEx_RandVar,
        MmlEx_AndVar,
        MmlEx_OrVar,
        MmlEx_XorVar,
        MmlEx_NotVar,
        MmlEx_ModVar,

        MmlEx_CmpVarEq = 144,
        MmlEx_CmpVarGe,
        MmlEx_CmpVarGt,
        MmlEx_CmpVarLe,
        MmlEx_CmpVarLt,
        MmlEx_CmpVarNe,

        MmlEx_Mod2Curve = 160,
        MmlEx_Mod2Phase,
        MmlEx_Mod2Depth,
        MmlEx_Mod2Speed,
        MmlEx_Mod2Type,
        MmlEx_Mod2Range,

        MmlEx_Mod3Curve,
        MmlEx_Mod3Phase,
        MmlEx_Mod3Depth,
        MmlEx_Mod3Speed,
        MmlEx_Mod3Type,
        MmlEx_Mod3Range,

        MmlEx_Mod4Curve,
        MmlEx_Mod4Phase,
        MmlEx_Mod4Depth,
        MmlEx_Mod4Speed,
        MmlEx_Mod4Type,
        MmlEx_Mod4Range,

        MmlEx_CallSeqUserProc = 224,

        MmlEx_Mod2Delay,
        MmlEx_Mod2Period,
        MmlEx_Mod3Delay,
        MmlEx_Mod3Period,
        MmlEx_Mod4Delay,
        MmlEx_Mod4Period,
    };
};

}  // namespace nn::atk::detail::driver
