#include <nn/atk/atk_HardwareManager.h>

#include <nn/atk/atk_BiquadFilterPresets.h>

namespace {

const int8_t AudioChannelIndexSettings[6]{};
const int8_t AtkChannelIndexSettings[6]{
    nn::atk::ChannelIndex_FrontLeft,   nn::atk::ChannelIndex_FrontRight,
    nn::atk::ChannelIndex_FrontCenter, nn::atk::ChannelIndex_Lfe,
    nn::atk::ChannelIndex_RearLeft,    nn::atk::ChannelIndex_RearRight,
};
const int32_t SubMixMainBusIndex{0};
const int32_t FinalMixBusCount{1};
const int32_t AdditionalSubMixBusCount{1};

int32_t ConvertAuxBusIndexToSubMixBusIndex(nn::atk::AuxBus bus) {}

}  // anonymous namespace

namespace nn::atk::detail::driver {

const BiquadFilterLpf BiquadFilterInstanceLpf;
const BiquadFilterHpf BiquadFilterInstanceHpf;
const BiquadFilterBpf512 BiquadFilterInstanceBpf512;
const BiquadFilterBpf1024 BiquadFilterInstanceBpf1024;
const BiquadFilterBpf2048 BiquadFilterInstanceBpf2048;
const BiquadFilterLpfNw4fCompatible48k BiquadFilterInstanceLpfNw4fCompatible48k;
const BiquadFilterHpfNw4fCompatible48k BiquadFilterInstanceHpfNw4fCompatible48k;
const BiquadFilterBpf512Nw4fCompatible48k BiquadFilterInstanceBpf512Nw4fCompatible48k;
const BiquadFilterBpf1024Nw4fCompatible48k BiquadFilterInstanceBpf1024Nw4fCompatible48k;
const BiquadFilterBpf2048Nw4fCompatible48k BiquadFilterInstanceBpf2048Nw4fCompatible48k;

HardwareManager::EffectAuxListScopedLock::EffectAuxListScopedLock() {
    HardwareManager::GetInstance().LockEffectAuxList();
}

HardwareManager::EffectAuxListScopedLock::~EffectAuxListScopedLock() {
    HardwareManager::GetInstance().UnlockEffectAuxList();
}

HardwareManager::EffectAuxListForFinalMixScopedLock::EffectAuxListForFinalMixScopedLock() {
    HardwareManager::GetInstance().LockEffectAuxListForFinalMix();
}

HardwareManager::EffectAuxListForFinalMixScopedLock::~EffectAuxListForFinalMixScopedLock() {
    HardwareManager::GetInstance().UnlockEffectAuxListForFinalMix();
}

HardwareManager::EffectAuxListForAdditionalSubMixScopedLock::
    EffectAuxListForAdditionalSubMixScopedLock() {
    HardwareManager::GetInstance().LockEffectAuxListForAdditionalSubMix();
}

HardwareManager::EffectAuxListForAdditionalSubMixScopedLock::
    ~EffectAuxListForAdditionalSubMixScopedLock() {
    HardwareManager::GetInstance().UnlockEffectAuxListForAdditionalSubMix();
}

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
HardwareManager::SubMixListScopedLock::SubMixListScopedLock() {
    HardwareManager::GetInstance().LockSubMixList();
}

HardwareManager::SubMixListScopedLock::~SubMixListScopedLock() {
    HardwareManager::GetInstance().UnlockSubMixList();
}
#endif

void HardwareManager::LockEffectAuxList() {
    m_EffectAuxListLock.Lock();
}

void HardwareManager::UnlockEffectAuxList() {
    m_EffectAuxListLock.Unlock();
}

void HardwareManager::LockEffectAuxListForFinalMix() {
    m_EffectAuxListForFinalMixLock.Lock();
}

void HardwareManager::UnlockEffectAuxListForFinalMix() {
    m_EffectAuxListForFinalMixLock.Unlock();
}

void HardwareManager::LockEffectAuxListForAdditionalSubMix() {
    m_EffectAuxListForAdditionalSubMixLock.Lock();
}

void HardwareManager::UnlockEffectAuxListForAdditionalSubMix() {
    m_EffectAuxListForAdditionalSubMixLock.Unlock();
}

#if NN_WARE_VER >= NN_MAKE_VER(4, 0, 0)
void HardwareManager::LockSubMixList() {
    m_SubMixListLock.Lock();
}

void HardwareManager::UnlockSubMixList() {
    m_SubMixListLock.Unlock();
}
#endif

}  // namespace nn::atk::detail::driver
