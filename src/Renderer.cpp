#include "Renderer.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <fstream>
#include <sstream>

// Define OpenGL constants missing from Windows GL/gl.h (OpenGL 1.1 only)
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif

namespace retris {

namespace {

std::string assetPath(const char* filename) {
    char* base = SDL_GetBasePath();
    std::string path = base ? base : "";
    SDL_free(base);
    return path + filename;
}

std::string loadFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// OpenGL 2.0+ function pointer types
typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum type);
typedef void (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint shader, GLsizei count, const char* const* string, const GLint* length);
typedef void (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint shader);
typedef void (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint shader, GLenum pname, GLint* params);
typedef void (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint shader, GLsizei bufSize, GLsizei* length, char* infoLog);
typedef void (APIENTRY *PFNGLDELETESHADERPROC)(GLuint shader);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint program, GLuint shader);
typedef void (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint program);
typedef void (APIENTRY *PFNGLGETPROGRAMIVPROC)(GLuint program, GLenum pname, GLint* params);
typedef void (APIENTRY *PFNGLGETPROGRAMINFOLOGPROC)(GLuint program, GLsizei bufSize, GLsizei* length, char* infoLog);
typedef void (APIENTRY *PFNGLDELETEPROGRAMPROC)(GLuint program);
typedef void (APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint program);
typedef GLint (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint program, const char* name);
typedef void (APIENTRY *PFNGLUNIFORM1IPROC)(GLint location, GLint v0);
typedef void (APIENTRY *PFNGLUNIFORM2FPROC)(GLint location, GLfloat v0, GLfloat v1);
typedef void (APIENTRY *PFNGLUNIFORM1FPROC)(GLint location, GLfloat v0);
typedef void (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum texture);
typedef void (APIENTRY *PFNGLGENFRAMEBUFFERSPROC)(GLsizei n, GLuint* framebuffers);
typedef void (APIENTRY *PFNGLBINDFRAMEBUFFERPROC)(GLenum target, GLuint framebuffer);
typedef void (APIENTRY *PFNGLFRAMEBUFFERTEXTURE2DPROC)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef GLenum (APIENTRY *PFNGLCHECKFRAMEBUFFERSTATUSPROC)(GLenum target);
typedef void (APIENTRY *PFNGLDELETEFRAMEBUFFERSPROC)(GLsizei n, const GLuint* framebuffers);

// Function pointers
PFNGLCREATESHADERPROC glCreateShader_ptr = nullptr;
PFNGLSHADERSOURCEPROC glShaderSource_ptr = nullptr;
PFNGLCOMPILESHADERPROC glCompileShader_ptr = nullptr;
PFNGLGETSHADERIVPROC glGetShaderiv_ptr = nullptr;
PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog_ptr = nullptr;
PFNGLDELETESHADERPROC glDeleteShader_ptr = nullptr;
PFNGLCREATEPROGRAMPROC glCreateProgram_ptr = nullptr;
PFNGLATTACHSHADERPROC glAttachShader_ptr = nullptr;
PFNGLLINKPROGRAMPROC glLinkProgram_ptr = nullptr;
PFNGLGETPROGRAMIVPROC glGetProgramiv_ptr = nullptr;
PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog_ptr = nullptr;
PFNGLDELETEPROGRAMPROC glDeleteProgram_ptr = nullptr;
PFNGLUSEPROGRAMPROC glUseProgram_ptr = nullptr;
PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation_ptr = nullptr;
PFNGLUNIFORM1IPROC glUniform1i_ptr = nullptr;
PFNGLUNIFORM2FPROC glUniform2f_ptr = nullptr;
PFNGLUNIFORM1FPROC glUniform1f_ptr = nullptr;
PFNGLACTIVETEXTUREPROC glActiveTexture_ptr = nullptr;
PFNGLGENFRAMEBUFFERSPROC glGenFramebuffers_ptr = nullptr;
PFNGLBINDFRAMEBUFFERPROC glBindFramebuffer_ptr = nullptr;
PFNGLFRAMEBUFFERTEXTURE2DPROC glFramebufferTexture2D_ptr = nullptr;
PFNGLCHECKFRAMEBUFFERSTATUSPROC glCheckFramebufferStatus_ptr = nullptr;
PFNGLDELETEFRAMEBUFFERSPROC glDeleteFramebuffers_ptr = nullptr;

