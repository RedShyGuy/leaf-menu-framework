#include "menu/dLeafMenuTalk.h"

#include "dDiagnose.h"
#include "game/dTalkFile.h"
#include "menu/dLeafMenuPane.h"
#include "menu/dLeafMenuTag.h"
#include "Npc/dNpcSpTable.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "Other/dRegion.h"
#include "script/dChip.h"
#include "script/dMsgEngine.h"
#include "script/dTalkSystem.h"
#include "script/dUiMgr.h"
#include "script/dUiSeq.h"
#include "script/dWordCPtr.h"
#include "script/dWordPtr.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"
#include "Sound/dSoundMgr.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/dLayoutMgr.h"
#include "ssys/ma/lyt/lyt_Api.h"

namespace leaf {
namespace menu {
namespace {
// (of the game, with its textures)
const char* const LAYOUT_ARCHIVE = "Layout/msgWin/msg_win.arc";
const char* const LAYOUT_NAME = "msg_win.bclyt";
const char* const TEXTURE_ARCHIVES[game::LayoutFile::TEXTURE_ARCHIVE_MAX] = {NULL};
// the memory of the drawing commands
const u32 CMD_CACHE_SIZE = 0x8000;
// above the clock and the Bells of the game (0x80)
const u8 LAYER = 140;
// the animations of the game move the window; this is where it is completely on the screen
const f32 WINDOW_Y = -54.0f;

const s32 PAGE_LINES = 3;
const f32 LINE_WIDTH = 318.0f; // (the text box has 320, the game breaks a line that is wider)
const u32 PAGE_LENGTH = 120;   // letters with the tags
const u32 RUBY_MAX = 24;
const u32 LETTER_MEMORY = 312; // of a text box, for each letter
const u32 MEMORY_REST = CMD_CACHE_SIZE + 0x6000; // for the layout, the name and what the game needs meanwhile

// What the game leaves to its window becomes letters that no text has, because the words are filled in without these tags.
// The tag 0.4 starts a new page.
const s32 PAGE_TAG_INDEX = 4;
const char16 PAGE_BREAK = '\f';

// The tag 7.0 is a pause (its parameter: twice the frames). These letters are the marks: the number, and nothing.
const s32 PAUSE_TAG_GROUP = 7;
const s32 PAUSE_TAG_INDEX = 0;
const char16 PAUSE_MARK = 0xF600;
const u32 PAUSE_VALUE_MAX = 0xFF;

// the letters per frame: Japanese and Korean, the other languages
const f32 SPEED_SYLLABLES = 0.6666667f;
const f32 SPEED_LETTERS = 1.2f;
const u32 SPEECH_FRAMES = 2;
const s32 SPEECH_LEVEL = 100;
// a full stop, and one of several
const u16 SPEECH_STOP = 165;
const u16 SPEECH_DOT = 158;
const char16 HIRAGANA_HA = 0x306F;
const char16 HIRAGANA_WA = 0x308F;

const char* const NPC_NAME_FILE = "STR_SPNpc_name";

bool IsSame(const char* a, const char* b)
{
    while (*a != 0 && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

bool IsPauseMark(char16 letter)
{
    return letter >= PAUSE_MARK && letter <= PAUSE_MARK + PAUSE_VALUE_MAX;
}

bool IsSyllableRegion()
{
    const u32 region = GetRegionIndex();
    return region == REGION_INDEX_JAPAN || region == REGION_INDEX_KOREA;
}

// "は" is said as "わ" when it is a particle: the game looks for one of these letters behind it
bool IsParticleEnd(char16 letter)
{
    static const char16 ENDS[] = {',', 0xB7, 0x30FB, '?', 0xFF1F, '!', 0xFF01, 0x3001, 0x3002, ' ', 0x3000, '.', '\n', 0};
    for (char16 end : ENDS) {
        if (letter == end) {
            return true;
        }
    }
    return false;
}

// (0: none)
u8 FindVoice(const Talk& talk)
{
    if (!IsSame(talk.nameFile, NPC_NAME_FILE) || g_NpcSpTable.entries == NULL) {
        return 0;
    }
    u32 name = 0;
    for (const char* digit = talk.nameLabel; *digit != 0; digit++) {
        name = name * 10 + (*digit - '0');
    }
    for (u32 i = 0; i < NpcSpTable::ENTRY_NUM; i++) {
        const NpcSpTable::Entry& entry = g_NpcSpTable.entries[i];
        if (entry.name == name && entry.voice != 0) {
            return entry.voice;
        }
    }
    return 0;
}

void MarkTags(char16* text)
{
    while (*text != 0) {
        char16* next = const_cast<char16*>(tag::Next(text));
        if (tag::IsTag(text)) {
            const char16* begin = text;
            const script::Tag tag = script::Tag::GetTag(&begin);
            if (tag.group == 0 && tag.index == PAGE_TAG_INDEX) {
                while (text < next) {
                    *text++ = PAGE_BREAK;
                }
            } else if (tag.group == PAUSE_TAG_GROUP && tag.index == PAUSE_TAG_INDEX) {
                const char16 value = tag.args[0] <= PAUSE_VALUE_MAX ? tag.args[0] : 0;
                *text++ = PAUSE_MARK + value;
                while (text < next) {
                    *text++ = PAUSE_MARK;
                }
            }
        }
        text = next;
    }
}

bool IsSpace(char16 letter)
{
    return letter == ' ' || letter == '\n' || letter == PAGE_BREAK;
}
} // namespace

LeafMenuTalk::LeafMenuTalk()
    : m_Render(PAGE_LENGTH, RUBY_MAX), m_FontSize(0.0f, 0.0f), m_pTalk(NULL), m_State(STATE_LOADING), m_Page(0),
      m_PageNum(0), m_Frame(0), m_IsShown(false), m_Voice(0), m_IsDots(false), m_pWritten(m_Text), m_pReading(NULL),
      m_pReadingEnd(NULL), m_LetterTime(0.0f), m_PauseFrames(0), m_PauseIndex(0), m_PauseNum(0)
{
    m_Text[0] = 0;
}

void LeafMenuTalk::Open(const Talk& talk)
{
    m_pTalk = &talk;
    m_Page = 0;
    m_PageNum = 0;
    if (m_State == STATE_ERROR) {
        return;
    }
    if (!ReadText(talk)) {
        // (another talk can still work)
        Diagnose(DIAGNOSE_MESSAGE);
        return;
    }
    m_Voice = FindVoice(talk);
    if (m_Voice != 0) {
        // (each talk of the game sets its own)
        const sead::CheckedArray<u8, 4> voices = {{m_Voice, 0, 0, 0}};
        SoundMgr::SSetSpeechVoices(voices);
        SoundMgr::SSetSpeechCharFrames(SPEECH_FRAMES);
        SoundMgr::SSetSpeechMood(0);
    }
    if (m_State == STATE_READY) {
        ShowPage();
    }
}

void LeafMenuTalk::Close()
{
    if (m_IsShown) {
        SoundMgr::PlaySound(SE_SYS_WIN_TEXT_CLOSE);
    }
    m_IsShown = false;
}

void LeafMenuTalk::Update()
{
    if (m_State == STATE_LOADING && m_PageNum > 0) {
        // (the heap of the menus, as BsMenuMgr::UpdateRequest)
        sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
        Load();
        if (m_State == STATE_READY) {
            ShowPage();
        }
    }
    const s32 frame = m_IsShown ? pane::POP_FRAMES : 0;
    if (m_State == STATE_READY) {
        if (m_Frame != frame) {
            SetFrame(m_Frame < frame ? m_Frame + 1 : m_Frame - 1);
        } else if (m_IsShown && IsWriting()) {
            Write();
        }
        if (m_Frame > 0 && m_Layout.m_IsAnimationChanged) {
            m_Layout.Animate();
        }
    }
}

void LeafMenuTalk::Draw()
{
    if (m_Frame > 0) {
        ssys::ma::lyt::LayoutMgr::Get()->Register(&m_Layout, false);
    }
}

void LeafMenuTalk::NextPage()
{
    if (!IsLastPage()) {
        m_Page++;
        ShowPage();
    }
}

void LeafMenuTalk::FinishPage()
{
    m_pWritten += tag::GetLength(m_pWritten);
    m_pReading = m_pReadingEnd;
    ShowWritten();
}

bool LeafMenuTalk::ReadText(const Talk& talk)
{
    game::TalkFile file;
    if (!file.Load(talk.file, sead::HeapMgr::s_pInstance->getCurrentHeap())) {
        return false;
    }
    u32 length = 0;
    for (s32 i = 0; i < talk.labelNum; i++) {
        char16* message = file.FindText(talk.labels[i]);
        // (room for the page break)
        if (message == NULL || length + 2 >= TEXT_LENGTH) {
            return false;
        }
        MarkTags(message);
        script::WordPtr word(m_Text + length, TEXT_LENGTH - length - 1);
        script::UiMgr* uiMgr = script::UiMgr::s_pInstance;
        // (without a recept the words for a man or a woman are those of the player)
        uiMgr->Begin(NULL);
        const script::WordCPtr source(message, tag::GetLength(message) + 1);
        const bool isRead = uiMgr->m_System.m_pSeq->Run(&word, &source, 0);
        uiMgr->End();
        if (!isRead) {
            return false;
        }
        length += tag::GetLength(m_Text + length);
        m_Text[length++] = PAGE_BREAK;
    }
    m_Text[length] = 0;
    SplitPages(TakePauses());
    return m_PageNum > 0;
}

u32 LeafMenuTalk::TakePauses()
{
    m_PauseNum = 0;
    char16* target = m_Text;
    const char16* source = m_Text;
    while (*source != 0) {
        if (IsPauseMark(*source)) {
            const s32 frames = (*source++ - PAUSE_MARK) / 2;
            if (frames > 0 && m_PauseNum < PAUSE_MAX) {
                m_Pauses[m_PauseNum].text = target;
                m_Pauses[m_PauseNum].frames = frames;
                m_PauseNum++;
            }
            continue;
        }
        const char16* next = tag::Next(source);
        while (source < next) {
            *target++ = *source++;
        }
    }
    *target = 0;
    return target - m_Text;
}

void LeafMenuTalk::SplitPages(u32 length)
{
    char16* text = m_Text;
    const char16* textEnd = m_Text + length;
    while (text < textEnd && m_PageNum < PAGE_MAX) {
        while (text < textEnd && IsSpace(*text)) {
            text++;
        }
        if (text >= textEnd) {
            break;
        }
        m_pPages[m_PageNum++] = text;
        s32 lineNum = 1;
        while (*text != PAGE_BREAK && (*text != '\n' || lineNum < PAGE_LINES)) {
            lineNum += *text == '\n' ? 1 : 0;
            text = const_cast<char16*>(tag::Next(text));
        }
        *text++ = 0;
    }
}

void LeafMenuTalk::Load()
{
    const game::LayoutFile::State state = m_File.Read(LAYOUT_ARCHIVE, TEXTURE_ARCHIVES);
    if (state == game::LayoutFile::STATE_LOADING) {
        return;
    }
    if (state == game::LayoutFile::STATE_ERROR || !Setup()) {
        Diagnose(DIAGNOSE_LAYOUT);
        m_State = STATE_ERROR;
        return;
    }
    m_State = STATE_READY;
}

bool LeafMenuTalk::Setup()
{
    // The game does not check this memory. The shadow of the text has a text box of its own: it is only there when it fits.
    const bool isRuby = IsRubyRegion();
    const u32 textMemory = PAGE_LENGTH * LETTER_MEMORY * (isRuby ? 2 : 1);
    const u32 freeMemory = ssys::ma::lyt::GetAllocator()->m_pHeap->getFreeSize();
    if (freeMemory < MEMORY_REST + textMemory) {
        return false;
    }
    const bool hasShadow = freeMemory >= MEMORY_REST + 2 * textMemory;
    m_Layout.m_pArcReader = m_File.GetReader();
    if (!m_Layout.Build(LAYOUT_NAME, NULL, CMD_CACHE_SIZE)) {
        return false;
    }
    m_Layout.m_Layer = LAYER;
    const char* const hidden[] = {"N_hard", "T_msg_00_W", "S_msg_00_W"};
    for (const char* name : hidden) {
        pane::SetVisible(m_Layout, name, false);
    }
    pane::SetVisible(m_Layout, "S_msg_00", hasShadow);
    pane::SetVisible(m_Layout, "RS_msg_00", hasShadow && isRuby);
    pane::SetVisible(m_Layout, "RT_msg_00", isRuby);
    m_Layout.FindPane("N_win_msg_00")->SetTranslate(nn::math::VEC3(0.0f, WINDOW_Y, 0.0f));
    m_Name.Setup(m_Layout.FindTextBox("T_nam_00"));
    m_Render.SetTextBoxes(m_Layout.FindTextBox("T_msg_00"), isRuby ? m_Layout.FindTextBox("RT_msg_00") : NULL,
                          hasShadow ? m_Layout.FindTextBox("S_msg_00") : NULL,
                          hasShadow && isRuby ? m_Layout.FindTextBox("RS_msg_00") : NULL);
    m_FontSize = m_Render.m_pText->m_FontSize;
    SetFrame(0);
    return true;
}

void LeafMenuTalk::ShowPage()
{
    if (!m_IsShown) {
        SoundMgr::PlaySound(SE_SYS_WIN_TEXT_OPEN);
    }
    m_Name.Set(m_pTalk->nameFile, m_pTalk->nameLabel);
    // (names of wide letters can make a line too long for the window)
    const char16* text = m_pPages[m_Page];
    const char16* end = text + tag::GetLength(text);
    m_Render.m_pText->SetFontSize(m_FontSize);
    const f32 width = script::Chip::MeasureWidth(m_Render.m_pText, &text, &end);
    const f32 scale = width > LINE_WIDTH ? LINE_WIDTH / width : 1.0f;
    const nw::lyt::Size fontSize(m_FontSize.width * scale, m_FontSize.height);
    m_Render.m_pText->SetFontSize(fontSize);
    if (m_Render.m_pText2 != NULL) {
        m_Render.m_pText2->SetFontSize(fontSize);
    }
    m_pWritten = m_pPages[m_Page];
    m_pReading = m_pReadingEnd;
    m_IsDots = false;
    m_LetterTime = 0.0f;
    m_PauseFrames = 0;
    m_PauseIndex = 0;
    while (m_PauseIndex < m_PauseNum && m_Pauses[m_PauseIndex].text < m_pWritten) {
        m_PauseIndex++;
    }
    ShowWritten();
    m_IsShown = true;
}

void LeafMenuTalk::Write()
{
    if (m_PauseFrames > 0) {
        m_PauseFrames--;
        return;
    }
    const char16* const written = m_pWritten;
    m_LetterTime += IsSyllableRegion() ? SPEED_SYLLABLES : SPEED_LETTERS;
    while (m_LetterTime >= 1.0f && IsWriting()) {
        const bool isSaid = m_pReading >= m_pReadingEnd;
        if (isSaid && m_PauseIndex < m_PauseNum && m_Pauses[m_PauseIndex].text <= m_pWritten) {
            m_PauseFrames = m_Pauses[m_PauseIndex++].frames;
            m_LetterTime = 0.0f;
            break;
        }
        WriteLetter();
    }
    if (m_pWritten != written || !IsWriting()) {
        ShowWritten();
    }
}

void LeafMenuTalk::WriteLetter()
{
    if (m_pReading < m_pReadingEnd) {
        const char16 letter = *m_pReading++;
        Speak(letter, m_pReading < m_pReadingEnd ? *m_pReading : 0);
        m_LetterTime -= 1.0f;
        return;
    }
    const char16* text = m_pWritten;
    m_pWritten = const_cast<char16*>(tag::Next(text));
    if (!tag::IsTag(text)) {
        Speak(*text, *m_pWritten);
        if (*text != ' ' && *text != 0x3000 && *text != '\n') {
            m_LetterTime -= 1.0f;
        }
        return;
    }
    const script::Tag tag = script::Tag::GetTag(&text);
    if (tag.group == 0 && tag.index == 0) {
        // (a word with its reading: the sizes of both in bytes, then the reading)
        m_pReading = tag.args + 2;
        m_pReadingEnd = m_pReading + tag.args[1] / sizeof(char16);
    }
}

void LeafMenuTalk::ShowWritten()
{
    const char16* page = m_pPages[m_Page];
    const char16 rest = *m_pWritten;
    *m_pWritten = 0;
    const script::WordCPtr word(page, m_pWritten - page + 1);
    m_Render.SetText(&word);
    m_Render.CommitText();
    *m_pWritten = rest;
    pane::SetVisible(m_Layout, "N_pageicn_00", !IsWriting() && !IsLastPage());
    m_Layout.m_IsAnimationChanged = 1;
}

void LeafMenuTalk::Speak(char16 letter, char16 next)
{
    if (m_Voice == 0) {
        return;
    }
    const bool isParticle = letter == HIRAGANA_HA && IsParticleEnd(next);
    m_IsDots = letter == '.' && (m_IsDots || next == '.');
    u16 sound = script::CharToSpeechSound(isParticle ? HIRAGANA_WA : letter);
    if (sound == SPEECH_STOP && m_IsDots && !IsSyllableRegion()) {
        sound = SPEECH_DOT;
    }
    SoundMgr::SQueueSpeechChar(sound, SPEECH_LEVEL);
}

void LeafMenuTalk::SetFrame(s32 frame)
{
    m_Frame = frame;
    pane::SetPopFrame(m_Layout.FindPane("N_win_msg"), frame);
    m_Layout.m_IsAnimationChanged = 1;
}
} // namespace menu
} // namespace leaf
