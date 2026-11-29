#pragma once

#include <nn/util/util_BinTypes.h>

#include <nn/atk/atk_DspadpcmReader.h>
#include <nn/atk/atk_WaveFile.h>

namespace nn::atk::detail {

class WaveFileReader {
public:
    static const int32_t SignatureFile{util::MakeSignature('F', 'W', 'A', 'V')};

    static SampleFormat GetSampleFormat(uint8_t format);

    WaveFileReader(const void* waveFile, int8_t waveType);

    bool IsAvailable() const { return m_pHeader != nullptr; }

    bool IsOriginalLoopAvailable() const;

    bool ReadWaveInfo(WaveInfo* info, const void* waveDataOffsetOrigin) const;

    const void* GetWaveDataAddress(const WaveFile::ChannelInfo* info,
                                   [[maybe_unused]] const void* waveDataOffsetOrigin) const;

private:
    const WaveFile::FileHeader* m_pHeader{};
    const WaveFile::InfoBlockBody* m_pInfoBlockBody{};
    const void* m_pDataBlockBody{};
    DspadpcmReader m_DspadpcmReader;
    int8_t m_WaveType;
};
static_assert(sizeof(WaveFileReader) == 0x28);

}  // namespace nn::atk::detail
