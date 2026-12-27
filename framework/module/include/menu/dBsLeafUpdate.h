#pragma once

#include "types.h"
#include "Button/dButtonActionControl.h"
#include "game/dLayoutFile.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuCursor.h"
#include "menu/dLeafMenuDialog.h"
#include "menu/dLeafMenuText.h"
#include "Other/dLayout.h"
#include "Other/dMenuBase.h"

namespace leaf {
namespace menu {
// The bubble on the title screen for an update of the project (update/dUpdate.h): it asks, shows how far the download is, and
// tells how it went. BsLeafMenuMgr makes it when there is a new version. The title screen is paused until it is away, so no
// button starts the game meanwhile.
class BsLeafUpdate : public ::MenuBase
{
public:
    BsLeafUpdate();
    virtual ~BsLeafUpdate();

    virtual oml::framework::Result Initialize();
    virtual oml::framework::Result Finalize();
    virtual oml::framework::Result Calc();
    virtual oml::framework::Result Draw();

    static BsLeafUpdate* s_pInstance; // the open window (NULL: none)

private:
    enum Page
    {
        PAGE_QUESTION,
        PAGE_PROGRESS,
        PAGE_DONE,
        PAGE_FAILED,
        PAGE_NUM,
        PAGE_NONE = PAGE_NUM,
    };
    struct PageLook;

    // the page for the state of the update
    static Page GetPage();
    void SetupButtons();
    void OpenPage(Page page);
    void UpdatePage();
    void Decide(LeafMenuDialog::Button button);
    void ShowProgress();

    static const PageLook PAGES[PAGE_NUM];

    // (the layout needs the file until its end)
    game::LayoutFile m_File;
    ::Layout m_Layout;
    ButtonActionControl m_Control;
    LeafMenuButton m_Buttons[LeafMenuDialog::BUTTON_NUM];
    LeafMenuCursor m_Cursor;
    LeafMenuDialog m_Dialog;
    LeafMenuSized<LeafMenuLabel, 40> m_Note;
    LeafMenuSized<LeafMenuLabel, 6> m_Percent;
    Page m_Page; // that is open (PAGE_NONE: none)
    s32 m_ShownPercent;
    bool m_IsClosing; // the page goes away
    bool m_IsCancelled; // only the end can still come
    bool m_IsRestarting;
};
} // namespace menu
} // namespace leaf
