#extension GL_ARB_shading_language_include:require

#include "shared.h"

out vec2 t_texCoord;
out vec4 t_color;

STORAGE_BUFFER(VERTEX_BUFFER_BINDING) VertexBuffer {
    ObjectVertex u_verticies[];
};

void main() {
    uint vertexIndex = u_culledTriIndicies[uint(gl_VertexID) / 3u] * 3u + (uint(gl_VertexID) % 3u);

    vec2 positionOffset = u_verticies[vertexIndex].positionOffset;
    vec2 texCoord       = u_verticies[vertexIndex].texCoord;
    uint spriteIndex    = uint(u_verticies[vertexIndex].spriteIndex);

#ifdef BISMUTH_ANDROID
    vec2 vertexPos = RawSprite_position(spriteIndex) + RawSprite_localTransform(spriteIndex) * positionOffset;
    gl_Position = u_mvp * vec4(vertexPos, 0.0, 1.0);
    t_color    = unpackUnorm4x8(RawSprite_color(spriteIndex));
#else
    vec2 vertexPos = RawSprite_position[spriteIndex] + RawSprite_localTransform[spriteIndex] * positionOffset;
    gl_Position = u_mvp * vec4(vertexPos, 0.0, 1.0);
    t_color    = unpackUnorm4x8(RawSprite_color[spriteIndex]);
#endif
    t_texCoord = texCoord;
}
