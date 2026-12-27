#pragma once

#include "types.h"
#include "game/dLayoutFile.h"
#include "leaf/dEntry.h"
#include "menu/dLeafMenuText.h"
#include "Other/dLayout.h"
#include "script/dRenderRubySet.h"

namespace leaf {
namespace menu {
// Somebody of the game talks on the upper screen (leaf::Say): the talk window of the game with its own layout file. The text
// comes letter by letter with the voice of the speaker, as in the game (script::TalkSeq). BsLeafMenu makes it for the first
// talk, has the buttons and keeps it until the menu ends.
class LeafMenuTalk
{
public:
    enum State
    {
        STATE_LOADING,
        STATE_READY,
        STATE_ERROR, // no text, no layout or no memory
    };

    LeafMenuTalk();

    // the first page (seen as soon as the state is STATE_READY)
    void Open(const Talk& talk);
    void Close();
    // call it in every frame
    void Update();
    void Draw();

    State GetState() const { return m_PageNum > 0 ? m_State : STATE_ERROR; }
    bool IsLastPage() const { return m_Page + 1 >= m_PageNum; }
    void NextPage();
    // letters of the page are still missing
    bool IsWriting() const { return *m_pWritten != 0 || m_pReading < m_pReadingEnd; }
    // all of them at once
    void FinishPage();

private:
    // (the longest one we use has 1500 with the tags, in 16 pages)
    static const u32 TEXT_LENGTH = 2400;
    static const s32 PAGE_MAX = 40;
    static const s32 PAUSE_MAX = 80;

    // the text waits before this letter
    struct Pause
    {
        const char16* text;
        s32 frames;
    };

    // the messages of the talk into m_Text; false: something is missing
    bool ReadText(const Talk& talk);
    // the marks of the pauses from m_Text into m_Pauses; the new length
    u32 TakePauses();
    void SplitPages(u32 length);
    void Load();
    // the text boxes; false: no memory
    bool Setup();
    void ShowPage();
    // the letters of this frame
    void Write();
    void WriteLetter();
    // the page up to m_pWritten
    void ShowWritten();
    void Speak(char16 letter, char16 next);
    void SetFrame(s32 frame);

    // (the layout needs the file until its end)
    game::LayoutFile m_File;
    ::Layout m_Layout;
    LeafMenuSized<LeafMenuLabel, 20> m_Name;
    script::RenderRubySet m_Render;
    nw::lyt::Size m_FontSize;
    const Talk* m_pTalk;
    State m_State;
    s32 m_Page;
    s32 m_PageNum;
    s32 m_Frame; // 0: away, pane::POP_FRAMES: in place
    bool m_IsShown;
    u8 m_Voice; // 0: none
    bool m_IsDots; // the full stop before was one of several
    char16* m_pWritten; // behind the last letter that is shown
    const char16* m_pReading; // what is still to be said of a Japanese word that is shown already
    const char16* m_pReadingEnd;
    f32 m_LetterTime; // the letters that are due
    s32 m_PauseFrames;
    s32 m_PauseIndex; // the next one
    s32 m_PauseNum;
    Pause m_Pauses[PAUSE_MAX];
    char16* m_pPages[PAGE_MAX];
    char16 m_Text[TEXT_LENGTH];
};
} // namespace menu
} // namespace leaf
