/*
    This header file is shared between the shaders and
    the actual c++ source code of the mod.
*/

#ifdef __cplusplus
#pragma once

#include <common.hpp>
#include <renderer/SAOBuffer.hpp>

#define CREATE_ALIGNED_STRUCT(Name_, Base_, Align_) \
    struct alignas(Align_) Name_ : public Base_ { \
        Name_() = default; \
        Name_(const Base_& v) : Base_(v) {} \
    };

CREATE_ALIGNED_STRUCT(std430vec2, glm::vec2, 8)
CREATE_ALIGNED_STRUCT(std430vec3, glm::vec3, 16)
CREATE_ALIGNED_STRUCT(std430vec4, glm::vec4, 16)
CREATE_ALIGNED_STRUCT(std430mat2, glm::mat2, 8)
CREATE_ALIGNED_STRUCT(std430mat3, glm::mat3, 16)
CREATE_ALIGNED_STRUCT(std430mat4, glm::mat4, 16)

#define vec2 std430vec2
#define vec3 std430vec3
#define vec4 std40vec4
#define mat2 std430mat2
#define mat3 std430mat3
#define mat4 std430mat4
#define bool unsigned int
#define uint unsigned int

struct alignas(4) RGBA {
    u8 r, g, b, a;

#ifdef __cplusplus
    auto operator<=>(const RGBA&) const = default;
#endif
};

#define GROUP_ID_LIMIT     0
#define TOTAL_OBJECT_COUNT 0

#define GLSL_ONLY(D)
#define CPP_ONLY(D) D

#define UNIFORM_BUFFER(_BINDING) struct
#define STORAGE_BUFFER(_BINDING) struct

#else // GLSL

#define SPRITE_SHEET_GAME_1   0
#define SPRITE_SHEET_GAME_2   1
#define SPRITE_SHEET_TEXT     2
#define SPRITE_SHEET_FIRE     3
#define SPRITE_SHEET_SPECIAL  4
#define SPRITE_SHEET_GLOW     5
#define SPRITE_SHEET_PIXEL    6
#define SPRITE_SHEET_UNK      7
#define SPRITE_SHEET_PARTICLE 8

#define RGBA uint
#define BitmapThing uint

const float PI = 3.1415926535897932384626433832795;

vec2 rotatePointAroundOrigin(vec2 point, float angleInRadians) {
    float rotSin = sin(angleInRadians);
    float rotCos = cos(angleInRadians);

    return vec2(
        point.x * rotCos - point.y * rotSin,
        point.x * rotSin + point.y * rotCos
    );
}

mat2 rotationMatrix(float angleInRadians) {
    float s = sin(angleInRadians);
    float c = cos(angleInRadians);

    return mat2(
         c, s,
        -s, c
    );
}

mat2 scaleMatrix(vec2 scale) {
    return mat2(
        scale.x, 0,
        0, scale.y
    );
}

#define BITMAP_GET(B, I) ( ( (B)[uint(I) >> 5u] >> (uint(I) & 0x1fu) ) & 1u )

#define GET_LOW16(V)  ( uint(V)         & 0xffffu )
#define GET_HIGH16(V) ( (uint(V) >> 16u) & 0xffffu )

#define GLSL_ONLY(D) D
#define CPP_ONLY(D)

#define UNIFORM_BUFFER(BindingId_) layout (std140, binding = BindingId_) uniform
#define STORAGE_BUFFER(BindingId_) layout (std430, binding = BindingId_) buffer

#define _SAO_VARS_AS_BUFFERS(BufferName_, Binding_, Type_, Name_) \
    layout (std430, binding = Binding_) buffer Buffer_##BufferName_##_##Name_ { \
        Type_ BufferName_##_##Name_[]; \
    };

#define SAO_BUFFER(Vars_, Name_) \
    Vars_(Name_, _SAO_VARS_AS_BUFFERS)

#endif // GLSL

#include "hsv.h"

////////////////////////////////////////////////////
//// UNIFORM BUFFERS AND SHADER STORAGE BUFFERS ////
////////////////////////////////////////////////////

#define GAME_STATE_BUFFER_BINDING    0

#ifdef BISMUTH_ANDROID

