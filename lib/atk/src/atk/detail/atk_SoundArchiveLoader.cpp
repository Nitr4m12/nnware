#include <nn/atk/atk_SoundArchiveLoader.h>

#include <algorithm>
#include <cstring>

#include <nn/atk/atk_BankFileReader.h>
#include <nn/atk/atk_GroupFileReader.h>
#include <nn/atk/atk_HardwareManager.h>
#include <nn/atk/atk_WaveArchiveFileReader.h>
#include <nn/atk/atk_WaveSoundFileReader.h>

namespace nn::atk::detail {

namespace {

class FileStreamHandle {
public:
    explicit FileStreamHandle(fnd::FileStream* pStream) : m_pStream(pStream) {};
    ~FileStreamHandle() = default;

    fnd::FileStream* operator->() { return m_pStream; }
    explicit operator bool() const { return m_pStream != nullptr; }

private:
    fnd::FileStream* m_pStream;
};

}  // anonymous namespace

SoundArchiveLoader::SoundArchiveLoader() = default;

SoundArchiveLoader::~SoundArchiveLoader() {
    m_pSoundArchive = nullptr;
};

void SoundArchiveLoader::SetSoundArchive(const SoundArchive* arc) {
    m_pSoundArchive = arc;
}

bool SoundArchiveLoader::IsAvailable() const {
    if (m_pSoundArchive == nullptr)
        return false;

    return m_pSoundArchive->IsAvailable();
}

// NON_MATCHING on versions lower than 1.0.0
bool SoundArchiveLoader::LoadData(SoundArchive::ItemId itemId, SoundMemoryAllocatable* pAllocator,
                                  uint32_t loadFlag, size_t loadBlockSize) {
    if (!IsAvailable())
        return false;

    if (itemId == SoundArchive::InvalidId)
        return false;

    if (pAllocator == nullptr)
        return false;

    m_pSoundArchive->FileAccessBegin();

    SoundArchive::SoundArchivePlayerInfo soundArchivePlayerInfo;
    if (!m_pSoundArchive->ReadSoundArchivePlayerInfo(&soundArchivePlayerInfo))
        return false;

    bool result;
    switch (Util::GetItemType(itemId)) {
    case ItemType_Sound:
        switch (m_pSoundArchive->GetSoundType(itemId)) {
        case SoundArchive::SoundType_Sequence:
            result = LoadSequenceSound(itemId, pAllocator, loadFlag, loadBlockSize);
            break;

        case SoundArchive::SoundType_Stream:
            result = LoadStreamSoundPrefetch(itemId, pAllocator, loadBlockSize);
            break;

        case SoundArchive::SoundType_Wave:
            if (soundArchivePlayerInfo.isAdvancedWaveSoundEnabled)
                result = LoadAdvancedWaveSound(itemId, pAllocator, loadFlag, loadBlockSize);
            else
                result = LoadWaveSound(itemId, pAllocator, loadFlag, loadBlockSize,
                                       SoundArchive::InvalidId);
            break;

        default:
            result = false;
            break;
        }
        break;
    case ItemType_SoundGroup:
        result = LoadSoundGroup(itemId, pAllocator, loadFlag, loadBlockSize);
        break;
    case ItemType_Bank:
        result = LoadBank(itemId, pAllocator, loadFlag, loadBlockSize);
        break;
    case ItemType_Player:
        result = false;
        break;
    case ItemType_WaveArchive:
        result = LoadWaveArchive(itemId, pAllocator, loadFlag, loadBlockSize);
        break;
    case ItemType_Group:
        result = LoadGroup(itemId, pAllocator, loadBlockSize);
        break;
    default:
        result = false;
        break;
    }

    m_pSoundArchive->FileAccessEnd();

    return result;
}

// NON_MATCHING on versions lower than 1.0.0
bool SoundArchiveLoader::LoadSequenceSound(SoundArchive::ItemId soundId,
                                           SoundMemoryAllocatable* pAllocator, uint32_t loadFlag,
                                           size_t loadBlockSize) {
    if ((loadFlag & LoadFlag_Seq) != 0) {
        uint32_t fileId{m_pSoundArchive->GetItemFileId(soundId)};

        const void* pFile{LoadImpl(fileId, pAllocator, loadBlockSize, false)};

        if (pFile == nullptr)
            return false;
    }

    if ((loadFlag & (LoadFlag_Bank | LoadFlag_Warc)) != 0) {
        SoundArchive::SequenceSoundInfo info;

        if (!m_pSoundArchive->ReadSequenceSoundInfo(&info, soundId))
            return false;

        for (int i{0}; i < static_cast<int>(SoundArchive::SequenceBankMax); ++i) {
            if (info.bankIds[i] != SoundArchive::InvalidId &&
                !LoadBank(info.bankIds[i], pAllocator, loadFlag, loadBlockSize))
                return false;
        }
    }

    return true;
}

bool SoundArchiveLoader::LoadAdvancedWaveSound(SoundArchive::ItemId soundId,
                                               SoundMemoryAllocatable* pAllocator,
                                               uint32_t loadFlag, size_t loadBlockSize) {
    uint32_t awsdFileId{m_pSoundArchive->GetItemFileId(soundId)};

    if ((loadFlag & LoadFlag_Wsd) != 0) {
        const void* pFile{LoadImpl(awsdFileId, pAllocator, loadBlockSize, false)};

        if (pFile == nullptr)
            return false;
    }

    if ((loadFlag & LoadFlag_Warc) != 0) {
        const void* pAwsdFile{GetFileAddressImpl(awsdFileId)};
        if (pAwsdFile == nullptr)
            return false;

        SoundArchive::AdvancedWaveSoundInfo info;
        if (!m_pSoundArchive->detail_ReadAdvancedWaveSoundInfo(soundId, &info))
            return false;

        if (!LoadWaveArchive(info.waveArchiveId, pAllocator, loadFlag, loadBlockSize))
            return false;
    }

    return true;
}

bool SoundArchiveLoader::LoadWaveSound(SoundArchive::ItemId soundId,
                                       SoundMemoryAllocatable* pAllocator, uint32_t loadFlag,
                                       size_t loadBlockSize, SoundArchive::ItemId waveSoundSetId) {
    uint32_t wsdFileId{m_pSoundArchive->GetItemFileId(soundId)};

    if ((loadFlag & LoadFlag_Wsd) != 0) {
        const void* pFile{LoadImpl(wsdFileId, pAllocator, loadBlockSize, false)};

        if (pFile == nullptr)
            return false;
    }

    if ((loadFlag & LoadFlag_Warc) != 0) {
        const void* pWsdFile{GetFileAddressImpl(wsdFileId)};
        if (pWsdFile != nullptr) {
            uint32_t index;
            {
                SoundArchive::WaveSoundInfo info;
                if (!m_pSoundArchive->detail_ReadWaveSoundInfo(soundId, &info))
                    return false;
                index = info.index;
            }

            uint32_t warcId{SoundArchive::InvalidId};
            uint32_t waveIndex;
            {
                WaveSoundFileReader reader{pWsdFile};
                WaveSoundNoteInfo info;

                if (!reader.ReadNoteInfo(&info, index, 0))
                    return false;

                warcId = info.waveArchiveId;
                waveIndex = info.waveIndex;
            }

            if (!LoadWaveArchiveImpl(warcId, waveIndex, pAllocator, loadFlag, loadBlockSize))
                return false;

        } else {
            SoundArchive::ItemId itemId{
                waveSoundSetId == SoundArchive::InvalidId ? soundId : waveSoundSetId,
            };

            const Util::Table<uint32_t>* pWarcIdTable{
                m_pSoundArchive->detail_GetWaveArchiveIdTable(itemId),
            };

            for (uint32_t i{0}; i < pWarcIdTable->count; ++i) {
                if (!LoadWaveArchive(pWarcIdTable->item[i], pAllocator, loadFlag, loadBlockSize))
                    return false;
            }
        }
    }

    return true;
}

// NON_MATCHING on versions lower than 1.0.0
bool SoundArchiveLoader::LoadStreamSoundPrefetch(SoundArchive::ItemId soundId,
                                                 SoundMemoryAllocatable* pAllocator,
                                                 size_t loadBlockSize) {
    uint32_t prefetchFileId{m_pSoundArchive->GetItemPrefetchFileId(soundId)};
    const void* pFile{LoadImpl(prefetchFileId, pAllocator, loadBlockSize, true)};
    return pFile != nullptr;
}

bool SoundArchiveLoader::LoadBank(SoundArchive::ItemId bankId, SoundMemoryAllocatable* pAllocator,
                                  uint32_t loadFlag, size_t loadBlockSize) {
    uint32_t bankFileId{m_pSoundArchive->GetItemFileId(bankId)};

    if ((loadFlag & LoadFlag_Bank) != 0) {
        const void* pFile{LoadImpl(bankFileId, pAllocator, loadBlockSize, false)};

        if (pFile == nullptr)
            return false;
    }

    if ((loadFlag & LoadFlag_Warc) != 0) {
        const void* pFile{GetFileAddressImpl(bankFileId)};
        if (pFile != nullptr) {
            BankFileReader reader{pFile};
            const Util::WaveIdTable* table{reader.GetWaveIdTable()};

            if (table == nullptr)
                return false;

            for (uint32_t i{0}; i < table->GetCount(); ++i) {
                const Util::WaveId* pWaveId{table->GetWaveId(i)};
                if (pWaveId == nullptr)
                    return false;

                if (!LoadWaveArchiveImpl(pWaveId->waveArchiveId, pWaveId->waveIndex, pAllocator,
                                         loadFlag, loadBlockSize))
                    return false;
            }

        } else {
            const Util::Table<uint32_t>* pWarcIdTable{
                m_pSoundArchive->detail_GetWaveArchiveIdTable(bankId),
            };

            for (uint32_t i{0}; i < pWarcIdTable->count; ++i) {
                if (!LoadWaveArchive(pWarcIdTable->item[i], pAllocator, loadFlag, loadBlockSize))
                    return false;
            }
        }
    }

    return true;
}

bool SoundArchiveLoader::LoadWaveArchive(SoundArchive::ItemId warcId,
                                         SoundMemoryAllocatable* pAllocator, uint32_t loadFlag,
                                         size_t loadBlockSize) {
    if ((loadFlag & LoadFlag_Warc) != 0) {
        uint32_t fileId{m_pSoundArchive->GetItemFileId(warcId)};

        const void* pFile{LoadImpl(fileId, pAllocator, loadBlockSize, true)};
        if (pFile == nullptr)
            return false;
    }

    return true;
}

bool SoundArchiveLoader::LoadGroup(SoundArchive::ItemId groupId, SoundMemoryAllocatable* pAllocator,
                                   size_t loadBlockSize) {
    const void* pGroupFile{
        LoadImpl(m_pSoundArchive->GetItemFileId(groupId), pAllocator, loadBlockSize, true),
    };
    if (pGroupFile == nullptr)
        return false;

    uint32_t fileId{PostProcessForLoadedGroupFile(pGroupFile, pAllocator, loadBlockSize)};
    return fileId;
}

bool SoundArchiveLoader::LoadSoundGroup(SoundArchive::ItemId soundGroupId,
                                        SoundMemoryAllocatable* pAllocator, uint32_t loadFlag,
                                        size_t loadBlockSize) {
    SoundArchive::SoundGroupInfo info;
    if (!m_pSoundArchive->detail_ReadSoundGroupInfo(soundGroupId, &info))
        return false;

    if (info.startId != SoundArchive::InvalidId) {
        switch (m_pSoundArchive->GetSoundType(info.startId)) {
        case SoundArchive::SoundType_Sequence:
            for (uint32_t id{info.startId}; id <= info.endId; ++id) {
                if (!LoadSequenceSound(id, pAllocator, loadFlag, loadBlockSize))
                    return false;
            }
            break;
        case SoundArchive::SoundType_Wave: {
            for (uint32_t id{info.startId}; id <= info.endId; ++id) {
                if (!LoadWaveSound(id, pAllocator, loadFlag, loadBlockSize, soundGroupId))
                    return false;
            }
        }
        default:
            break;
        }
    }

    return true;
}

bool SoundArchiveLoader::LoadData(const char* pItemName, SoundMemoryAllocatable* pAllocator,
                                  uint32_t loadFlag, size_t loadBlockSize) {
    SoundArchive::ItemId itemId{m_pSoundArchive->GetItemId(pItemName)};
    return LoadData(itemId, pAllocator, loadFlag, loadBlockSize);
}

const void* SoundArchiveLoader::LoadImpl(SoundArchive::FileId fileId,
                                         SoundMemoryAllocatable* pAllocator, size_t loadBlockSize,
                                         bool needMemoryPool) {
    const void* fileAddress{GetFileAddressImpl(fileId)};

    if (fileAddress == nullptr) {
        fileAddress = LoadFile(fileId, pAllocator, loadBlockSize, needMemoryPool);
        if (fileAddress != nullptr)
            SetFileAddressToTable(fileId, fileAddress);
    }

    return fileAddress;
}

// NON_MATCHING on versions lower than 1.0.0
void* SoundArchiveLoader::LoadFile(SoundArchive::FileId fileId, SoundMemoryAllocatable* allocator,
                                   size_t loadBlockSize, bool needMemoryPool) {
    SoundArchive::FileInfo fileInfo;
    if (!m_pSoundArchive->detail_ReadFileInfo(fileId, &fileInfo))
        return nullptr;

    uint32_t fileSize{fileInfo.fileSize};
    if (fileSize + 1 <= 1)
        return nullptr;

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    size_t bufferSize{allocator->GetAllocateSize(fileSize, needMemoryPool)};
    void* buffer{};
    audio::MemoryPoolType* pPool{};
    if (needMemoryPool) {
        pPool = GetMemoryPoolPointerFromTable(fileId);
        buffer = allocator->Allocate(fileSize, DisposeCallbackFunc, pPool);
    } else {
        buffer = allocator->Allocate(bufferSize);
    }
#else
    void* buffer{allocator->Allocate(allocator->GetAllocateSize(fileSize, needMemoryPool))};
#endif

    if (buffer == nullptr)
        return nullptr;

    if (ReadFile(fileId, buffer, static_cast<int>(fileSize), 0, loadBlockSize) !=
        static_cast<size_t>(static_cast<int>(fileSize)))
        return nullptr;

    driver::HardwareManager::FlushDataCache(buffer, fileSize);
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    if (needMemoryPool)
        driver::HardwareManager::GetInstance().AttachMemoryPool(pPool, buffer, bufferSize, true);
#endif

    return buffer;
}

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
void SoundArchiveLoader::DisposeCallbackFunc(void* mem) {
    auto* pPool{static_cast<audio::MemoryPoolType*>(mem)};
    driver::HardwareManager::GetInstance().DetachMemoryPool(pPool, true);
}
#endif

bool SoundArchiveLoader::LoadWaveArchiveImpl(SoundArchive::ItemId warcId, uint32_t waveIndex,
                                             SoundMemoryAllocatable* pAllocator, uint32_t loadFlag,
                                             size_t loadBlockSize) {
    SoundArchive::WaveArchiveInfo info;
    if (!m_pSoundArchive->ReadWaveArchiveInfo(warcId, &info))
        return false;

    if (info.isLoadIndividual) {
        if (!LoadIndividualWave(warcId, waveIndex, pAllocator, loadBlockSize))
            return false;
    } else {
        if (!LoadWaveArchive(warcId, pAllocator, loadFlag, loadBlockSize))
            return false;
    }

    return true;
}

bool SoundArchiveLoader::LoadIndividualWave(SoundArchive::ItemId warcId, uint32_t waveIndex,
                                            SoundMemoryAllocatable* pAllocator,
                                            size_t loadBlockSize) {
    uint32_t fileId{m_pSoundArchive->GetItemFileId(warcId)};
    const void* pWaveArchiveFile{GetFileAddressImpl(fileId)};

    if (pWaveArchiveFile == nullptr) {
        pWaveArchiveFile = LoadWaveArchiveTable(warcId, pAllocator, loadBlockSize);
        if (pWaveArchiveFile == nullptr)
            return false;
    }

    WaveArchiveFileReader reader{pWaveArchiveFile, true};
    if (reader.IsLoaded(waveIndex))
        return true;

    const size_t WaveFileSize{reader.GetWaveFileSize(waveIndex)};
    const size_t RequiredSize{
        util::align_up(WaveFileSize + sizeof(IndividualWaveInfo) + WaveBufferAlignSize,
                       fnd::Thread::StackAlignment),
    };

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    audio::MemoryPoolType* pPool{reader.GetMemoryPoolPointerForWaveFile(waveIndex)};
    void* buffer{pAllocator->Allocate(RequiredSize, DisposeCallbackFunc, pPool)};
#else
    void* buffer{pAllocator->Allocate(RequiredSize)};
#endif
    if (buffer == nullptr)
        return false;

    uint8_t* pAlignedBuffer{util::BytePtr(buffer).AlignUp(WaveBufferAlignSize).Get<uint8_t>()};
    {
        IndividualWaveInfo iWavInfo{fileId, waveIndex};
        std::memcpy(pAlignedBuffer, &iWavInfo, sizeof(IndividualWaveInfo));
    }

    {
        void* loadingAddress{pAlignedBuffer + sizeof(IndividualWaveInfo)};

        size_t readSize{
            ReadFile(fileId, loadingAddress, WaveFileSize,
                     static_cast<int>(reader.GetWaveFileOffsetFromFileHead(waveIndex)),
                     loadBlockSize),
        };

        if (readSize != WaveFileSize)
            return false;

        reader.SetWaveFile(waveIndex, loadingAddress);
        driver::HardwareManager::FlushDataCache(loadingAddress, WaveFileSize);
    }

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    driver::HardwareManager::GetInstance().AttachMemoryPool(pPool, buffer, RequiredSize, true);
#endif

    return true;
}

const void* SoundArchiveLoader::LoadWaveArchiveTable(SoundArchive::ItemId warcId,
                                                     SoundMemoryAllocatable* pAllocator,
                                                     size_t loadBlockSize) {
    uint32_t fileId{m_pSoundArchive->GetItemFileId(warcId)};

    const void* pWaveArchiveFile{GetFileAddressImpl(fileId)};
    if (pWaveArchiveFile != nullptr)
        return pWaveArchiveFile;

    uint32_t waveCount;
    {
        SoundArchive::WaveArchiveInfo info;
        if (!m_pSoundArchive->ReadWaveArchiveInfo(warcId, &info))
            return nullptr;

        if (info.waveCount == 0)
            return nullptr;

        waveCount = info.waveCount;
    }

    position_t fileBlockOffset;
    {
        char pBuffer[sizeof(WaveArchiveFile::FileHeader)];
        size_t readSize{
            ReadFile(fileId, pBuffer, sizeof(WaveArchiveFile::FileHeader), 0, loadBlockSize),
        };

        if (readSize != sizeof(WaveArchiveFile::FileHeader))
            return nullptr;

        const WaveArchiveFile::FileHeader* pHeader{
            reinterpret_cast<const WaveArchiveFile::FileHeader*>(pBuffer),
        };

        fileBlockOffset = pHeader->GetFileBlockOffset();
        position_t infoBlockOffset{pHeader->GetInfoBlockOffset()};

        if (infoBlockOffset > fileBlockOffset)
            return nullptr;
    }

    const size_t RequiredSize{
        fileBlockOffset +
            static_cast<size_t>(waveCount) * sizeof(WaveArchiveFileReader::IndividualLoadTable) + 4,
    };
    void* buffer{pAllocator->Allocate(RequiredSize)};
    if (buffer == nullptr)
        return nullptr;

    {
        size_t readSize{ReadFile(fileId, buffer, fileBlockOffset, 0, loadBlockSize)};
        if (readSize != static_cast<size_t>(fileBlockOffset))
            return nullptr;
    }

    util::BytePtr(buffer, fileBlockOffset).Get<WaveArchiveFile::FileBlock>()->header.kind =
        static_cast<int>(WaveArchiveFileReader::SignatureWarcTable);

    WaveArchiveFileReader reader{buffer, true};
    reader.InitializeFileTable();

    SetFileAddressToTable(fileId, buffer);
    return buffer;
}

size_t SoundArchiveLoader::ReadFile(SoundArchive::FileId fileId, void* buffer, size_t size,
                                    int offset, size_t loadBlockSize) {
    FileStreamHandle stream{m_pSoundArchive->detail_OpenFileStream(
        fileId, m_StreamArea, sizeof(m_StreamArea), nullptr, 0)};

    if (!stream)
        return 0;

    if (!stream->CanSeek() || !stream->CanRead())
        return 0;

    stream->Seek(offset, fnd::FileStream::SeekOrigin_Begin);

    if (loadBlockSize == 0) {
        fnd::FndResult result;
        stream->Read(buffer, size, &result);
        if (result.IsFailed())
            return 0;
    } else {
        uint8_t* ptr{static_cast<uint8_t*>(buffer)};
        size_t restSize{size};

        while (restSize > 0) {
            fnd::FndResult result;
            size_t curReadingSize{std::min(loadBlockSize, restSize)};
            size_t readByte{stream->Read(ptr, curReadingSize, &result)};
            if (result.IsFailed())
                return 0;

            if (restSize > readByte) {
                restSize -= readByte;
                ptr += readByte;
            } else {
                restSize = 0;
            }
        }
    }

    return size;
}

bool SoundArchiveLoader::PostProcessForLoadedGroupFile(const void* pGroupFile,
                                                       SoundMemoryAllocatable* pAllocator,
                                                       size_t loadBlockSize) {
    GroupFileReader reader{pGroupFile};
    bool isLinkGroup{false};
    uint32_t groupItemCount{reader.GetGroupItemCount()};

    for (uint32_t i{0}; i < groupItemCount; ++i) {
        GroupItemLocationInfo info;
        if (!reader.ReadGroupItemLocationInfo(&info, i))
            return false;

        if (info.address == nullptr)
            isLinkGroup = i == 0;
        else
            SetFileAddressToTable(info.fileId, info.address);

        if (isLinkGroup)
            break;
    }

    if (isLinkGroup) {
        uint32_t groupItemInfoExCount{reader.GetGroupItemExCount()};
        for (uint32_t i{0}; i < groupItemInfoExCount; ++i) {
            GroupFile::GroupItemInfoEx infoEx;
            if (reader.ReadGroupItemInfoEx(&infoEx, i) &&
                !LoadData(infoEx.itemId, pAllocator, infoEx.loadFlag, loadBlockSize))
                return false;
        }

        return true;
    }

    uint32_t groupItemInfoExCount{reader.GetGroupItemExCount()};
    for (uint32_t i{0}; i < groupItemInfoExCount; ++i) {
        GroupFile::GroupItemInfoEx infoEx;
        if (!reader.ReadGroupItemInfoEx(&infoEx, i))
            continue;

        if ((infoEx.loadFlag & LoadFlag_Warc) == 0)
            continue;

        switch (Util::GetItemType(infoEx.itemId)) {
        case ItemType_Sound: {
            if (m_pSoundArchive->GetSoundType(infoEx.itemId) == SoundArchive::SoundType_Sequence)
                SetWaveArchiveTableWithSeqInEmbeddedGroup(infoEx.itemId, pAllocator);
            break;
        }
        case ItemType_SoundGroup: {
            SoundArchive::SoundGroupInfo info;
            if (!m_pSoundArchive->detail_ReadSoundGroupInfo(infoEx.itemId, &info))
                break;

            if (info.startId == SoundArchive::InvalidId)
                break;

            switch (m_pSoundArchive->GetSoundType(info.startId)) {
            case SoundArchive::SoundType_Sequence:
                for (uint32_t id{info.startId}; id <= info.endId; ++id) {
                    SetWaveArchiveTableWithSeqInEmbeddedGroup(id, pAllocator);
                }
                break;

            case SoundArchive::SoundType_Wave:
                SetWaveArchiveTableWithWsdInEmbeddedGroup(info.startId, pAllocator);
                break;

            default:
                break;
            }

            break;
        }
        case ItemType_Bank: {
            SetWaveArchiveTableWithBankInEmbeddedGroup(infoEx.itemId, pAllocator);
            break;
        }
        case ItemType_Player:
        case ItemType_WaveArchive:
        case ItemType_Group:
            break;
        }
    }

    return true;
}

void SoundArchiveLoader::SetWaveArchiveTableWithSeqInEmbeddedGroup(
    SoundArchive::ItemId seqId, SoundMemoryAllocatable* pAllocator) {
    SoundArchive::SequenceSoundInfo info;
    if (!m_pSoundArchive->ReadSequenceSoundInfo(&info, seqId))
        return;

    for (int i{0}; i < static_cast<int>(SoundArchive::SequenceBankMax); ++i)
        SetWaveArchiveTableWithBankInEmbeddedGroup(info.bankIds[i], pAllocator);
}

void SoundArchiveLoader::SetWaveArchiveTableWithBankInEmbeddedGroup(
    SoundArchive::ItemId bankId, SoundMemoryAllocatable* pAllocator) {
    if (bankId == SoundArchive::InvalidId)
        return;

    SoundArchive::BankInfo bankInfo;
    if (!m_pSoundArchive->ReadBankInfo(&bankInfo, bankId))
        return;

    const void* bankFile{GetFileAddressImpl(bankInfo.fileId)};
    if (bankFile == nullptr)
        return;

    BankFileReader reader{bankFile};
    const Util::WaveIdTable* table{reader.GetWaveIdTable()};
    if (table == nullptr)
        return;

    const Util::WaveId* pWaveId{table->GetWaveId(0)};
    if (pWaveId == nullptr)
        return;

    SoundArchive::ItemId warcId{pWaveId->waveArchiveId};
    SetWaveArchiveTableInEmbeddedGroupImpl(warcId, pAllocator);
}

void SoundArchiveLoader::SetWaveArchiveTableWithWsdInEmbeddedGroup(
    SoundArchive::ItemId wsdId, SoundMemoryAllocatable* pAllocator) {
    if (wsdId == SoundArchive::InvalidId)
        return;

    SoundArchive::SoundInfo soundInfo;
    if (!m_pSoundArchive->ReadSoundInfo(&soundInfo, wsdId))
        return;

    SoundArchive::WaveSoundInfo wsdInfo;
    if (!m_pSoundArchive->detail_ReadWaveSoundInfo(wsdId, &wsdInfo))
        return;

    const void* wsdFile{GetFileAddressImpl(soundInfo.fileId)};
    if (wsdFile == nullptr)
        return;

    WaveSoundFileReader reader{wsdFile};
    WaveSoundNoteInfo noteInfo;
    if (!reader.ReadNoteInfo(&noteInfo, wsdInfo.index, 0))
        return;

    SetWaveArchiveTableInEmbeddedGroupImpl(noteInfo.waveArchiveId, pAllocator);
}

void SoundArchiveLoader::SetWaveArchiveTableInEmbeddedGroupImpl(
    SoundArchive::ItemId warcId, SoundMemoryAllocatable* pAllocator) {
    SoundArchive::WaveArchiveInfo info;
    if (!m_pSoundArchive->ReadWaveArchiveInfo(warcId, &info))
        return;

    if (!info.isLoadIndividual)
        return;

    const void* warcFile{GetFileAddressImpl(info.fileId)};
    WaveArchiveFileReader loadedFileReader{warcFile, false};
    if (loadedFileReader.HasIndividualLoadTable())
        return;

    uint32_t fileBlockOffset{
        static_cast<const WaveArchiveFile::FileHeader*>(warcFile)->GetFileBlockOffset(),
    };

    const uint32_t RequiredTableSize{
        static_cast<uint32_t>(fileBlockOffset + info.waveCount * sizeof(uint32_t) + sizeof(int)),
    };

    void* buffer{pAllocator->Allocate(RequiredTableSize)};
    if (buffer == nullptr)
        return;

    std::memcpy(buffer, warcFile, fileBlockOffset);
    util::BytePtr(buffer, fileBlockOffset).Get<WaveArchiveFile::FileBlock>()->header.kind =
        static_cast<int>(WaveArchiveFileReader::SignatureWarcTable);

    WaveArchiveFileReader reader{buffer, true};
    reader.InitializeFileTable();

    for (uint32_t i{0}; i < info.waveCount; ++i)
        reader.SetWaveFile(i, loadedFileReader.GetWaveFile(i));

    SetFileAddressToTable(info.fileId, buffer);
}

bool SoundArchiveLoader::IsDataLoaded(const char* pItemName, uint32_t loadFlag) const {
    SoundArchive::ItemId id{m_pSoundArchive->GetItemId(pItemName)};
    return IsDataLoaded(id, loadFlag);
}

bool SoundArchiveLoader::IsDataLoaded(SoundArchive::ItemId itemId, uint32_t loadFlag) const {
    if (!IsAvailable())
        return false;

    if (itemId == SoundArchive::InvalidId)
        return false;

    switch (Util::GetItemType(itemId)) {
    case ItemType_Sound:
        switch (m_pSoundArchive->GetSoundType(itemId)) {
        case SoundArchive::SoundType_Sequence:
            return IsSequenceSoundDataLoaded(itemId, loadFlag);

        case SoundArchive::SoundType_Wave:
            return IsWaveSoundDataLoaded(itemId, loadFlag);

        default:
            return false;
        }
        break;
    case ItemType_SoundGroup:
        return IsSoundGroupDataLoaded(itemId, loadFlag);

    case ItemType_Bank:
        return IsBankDataLoaded(itemId, loadFlag);

    case ItemType_Player:
        return false;

    case ItemType_WaveArchive:
        return IsWaveArchiveDataLoaded(itemId, SoundArchive::InvalidId);

    case ItemType_Group:
        return IsGroupDataLoaded(itemId);
    }

    return false;
}

bool SoundArchiveLoader::IsSequenceSoundDataLoaded(SoundArchive::ItemId itemId,
                                                   uint32_t loadFlag) const {
    if ((loadFlag & LoadFlag_Seq) != 0) {
        uint32_t fileId{m_pSoundArchive->GetItemFileId(itemId)};

        if (GetFileAddressImpl(fileId) == nullptr)
            return false;
    }

    if ((loadFlag & (LoadFlag_Warc | LoadFlag_Bank)) != 0) {
        SoundArchive::SequenceSoundInfo info;
        if (!m_pSoundArchive->ReadSequenceSoundInfo(&info, itemId))
            return false;

        for (int i{0}; i < static_cast<int>(SoundArchive::SequenceBankMax); ++i) {
            uint32_t bankId{info.bankIds[i]};
            if (bankId != SoundArchive::InvalidId && !IsBankDataLoaded(bankId, loadFlag))
                return false;
        }
    }

    return true;
}

bool SoundArchiveLoader::IsWaveSoundDataLoaded(SoundArchive::ItemId itemId,
                                               uint32_t loadFlag) const {
    const void* pWsdFile;
    {
        uint32_t wsdFileId{m_pSoundArchive->GetItemFileId(itemId)};
        pWsdFile = GetFileAddressImpl(wsdFileId);
    }

    if ((loadFlag & LoadFlag_Wsd) != 0 || (loadFlag & LoadFlag_Warc) != 0) {
        if (pWsdFile == nullptr)
            return false;
    }

    if ((loadFlag & LoadFlag_Warc) != 0) {
        uint32_t index;
        {
            SoundArchive::WaveSoundInfo info;
            if (!m_pSoundArchive->detail_ReadWaveSoundInfo(itemId, &info))
                return false;

            index = info.index;
        }

        uint32_t warcId;
        uint32_t waveIndex;
        {
            WaveSoundFileReader reader{pWsdFile};
            WaveSoundNoteInfo info;
            if (!reader.ReadNoteInfo(&info, index, 0))
                return false;

            warcId = info.waveArchiveId;
            waveIndex = info.waveIndex;
        }

        if (!IsWaveArchiveDataLoaded(warcId, waveIndex))
            return false;
    }

    return true;
}

bool SoundArchiveLoader::IsBankDataLoaded(SoundArchive::ItemId itemId, uint32_t loadFlag) const {
    const void* pBankFile;
    {
        uint32_t fileId{m_pSoundArchive->GetItemFileId(itemId)};
        pBankFile = GetFileAddressImpl(fileId);
    }

    if ((loadFlag & LoadFlag_Bank) != 0 || (loadFlag & LoadFlag_Warc) != 0) {
        if (pBankFile == nullptr)
            return false;
    }

    if ((loadFlag & LoadFlag_Warc) != 0) {
        BankFileReader reader{pBankFile};
        const Util::WaveIdTable* table{reader.GetWaveIdTable()};

        if (table == nullptr)
            return false;

        for (uint32_t i{0}; i < table->GetCount(); ++i) {
            const Util::WaveId* pWaveId{table->GetWaveId(i)};

            uint32_t warcId{pWaveId->waveArchiveId};
            uint32_t waveIndex{pWaveId->waveIndex};

            if (!IsWaveArchiveDataLoaded(warcId, waveIndex))
                return false;
        }
    }

    return true;
}

bool SoundArchiveLoader::IsWaveArchiveDataLoaded(SoundArchive::ItemId itemId,
                                                 uint32_t waveIndex) const {
    const void* pWarcFile;
    {
        uint32_t fileId{m_pSoundArchive->GetItemFileId(itemId)};
        pWarcFile = GetFileAddressImpl(fileId);
    }

    if (pWarcFile == nullptr)
        return false;

    SoundArchive::WaveArchiveInfo info;
    if (!m_pSoundArchive->ReadWaveArchiveInfo(itemId, &info))
        return false;

    if (info.isLoadIndividual) {
        WaveArchiveFileReader reader{pWarcFile, info.isLoadIndividual};
        if (waveIndex != SoundArchive::InvalidId && !reader.IsLoaded(waveIndex))
            return false;

        if (waveIndex == SoundArchive::InvalidId) {
            uint32_t waveCount{reader.GetWaveFileCount()};
            for (uint32_t i{0}; i < waveCount; ++i) {
                if (!reader.IsLoaded(i))
                    return false;
            }
        }
    }

    return true;
}

bool SoundArchiveLoader::IsGroupDataLoaded(SoundArchive::ItemId itemId) const {
    uint32_t fileId{m_pSoundArchive->GetItemFileId(itemId)};
    return GetFileAddressImpl(fileId) != nullptr;
}

bool SoundArchiveLoader::IsSoundGroupDataLoaded(SoundArchive::ItemId itemId,
                                                uint32_t loadFlag) const {
    SoundArchive::SoundGroupInfo info;
    if (!m_pSoundArchive->detail_ReadSoundGroupInfo(itemId, &info))
        return false;

    switch (m_pSoundArchive->GetSoundType(info.startId)) {
    case SoundArchive::SoundType_Sequence:
        for (uint32_t id{info.startId}; id <= info.endId; ++id) {
            if (!IsSequenceSoundDataLoaded(id, loadFlag))
                return false;
        }
        break;

    case SoundArchive::SoundType_Wave:
        for (uint32_t id{info.startId}; id <= info.endId; ++id) {
            if (!IsWaveSoundDataLoaded(id, loadFlag))
                return false;
        }
        break;

    default:
        break;
    }

    return true;
}

const void* SoundArchiveLoader::GetFileAddressFromSoundArchive(SoundArchive::FileId fileId) const {
    if (m_pSoundArchive == nullptr)
        return nullptr;

    return m_pSoundArchive->detail_GetFileAddress(fileId);
}

const void* SoundArchiveLoader::detail_GetFileAddressByItemId(SoundArchive::ItemId itemId) const {
    if (m_pSoundArchive == nullptr)
        return nullptr;

    SoundArchive::FileId fileId{SoundArchive::InvalidId};
    const void* result{};

    switch (Util::GetItemType(itemId)) {
    case ItemType_Sound: {
        SoundArchive::SoundInfo info;
        m_pSoundArchive->ReadSoundInfo(&info, itemId);
        fileId = info.fileId;
        break;
    }
    case ItemType_SoundGroup:
        break;

    case ItemType_Bank: {
        SoundArchive::BankInfo info;
        m_pSoundArchive->ReadBankInfo(&info, itemId);
        fileId = info.fileId;
        break;
    }
    case ItemType_Player:
        break;

    case ItemType_WaveArchive: {
        SoundArchive::WaveArchiveInfo info;
        m_pSoundArchive->ReadWaveArchiveInfo(itemId, &info);
        fileId = info.fileId;
        break;
    }
    case ItemType_Group: {
        SoundArchive::GroupInfo info;
        m_pSoundArchive->ReadGroupInfo(&info, itemId);
        fileId = info.fileId;
        break;
    }
    }

    if (fileId != SoundArchive::InvalidId)
        result = GetFileAddressImpl(fileId);

    return result;
}

bool SoundArchiveLoader::detail_LoadWaveArchiveByBankFile(const void* bankFile,
                                                          SoundMemoryAllocatable* pAllocator) {
    if (bankFile == nullptr)
        return false;

    BankFileReader reader{bankFile};
    const Util::WaveIdTable* table{reader.GetWaveIdTable()};

    if (table == nullptr)
        return false;

    for (uint32_t i{0}; i < table->GetCount(); ++i) {
        const Util::WaveId* pWaveId{table->GetWaveId(i)};

        if (!LoadWaveArchiveImpl(pWaveId->waveArchiveId, pWaveId->waveIndex, pAllocator,
                                 LoadFlag_Warc, 0))
            return false;
    }

    return true;
}

bool SoundArchiveLoader::detail_LoadWaveArchiveByWaveSoundFile(const void* wsdFile, int wsdIndex,
                                                               SoundMemoryAllocatable* pAllocator) {
    if (wsdFile == nullptr)
        return false;

    uint32_t warcId{SoundArchive::InvalidId};
    uint32_t waveIndex;
    {
        WaveSoundFileReader reader{wsdFile};
        WaveSoundNoteInfo info;

        if (!reader.ReadNoteInfo(&info, wsdIndex, 0))
            return false;

        warcId = info.waveArchiveId;
        waveIndex = info.waveIndex;
    }

    // NOLINTBEGIN(readability-simplify-boolean-expr)
    if (!LoadWaveArchiveImpl(warcId, waveIndex, pAllocator, LoadFlag_Warc, 0))
        return false;

    return true;
    // NOLINTEND(readability-simplify-boolean-expr)
}

}  // namespace nn::atk::detail
