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

private:
    static const u32 NAME_LENGTH = 32;

    // the name of the project and its version
    void SetName();
    // the alpha of the version of the game (0: it is not shown)
    static u8 GetVersionAlpha();
    void WarnOfPlugin();

    // (the layout needs the file until its end)
    game::LayoutFile m_File;
    ::Layout m_Layout;
    LeafMenuSized<LeafMenuLabel, NAME_LENGTH> m_Name;
    u8 m_Alpha;
    bool m_IsReady;

    static BsLeafTitle* s_pInstance; // (NULL: none)
};
} // namespace menu
} // namespace leaf