#define COLOR_CHANNEL_BUFFER_BINDING 1
#define PULSE_ENTRY_BUFFER_BINDING   2

#define GROUP_STATE_BUFFER_BINDING   0
#define OBJECT_INFO_BUFFER_BINDING   1
#define INPUT_SPRITE_BUFFER_BINDING  2
#define WORK_GROUP_BUFFER_BINDING    3
#define DRAW_COMMAND_BUFFER_BINDING  4
#define SPRITE_REMAP_BUFFER_BINDING  5
#define CULLED_TRI_INDEX_BUFFER      6
#define PRE_CULLED_SPRITE_BINDING    6
#define RAW_SPRITE_BINDING           7
#define VERTEX_BUFFER_BINDING        0

#else

#define COLOR_CHANNEL_BUFFER_BINDING 0
#define GROUP_STATE_BUFFER_BINDING   1
#define OBJECT_INFO_BUFFER_BINDING   2
#define INPUT_SPRITE_BUFFER_BINDING  4
#define WORK_GROUP_BUFFER_BINDING    5
#define DRAW_COMMAND_BUFFER_BINDING  6
#define SPRITE_REMAP_BUFFER_BINDING  7
#define VERTEX_BUFFER_BINDING        8
#define CULLED_TRI_INDEX_BUFFER      9
#define PULSE_ENTRY_BUFFER_BINDING   15

#endif

#define PRE_CULLED_SPRITE(B, M) \
    M(B, 10, vec2, startPosition) \
    M(B, 11, uint, groupCombinationIndex)

#define RAW_SPRITE(B, M) \
    M(B, 12, uint, color) \
    M(B, 13, vec2, position) \
    M(B, 14, mat2, localTransform)

#ifdef __cplusplus
SAO_BUFFER(RAW_SPRITE, RawSprite)
SAO_BUFFER(PRE_CULLED_SPRITE, PreCulledSprite)
#elif defined(BISMUTH_ANDROID)
struct PackedRawSprite {
    uint color;
    uint _pad;
    vec2 position;
    mat2 localTransform;
};
struct PackedPreCulledSprite {
    vec2 startPosition;
    uint groupCombinationIndex;
    uint _pad;
};
layout (std430, binding = RAW_SPRITE_BINDING) buffer Buffer_RawSprite_Packed {
    PackedRawSprite u_rawSprites[];
};
#define RawSprite_color(i)          u_rawSprites[i].color
#define RawSprite_position(i)       u_rawSprites[i].position
#define RawSprite_localTransform(i) u_rawSprites[i].localTransform
#else
layout (std430, binding = 12) buffer Buffer_RawSprite_color { uint RawSprite_color[]; };
layout (std430, binding = 13) buffer Buffer_RawSprite_position { vec2 RawSprite_position[]; };
layout (std430, binding = 14) buffer Buffer_RawSprite_localTransform { mat2 RawSprite_localTransform[]; };
layout (std430, binding = 10) buffer Buffer_PreCulledSprite_startPosition { vec2 PreCulledSprite_startPosition[]; };
layout (std430, binding = 11) buffer Buffer_PreCulledSprite_groupCombinationIndex { uint PreCulledSprite_groupCombinationIndex[]; };
#endif

struct ObjectVertex {
    vec2 positionOffset;
    vec2 texCoord;
    int  spriteIndex;
};

STORAGE_BUFFER(CULLED_TRI_INDEX_BUFFER) CulledTriIndexBuffer {
    uint u_culledTriIndicies[];
};

#include "colorChannelBuffer.h"
#include "groupStateBuffer.h"
#include "objectInfoBuffer.h"
#include "gameStateBuffer.h"
#include "rawSpriteBuffer.h"
#include "inputSpriteBuffer.h"
#include "workGroupBuffer.h"
#include "pulseEntryBuffer.h"

struct DrawCommand {
    uint count;
    uint instanceCount;
    uint first;
    uint baseInstance;
};

#ifndef GLSL
#undef vec2
#undef vec3
#undef vec4
#undef mat2
#undef mat3
#undef mat4
#undef bool
#undef uint
#undef HSV
#undef UNIFORM_BUFFER
#undef STORAGE_BUFFER
#endif
