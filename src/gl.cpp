#define GLAD_API_CALL
#include "gl.hpp"
#include <cstdint>

struct CastableFuncPtr {
    void* ptr;

    template <typename T>
    operator T() {
        return (T)ptr;
    }
};

static bool loaded = false;

inline void* glGetProcAddressRaw(const char* name) {
#ifdef _WIN32
    return (void*)wglGetProcAddress(name);
#elif defined(__ANDROID__)
    return (void*)eglGetProcAddress(name);
#else
    return nullptr;
#endif
}

inline CastableFuncPtr glGetProcAddress(const char* name) {
    return (CastableFuncPtr)glGetProcAddressRaw(name);
}

#ifdef __ANDROID__
static void fallbackMultiDrawElementsIndirect(GLenum mode, GLenum type, const void* indirect, GLsizei drawcount, GLsizei stride) {
    if (stride == 0) stride = 5 * sizeof(GLuint);
    auto base = reinterpret_cast<uintptr_t>(indirect);
    for (GLsizei i = 0; i < drawcount; ++i) {
        glDrawElementsIndirect(mode, type, reinterpret_cast<const void*>(base + i * stride));
    }
}

static void fallbackMultiDrawArraysIndirect(GLenum mode, const void* indirect, GLsizei drawcount, GLsizei stride) {
    if (stride == 0) stride = 4 * sizeof(GLuint);
    auto base = reinterpret_cast<uintptr_t>(indirect);
    for (GLsizei i = 0; i < drawcount; ++i) {
        glDrawArraysIndirect(mode, reinterpret_cast<const void*>(base + i * stride));
    }
}

static void fallbackGetQueryObjecti64v(GLuint id, GLenum pname, GLint64* params) {
    if (params) *params = 0;
}
#endif

bool hasLoadedNewerOpenGLFunctions() {
    return loaded;
}

void loadNewerOpenGLFunctions() {
#ifdef __ANDROID__
    glMultiDrawElementsIndirect = glGetProcAddress("glMultiDrawElementsIndirectEXT");
    if (!glMultiDrawElementsIndirect) {
        glMultiDrawElementsIndirect = fallbackMultiDrawElementsIndirect;
    }

    glMultiDrawArraysIndirect = glGetProcAddress("glMultiDrawArraysIndirectEXT");
    if (!glMultiDrawArraysIndirect) {
        glMultiDrawArraysIndirect = fallbackMultiDrawArraysIndirect;
    }

    glGetQueryObjecti64v = glGetProcAddress("glGetQueryObjecti64vEXT");
    if (!glGetQueryObjecti64v) {
        glGetQueryObjecti64v = fallbackGetQueryObjecti64v;
    }

    glDispatchCompute = glGetProcAddress("glDispatchCompute");
    glSpecializeShader = glGetProcAddress("glSpecializeShader");
    glGetProgramResourceIndex = glGetProcAddress("glGetProgramResourceIndex");
    glShaderStorageBlockBinding = glGetProcAddress("glShaderStorageBlockBinding");
#else
    glMultiDrawElementsIndirect = glGetProcAddress("glMultiDrawElementsIndirect");
    glMultiDrawArraysIndirect = glGetProcAddress("glMultiDrawArraysIndirect");
    glDispatchCompute = glGetProcAddress("glDispatchCompute");
    glSpecializeShader = glGetProcAddress("glSpecializeShader");
    glGetProgramResourceIndex = glGetProcAddress("glGetProgramResourceIndex");
    glShaderStorageBlockBinding = glGetProcAddress("glShaderStorageBlockBinding");
#endif

    loaded = true;
}

static int storedVAO;

void storeVAO() {
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &storedVAO);
}

void restoreVAO() {
    glBindVertexArray(storedVAO);
}
