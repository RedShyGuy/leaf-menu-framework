#pragma once

#include "types.h"

namespace nw::lyt {
class TextBox;
} // namespace nw::lyt

namespace script {
class Chip
{
public:
    // the width of the text between *begin and *end with the font of the text box
    static f32 MeasureWidth(const nw::lyt::TextBox* pTextBox, const char16* const* begin, const char16* const* end);
};
} // namespace script
