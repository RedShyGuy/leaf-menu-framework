#pragma once

#include "types.h"
#include "Other/dMenuBase.h"
#include "Sound/dSoundLabel.h"
#include "oml/framework/dProcess.h"
#include "script/dITalkRecept.h"
#include "script/dWordCPtr.h"
#include "ssys/ma/lyt/dArcResAccReader.h"
#include "state/dMode.h"

class ComButton1Lyt;
class ComButton2Lyt;
class ComButton3Lyt;

namespace gui {
class ButtonEx2;
class CellPhoneKeySet;
class GridKeySet;
class KanaKeySet;
class KeySet;
class QwertyKeySet;
class RadioButton;
class RepeatButton;
class TextArea;
class TextAreaEx;
} // namespace gui

namespace lyt {
class AnmObject;
class Object;
class TextArea;
} // namespace lyt

namespace sead {
class Heap;
} // namespace sead

// The software keyboard menu: the text area of the keyboard kind (sys::g_KeyboardKind: 0 chat, 1 comment, 2 birthday,
// 3 friend, 4..14/17/18 titles, 15 bulletin board, 16 letter) with the widget that edits it, one of four key sets
// (Layout/Swkbd/swkbd_qwerty, _kana, _grid, _cell; the selection buttons char_type_00..03), the buttons of the bottom
// bar (ComButton1/2/3Lyt after the number of buttons of sys::g_KeyboardParam), the melody player of the town tune
// keyboard and the UGC check of the text.
class BsSkb : public ::MenuBase, public ::script::ITalkRecept, public ::state::Mode<BsSkb>
{
public:
    BsSkb();
    ~BsSkb();
    oml::framework::Result Initialize();
    oml::framework::Result Finalize();
    oml::framework::Result Calc();
    oml::framework::Result Draw();
    void OnClose();
    // the open keyboard (NULL: none; read by the menus before they open one)
    static BsSkb* s_pInstance;

