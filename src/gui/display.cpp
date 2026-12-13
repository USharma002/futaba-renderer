#include "display.h"

namespace futaba {

Display::Display() {
    glGenFramebuffers(1, &m_fbo);
}

Display::~Display() {
    release();
    if (m_fbo != 0)
        glDeleteFramebuffers(1, &m_fbo);
}

void Display::release() {
    if (m_resource != nullptr) {
        cudaGraphicsUnregisterResource(m_resource);
        m_resource = nullptr;
    }
    if (m_pbo != 0) {
        glDeleteBuffers(1, &m_pbo);
        m_pbo = 0;
    }
    if (m_texture != 0) {
        glDeleteTextures(1, &m_texture);
        m_texture = 0;
    }
}

void Display::resize(int width, int height) {
    release();
    m_width  = width;
    m_height = height;

    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glGenBuffers(1, &m_pbo);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, m_pbo);
    glBufferData(GL_PIXEL_UNPACK_BUFFER, (GLsizeiptr)width * height * 4,
                 nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

    cudaGraphicsGLRegisterBuffer(&m_resource, m_pbo,
                                 cudaGraphicsMapFlagsWriteDiscard);
}

uchar4* Display::map() {
    uchar4* pixels = nullptr;
    size_t  size   = 0;
    cudaGraphicsMapResources(1, &m_resource, 0);
    cudaGraphicsResourceGetMappedPointer((void**)&pixels, &size, m_resource);
    return pixels;
}

void Display::unmap() {
    cudaGraphicsUnmapResources(1, &m_resource, 0);
}

void Display::draw(int framebufferWidth, int framebufferHeight) const {
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, m_pbo);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, m_texture, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

    // Row 0 of the image is the top, so flip vertically.
    glBlitFramebuffer(0, 0, m_width, m_height,
                      0, framebufferHeight, framebufferWidth, 0,
                      GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}

} // namespace futaba
