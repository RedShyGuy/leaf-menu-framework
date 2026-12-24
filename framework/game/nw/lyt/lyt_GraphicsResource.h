#pragma once

#include "types.h"
#include "nn/gx/gx_Types.h"
#include "nn/math/math_MTX34.h"

namespace nw::lyt {
// The GL resources of the layout drawing: the shader of the font RectDrawer (a copy), the text writer, the pane
// shader with its uniform locations, the shader of constant colors and the vertex buffers of a quad; plus a cache of
// the GL state the materials set.
class GraphicsResource
{
public:
    // the uniforms of the pane shader (the order of s_UniformNames)
    enum Uniform : u8 // (only what is used)
    {
        UNIFORM_MAX = 79,
    };
    // the texture coordinate sets of the vertices
    static const int VERTEX_TEXCOORD_MAX = 3;

    GraphicsResource();
    ~GraphicsResource();
    void* m_pRectDrawerShader;                          // 0x000
    u32 m_RectDrawerShaderSize;                         // 0x004
    alignas(4) u8 m_TextWriterResource[0xF0];      // 0x008, font::TextWriterResource
    alignas(4) u8 m_TextWriter[0x64];         // 0x0F8, font::TextWriterBase<wchar_t>
    GLuint m_GlProgram;                                 // 0x15C the pane shader
    GLuint m_GlProgramConstColor;                       // 0x160
    nn::math::MTX34 m_ModelViewMtx;                     // 0x164
    GLuint m_VertexBufferObjects[2];                    // 0x194 the vertices, the indices
    GLint m_UniformLocations[UNIFORM_MAX];              // 0x19C
    s8 m_VertexTexCoordSrc[VERTEX_TEXCOORD_MAX];        // 0x2D8 the texture coordinates of the
                                                        // vertex sets (-1: none)
    u8 m_NumTexEnv;                                     // 0x2DB the combiner stages set
    u8 m_TexEnvMode;                                    // 0x2DC
    bool m_IsTexEnvModeValid;                           // 0x2DD
    bool m_IsModelViewMtxLoaded;                        // 0x2DE
    bool m_IsVertexAttribDirty;                         // 0x2DF
    bool m_Initialized;                                 // 0x2E0
};
ASSERT_SIZE(GraphicsResource, 0x2E4);
} // namespace nw::lyt