    sead::Heap* m_pHeap;                                // 0x0C8 the heap of the layout allocator
    ssys::ma::lyt::ArcResAccReader m_Reader;            // 0x0CC the archive of the text area (key16/board/ltr/cmn_title_win)
    ssys::ma::lyt::ArcResAccReader m_CommonReader;      // 0x314 Layout/Swkbd/swkbd_common.arc
    lyt::Object* m_pBg;                                 // 0x55C BG.bclyt
    lyt::AnmObject* m_pBgInAnim;                        // 0x560
    lyt::AnmObject* m_pBgOutAnim;                       // 0x564
    lyt::TextArea* m_pTextArea;                         // 0x568
    gui::TextArea* m_pTextWidget;                       // 0x56C (not for the board and the letter)
    lyt::AnmObject* m_pTextInAnim;                      // 0x570
    lyt::AnmObject* m_pTextOutAnim;                     // 0x574
    lyt::AnmObject* m_pMelodyInAnim;                    // 0x578 mld_ply_in
    lyt::AnmObject* m_pMelodyOutAnim;                   // 0x57C mld_ply_out
    lyt::AnmObject* m_pTitleMsgPosAnim;                 // 0x580 cmn_title_win_msg_pos (titles)
    lyt::AnmObject* m_pTitleIconAnim;                   // 0x584 cmn_title_win_Pattern_chara_icon (titles)
    ComButton1Lyt* m_pButton1;                          // 0x588 the bottom bar with one, two or three buttons
    ComButton2Lyt* m_pButton2;                          // 0x58C
    ComButton3Lyt* m_pButton3;                          // 0x590
    lyt::Object* m_pArrow;                              // 0x594 Key_arrow (board and letter: the scroll arrows)
    gui::TextAreaEx* m_pPageWidget;                     // 0x598 the widget of the board or the letter
    ssys::ma::lyt::ArcResAccReader m_KeyReader;         // 0x59C the archive of the current key set
    ssys::ma::lyt::ArcResAccReader m_Readers[4];        // 0x7E4 (only made and destroyed)
    s32 m_KeySetKind;                                   // 0x1104 KeySetKind
    s32 m_RequestedKeySet;                              // 0x1108 the key set to load (KEY_SET_NONE: none)
    lyt::Object* m_pKeySetSelect;                       // 0x110C KeytopModeSelect.bclyt
    lyt::Object* m_pGridArrow;                          // 0x1110 LncArw_00.bclyt (the page arrows of the grid)
    lyt::Object* m_pMelody;                             // 0x1114 mld_ply.bclyt
    lyt::AnmObject* m_pGridArrowAnims[2];               // 0x1118 LncArw_00_Appear
    gui::RadioButton* m_pKeySetButtons[4];              // 0x1120 char_type_00..03
    u32 m_Unknown0x1130;                                // 0x1130
    gui::ButtonEx2* m_pMelodyButton;                    // 0x1134
    gui::RepeatButton* m_pGridArrowButtons[2];          // 0x1138 the page arrows of the grid
    gui::KeySet* m_pKeySet;                             // 0x1140 the current key set
    bool m_IsLabel16;                                   // 0x1144 the label of the key set is 1 or 6
    bool m_IsLabel27;                                   // 0x1145 the label of the key set is 2 or 7
    bool m_IsShifted;                                   // 0x1146 (grid: the label is a shifted one)
    bool m_IsKeySetLoading;                             // 0x1147
    bool m_IsResultUsed;                                // 0x1148 the button chosen goes to BsMenuMgr::s_Result
    bool m_IsMelodyPlaying;                             // 0x1149 the melody button was pressed
    bool m_IsMelodyStarted;                             // 0x114A the melody has played a note
    s32 m_GridPageNum;                                  // 0x114C the pages of the grid with characters
    s32 m_GridPages[10];                                // 0x1150
    s32 m_CellPhonePageNum;                             // 0x1178
    s32 m_CellPhonePages[10];                           // 0x117C
    const s32* m_pPages;                                // 0x11A4 the pages of the key set (grid or cellphone)
    u32 m_Unknown0x11A8;                                // 0x11A8
    s32 m_Unknown0x11AC;                                // 0x11AC
    bool m_HasTextAnim;                                 // 0x11B0 the text area has in/out animations of its own
    bool m_IsTextAcceptable;                            // 0x11B1 the last state of sys::IsTextAcceptable (the ok button)
    SeID m_OkSe;                                        // 0x11B4 the sound of the ok button
    SeID m_CancelSe;                                    // 0x11B8
    s32 m_Unknown0x11BC;                                // 0x11BC
    s32 m_PageIndex;                                    // 0x11C0 the page of the key set (KeyboardSetting)
    bool m_IsSettingInitialized;                        // 0x11C4
    bool m_Unknown0x11C5;                               // 0x11C5 the keyboard closes
    alignas(4) u8 m_TextCheck[0x10];                         // 0x11C8 the UGC check of the text, lyt::TextCheck
    script::WordCPtr m_CheckText;                       // 0x11D8
    s32 m_Result;                                       // 0x11E4 the result of the keyboard (sys::SetFinished)
    s32 m_ErrorLabel;                                   // 0x11E8 the label of the error dialog
    u8 m_Melody[0x10];                               // 0x11EC the town tune that is played, SoundMelody
    gui::QwertyKeySet* m_pQwerty;                       // 0x11FC
    gui::KanaKeySet* m_pKana;                           // 0x1200
    gui::GridKeySet* m_pGrid;                           // 0x1204
    gui::CellPhoneKeySet* m_pCellPhone;                 // 0x1208
    bool m_IsInputEnabled;                              // 0x120C
    s8 m_IsWriting;                                     // 0x120D the text area is being written (lyt::TextArea +0x738)
    bool m_IsRandomMatch;                               // 0x120E
    s32 m_InitStep;                                     // 0x1210 the step of Initialize
    u32 m_Unknown0x1214;                                // 0x1214
    u32 m_Unknown0x1218[2];                             // 0x1218
    f32 m_Unknown0x1220;                                // 0x1220
    u32 m_Unknown0x1224;                                // 0x1224
};
ASSERT_SIZE(BsSkb, 0x1228);
