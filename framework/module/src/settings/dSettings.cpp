#include "settings/dSettings.h"

#include "game/dSdFile.h"
#include "leaf/dPlugin.h"

namespace leaf {
namespace settings {
namespace {
const wchar_t* const FILE_EXTENSION = L".dat";
const char* const MENU_FILE_NAME = "LEAF_MENU";
const u32 FILE_NAME_LENGTH = 40;
const u32 MAGIC = 0x4641454C; // "LEAF"
const u32 MAGIC_UNSAVED = 1;
// (only changes when the old values cannot be used any more; 1: before the framework)
const u32 FORMAT = 2;

struct SaveFile
{
    u32 magic;
    u32 format;
    u32 checksum; // of data
    u8 data[SETTINGS_SIZE_MAX]; // (0 behind the settings)
};
ASSERT_SIZE(SaveFile, 0x10C);

// settings and their file
struct Store
{
    const char* name;
    void* settings;
    u32 size;
    SaveFile* file; // what is in the file (magic: MAGIC_UNSAVED when it could not be written)
};

bool s_IsError = false;
SaveFile s_File;
SaveFile s_MenuFile;

Store GetStore()
{
    const Plugin& plugin = GetPlugin();
    u32 size = plugin.settings != NULL ? plugin.settingsSize : 0;
    if (size > SETTINGS_SIZE_MAX) {
        size = SETTINGS_SIZE_MAX;
    }
    return {plugin.messageFile, plugin.settings, size, &s_File};
}

Store GetMenuStore()
{
    return {MENU_FILE_NAME, &g_MenuSettings, sizeof(g_MenuSettings), &s_MenuFile};
}

// (FNV-1a)
u32 GetChecksum(const SaveFile& file)
{
    u32 value = 0x811C9DC5;
    for (u8 byte : file.data) {
        value = (value ^ byte) * 0x01000193;
    }
    return value;
}

struct FileName
{
    explicit FileName(const char* name)
    {
        u32 length = 0;
        for (const char* c = name; *c != 0 && length < FILE_NAME_LENGTH; c++) {
            text[length++] = *c;
        }
        for (const wchar_t* c = FILE_EXTENSION; *c != 0; c++) {
            text[length++] = *c;
        }
        text[length] = 0;
    }

    wchar_t text[FILE_NAME_LENGTH + 5];
};

void Load(const Store& store)
{
    if (store.size == 0) {
        return;
    }
    SaveFile& file = *store.file;
    if (game::ReadSdFile(FileName(store.name).text, &file, sizeof(file)) && file.magic == MAGIC && file.format == FORMAT &&
        file.checksum == GetChecksum(file)) {
        std::memcpy(store.settings, file.data, store.size);
        return;
    }
    std::memset(&file, 0, sizeof(file));
    std::memcpy(file.data, store.settings, store.size);
}

bool SaveChanges(const Store& store)
{
    SaveFile& file = *store.file;
    if (store.size == 0 ||
        (file.magic != MAGIC_UNSAVED && std::memcmp(file.data, store.settings, store.size) == 0)) {
        return true;
    }
    std::memcpy(file.data, store.settings, store.size);
    file.magic = MAGIC;
    file.format = FORMAT;
    file.checksum = GetChecksum(file);
    if (!game::WriteSdFile(FileName(store.name).text, &file, sizeof(file))) {
        file.magic = MAGIC_UNSAVED;
        return false;
    }
    return true;
}
} // namespace

MenuSettings g_MenuSettings;

void Load()
{
    Load(GetStore());
    Load(GetMenuStore());
}

bool SaveChanges()
{
    const bool isSaved = SaveChanges(GetStore());
    const bool isMenuSaved = SaveChanges(GetMenuStore());
    if (!isSaved || !isMenuSaved) {
        s_IsError = true;
        return false;
    }
    return true;
}

bool TakeError()
{
    const bool isError = s_IsError;
    s_IsError = false;
    return isError;
}
} // namespace settings

void ReportSaveError()
{
    settings::s_IsError = true;
}
} // namespace leaf
