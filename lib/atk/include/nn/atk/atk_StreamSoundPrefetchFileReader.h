#pragma once

#include <nn/atk/atk_StreamSoundPrefetchFile.h>
#include <nn/atk/detail/atk_IRegionInfoReadable.h>

namespace nn::atk::detail {

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
class StreamSoundPrefetchFileReader
#else
class StreamSoundPrefetchFileReader : public IRegionInfoReadable
#endif
{
public:
    struct PrefetchDataInfo {
        uint32_t startFrame;
        uint32_t prefetchSize;
        const void* dataAddress;
    };

    StreamSoundPrefetchFileReader();
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    ~StreamSoundPrefetchFileReader() = default;
#else
    ~StreamSoundPrefetchFileReader() override;
#endif

    void Initialize(const void* streamSoundPrefetchFile);
    void Finalize();

    bool IsAvailable() const { return m_pHeader != nullptr; }

    bool IsIncludeRegionInfo() const;
    bool IsCrc32CheckAvailable() const;
    bool IsRegionIndexCheckAvailable() const;

    bool IsValidFileHeader(const void* streamSoundPrefetchFile) const;

    bool ReadStreamSoundInfo(StreamSoundFile::StreamSoundInfo* strmInfo) const;
    bool ReadDspAdpcmChannelInfo(DspAdpcmParam* pParam, DspAdpcmLoopParam* pLoopParam,
                                 int channelIndex) const;
    bool ReadPrefetchDataInfo(PrefetchDataInfo* pDataInfo, int prefetchIndex) const;

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    bool ReadRegionInfo(StreamSoundFile::RegionInfo* pInfo, uint32_t regionIndex) const;
#else
    bool ReadRegionInfo(StreamSoundFile::RegionInfo* pInfo, uint32_t regionIndex) const override;
#endif

    uint32_t GetChannelCount() const {
        return m_pInfoBlockBody->GetChannelInfoTable()->GetChannelCount();
    }

    uint32_t GetPrefetchDataCount() const {
        return m_pPrefetchDataBlockBody->GetPrefetchDataCount();
    }

    uint32_t GetRegionDataOffset() const;
    uint16_t GetRegionInfoBytes() const;

private:
    const StreamSoundPrefetchFile::FileHeader* m_pHeader{};
    const StreamSoundFile::InfoBlockBody* m_pInfoBlockBody{};
    const StreamSoundPrefetchFile::PrefetchDataBlockBody* m_pPrefetchDataBlockBody{};
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    uint32_t m_RegionDataOffset{0};
    uint16_t m_RegionInfoBytes{0};
#endif
};
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
static_assert(sizeof(StreamSoundPrefetchFileReader) == 0x18);
#else
static_assert(sizeof(StreamSoundPrefetchFileReader) == 0x28);
#endif

}  // namespace nn::atk::detail
