#include "Texture.hpp"
#include <EGL/egl.h>

CTexture::CTexture() {
    ; // naffin'
}

CTexture::~CTexture() {
    destroyTexture();
}

void CTexture::destroyTexture() {
    if (m_bAllocated) {
        if (eglGetCurrentContext() != EGL_NO_CONTEXT)
            glDeleteTextures(1, &m_iTexID);
        m_iTexID = 0;
    }
    m_bAllocated = false;
}

void CTexture::allocate() {
    if (!m_bAllocated)
        glGenTextures(1, &m_iTexID);
    m_bAllocated = true;
}
