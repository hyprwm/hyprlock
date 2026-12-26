#include <gtest/gtest.h>
#include <EGL/egl.h>

#include "../src/renderer/Texture.hpp"

#include <memory>
#include <vector>

struct SGLMockState {
    EGLContext          currentContext            = EGL_NO_CONTEXT;
    GLuint              nextTexID                 = 1;
    int                 genTexturesCalls          = 0;
    int                 deleteTexturesCalls       = 0;
    int                 deleteWithoutContextCalls = 0;
    std::vector<GLuint> deletedTexIDs;
};

static SGLMockState g_mockState;

static void         resetMockState(EGLContext ctx) {
    g_mockState                = {};
    g_mockState.currentContext = ctx;
}

extern "C" {
EGLContext eglGetCurrentContext(void) {
    return g_mockState.currentContext;
}

void glGenTextures(GLsizei n, GLuint* textures) {
    g_mockState.genTexturesCalls++;
    for (GLsizei i = 0; i < n; ++i)
        textures[i] = g_mockState.nextTexID++;
}

void glDeleteTextures(GLsizei n, const GLuint* textures) {
    g_mockState.deleteTexturesCalls++;
    if (g_mockState.currentContext == EGL_NO_CONTEXT)
        g_mockState.deleteWithoutContextCalls++;

    for (GLsizei i = 0; i < n; ++i)
        g_mockState.deletedTexIDs.push_back(textures[i]);
}
}

TEST(TextureTest, DestroyTextureWithActiveContext) {
    int dummyCtx = 0;
    resetMockState(&dummyCtx);

    CTexture tex;
    tex.allocate();

    EXPECT_TRUE(tex.m_bAllocated);
    EXPECT_EQ(tex.m_iTexID, 1u);
    EXPECT_EQ(g_mockState.genTexturesCalls, 1);

    tex.destroyTexture();

    EXPECT_FALSE(tex.m_bAllocated);
    EXPECT_EQ(tex.m_iTexID, 0u);
    EXPECT_EQ(g_mockState.deleteTexturesCalls, 1);
    EXPECT_EQ(g_mockState.deleteWithoutContextCalls, 0);
    ASSERT_EQ(g_mockState.deletedTexIDs.size(), 1u);
    EXPECT_EQ(g_mockState.deletedTexIDs[0], 1u);
}

TEST(TextureTest, DestroyUnallocatedTexture) {
    int dummyCtx = 0;
    resetMockState(&dummyCtx);

    CTexture tex;
    tex.destroyTexture();

    EXPECT_FALSE(tex.m_bAllocated);
    EXPECT_EQ(tex.m_iTexID, 0u);
    EXPECT_EQ(g_mockState.deleteTexturesCalls, 0);
}

// Exposes https://github.com/hyprwm/hyprlock/issues/1092:
// When failing to acquire the session lock, exit(1) tears down g_pEGL (destroying the EGL
// context and calling eglReleaseThread) before g_asyncResourceManager destroys its cached
// CTexture instances. Calling glDeleteTextures without an active EGL context causes SIGSEGV
// on NVIDIA drivers.
TEST(TextureTest, DestroyTextureAfterEglTeardownExpectedFailure) {
    int dummyCtx = 0;
    resetMockState(&dummyCtx);

    CTexture tex;
    tex.allocate();

    // Simulate CEGL::~CEGL() running before CTexture::destroyTexture() during exit(1).
    g_mockState.currentContext = EGL_NO_CONTEXT;

    tex.destroyTexture();

    EXPECT_FALSE(tex.m_bAllocated);
    EXPECT_EQ(tex.m_iTexID, 0u);
    EXPECT_EQ(g_mockState.deleteWithoutContextCalls, 0) << "glDeleteTextures was called after EGL context teardown (SIGSEGV on NVIDIA, issue #1092)";
}

TEST(TextureTest, DestructorAfterEglTeardownExpectedFailure) {
    int dummyCtx = 0;
    resetMockState(&dummyCtx);

    auto tex = std::make_unique<CTexture>();
    tex->allocate();

    // Simulate CEGL::~CEGL() destroying the EGL context before g_asyncResourceManager frees textures.
    g_mockState.currentContext = EGL_NO_CONTEXT;

    tex.reset();

    EXPECT_EQ(g_mockState.deleteWithoutContextCalls, 0) << "CTexture::~CTexture() called glDeleteTextures after EGL context teardown (SIGSEGV on NVIDIA, issue #1092)";
}
