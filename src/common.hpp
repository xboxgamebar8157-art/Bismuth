#pragma once

#ifdef GEODE_IS_ANDROID
    #ifndef GL_GLEXT_PROTOTYPES
        #define GL_GLEXT_PROTOTYPES 1
    #endif
    #include <GLES3/gl31.h>
    #include <GLES2/gl2ext.h>

    #ifndef GL_READ_WRITE
        #define GL_READ_WRITE GL_READ_WRITE_OES
    #endif
    #ifndef GL_READ_ONLY
        #define GL_READ_ONLY GL_READ_ONLY_OES
    #endif
    #ifndef GL_WRITE_ONLY
        #define GL_WRITE_ONLY GL_WRITE_ONLY_OES
    #endif
#endif

#include "Geode/cocos/cocoa/CCGeometry.h"
#include "gl.hpp"
#include "ccTypes.h"
#include "glm/fwd.hpp"
#include <cstring>
#include <filesystem>
#include <glm/glm.hpp>
#include <Geode/Geode.hpp>
#include <chrono>
#include <memory>
#include <stdint.h>

namespace asp::fs {
    using Path = std::filesystem::path;
}

#define MOVE_TRIGGER_ID   901
#define ALPHA_TRIGGER_ID  1007
#define TOGGLE_TRIGGER_ID 1049
#define ROTATE_TRIGGER_ID 1346
#define FOLLOW_TRIGGER_ID 1347
#define TOGGLE_ORB_ID     1594

#define CAMERA_STATIC_TRIGGER_ID 1914
#define CAMERA_EDGE_TRIGGER_ID   2062

#define GUIDE_OBJECT_ID    2016
#define KEYFRAME_OBJECT_ID 3032

#ifdef __GNUC__
#define PACKED( __Declaration__ ) __Declaration__ __attribute__((__packed__))
#endif

#ifdef _MSC_VER
#define PACKED( __Declaration__ ) __pragma( pack(push, 1) ) __Declaration__ __pragma( pack(pop))
#endif

#define DEBUG_LOG(...)

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using vec2 = glm::vec2;
using vec3 = glm::vec3;
using vec4 = glm::vec4;

namespace fs = std::filesystem;

#define BISMUTH_ASSERT(COND)

using usize = uintptr_t;
using isize = intptr_t;

template <typename T>
using UPtr = std::unique_ptr<T>;

template <typename T, typename... Args>
inline std::unique_ptr<T> makeUnique(Args&& ...args) {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

inline vec2 ccPointToGLM(const cocos2d::CCPoint& point) {
    return vec2(point.x, point.y);
}

inline vec3 ccColor3BToGLM(const cocos2d::ccColor3B& color) {
    return vec3(color.r / 255.f, color.g / 255.f, color.b / 255.f);
}

extern std::chrono::steady_clock::time_point modStartTime;

inline u64 getTime() {
    return (std::chrono::high_resolution_clock::now() - modStartTime).count();
}

inline usize alignUp(usize value, usize align) {
    usize rem = value % align;
    return rem ? value + (align - rem) : value;
}

std::string byteSizeToString(usize size);

inline const char* safeGLString(GLenum name) {
    const auto* str = reinterpret_cast<const char*>(glGetString(name));
    return str ? str : "";
}

inline bool isNVidiaGPU() {
    return strcmp(safeGLString(GL_VENDOR), "NVIDIA Corporation") == 0;
}

inline bool isAMDGPU() {
    return strcmp(safeGLString(GL_VENDOR), "AMD") == 0;
}

inline bool isIntelGPU() {
    std::string vendor = safeGLString(GL_VENDOR);
    std::string renderer = safeGLString(GL_RENDERER);
    return vendor == "Intel" && !renderer.starts_with("Mesa");
}

inline bool isQualcommGPU() {
    return strcmp(safeGLString(GL_VENDOR), "Qualcomm") == 0;
}

bool isOpenGLAtLeastVersion(u32 major, u32 minor);

void glObjectLabel(GLenum id, GLuint name, GLsizei length, const char* label);

/*
    Draws a fullscreen quad.
    VAO is handled automatically.
*/
void drawFullscreenQuad();

std::optional<std::string> readResourceFile(const asp::fs::Path& path);

inline glm::vec2 getClockwise(const glm::vec2& v) {
    return { v.y, -v.x };
}

inline glm::vec2 getCounterClockwise(const glm::vec2& v) {
    return { -v.y, v.x };
}
