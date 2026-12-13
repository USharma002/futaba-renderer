#pragma once

#include <nanogui/opengl.h>
#include <cuda_runtime.h>
#include <cuda_gl_interop.h>
#include <vector_types.h>

namespace futaba {

// An RGBA8 image that CUDA writes into and OpenGL draws to the screen,
// shared through a pixel buffer object so it never leaves the GPU.
class Display {
public:
    Display();
    ~Display();

    Display(const Display&)            = delete;
    Display& operator=(const Display&) = delete;

    void resize(int width, int height);

    // Device pointer to width * height pixels, valid until unmap().
    uchar4* map();
    void    unmap();

    // Copies the image into the default framebuffer, stretched to fit.
    void draw(int framebufferWidth, int framebufferHeight) const;

    int width()  const { return m_width; }
    int height() const { return m_height; }

private:
    void release();

    int                    m_width    = 0;
    int                    m_height   = 0;
    GLuint                 m_texture  = 0;
    GLuint                 m_pbo      = 0;
    GLuint                 m_fbo      = 0;
    cudaGraphicsResource_t m_resource = nullptr;
};

} // namespace futaba
