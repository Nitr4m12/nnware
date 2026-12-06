#include <nn/atk/atk_SequenceSoundFileReader.h>

namespace nn::atk::detail {

namespace {

const uint32_t SignatureDataBlockSeq{util::MakeSignature('D', 'A', 'T', 'A')};
const uint32_t SignatureLabelBlockSeq{util::MakeSignature('L', 'A', 'B', 'L')};

const uint32_t SupportedFileVersionSeq{NN_MAKE_VER(1, 0, 0)};
const uint32_t CurrentFileVersionSeq{NN_MAKE_VER(2, 0, 0)};

bool IsValidFileHeaderSeq(const void* sequenceFile) {
    const BinaryFileHeader* header{util::ConstBytePtr(sequenceFile).Get<BinaryFileHeader>()};

    bool isSupportedVersion{
        header->signature == SequenceSoundFileReader::SignatureFile &&
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
            header->byteOrder == BinaryFileHeader::ValidByteOrderMark &&
#endif
            header->version >= SupportedFileVersionSeq && header->version <= CurrentFileVersionSeq,
    };

    return isSupportedVersion;
}

}  // anonymous namespace

SequenceSoundFileReader::SequenceSoundFileReader(const void* sequenceFile) {
    if (!IsValidFileHeaderSeq(sequenceFile))
        return;

    m_pHeader = reinterpret_cast<const SequenceSoundFile::FileHeader*>(sequenceFile);

    const SequenceSoundFile::DataBlock* dataBlock{m_pHeader->GetDataBlock()};
    if (dataBlock->header.kind != SignatureDataBlockSeq)
        return;

    const SequenceSoundFile::LabelBlock* labelBlock{m_pHeader->GetLabelBlock()};
    if (labelBlock->header.kind != SignatureLabelBlockSeq)
        return;

    m_pDataBlockBody = &dataBlock->body;
    m_pLabelBlockBody = &labelBlock->body;
}

const void* SequenceSoundFileReader::GetSequenceData() const {
    return m_pDataBlockBody;
}

bool SequenceSoundFileReader::GetOffsetByLabel(const char* label, uint32_t* offsetPtr) const {
    return m_pLabelBlockBody->GetOffsetByLabel(label, offsetPtr);
}

const char* SequenceSoundFileReader::GetLabelByOffset(uint32_t offset) const {
    return m_pLabelBlockBody->GetLabelByOffset(offset);
}

}  // namespace nn::atk::detail
