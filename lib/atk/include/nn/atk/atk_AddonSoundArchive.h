#pragma once

#include <nn/atk/atk_MemorySoundArchive.h>

namespace nn::atk {

class AddonSoundArchive : public MemorySoundArchive {
public:
    ~AddonSoundArchive() override = default;

    bool IsAddon() const override;
};

}  // namespace nn::atk
