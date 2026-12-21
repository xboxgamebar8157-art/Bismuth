#include "Buffer.hpp"
#include <cstring>

using namespace geode::prelude;

Buffer::~Buffer() {
    if (shouldMap) {
        if (mappedData) {
            bindAs(GL_ARRAY_BUFFER);
            glUnmapBuffer(GL_ARRAY_BUFFER);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            mappedData = nullptr;
        }
    } else {
        delete[] mappedData;
        mappedData = nullptr;
    }
    if (id != 0) {
        glDeleteBuffers(1, &id);
    }
}

void Buffer::read(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    if (size == 0) return;

    i32 previouslyBoundBuffer = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);
#ifdef GEODE_IS_ANDROID
    void* ptr = glMapBufferRange(GL_ARRAY_BUFFER, offset, size, GL_MAP_READ_BIT);
    if (ptr) {
        std::memcpy(data, ptr, size);
        glUnmapBuffer(GL_ARRAY_BUFFER);
    }
#else
    glGetBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
#endif

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);
}

void Buffer::write(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    if (size == 0) return;

    i32 previouslyBoundBuffer = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);
    glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);
}

void* Buffer::map(i32 type) {
    if (mappedData) return mappedData;

    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
#ifdef GEODE_IS_ANDROID
        // Trên OpenGL ES 3.0+, luôn dùng GL_MAP_*_BIT thay vì GL_READ_ONLY/GL_WRITE_ONLY
        GLbitfield access = GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
        #ifdef GL_READ_ONLY
        if (type == GL_READ_ONLY) access = GL_MAP_READ_BIT;
        else if (type == GL_WRITE_ONLY) access = GL_MAP_WRITE_BIT;
        #endif
        mappedData = (u8*)glMapBufferRange(GL_ARRAY_BUFFER, 0, size, access);
#else
        mappedData = (u8*)glMapBuffer(GL_ARRAY_BUFFER, type);
#endif
    } else {
        mappedData = new u8[size];
    }
    return mappedData;
}

void Buffer::unmap() {
    if (!mappedData) return;

    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        glUnmapBuffer(GL_ARRAY_BUFFER);
    } else {
        delete[] mappedData;
    }
    mappedData = nullptr;
}

void Buffer::flush(usize offset, usize size) {
    if (!mappedData) return;

    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        glFlushMappedBufferRange(GL_ARRAY_BUFFER, offset, size);
    } else {
        write(mappedData + offset, size, offset);
    }
}

UPtr<Buffer> Buffer::create(const char* name, usize size, GLenum usage) {
    u32 buffer = 0;
    glGenBuffers(1, &buffer);

    // glObjectLabel chỉ phục vụ debug trên PC và gây crash SIGSEGV trên OpenGL ES 3.0 Android
#ifndef GEODE_IS_ANDROID
    if (name) {
        glObjectLabel(GL_BUFFER, buffer, strlen(name), name);
    }
#endif

    i32 previouslyBoundBuffer = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, size, NULL, usage);

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);

    auto ret = std::make_unique<Buffer>();
    ret->name = name ? name : "";
    ret->id = buffer;
    ret->size = size;
    ret->shouldMap = false;

    return ret;
}
