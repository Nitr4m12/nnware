#pragma once

#include <nn/atk/atk_BankFileReader.h>
#include <nn/atk/atk_NoteOnCallback.h>
#include <nn/atk/atk_WaveArchiveFileReader.h>

namespace nn::atk::detail::driver {

class Bank {
public:
    Bank();
    // NOLINTNEXTLINE(performance-trivially-destructible)
    ~Bank();

    Channel* NoteOn(const BankFileReader& bankReader, const WaveArchiveFileReader& warcReader,
                    const NoteOnInfo& noteOnInfo) const;

    static float CalcChannelVelocityVolume(uint8_t velocity);
};
static_assert(sizeof(Bank) == 0x1);

}  // namespace nn::atk::detail::driver