bool loadGLFunctions() {
    glCreateShader_ptr = (PFNGLCREATESHADERPROC)SDL_GL_GetProcAddress("glCreateShader");
    glShaderSource_ptr = (PFNGLSHADERSOURCEPROC)SDL_GL_GetProcAddress("glShaderSource");
    glCompileShader_ptr = (PFNGLCOMPILESHADERPROC)SDL_GL_GetProcAddress("glCompileShader");
    glGetShaderiv_ptr = (PFNGLGETSHADERIVPROC)SDL_GL_GetProcAddress("glGetShaderiv");
    glGetShaderInfoLog_ptr = (PFNGLGETSHADERINFOLOGPROC)SDL_GL_GetProcAddress("glGetShaderInfoLog");
    glDeleteShader_ptr = (PFNGLDELETESHADERPROC)SDL_GL_GetProcAddress("glDeleteShader");
    glCreateProgram_ptr = (PFNGLCREATEPROGRAMPROC)SDL_GL_GetProcAddress("glCreateProgram");
    glAttachShader_ptr = (PFNGLATTACHSHADERPROC)SDL_GL_GetProcAddress("glAttachShader");
    glLinkProgram_ptr = (PFNGLLINKPROGRAMPROC)SDL_GL_GetProcAddress("glLinkProgram");
    glGetProgramiv_ptr = (PFNGLGETPROGRAMIVPROC)SDL_GL_GetProcAddress("glGetProgramiv");
    glGetProgramInfoLog_ptr = (PFNGLGETPROGRAMINFOLOGPROC)SDL_GL_GetProcAddress("glGetProgramInfoLog");
    glDeleteProgram_ptr = (PFNGLDELETEPROGRAMPROC)SDL_GL_GetProcAddress("glDeleteProgram");
    glUseProgram_ptr = (PFNGLUSEPROGRAMPROC)SDL_GL_GetProcAddress("glUseProgram");
    glGetUniformLocation_ptr = (PFNGLGETUNIFORMLOCATIONPROC)SDL_GL_GetProcAddress("glGetUniformLocation");
    glUniform1i_ptr = (PFNGLUNIFORM1IPROC)SDL_GL_GetProcAddress("glUniform1i");
    glUniform2f_ptr = (PFNGLUNIFORM2FPROC)SDL_GL_GetProcAddress("glUniform2f");
    glUniform1f_ptr = (PFNGLUNIFORM1FPROC)SDL_GL_GetProcAddress("glUniform1f");
    glActiveTexture_ptr = (PFNGLACTIVETEXTUREPROC)SDL_GL_GetProcAddress("glActiveTexture");

    glGenFramebuffers_ptr = (PFNGLGENFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glGenFramebuffers");
    glBindFramebuffer_ptr = (PFNGLBINDFRAMEBUFFERPROC)SDL_GL_GetProcAddress("glBindFramebuffer");
    glFramebufferTexture2D_ptr = (PFNGLFRAMEBUFFERTEXTURE2DPROC)SDL_GL_GetProcAddress("glFramebufferTexture2D");
    glCheckFramebufferStatus_ptr = (PFNGLCHECKFRAMEBUFFERSTATUSPROC)SDL_GL_GetProcAddress("glCheckFramebufferStatus");
    glDeleteFramebuffers_ptr = (PFNGLDELETEFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteFramebuffers");

    if (!glGenFramebuffers_ptr) glGenFramebuffers_ptr = (PFNGLGENFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glGenFramebuffersEXT");
    if (!glBindFramebuffer_ptr) glBindFramebuffer_ptr = (PFNGLBINDFRAMEBUFFERPROC)SDL_GL_GetProcAddress("glBindFramebufferEXT");
    if (!glFramebufferTexture2D_ptr) glFramebufferTexture2D_ptr = (PFNGLFRAMEBUFFERTEXTURE2DPROC)SDL_GL_GetProcAddress("glFramebufferTexture2DEXT");
    if (!glCheckFramebufferStatus_ptr) glCheckFramebufferStatus_ptr = (PFNGLCHECKFRAMEBUFFERSTATUSPROC)SDL_GL_GetProcAddress("glCheckFramebufferStatusEXT");
    if (!glDeleteFramebuffers_ptr) glDeleteFramebuffers_ptr = (PFNGLDELETEFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteFramebuffersEXT");

    return glCreateShader_ptr && glShaderSource_ptr && glCompileShader_ptr &&
           glGetShaderiv_ptr && glGetShaderInfoLog_ptr && glDeleteShader_ptr &&
           glCreateProgram_ptr && glAttachShader_ptr && glLinkProgram_ptr &&
           glGetProgramiv_ptr && glGetProgramInfoLog_ptr && glDeleteProgram_ptr && glUseProgram_ptr &&
           glGetUniformLocation_ptr && glUniform1i_ptr && glUniform2f_ptr &&
           glUniform1f_ptr && glActiveTexture_ptr && glGenFramebuffers_ptr &&
           glBindFramebuffer_ptr && glFramebufferTexture2D_ptr &&
           glCheckFramebufferStatus_ptr && glDeleteFramebuffers_ptr;
}

} // anonymous namespace

Renderer::Renderer()
    : window_(nullptr)
    , glContext_(nullptr)
    , font_(nullptr)
    , fullscreen_(false)
    , windowedWidth_(960)
    , windowedHeight_(720)
    , windowWidth_(960)
    , windowHeight_(720)
    , currentWidth_(960)
    , currentHeight_(720)
    , viewX_(0)
    , viewY_(0)
    , shaderEnabled_(false)
    , shaderProgram_(0)
    , screenTexture_(0)
    , framebuffer_(0)
    , renderTargetReady_(false)
{}

bool Renderer::initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "Failed to initialize SDL: " << SDL_GetError() << std::endl;
        return false;
    }

    if (TTF_Init() < 0) {
        std::cerr << "Failed to initialize SDL_ttf: " << TTF_GetError() << std::endl;
        SDL_Quit();
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);

    SDL_DisplayMode dm;
    if (SDL_GetCurrentDisplayMode(0, &dm) != 0) {
        std::cerr << "Failed to get display mode: " << SDL_GetError() << std::endl;
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    window_ = SDL_CreateWindow("Retris", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, dm.w, dm.h, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN);
    if (!window_) {
        std::cerr << "Failed to create window: " << SDL_GetError() << std::endl;
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    glContext_ = SDL_GL_CreateContext(window_);
    if (!glContext_) {
        std::cerr << "Failed to create OpenGL context: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window_);
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    SDL_GL_MakeCurrent(window_, glContext_);

    if (!loadGLFunctions()) {
        std::cerr << "Failed to load required OpenGL functions." << std::endl;
        shutdown();
        return false;
    }

    SDL_GL_SetSwapInterval(1); // VSync

    if (!loadFont()) {
        std::cerr << "Failed to load any system font." << std::endl;
        shutdown();
        return false;
    }

    fullscreen_ = true;
    fitView(dm.w, dm.h);
    renderTargetReady_ = recreateRenderTarget(currentWidth_, currentHeight_);

    SDL_ShowWindow(window_);
    SDL_RaiseWindow(window_);

    if (renderTargetReady_ && compileShader()) {
        shaderEnabled_ = true;
    } else {
        std::cerr << "Shader compilation failed; running without CRT effect." << std::endl;
        shaderEnabled_ = false;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return true;
}

bool Renderer::loadFont() {
    std::vector<std::string> fontPaths = {
        assetPath("retris.ttf"),
        "src/retris.ttf",
        "../../src/retris.ttf",
        "../src/retris.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };

    for (const auto& path : fontPaths) {
        font_ = TTF_OpenFont(path.c_str(), 72);
        if (font_) {
            return true;
        }
    }
    return false;
}

void Renderer::shutdown() {
    if (framebuffer_) {
        glDeleteFramebuffers_ptr(1, &framebuffer_);
        framebuffer_ = 0;
    }
    if (screenTexture_) {
        glDeleteTextures(1, &screenTexture_);
        screenTexture_ = 0;
    }
    if (shaderProgram_) {
        glUseProgram_ptr(0);
        glDeleteProgram_ptr(shaderProgram_);
        shaderProgram_ = 0;
    }
    if (font_) {
        TTF_CloseFont(font_);
        font_ = nullptr;
    }
    if (glContext_) {
        SDL_GL_DeleteContext(glContext_);
        glContext_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    TTF_Quit();
    SDL_Quit();
}

void Renderer::toggleFullscreen() {
    if (!fullscreen_) SDL_GetWindowSize(window_, &windowedWidth_, &windowedHeight_);
    if (SDL_SetWindowFullscreen(window_, fullscreen_ ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) return;
    fullscreen_ = !fullscreen_;
    if (!fullscreen_) {
        SDL_SetWindowSize(window_, windowedWidth_, windowedHeight_);
        SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
    int w, h;
    SDL_GetWindowSize(window_, &w, &h);
    fitView(w, h);
    renderTargetReady_ = recreateRenderTarget(currentWidth_, currentHeight_);
    if (!renderTargetReady_) {
        shaderEnabled_ = false;
    }
}

// The game draws into the largest 4:3 area of the window, centred, with black bars beside or above it.
void Renderer::fitView(int w, int h) {
    windowWidth_ = w;
    windowHeight_ = h;
    currentWidth_ = std::min(w, h * 4 / 3);
    currentHeight_ = std::min(h, w * 3 / 4);
    viewX_ = (w - currentWidth_) / 2;
    viewY_ = (h - currentHeight_) / 2;
}

void Renderer::setShaderEnabled(bool enabled) {
    shaderEnabled_ = enabled && shaderProgram_ != 0 && renderTargetReady_;
}

bool Renderer::recreateRenderTarget(int w, int h) {
    if (framebuffer_ == 0) {
        glGenFramebuffers_ptr(1, &framebuffer_);
    }
    if (screenTexture_ == 0) {
        glGenTextures(1, &screenTexture_);
    }

    glBindTexture(GL_TEXTURE_2D, screenTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glBindFramebuffer_ptr(GL_FRAMEBUFFER, framebuffer_);
    glFramebufferTexture2D_ptr(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, screenTexture_, 0);
    GLenum status = glCheckFramebufferStatus_ptr(GL_FRAMEBUFFER);
    glBindFramebuffer_ptr(GL_FRAMEBUFFER, 0);

    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Failed to create render target framebuffer: 0x" << std::hex << status << std::dec << std::endl;
        return false;
    }

    return true;
}

bool Renderer::compileShader() {
    std::string raw;
    std::vector<std::string> shaderPaths = {
        assetPath("shader.glsl"),
        "src/shader.glsl",
        "../../src/shader.glsl",
        "../src/shader.glsl",
        "shader.glsl"
    };
    for (const auto& path : shaderPaths) {
        raw = loadFile(path);
        if (!raw.empty()) break;
    }
    if (raw.empty()) {
        std::cerr << "Failed to load shader.glsl from any known path." << std::endl;
        return false;
    }

    if (shaderProgram_) {
        glUseProgram_ptr(0);
        glDeleteProgram_ptr(shaderProgram_);
        shaderProgram_ = 0;
    }

    std::string frag = buildFragmentShaderSource(raw);
    if (frag.empty()) {
        std::cerr << "Failed to prepare shader.glsl for OpenGL." << std::endl;
        return false;
    }

    const char* vertSource = R"(
#version 120
varying vec4 TEX0;
void main() {
    gl_Position = gl_Vertex;
    TEX0 = gl_MultiTexCoord0;
}
)";

    GLuint vert = glCreateShader_ptr(GL_VERTEX_SHADER);
    glShaderSource_ptr(vert, 1, &vertSource, nullptr);
    glCompileShader_ptr(vert);
    GLint status = 0;
    glGetShaderiv_ptr(vert, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE) {
        char log[1024];
        glGetShaderInfoLog_ptr(vert, sizeof(log), nullptr, log);
        std::cerr << "Vertex shader compilation failed: " << log << std::endl;
        glDeleteShader_ptr(vert);
        return false;
    }

    const char* fragSrc = frag.c_str();
    GLuint fragShader = glCreateShader_ptr(GL_FRAGMENT_SHADER);
    glShaderSource_ptr(fragShader, 1, &fragSrc, nullptr);
    glCompileShader_ptr(fragShader);
    glGetShaderiv_ptr(fragShader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE) {
        char log[4096];
        glGetShaderInfoLog_ptr(fragShader, sizeof(log), nullptr, log);
        std::cerr << "Fragment shader compilation failed: " << log << std::endl;
        glDeleteShader_ptr(vert);
        glDeleteShader_ptr(fragShader);
        return false;
    }

    shaderProgram_ = glCreateProgram_ptr();
    glAttachShader_ptr(shaderProgram_, vert);
    glAttachShader_ptr(shaderProgram_, fragShader);
    glLinkProgram_ptr(shaderProgram_);
    glGetProgramiv_ptr(shaderProgram_, GL_LINK_STATUS, &status);
    if (status != GL_TRUE) {
        char log[1024];
        glGetProgramInfoLog_ptr(shaderProgram_, sizeof(log), nullptr, log);
        std::cerr << "Shader program linking failed: " << log << std::endl;
        glDeleteShader_ptr(vert);
        glDeleteShader_ptr(fragShader);
        glDeleteProgram_ptr(shaderProgram_);
        shaderProgram_ = 0;
        return false;
    }

    glDeleteShader_ptr(vert);
    glDeleteShader_ptr(fragShader);
    return true;
}

std::string Renderer::buildFragmentShaderSource(const std::string& raw) {
    if (raw.find("#elif defined(FRAGMENT)") == std::string::npos) {
        return "";
    }

    std::stringstream input(raw);
    std::stringstream output;
    output << "#version 120\n";
    output << "#define FRAGMENT\n";

    std::string line;
    while (std::getline(input, line)) {
        size_t first = line.find_first_not_of(" \t\r");
        if (first != std::string::npos && line.compare(first, 17, "#pragma parameter") == 0) {
            continue;
        }
        output << line << '\n';
    }

    return output.str();
}

void Renderer::bindRenderTarget() {
    if (renderTargetReady_) {
        glBindFramebuffer_ptr(GL_FRAMEBUFFER, framebuffer_);
        glViewport(0, 0, currentWidth_, currentHeight_);
    } else {
        glBindFramebuffer_ptr(GL_FRAMEBUFFER, 0);
        glViewport(viewX_, viewY_, currentWidth_, currentHeight_);
    }
    glUseProgram_ptr(0);
    glDisable(GL_TEXTURE_2D);
}

void Renderer::setupOrtho(int w, int h) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Renderer::drawText(const std::string& text, float x, float y, int size, const Color& color, bool centerX, bool centerY, bool bold) {
    if (!font_ || text.empty()) return;
    TTF_SetFontSize(font_, size);
    TTF_SetFontStyle(font_, bold ? TTF_STYLE_BOLD : TTF_STYLE_NORMAL);
    SDL_Color textColor{color.r, color.g, color.b, color.a};
    SDL_Surface* textSurface = TTF_RenderText_Blended(font_, text.c_str(), textColor);
    if (!textSurface) return;

    SDL_Surface* surface = SDL_ConvertSurfaceFormat(textSurface, SDL_PIXELFORMAT_ABGR8888, 0);
    SDL_FreeSurface(textSurface);
    if (!surface) return;

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, surface->w, surface->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, surface->pixels);

    int w = surface->w;
    int h = surface->h;
    float drawX = centerX ? x - w / 2.0f : x;
    float drawY = centerY ? y - h / 2.0f : y;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4ub(255, 255, 255, 255);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(drawX, drawY);
    glTexCoord2f(1, 0); glVertex2f(drawX + w, drawY);
    glTexCoord2f(1, 1); glVertex2f(drawX + w, drawY + h);
    glTexCoord2f(0, 1); glVertex2f(drawX, drawY + h);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    glDeleteTextures(1, &texture);
    SDL_FreeSurface(surface);
}

void Renderer::measureText(const std::string& text, int size, bool bold, int& outW, int& outH) {
    if (!font_) { outW = 0; outH = 0; return; }
    TTF_SetFontSize(font_, size);
    TTF_SetFontStyle(font_, bold ? TTF_STYLE_BOLD : TTF_STYLE_NORMAL);
    TTF_SizeText(font_, text.c_str(), &outW, &outH);
}

void Renderer::drawRect(float x, float y, float w, float h, const Color& color, bool fill) {
    glDisable(GL_TEXTURE_2D);
    glColor4ub(color.r, color.g, color.b, color.a);
    if (fill) {
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
        glEnd();
    } else {
        glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
        glEnd();
    }
}

void Renderer::drawLine(float x1, float y1, float x2, float y2, const Color& color) {
    glDisable(GL_TEXTURE_2D);
    glColor4ub(color.r, color.g, color.b, color.a);
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
}

void Renderer::calculateLayout(int windowW, int windowH, float& blockSize, float& boardOffsetX, float& boardOffsetY) {
    float minMargin = 20.0f;
    float uiWidth = 200.0f;

    float availableWidth = windowW - 2 * minMargin - uiWidth;
    float availableHeight = windowH - 2 * minMargin;

    blockSize = std::min(availableWidth / BOARD_WIDTH, availableHeight / BOARD_HEIGHT);
    blockSize = std::floor(blockSize);

    float boardWidth = blockSize * BOARD_WIDTH;
    float boardHeight = blockSize * BOARD_HEIGHT;

    boardOffsetX = (windowW - boardWidth - uiWidth) / 2 + uiWidth / 2;
    boardOffsetY = (windowH - boardHeight) / 2;
}

void Renderer::drawBlock(float x, float y, float size, const Color& color, bool ghost) {
    glDisable(GL_TEXTURE_2D);
    if (ghost) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glColor4ub(color.r, color.g, color.b, 80);
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + size - 1, y);
        glVertex2f(x + size - 1, y + size - 1);
        glVertex2f(x, y + size - 1);
        glEnd();

        glColor4ub(color.r, color.g, color.b, 255);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + size - 1, y);
        glVertex2f(x + size - 1, y + size - 1);
        glVertex2f(x, y + size - 1);
        glEnd();

    } else {
        const BlockShades shades = blockShades(color);
        glEnable(GL_BLEND);
        glColor4ub(shades.face.r, shades.face.g, shades.face.b, 255);
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + size - 1, y);
        glVertex2f(x + size - 1, y + size - 1);
        glVertex2f(x, y + size - 1);
        glEnd();

        glColor4ub(shades.light.r, shades.light.g, shades.light.b, 255);
        glBegin(GL_QUADS);
        glVertex2f(x + 1, y + 1);
        glVertex2f(x + size - 2, y + 1);
        glVertex2f(x + size - 2, y + 4);
        glVertex2f(x + 1, y + 4);
        glEnd();

        glColor4ub(shades.dark.r, shades.dark.g, shades.dark.b, 255);
        glBegin(GL_QUADS);
        glVertex2f(x + 1, y + size - 4);
        glVertex2f(x + size - 2, y + size - 4);
        glVertex2f(x + size - 2, y + size - 1);
        glVertex2f(x + 1, y + size - 1);
        glEnd();
    }
}

void Renderer::drawBoard(const Board& board, float offsetX, float offsetY, float blockSize) {
    drawRect(offsetX, offsetY, BOARD_WIDTH * blockSize, BOARD_HEIGHT * blockSize, Color(20, 20, 20));
    drawRect(offsetX, offsetY, BOARD_WIDTH * blockSize, BOARD_HEIGHT * blockSize, Color(100, 100, 100), false);

    Color gridColor(50, 50, 50);
    for (int x = 0; x <= BOARD_WIDTH; ++x) {
        drawLine(offsetX + x * blockSize, offsetY, offsetX + x * blockSize, offsetY + BOARD_HEIGHT * blockSize, gridColor);
    }
    for (int y = 0; y <= BOARD_HEIGHT; ++y) {
        drawLine(offsetX, offsetY + y * blockSize, offsetX + BOARD_WIDTH * blockSize, offsetY + y * blockSize, gridColor);
    }

    for (int y = 0; y < BOARD_HEIGHT; ++y) {
        for (int x = 0; x < BOARD_WIDTH; ++x) {
            Color cell = board.getCell(x, y);
            if (cell != Color::Transparent) {
                drawBlock(offsetX + x * blockSize, offsetY + y * blockSize, blockSize, cell);
            }
        }
    }
}

void Renderer::drawPiece(const Piece& piece, float offsetX, float offsetY, float blockSize, const Color& color, bool ghost) {
    const auto& shape = piece.getShape();
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            if (shape[y][x]) {
                drawBlock(
                    offsetX + (piece.getX() + x) * blockSize,
                    offsetY + (piece.getY() + y) * blockSize,
                    blockSize, color, ghost
                );
            }
        }
    }
}

void Renderer::drawGhostPiece(const Game& game, float offsetX, float offsetY, float blockSize) {
    Piece ghost = game.getCurrentPiece();
    while (game.getBoard().isValidMove(ghost, 0, 1)) {
        ghost.move(0, 1);
    }

    int colorIdx = static_cast<int>(ghost.getType());
    Color color = Color::White;
    if (colorIdx >= 0 && colorIdx < static_cast<int>(game.getSettings().blockColors.size())) {
        color = game.getSettings().blockColors[colorIdx];
    }
    drawPiece(ghost, offsetX, offsetY, blockSize, color, true);
}

void Renderer::drawPreview(const std::vector<PieceType>& preview, float offsetX, float offsetY, float blockSize, const std::vector<Color>& colors) {
    float scaleFactor = currentHeight_ / 1080.0f;
    drawText("NEXT", offsetX, offsetY - 45 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::White);

    float yOffset = 0;
    for (size_t i = 0; i < preview.size() && i < PREVIEW_COUNT; ++i) {
        Piece p(preview[i]);
        const auto& shape = p.getShape();
        int colorIdx = static_cast<int>(preview[i]);
        Color color = (colorIdx >= 0 && colorIdx < static_cast<int>(colors.size())) ? colors[colorIdx] : Color::White;

        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (shape[y][x]) {
                    drawBlock(offsetX + x * blockSize * 0.7f, offsetY + yOffset + y * blockSize * 0.7f, blockSize * 0.7f, color);
                }
            }
        }
        yOffset += blockSize * 3.5f;
    }
}

