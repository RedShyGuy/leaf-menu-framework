#pragma once

#include "types.h"
#include "game/dLayoutFile.h"
#include "menu/dLeafMenuText.h"
#include "Other/dBase.h"
#include "Other/dLayout.h"

namespace leaf {
namespace menu {
// The name and the version of the project on the title screen, beside the version of the game: so the player sees that the menu
// is installed. It is a child of the title screen, so it ends with it, and it is as visible as the text of the game. When
// that is there, it also tells the player once that another plugin is loaded.
class BsLeafTitle : public ::Base
{
public:
    BsLeafTitle();
    virtual ~BsLeafTitle();

    virtual oml::framework::Result Initialize();
    virtual oml::framework::Result Calc();
    virtual oml::framework::Result Draw();

    // makes it when the title screen is there
    static void Update();
    // the title screen is shown completely and waits for the player
    static bool IsShown() { return s_pInstance != NULL && s_pInstance->m_IsWaiting; }

private:
    static const u32 NAME_LENGTH = 32;
    static const u8 ALPHA_FULL = 0xFF;

    // the name of the project and its version
    void SetName();
    // a text of the title screen on the lower screen (NULL: not there) and its layout
    static nw::lyt::Pane* FindText(const char* name, ::ssys::ma::lyt::Layout** layout);
    // the alpha of the version of the game (0: it is not shown)
    static u8 GetVersionAlpha();
    // the text that asks for a button is there (it comes last: the background and the logo have faded in)
    static bool IsWaiting();
    void WarnOfPlugin();

    // (the layout needs the file until its end)
    game::LayoutFile m_File;
    ::Layout m_Layout;
    LeafMenuSized<LeafMenuLabel, NAME_LENGTH> m_Name;
    u8 m_Alpha;
    bool m_IsReady;
    bool m_IsWaiting;

    static BsLeafTitle* s_pInstance; // (NULL: none)
};
} // namespace menu
} // namespace leaf
