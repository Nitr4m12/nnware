#include <nn/atk/atk_StreamSoundPrefetchFileReader.h>

#include <nn/util/util_BinTypes.h>

namespace nn::atk::detail {

const uint32_t SignatureFileStp{util::MakeSignature('F', 'S', 'T', 'P')};
const uint32_t SignatureInfoBlockStp{util::MakeSignature('I', 'N', 'F', 'O')};
const uint32_t SignaturePrefetchdataBlockStp{util::MakeSignature('P', 'D', 'A', 'T')};

const int SupportedFileVersionStp{NN_MAKE_VER(1, 0, 0)};
const int CurrentFileVersionStp{NN_MAKE_VER(5, 2, 0)};

const int IncludeRegionInfoVersionStp{NN_MAKE_VER(3, 0, 0)};
const int IncludeCrc32CheckVersionStp{NN_MAKE_VER(4, 0, 0)};
const int IncludeRegionIndexCheckVersionStp{NN_MAKE_VER(5, 1, 0)};

StreamSoundPrefetchFileReader::StreamSoundPrefetchFileReader() = default;

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
StreamSoundPrefetchFileReader::~StreamSoundPrefetchFileReader() {
    Finalize();
}
#endif

bool StreamSoundPrefetchFileReader::IsValidFileHeader(const void* streamSoundPrefetchFile) const {
    const BinaryFileHeader& header{
        *util::ConstBytePtr(streamSoundPrefetchFile).Get<BinaryFileHeader>(),
    };

    bool isSupportedVersion{
        header.signature == SignatureFileStp &&
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
            header.byteOrder == BinaryFileHeader::ValidByteOrderMark &&
#endif
            header.version >= SupportedFileVersionStp && header.version <= CurrentFileVersionStp,
    };

    return isSupportedVersion;
}

void StreamSoundPrefetchFileReader::Initialize(const void* streamSoundPrefetchFile) {
    if (IsValidFileHeader(streamSoundPrefetchFile)) {
        m_pHeader =
            util::ConstBytePtr(streamSoundPrefetchFile).Get<StreamSoundPrefetchFile::FileHeader>();
        auto* infoBlock{m_pHeader->GetInfoBlock()};
        if (infoBlock->header.kind == SignatureInfoBlockStp) {
            auto* dataBlock{m_pHeader->GetPrefetchDataBlock()};
            if (dataBlock->header.kind == SignaturePrefetchdataBlockStp) {
                m_pInfoBlockBody = &infoBlock->body;
                m_pPrefetchDataBlockBody = &dataBlock->body;

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
                m_RegionDataOffset = GetRegionDataOffset();
                m_RegionInfoBytes = GetRegionInfoBytes();
#endif
            }
        }
    }
}

bool StreamSoundPrefetchFileReader::IsIncludeRegionInfo() const {
    return m_pHeader->header.version >= IncludeRegionInfoVersionStp;
}

bool StreamSoundPrefetchFileReader::IsCrc32CheckAvailable() const {
    return m_pHeader->header.version >= IncludeCrc32CheckVersionStp;
}

bool StreamSoundPrefetchFileReader::IsRegionIndexCheckAvailable() const {
    return m_pHeader->header.version >= IncludeRegionIndexCheckVersionStp;
}

bool StreamSoundPrefetchFileReader::ReadStreamSoundInfo(
    StreamSoundFile::StreamSoundInfo* strmInfo) const {
    *strmInfo = *m_pInfoBlockBody->GetStreamSoundInfo();
    return true;
}

bool StreamSoundPrefetchFileReader::ReadDspAdpcmChannelInfo(DspAdpcmParam* pParam,
                                                            DspAdpcmLoopParam* pLoopParam,
                                                            int channelIndex) const {
    auto* src{
        m_pInfoBlockBody->GetChannelInfoTable()
            ->GetChannelInfo(channelIndex)
            ->GetDspAdpcmChannelInfo(),
    };
    if (src != nullptr) {
        *pParam = src->param;
        *pLoopParam = src->loopParam;
        return true;
    }

    return false;
}

void StreamSoundPrefetchFileReader::Finalize() {
    m_pHeader = nullptr;
    m_pInfoBlockBody = nullptr;
    m_pPrefetchDataBlockBody = nullptr;
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    m_RegionDataOffset = 0;
    m_RegionInfoBytes = 0;
#endif
}

bool StreamSoundPrefetchFileReader::ReadPrefetchDataInfo(PrefetchDataInfo* pDataInfo,
                                                         int prefetchIndex) const {
    auto* data{m_pPrefetchDataBlockBody->GetPrefetchData(prefetchIndex)};
    pDataInfo->startFrame = data->startFrame;
    pDataInfo->prefetchSize = data->prefetchSize;

    auto* sample{data->GetPrefetchSample()};
    pDataInfo->dataAddress = sample->GetSampleAddress();

    return true;
}

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
bool StreamSoundPrefetchFileReader::ReadRegionInfo(StreamSoundFile::RegionInfo* pInfo,
                                                   uint32_t regionIndex) const {
    if (m_RegionDataOffset == 0 || m_RegionInfoBytes == 0)
        return false;

#if NN_WARE_VER < NN_MAKE_VER(4, 0, 0)
    position_t offset{m_RegionDataOffset + m_RegionInfoBytes * regionIndex};
#else
    position_t offset{
        m_RegionDataOffset + static_cast<position_t>(m_RegionInfoBytes) * regionIndex,
    };
#endif
    auto bytePtr{util::ConstBytePtr(m_pHeader)};
    *pInfo = *bytePtr.Advance(offset).Get<StreamSoundFile::RegionInfo>();
    return true;
}
#endif

uint32_t StreamSoundPrefetchFileReader::GetRegionDataOffset() const {
    uint32_t result{0};

    if (IsAvailable() && m_pHeader->HasRegionBlock()) {
        result = m_pHeader->GetRegionBlockOffset() + sizeof(BinaryBlockHeader) +
                 m_pInfoBlockBody->GetStreamSoundInfo()->regionDataOffset.offset;
    }

    return result;
}

uint16_t StreamSoundPrefetchFileReader::GetRegionInfoBytes() const {
    uint16_t result{m_pInfoBlockBody->GetStreamSoundInfo()->regionInfoBytes};
    return result;
}

}  // namespace nn::atk::detail
