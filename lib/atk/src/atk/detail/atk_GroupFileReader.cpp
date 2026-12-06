#include <nn/atk/atk_GroupFileReader.h>

namespace nn::atk::detail {

namespace {

const uint32_t SignatureInfoBlockGroup{util::MakeSignature('I', 'N', 'F', 'O')};
const uint32_t SignatureFileBlockGroup{util::MakeSignature('F', 'I', 'L', 'E')};
const uint32_t SignatureInfoexBlockGroup{util::MakeSignature('I', 'N', 'F', 'X')};

const uint32_t SupportedFileVersionGroup{NN_MAKE_VER(1, 0, 0)};
const uint32_t CurrentFileVersionGroup{NN_MAKE_VER(1, 0, 0)};

bool IsValidFileHeaderGroup(const void* groupFile) {
    const BinaryFileHeader* header{util::ConstBytePtr(groupFile).Get<BinaryFileHeader>()};

    bool isSupportedVersion{
        header->signature == GroupFileReader::SignatureFile &&
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
            header->byteOrder == BinaryFileHeader::ValidByteOrderMark &&
#endif
            header->version >= SupportedFileVersionGroup &&
            header->version <= CurrentFileVersionGroup,
    };

    return isSupportedVersion;
}

}  // anonymous namespace

GroupFileReader::GroupFileReader(const void* groupFile) {
    if (IsValidFileHeaderGroup(groupFile)) {
        auto* header{reinterpret_cast<const GroupFile::FileHeader*>(groupFile)};

        const GroupFile::InfoBlock* infoBlock{header->GetInfoBlock()};
        const GroupFile::FileBlock* fileBlock{header->GetFileBlock()};
        const GroupFile::InfoExBlock* infoExBlock{header->GetInfoExBlock()};

        if (infoBlock != nullptr && fileBlock != nullptr) {
            if (infoBlock->header.kind != SignatureInfoBlockGroup ||
                fileBlock->header.kind != SignatureFileBlockGroup)
                return;

            if (infoExBlock != nullptr) {
                if (infoExBlock->header.kind != SignatureInfoexBlockGroup)
                    return;

                m_pInfoExBlockBody = &infoExBlock->body;
            }

            m_pInfoBlockBody = &infoBlock->body;
            m_pFileBlockBody = &fileBlock->body;
        }
    }
}

bool GroupFileReader::ReadGroupItemLocationInfo(GroupItemLocationInfo* out, uint32_t index) const {
    if (m_pInfoBlockBody == nullptr)
        return false;

    const GroupFile::GroupItemInfo* groupItemInfo{m_pInfoBlockBody->GetGroupItemInfo(index)};
    if (groupItemInfo == nullptr)
        return false;

    out->fileId = groupItemInfo->fileId;
    out->address = groupItemInfo->GetFileLocation(m_pFileBlockBody);

    return true;
}

uint32_t GroupFileReader::GetGroupItemExCount() const {
    if (m_pInfoExBlockBody == nullptr)
        return 0;

    return m_pInfoExBlockBody->GetGroupItemInfoExCount();
}

bool GroupFileReader::ReadGroupItemInfoEx(GroupFile::GroupItemInfoEx* out, uint32_t index) const {
    if (m_pInfoExBlockBody == nullptr)
        return false;

    const GroupFile::GroupItemInfoEx* groupItemInfo{m_pInfoExBlockBody->GetGroupItemInfoEx(index)};
    if (groupItemInfo == nullptr)
        return false;

    *out = *groupItemInfo;

    return true;
}

}  // namespace nn::atk::detail