void Renderer::drawHold(PieceType held, bool hasHeld, float offsetX, float offsetY, float blockSize, const std::vector<Color>& colors) {
    float scaleFactor = currentHeight_ / 1080.0f;
    drawText("HOLD", offsetX, offsetY - 45 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::White);

    if (hasHeld && held != PieceType::None) {
        Piece p(held);
        const auto& shape = p.getShape();
        int colorIdx = static_cast<int>(held);
        Color color = (colorIdx >= 0 && colorIdx < static_cast<int>(colors.size())) ? colors[colorIdx] : Color::White;

        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                if (shape[y][x]) {
                    drawBlock(offsetX + x * blockSize * 0.7f, offsetY + y * blockSize * 0.7f, blockSize * 0.7f, color);
                }
            }
        }
    }
}

void Renderer::drawUI(const Game& game, float offsetX, float offsetY) {
    float scaleFactor = currentHeight_ / 1080.0f;

    drawText("SCORE", offsetX, offsetY, static_cast<int>(30 * scaleFactor), Color::White);
    drawText(std::to_string(game.getScore()), offsetX, offsetY + 38 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White);

    drawText("LEVEL", offsetX, offsetY + 105 * scaleFactor, static_cast<int>(30 * scaleFactor), Color::White);
    drawText(std::to_string(game.getLevel()), offsetX, offsetY + 143 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White);

    drawText("LINES", offsetX, offsetY + 210 * scaleFactor, static_cast<int>(30 * scaleFactor), Color::White);
    drawText(std::to_string(game.getLinesCleared()), offsetX, offsetY + 248 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White);
}

