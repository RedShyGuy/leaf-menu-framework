#include "game/dTalkFile.h"

#include "game/dLanguage.h"
#include "sead/seadFileDevice.h"
#include "sead/seadFixedSafeString.h"
#include "sead/seadHeap.h"
#include "ssys/ma/dFile.h"

namespace leaf {
namespace game {
namespace {
const s32 ALIGNMENT = 16;

bool ReadAt(ssys::ma::File* file, u32 offset, void* buffer, u32 size)
{
    return file->m_pDevice->trySeek(&file->m_Handle, offset, sead::FileDevice::SEEK_ORIGIN_BEGIN) &&
           file->Read(static_cast<u8*>(buffer), size) == size;
}
} // namespace

TalkFile::~TalkFile()
{
    if (m_pData != NULL) {
        m_Message.Finalize();
        m_pHeap->free(m_pData);
    }
}

bool TalkFile::Load(const char* name, sead::Heap* heap)
{
    sead::FixedSafeString<64> path;
    path.format("Script/Talk/%s.umsbt", name);
    ssys::ma::File file;
    LanguageEntry entry;
    if (!file.Open(path) || !ReadAt(&file, GetLanguage() * sizeof(entry), &entry, sizeof(entry))) {
        return false;
    }
    u8* data = static_cast<u8*>(heap->tryAlloc(entry.size, ALIGNMENT));
    if (data == NULL) {
        return false;
    }
    if (!ReadAt(&file, entry.offset, data, entry.size)) {
        heap->free(data);
        return false;
    }
    m_pHeap = heap;
    m_pData = data;
    m_Message.Initialize(data);
    return true;
}

char16* TalkFile::FindText(const char* label)
{
    // (inside m_pData)
    return static_cast<char16*>(const_cast<void*>(m_Message.GetTextByLabel(label)));
}
} // namespace game
} // namespace leaf
