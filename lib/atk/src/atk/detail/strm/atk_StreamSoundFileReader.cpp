#include <nn/atk/atk_StreamSoundFileReader.h>

#include <nn/util/util_BinTypes.h>

namespace nn::atk::detail {

const uint32_t SignatureFileStm{util::MakeSignature('F', 'S', 'T', 'M')};
const uint32_t SignatureInfoBlockStm{util::MakeSignature('I', 'N', 'F', 'O')};

const uint32_t SupportedFileVersionStm{NN_MAKE_VER(1, 0, 0)};
const uint32_t CurrentFileVersionStm{NN_MAKE_VER(6, 2, 0)};

const uint32_t IncludeTrackinfoVersionStm{NN_MAKE_VER(2, 0, 0)};
const uint32_t IncludeOriginalloopVersionStm{NN_MAKE_VER(4, 0, 0)};
const uint32_t IncludeCrc32CheckVersionStm{NN_MAKE_VER(5, 0, 0)};
const uint32_t IncludeRegionIndexCheckVersionStm{NN_MAKE_VER(6, 1, 0)};

StreamSoundFileReader::StreamSoundFileReader() = default;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
bool StreamSoundFileReader::IsValidFileHeader(const void* streamSoundFile) const
#else
bool StreamSoundFileReader::IsValidFileHeader(const void* streamSoundFile)
#endif
{
    const BinaryFileHeader& header{*util::ConstBytePtr(streamSoundFile).Get<BinaryFileHeader>()};

    bool isSupportedVersion{
        header.signature == SignatureFileStm &&
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
            header.byteOrder == BinaryFileHeader::ValidByteOrderMark &&
#endif
            header.version >= SupportedFileVersionStm && header.version <= CurrentFileVersionStm,
    };

    return isSupportedVersion;
}

void StreamSoundFileReader::Initialize(const void* streamSoundFile) {
    if (IsValidFileHeader(streamSoundFile)) {
        m_pHeader = util::ConstBytePtr(streamSoundFile).Get<StreamSoundFile::FileHeader>();
        const StreamSoundFile::InfoBlock* infoBlock{m_pHeader->GetInfoBlock()};
        if (infoBlock->header.kind == SignatureInfoBlockStm)
            m_pInfoBlockBody = &infoBlock->body;
    }
}

void StreamSoundFileReader::Finalize() {
    m_pHeader = nullptr;
    m_pInfoBlockBody = nullptr;
}

bool StreamSoundFileReader::IsTrackInfoAvailable() const {
    auto& header{*util::ConstBytePtr(m_pHeader).Get<BinaryFileHeader>()};

    return header.version <= IncludeTrackinfoVersionStm;
}

bool StreamSoundFileReader::IsOriginalLoopAvailable() const {
    return IsOriginalLoopAvailableImpl(m_pHeader);
}

bool StreamSoundFileReader::IsOriginalLoopAvailableImpl(
    const StreamSoundFile::FileHeader* pHeader) {
    return pHeader->version >= IncludeOriginalloopVersionStm;
}

bool StreamSoundFileReader::IsCrc32CheckAvailable() const {
    auto& header{*util::ConstBytePtr(m_pHeader).Get<BinaryFileHeader>()};

    return header.version >= IncludeCrc32CheckVersionStm;
}

bool StreamSoundFileReader::IsRegionIndexCheckAvailable() const {
    auto& header{*util::ConstBytePtr(m_pHeader).Get<BinaryFileHeader>()};

    return header.version >= IncludeRegionIndexCheckVersionStm;
}

bool StreamSoundFileReader::ReadStreamSoundInfo(StreamSoundFile::StreamSoundInfo* strmInfo) const {
    auto* info{m_pInfoBlockBody->GetStreamSoundInfo()};

    strmInfo->encodeMethod = info->encodeMethod;
    strmInfo->isLoop = info->isLoop;
    strmInfo->channelCount = info->channelCount;
    strmInfo->regionCount = info->regionCount;
    strmInfo->sampleRate = info->sampleRate;
    strmInfo->loopStart = info->loopStart;
    strmInfo->frameCount = info->frameCount;
    strmInfo->blockCount = info->blockCount;
    strmInfo->oneBlockBytes = info->oneBlockBytes;
    strmInfo->oneBlockSamples = info->oneBlockSamples;
    strmInfo->lastBlockBytes = info->lastBlockBytes;
    strmInfo->lastBlockSamples = info->lastBlockSamples;
    strmInfo->lastBlockPaddedBytes = info->lastBlockPaddedBytes;
    strmInfo->sizeofSeekInfoAtom = info->sizeofSeekInfoAtom;
    strmInfo->seekInfoIntervalSamples = info->seekInfoIntervalSamples;
    strmInfo->sampleDataOffset = info->sampleDataOffset;
    strmInfo->regionInfoBytes = info->regionInfoBytes;
    strmInfo->regionDataOffset = info->regionDataOffset;

    if (IsOriginalLoopAvailable()) {
        strmInfo->originalLoopStart = info->originalLoopStart;
        strmInfo->originalLoopEnd = info->originalLoopEnd;
    } else {
        strmInfo->originalLoopStart = info->loopStart;
        strmInfo->originalLoopEnd = info->frameCount;
    }

#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    if (IsCrc32CheckAvailable())
        strmInfo->crc32Value = info->crc32Value;
    else
        strmInfo->crc32Value = 0;
#endif

    return true;
}

bool StreamSoundFileReader::ReadStreamTrackInfo(TrackInfo* pTrackInfo, int trackIndex) const {
    auto* table{m_pInfoBlockBody->GetTrackInfoTable()};
    if (table != nullptr && trackIndex < static_cast<int>(table->GetTrackCount())) {
        auto* src{table->GetTrackInfo(trackIndex)};
        pTrackInfo->volume = src->volume;
        pTrackInfo->pan = src->pan;
        pTrackInfo->span = src->span;
        pTrackInfo->flags = src->flags;
        pTrackInfo->channelCount = src->GetTrackChannelCount();

        uint32_t count{pTrackInfo->channelCount};
        count = std::min(count, 2u);

        for (uint32_t i{0}; i < count; ++i)
            pTrackInfo->globalChannelIndex[i] = src->GetGlobalChannelIndex(i);

        return true;
    }

    return false;
}

bool StreamSoundFileReader::ReadDspAdpcmChannelInfo(DspAdpcmParam* pParam,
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

}  // namespace nn::atk::detail
