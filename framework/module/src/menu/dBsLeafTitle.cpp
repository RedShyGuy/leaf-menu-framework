#include "menu/dBsLeafTitle.h"

#include "applet/dErrEulaMgr.h"
#include "dRomFile.h"
#include "game/dOtherPlugin.h"
#include "game/dProcessTable.h"
#include "leaf/dPlugin.h"
#include "menu/dLeafMenuLabel.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "oml/framework/dProcessManager.h"
#include "script/dWordCPtr.h"
#include "script/dWordFix.h"
#include "script/dWordPtr.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"
#include "settings/dSettings.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/dLayoutMgr.h"
#include "ssys/ma/lyt/lyt_Api.h"

namespace leaf {
namespace menu {
namespace {
const char* const LAYOUT_ARCHIVE = LEAF_ROM_FILE("Layout/leaf/leaf_title.arc");
const char* const LAYOUT_NAME = "leaf_title.bclyt";
// (only text)
const char* const TEXTURE_ARCHIVES[game::LayoutFile::TEXTURE_ARCHIVE_MAX] = {};
// the memory of the drawing commands
const u32 CMD_CACHE_SIZE = 0x4000;
// the version of the game, in opng_titl_00.bclyt: the text and the picture around it
const char* const VERSION_PANE = "T_ver_00";
const char* const VERSION_PICTURE = "P_ver";
// "Press A", in the same layout: hidden until the title screen waits, then it grows from nothing and pulses a little
const char* const WAIT_PANE = "T_tex_00";
const f32 WAIT_SCALE_MIN = 0.9f;

// USA WA sets the text of its version, but then hides it when it makes the title screen (its text is wrong too: "Ver. 1.0",
// version.json corrects it)
void ShowVersion(ssys::ma::lyt::Layout* layout)
{
    const char* const names[] = {VERSION_PICTURE, VERSION_PANE};
    bool isChanged = false;
    for (u32 i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        nw::lyt::Pane* pane = layout->FindPane(names[i]);
        if (pane != NULL && (pane->m_Flag & nw::lyt::Pane::FLAG_VISIBLE) == 0) {
            pane->m_Flag |= nw::lyt::Pane::FLAG_VISIBLE;
            isChanged = true;
        }
    }
    if (isChanged) {
        // (the matrices and the alpha of hidden panes are not calculated)
        layout->Animate();
    }
}

// (0: it or a pane above it is hidden)
u8 GetShownAlpha(const nw::lyt::Pane* text)
{
    for (const nw::lyt::Pane* pane = text; pane != NULL; pane = pane->m_pParent) {
        if ((pane->m_Flag & nw::lyt::Pane::FLAG_VISIBLE) == 0) {
            return 0;
        }
    }
    return text->m_GlbAlpha;
}
} // namespace

BsLeafTitle* BsLeafTitle::s_pInstance = NULL;

BsLeafTitle::BsLeafTitle() : m_Alpha(0), m_IsReady(false), m_IsWaiting(false)
{
    s_pInstance = this;
}

BsLeafTitle::~BsLeafTitle()
{
    s_pInstance = NULL;
}

void BsLeafTitle::Update()
{
    using oml::framework::ProcessManager;
    if (s_pInstance != NULL) {
        return;
    }
    oml::framework::Process* title = ProcessManager::Get()->FindProcess(game::PROC_BS_TITLE, NULL);
    if (title == NULL) {
        return;
    }
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    ProcessManager::Get()->CreateProcess(game::PROC_BS_LEAF_TITLE, title, 0, 0);
}

oml::framework::Result BsLeafTitle::Initialize()
{
    // (it never holds the title screen up: without its layout it is just not there)
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafTitle::Calc()
{
    if (m_IsReady) {
        if (m_Alpha == ALPHA_FULL) {
            WarnOfPlugin();
        }
        if (m_Layout.m_IsAnimationChanged) {
            m_Layout.Animate();
        }
        return oml::framework::RESULT_SUCCESS;
    }
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    const game::LayoutFile::State state = m_File.Read(LAYOUT_ARCHIVE, TEXTURE_ARCHIVES);
    if (state == game::LayoutFile::STATE_READY) {
        m_Layout.m_pArcReader = m_File.GetReader();
        m_IsReady = m_Layout.Build(LAYOUT_NAME, NULL, CMD_CACHE_SIZE);
    }
    if (m_IsReady) {
        m_Name.Setup(m_Layout.FindTextBox("T_name"));
        SetName();
        m_Layout.FindPane("T_name")->m_Alpha = 0;
        m_Layout.m_IsAnimationChanged = 1;
        m_Layout.Animate();
    }
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafTitle::Draw()
{
    m_IsWaiting = IsWaiting();
    if (!m_IsReady) {
        return oml::framework::RESULT_SUCCESS;
    }
    const u8 alpha = GetVersionAlpha();
    if (alpha != m_Alpha) {
        m_Alpha = alpha;
        m_Layout.FindPane("T_name")->m_Alpha = alpha;
        m_Layout.m_IsAnimationChanged = 1;
    }
    if (alpha != 0) {
        ssys::ma::lyt::LayoutMgr::Get()->Register(&m_Layout, true);
    }
    return oml::framework::RESULT_SUCCESS;
}

void BsLeafTitle::SetName()
{
    const char16 space[] = {' ', 0};
    script::WordFix<NAME_LENGTH + 1> name;
    script::WordFix<NAME_LENGTH + 1> version;
    ReadText(&name, GetPlugin().messageFile, GetPlugin().root.label);
    ReadText(&version, MESSAGE_FILE, LABEL_VERSION_NUMBER);
    name.Append(script::WordCPtr(space, 2));
    name.Append(version);
    m_Name.SetLongWord(&name);
}

nw::lyt::Pane* BsLeafTitle::FindText(const char* name, ::ssys::ma::lyt::Layout** layout)
{
    // (the title screen has just put its layouts there)
    const ssys::st::ListNode* node = ssys::ma::lyt::LayoutMgr::Get()->m_DrawListB.m_pFirst;
    for (; node != NULL; node = node->m_pNext) {
        *layout = const_cast<ssys::ma::lyt::Layout*>(static_cast<const ssys::ma::lyt::Layout*>(node));
        nw::lyt::Pane* pane = (*layout)->FindPane(name);
        if (pane != NULL) {
            return pane;
        }
    }
    return NULL;
}

u8 BsLeafTitle::GetVersionAlpha()
{
    ::ssys::ma::lyt::Layout* layout;
    const nw::lyt::Pane* version = FindText(VERSION_PANE, &layout);
    if (version == NULL) {
        return 0;
    }
    ShowVersion(layout);
    return GetShownAlpha(version);
}

bool BsLeafTitle::IsWaiting()
{
    ::ssys::ma::lyt::Layout* layout;
    const nw::lyt::Pane* text = FindText(WAIT_PANE, &layout);
    return text != NULL && GetShownAlpha(text) == ALPHA_FULL && text->m_Scale.x >= WAIT_SCALE_MIN;
}

void BsLeafTitle::WarnOfPlugin()
{
    using applet::ErrEulaMgr;
    u8& isKnown = settings::g_MenuSettings.isPluginKnown;
    const bool isLoaded = game::IsPluginLoaded();
    if (isLoaded == (isKnown != 0)) {
        return;
    }
    if (isLoaded) {
        if (!ErrEulaMgr::Request(0, false)) {
            return;
        }
        ErrEulaMgr::Parameter& parameter = ErrEulaMgr::s_pInstance->m_Parameter;
        parameter.type = ErrEulaMgr::Parameter::TYPE_TEXT;
        script::WordPtr text(parameter.text, ErrEulaMgr::TEXT_LENGTH);
        ReadText(&text, MESSAGE_FILE, LABEL_PLUGIN);
    }
    isKnown = isLoaded;
    settings::SaveChanges();
}
} // namespace menu
} // namespace leaf
