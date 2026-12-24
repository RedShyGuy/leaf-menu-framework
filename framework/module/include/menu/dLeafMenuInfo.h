#pragma once

#include "types.h"
#include "game/dLayoutFile.h"
#include "menu/dLeafMenuParagraph.h"
#include "menu/dLeafMenuTicker.h"
#include "Other/dLayout.h"

namespace leaf {
namespace menu {
// The help of an entry: the large bubble in which the game asks and tells important things, over the upper screen. The
// layout is ours (assets/Layout/leaf_info.json).
class LeafMenuInfo
{
public:
    LeafMenuInfo();

    // call it until it is no longer loading
    game::LayoutFile::State Read();
    // false: something is missing
    bool Build();
    // (game::LayoutFile)
    bool FreeTextureArchives() { return m_File.FreeTextureArchives(); }
    void Setup();

    void Show(const char* nameFile, const char* nameLabel, const char* textFile, const char* textLabel);
    void Hide();
    void Update();
    void Draw();

private:
    void SetFrame(s32 frame);

    // (the layout needs the file until its end)
    game::LayoutFile m_File;
    ::Layout m_Layout;
    LeafMenuSized<LeafMenuTicker, 30> m_Name;
    LeafMenuSized<LeafMenuParagraph, 170> m_Text;
    nw::lyt::Pane* m_pWindow;
    s32 m_Frame; // 0: away, pane::POP_FRAMES: in place
    bool m_IsShown;
};
} // namespace menu
} // namespace leaf
