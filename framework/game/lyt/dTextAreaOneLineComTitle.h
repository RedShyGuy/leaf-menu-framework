#pragma once

#include "types.h"
#include "lyt/dTextAreaOneLine.h"
#include "script/dRenderRubySet.h"

namespace lyt {
class TextAreaOneLineComTitle : public ::lyt::TextAreaOneLine
{
public:
    TextAreaOneLineComTitle() = delete; // (the class is larger, only what is used is here)
    script::RenderRubySet m_Title;                 // 0x6F8
};
} // namespace lyt
