#pragma once

#include "types.h"
#include "game/dLayoutFile.h"
#include "leaf/dCatalog.h"
#include "menu/dLeafMenuDrawings.h"
#include "nw/lyt/lyt_Types.h"
#include "Other/dLayout.h"

namespace nw::lyt {
class Pane;
} // namespace nw::lyt

namespace leaf {
namespace menu {
// The pictures of a catalog (leaf/dCatalog.h) in the panes of a layout: textures of an archive of the game, and pictures the
// project draws (LeafMenuDrawings). Until a drawn one is ready its place is empty.
class LeafMenuPictures
{
public:
    // where a picture is shown
    struct Place
    {
        nw::lyt::Pane* pane;
        nw::lyt::Pane* small; // (in the corner)
        s32 drawing;          // CatalogPicture::NOT_DRAWN: none
        bool isWaiting;       // the drawing is not ready
    };

    // places: those to be drawn first come first
    LeafMenuPictures(Place* places, s32 placeNum);

    // the archive with the textures and the drawings of the entry of a catalog; call it until it is no longer loading
    game::LayoutFile::State Read(const Entry& entry);
    void SetPlace(s32 place, nw::lyt::Pane* pane, nw::lyt::Pane* small);
    void Show(s32 place, const CatalogPicture& picture);
    void Hide(s32 place);
    // goes on with the drawings that are missing, in every frame; true: a place has got its picture
    bool Update();

private:
    // false: there is no such texture
    bool ShowTexture(nw::lyt::Pane* pane, const char* file);
    // false: it is not ready
    bool ShowDrawing(const Place& place);
    // the drawing of the first place that waits (NOT_DRAWN: none)
    s32 GetWanted() const;

    game::LayoutFile m_File;
    LeafMenuDrawings m_Drawings;
    Place* m_pPlaces;
    s32 m_PlaceNum;
};
} // namespace menu
} // namespace leaf
