#include "menu/dLeafMenuPictures.h"

#include "nn/gx/gx_Api.h"
#include "nw/lyt/lyt_Material.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TexMap.h"
#include "Other/dPaneVisible.h"
#include "sead/seadFixedSafeString.h"

namespace leaf {
namespace menu {
namespace {
const char* const NO_TEXTURE_ARCHIVES[game::LayoutFile::TEXTURE_ARCHIVE_MAX] = {};
const s32 SIZE = Catalog::PICTURE_SIZE;
const u8 TEX_FORMAT_RGB5A1 = 7;

void SetTexture(nw::lyt::Pane* pane, const nw::lyt::TextureInfo& texture)
{
    nw::lyt::Material* material = pane->GetMaterial(0);
    material->GetTexMapAry()->Set(texture);
    material->SetCacheDirty();
}
} // namespace

LeafMenuPictures::LeafMenuPictures(Place* places, s32 placeNum) : m_pPlaces(places), m_PlaceNum(placeNum) {}

game::LayoutFile::State LeafMenuPictures::Read(const Entry& entry)
{
    const char* file = entry.catalog->file;
    const game::LayoutFile::State state =
        file != NULL ? m_File.Read(file, NO_TEXTURE_ARCHIVES) : game::LayoutFile::STATE_READY;
    if (state == game::LayoutFile::STATE_READY) {
        m_Drawings.Open(entry);
    }
    return state;
}

void LeafMenuPictures::SetPlace(s32 place, nw::lyt::Pane* pane, nw::lyt::Pane* small)
{
    m_pPlaces[place].pane = pane;
    m_pPlaces[place].small = small;
    Hide(place);
}

void LeafMenuPictures::Hide(s32 index)
{
    Place& place = m_pPlaces[index];
    place.drawing = CatalogPicture::NOT_DRAWN;
    place.isWaiting = false;
    SetFlagVisible(place.pane, false);
    SetFlagVisible(place.small, false);
}

void LeafMenuPictures::Show(s32 index, const CatalogPicture& picture)
{
    Hide(index);
    Place& place = m_pPlaces[index];
    if (picture.small != NULL) {
        SetFlagVisible(place.small, ShowTexture(place.small, picture.small));
    }
    if (picture.file != NULL) {
        SetFlagVisible(place.pane, ShowTexture(place.pane, picture.file));
    } else if (picture.drawing != CatalogPicture::NOT_DRAWN) {
        place.drawing = picture.drawing;
        place.isWaiting = !ShowDrawing(place);
    }
}

bool LeafMenuPictures::ShowTexture(nw::lyt::Pane* pane, const char* file)
{
    sead::FixedSafeString<32> name;
    name.format("%s.bclim", file);
    const nw::lyt::TextureInfo texture = m_File.GetOwnTexture(name.getCString());
    if (texture.physicalAddress == 0) {
        return false;
    }
    SetTexture(pane, texture);
    return true;
}

bool LeafMenuPictures::ShowDrawing(const Place& place)
{
    const void* data = m_Drawings.GetTexture(place.drawing);
    if (data == NULL) {
        return false;
    }
    nw::lyt::TextureInfo texture;
    texture.physicalAddress = nngxGetPhysicalAddr(reinterpret_cast<uptr>(data));
    texture.size = nw::lyt::TexSize(SIZE, SIZE);
    texture.realSize = texture.size;
    texture.format = TEX_FORMAT_RGB5A1;
    SetTexture(place.pane, texture);
    SetFlagVisible(place.pane, true);
    return true;
}

s32 LeafMenuPictures::GetWanted() const
{
    for (s32 i = 0; i < m_PlaceNum; i++) {
        if (m_pPlaces[i].isWaiting) {
            return m_pPlaces[i].drawing;
        }
    }
    return CatalogPicture::NOT_DRAWN;
}

bool LeafMenuPictures::Update()
{
    const s32 drawing = m_Drawings.Update(GetWanted());
    if (drawing == CatalogPicture::NOT_DRAWN) {
        return false;
    }
    bool isShown = false;
    for (s32 i = 0; i < m_PlaceNum; i++) {
        Place& place = m_pPlaces[i];
        if (place.isWaiting && place.drawing == drawing) {
            place.isWaiting = !ShowDrawing(place);
            isShown = true;
        }
    }
    return isShown;
}
} // namespace menu
} // namespace leaf