void Renderer::renderMenu(const Menu& menu) {
    bindRenderTarget();
    glClearColor(0.1f, 0.1f, 0.15f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    setupOrtho(currentWidth_, currentHeight_);
    menu.render(this);
}

void Renderer::renderGame(const Game& game) {
    bindRenderTarget();
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    setupOrtho(currentWidth_, currentHeight_);

    float blockSize, boardOffsetX, boardOffsetY;
    calculateLayout(currentWidth_, currentHeight_, blockSize, boardOffsetX, boardOffsetY);

    drawBoard(game.getBoard(), boardOffsetX, boardOffsetY, blockSize);

    if (game.getState() == GameState::Playing) {
        drawGhostPiece(game, boardOffsetX, boardOffsetY, blockSize);
    }

    int colorIdx = static_cast<int>(game.getCurrentPiece().getType());
    Color pieceColor = Color::White;
    if (colorIdx >= 0 && colorIdx < static_cast<int>(game.getSettings().blockColors.size())) {
        pieceColor = game.getSettings().blockColors[colorIdx];
    }
    drawPiece(game.getCurrentPiece(), boardOffsetX, boardOffsetY, blockSize, pieceColor);

    float previewX = boardOffsetX + BOARD_WIDTH * blockSize + 30;
    float previewY = boardOffsetY + 50;
    drawPreview(game.getPreview(), previewX, previewY, blockSize, game.getSettings().blockColors);

    float holdX = boardOffsetX - 150;
    float holdY = boardOffsetY + 50;
    drawHold(game.getHeldPiece(), game.hasHeldPiece(), holdX, holdY, blockSize, game.getSettings().blockColors);

    drawUI(game, previewX, boardOffsetY + PREVIEW_COUNT * blockSize * 3.5f + 50);
}

void Renderer::renderPause() {
    float scaleFactor = currentHeight_ / 1080.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    drawRect(0, 0, currentWidth_, currentHeight_, Color(0, 0, 0, 180));

    drawText("PAUSED", currentWidth_ / 2.0f, currentHeight_ / 2.0f, static_cast<int>(96 * scaleFactor), Color::Yellow, true, true, true);
    drawText("Press P to resume", currentWidth_ / 2.0f, currentHeight_ / 2.0f + 90 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::White, true, true);
    glDisable(GL_BLEND);
}

void Renderer::renderGameOver(int score, int level, int lines) {
    float scaleFactor = currentHeight_ / 1080.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    drawRect(0, 0, currentWidth_, currentHeight_, Color(0, 0, 0, 200));

    drawText("GAME OVER", currentWidth_ / 2.0f, currentHeight_ / 2.0f - 120 * scaleFactor, static_cast<int>(96 * scaleFactor), Color::Red, true, true, true);
    drawText("Score: " + std::to_string(score), currentWidth_ / 2.0f, currentHeight_ / 2.0f - 15 * scaleFactor, static_cast<int>(48 * scaleFactor), Color::White, true, true);
    drawText("Level: " + std::to_string(level), currentWidth_ / 2.0f, currentHeight_ / 2.0f + 45 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White, true, true);
    drawText("Lines: " + std::to_string(lines), currentWidth_ / 2.0f, currentHeight_ / 2.0f + 98 * scaleFactor, static_cast<int>(42 * scaleFactor), Color::White, true, true);
    drawText("Press ENTER for menu", currentWidth_ / 2.0f, currentHeight_ / 2.0f + 180 * scaleFactor, static_cast<int>(36 * scaleFactor), Color::Yellow, true, true);
    glDisable(GL_BLEND);
}

void Renderer::presentWithShader() {
    glUseProgram_ptr(shaderProgram_);

    glActiveTexture_ptr(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, screenTexture_);
    glUniform1i_ptr(glGetUniformLocation_ptr(shaderProgram_, "source"), 0);

    glUniform2f_ptr(glGetUniformLocation_ptr(shaderProgram_, "OutputSize"), static_cast<float>(currentWidth_), static_cast<float>(currentHeight_));
    glUniform2f_ptr(glGetUniformLocation_ptr(shaderProgram_, "TextureSize"), static_cast<float>(currentWidth_), static_cast<float>(currentHeight_));
    glUniform2f_ptr(glGetUniformLocation_ptr(shaderProgram_, "InputSize"), static_cast<float>(currentWidth_), static_cast<float>(currentHeight_));

    presentTexture();

    glUseProgram_ptr(0);
}

void Renderer::presentTexture() {
    glActiveTexture_ptr(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, screenTexture_);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glColor4ub(255, 255, 255, 255);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, -1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f, 1.0f);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    if (blendWasEnabled) {
        glEnable(GL_BLEND);
    }

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void Renderer::present() {
    if (renderTargetReady_) {
        glBindFramebuffer_ptr(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, windowWidth_, windowHeight_);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glViewport(viewX_, viewY_, currentWidth_, currentHeight_);

        if (shaderEnabled_ && shaderProgram_ != 0) {
            presentWithShader();
        } else {
            glUseProgram_ptr(0);
            presentTexture();
        }
    }
    SDL_GL_MakeCurrent(window_, glContext_);
    SDL_GL_SwapWindow(window_);
}

} // namespace retris