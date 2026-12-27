#pragma once

#include "types.h"
#include "leaf/dCatalog.h"
#include "menu/dBsLeafSquare.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuFavorites.h"
#include "menu/dLeafMenuPictures.h"
#include "menu/dLeafMenuText.h"

namespace leaf {
namespace menu {
// The window for building with the things of a catalog (CatalogBuilder): the square puts things there, takes them away or copies
// them. The picture of the thing opens the catalog to pick another one. The thing, the size and the place stay for the next
// window. Replacing is off again when everything was closed.
class BsLeafBuilder : public BsLeafSquare
{
public:
    BsLeafBuilder();
    virtual ~BsLeafBuilder();

    // the entry of the catalog for the next windows, and the thing they start with (CATALOG_GAP: the last one)
    static void SetEntry(const Entry& entry, u16 item);
    static void SetReplacing(bool isReplacing) { s_IsReplacing = isReplacing; }
    static Result GetResult() { return s_Result; }

    static BsLeafBuilder* s_pInstance; // the open window (NULL: none)

private:
    // (assets/Layout/leaf_build.json)
    enum ButtonIndex
    {
        BUTTON_NEXT = BUTTON_SHARED_NUM,
        BUTTON_PLACE,
        BUTTON_COPY,
        BUTTON_REMOVE,
        BUTTON_REPLACE,
        BUTTON_ITEM, // (closes the window)
        BUTTON_DIALOG,
        BUTTON_NUM = BUTTON_DIALOG + LeafMenuDialog::BUTTON_NUM,
    };
    static const s32 KEY_NUM = 4;

    virtual game::LayoutFile::State ReadFiles();
    virtual void SetupWindow();
    virtual bool UpdatePictures();
    virtual void SetupWindowButtons();
    virtual void Decide(s32 button);
    virtual void Repeat(s32 button);
    virtual void BeginPlace();
    virtual void EndPlace();
    virtual void UpdatePlace();
    virtual bool MovePlace(s32 x, s32 z);

    const CatalogBuilder& GetBuilder() const { return *s_pEntry->catalog->builder; }
    // the thing at the start, if none was selected yet
    u16 GetFirstItem() const;

    void ShowItem(u16 item);
    void ShowReplacing(bool isReplacing);
    // (true: something has changed)
    bool Place();
    bool Remove();
    void Copy();
    void OpenNextFavorite();

    LeafMenuPictures::Place m_PicturePlace;
    LeafMenuPictures m_Pictures;
    LeafMenuButton m_Buttons[BUTTON_NUM];
    LeafMenuFavorites m_Favorites;
    LeafMenuSized<LeafMenuLabel, 32> m_Name;
    LeafMenuSized<LeafMenuLabel, 24> m_Labels[KEY_NUM];
    LeafMenuSized<LeafMenuLabel, 1> m_Keys[KEY_NUM];
    LeafMenuSized<LeafMenuLabel, 24> m_Replace;
    LeafMenuSized<LeafMenuLabel, 6> m_Switch;

    static const Entry* s_pEntry;
    static u16 s_Item;
    static s32 s_SizeIndex;
    static bool s_IsReplacing;
    static Result s_Result;
};
} // namespace menu
} // namespace leaf
