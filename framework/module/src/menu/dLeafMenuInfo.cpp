#include "menu/dLeafMenuInfo.h"

#include "dRomFile.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "ssys/ma/lyt/dLayoutMgr.h"

namespace leaf {
namespace menu {
namespace {
const char* const LAYOUT_ARCHIVE = LEAF_ROM_FILE("Layout/leaf/leaf_info.arc");
const char* const LAYOUT_NAME = "leaf_info.bclyt";
// the archives of the game with the textures of the layout
const char* const TEXTURE_ARCHIVES[game::LayoutFile::TEXTURE_ARCHIVE_MAX] = {
    "Layout/common/cmn_dialog_A.arc",
};
// the memory of the drawing commands
const u32 CMD_CACHE_SIZE = 0x8000;
// above the clock and the Bells of the game (0x80)
const u8 LAYER = 140;
// (well inside the round ends of the bubble)
const f32 NAME_WIDTH = 185.0f;
const f32 TEXT_WIDTH = 300.0f;
const s32 TEXT_LINES = 4;
} // namespace

LeafMenuInfo::LeafMenuInfo() : m_pWindow(NULL), m_Frame(0), m_IsShown(false) {}

game::LayoutFile::State LeafMenuInfo::Read()
{
    return m_File.Read(LAYOUT_ARCHIVE, TEXTURE_ARCHIVES);
}

bool LeafMenuInfo::Build()
{
    m_Layout.m_pArcReader = m_File.GetReader();
    return m_Layout.Build(LAYOUT_NAME, NULL, CMD_CACHE_SIZE);
}

void LeafMenuInfo::Setup()
{
    m_Layout.m_Layer = LAYER;
    m_pWindow = m_Layout.FindPane("N_window");
    m_Name.Setup(m_Layout.FindTextBox("T_name"));
    m_Text.Setup(m_Layout.FindTextBox("T_text"), m_Layout.FindTextBox("R_text"), TEXT_WIDTH, TEXT_LINES);
    SetFrame(0);
}

void LeafMenuInfo::Show(const char* nameFile, const char* nameLabel, const char* textFile, const char* textLabel)
{
    m_Name.Set(nameFile, nameLabel, 0.0f, NAME_WIDTH);
    m_Text.Set(textFile, textLabel);
    // (else the bubble goes on with its saved drawing, which has the old text)
    m_Layout.m_IsAnimationChanged = 1;
    m_IsShown = true;
}

void LeafMenuInfo::Hide()
{
    m_IsShown = false;
}

void LeafMenuInfo::Update()
{
    const s32 frame = m_IsShown ? pane::POP_FRAMES : 0;
    if (m_Frame != frame) {
        SetFrame(m_Frame < frame ? m_Frame + 1 : m_Frame - 1);
    }
    if (m_Frame > 0 && m_Layout.m_IsAnimationChanged) {
        m_Layout.Animate();
    }
}

void LeafMenuInfo::Draw()
{
    if (m_Frame > 0) {
        ssys::ma::lyt::LayoutMgr::Get()->Register(&m_Layout, false);
    }
}

void LeafMenuInfo::SetFrame(s32 frame)
{
    m_Frame = frame;
    pane::SetPopFrame(m_pWindow, frame);
    m_Layout.m_IsAnimationChanged = 1;
}
} // namespace menu
} // namespace leaf
