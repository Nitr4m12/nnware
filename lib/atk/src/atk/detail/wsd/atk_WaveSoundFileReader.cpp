#include <nn/atk/atk_WaveSoundFileReader.h>

namespace nn::atk::detail {

namespace {

const uint32_t SignatureInfoBlockWsd{util::MakeSignature('I', 'N', 'F', 'O')};

const uint32_t SupportedFileVersionWsd{NN_MAKE_VER(1, 0, 0)};
const uint32_t CurrentFileVersionWsd{NN_MAKE_VER(1, 1, 0)};
const uint32_t FilterSupportedVersionWsd{NN_MAKE_VER(1, 1, 0)};

bool IsValidFileHeaderWsd(const void* waveSoundFile) {
    const BinaryFileHeader& header{*util::ConstBytePtr(waveSoundFile).Get<BinaryFileHeader>()};

    bool isSupportedVersion{
        header.signature == WaveSoundFileReader::SignatureFile &&
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
            header.byteOrder == BinaryFileHeader::ValidByteOrderMark &&
#endif
            header.version >= SupportedFileVersionWsd && header.version <= CurrentFileVersionWsd,
    };

    return isSupportedVersion;
}

}  // anonymous namespace

WaveSoundFileReader::WaveSoundFileReader(const void* waveSoundFile) {
    if (IsValidFileHeaderWsd(waveSoundFile)) {
        m_pHeader = reinterpret_cast<const WaveSoundFile::FileHeader*>(waveSoundFile);

        const WaveSoundFile::InfoBlock* infoBlock{m_pHeader->GetInfoBlock()};

        if (infoBlock != nullptr && infoBlock->header.kind == SignatureInfoBlockWsd)
            m_pInfoBlockBody = &infoBlock->body;
    }
}

uint32_t WaveSoundFileReader::GetWaveSoundCount() const {
    return m_pInfoBlockBody->GetWaveSoundCount();
}

uint32_t WaveSoundFileReader::GetNoteInfoCount(uint32_t index) const {
    const WaveSoundFile::WaveSoundData& wsdData{m_pInfoBlockBody->GetWaveSoundData(index)};

    return wsdData.GetNoteCount();
}

uint32_t WaveSoundFileReader::GetTrackInfoCount(uint32_t index) const {
    const WaveSoundFile::WaveSoundData& wsdData{m_pInfoBlockBody->GetWaveSoundData(index)};

    return wsdData.GetTrackCount();
}

bool WaveSoundFileReader::ReadWaveSoundInfo(WaveSoundInfo* dst, uint32_t index) const {
    const WaveSoundFile::WaveSoundInfo& src{
        m_pInfoBlockBody->GetWaveSoundData(index).GetWaveSoundInfo(),
    };

    dst->pitch = src.GetPitch();
    dst->pan = src.GetPan();
    dst->surroundPan = src.GetSurroundPan();
    src.GetSendValue(&dst->mainSend, dst->fxSend, AuxBus_Count);
    dst->adshr = src.GetAdshrCurve();

    if (IsFilterSupportedVersion()) {
        dst->lpfFreq = src.GetLpfFreq();
        dst->biquadType = src.GetBiquadType();
        dst->biquadValue = src.GetBiquadValue();
    } else {
        dst->lpfFreq = 64;     // WsdDefaultLpfFreq
        dst->biquadType = 0;   // WsdDefaultBiquadType
        dst->biquadValue = 0;  // WsdDefaultBiquadValue
    }

    return true;
}

bool WaveSoundFileReader::ReadNoteInfo(WaveSoundNoteInfo* dst, uint32_t index,
                                       uint32_t noteIndex) const {
    const WaveSoundFile::NoteInfo& src{
        m_pInfoBlockBody->GetWaveSoundData(index).GetNoteInfo(noteIndex),
    };

    const Util::WaveId* pWaveId{m_pInfoBlockBody->GetWaveIdTable().GetWaveId(src.waveIdTableIndex)};
    if (pWaveId == nullptr)
        return false;

    dst->waveArchiveId = pWaveId->waveArchiveId;
    dst->waveIndex = static_cast<int32_t>(pWaveId->waveIndex);
    dst->pitch = src.GetPitch();
    dst->adshr = src.GetAdshrCurve();
    dst->originalKey = src.GetOriginalKey();
    dst->pan = src.GetPan();
    dst->surroundPan = src.GetSurroundPan();
    dst->volume = src.GetVolume();

    return true;
}

bool WaveSoundFileReader::IsFilterSupportedVersion() const {
    return m_pHeader->header.version >= FilterSupportedVersionWsd;
}

}  // namespace nn::atk::detail
