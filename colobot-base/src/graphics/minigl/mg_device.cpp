/*
 * This file is part of the Colobot: Gold Edition source code
 * Copyright (C) 2001-2021, Daniel Roux, EPSITEC SA & TerranovaTeam
 * http://epsitec.ch; http://colobot.info; http://github.com/colobot
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see http://gnu.org/licenses
 */

#include "graphics/minigl/mg_device.h"

#include "graphics/minigl/mg_renderers.h"
#include "graphics/minigl/mgl.h"

#include "graphics/core/video.h"

#include "common/image.h"
#include "common/logger.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace Gfx
{

// The window side (graphics/core/video.h): minigl draws into a frame of
// its own and shows it at mgswap; it needs no GL context.

unsigned int VideoWindowFlags()
{
    return 0;
}

void SetVideoAttribute(int attribute, int value)
{
}

#ifdef __plan9__
// sdl9: the pointer in a frame of this size, shown scaled into the window
extern "C" void npe_sdl_setframe(int w, int h);
#endif

bool CreateVideoContext(SDL_Window* window)
{
    int w, h;

    SDL_GetWindowSize(window, &w, &h);
    if (mginit(w, h) < 0)
        return false;
#ifdef __plan9__
    // minigl's frame keeps this size when the window is resized: it is
    // drawn scaled to fit, and the pointer must be mapped the same way
    npe_sdl_setframe(w, h);
#endif
    return true;
}

void DestroyVideoContext()
{
}

void SwapVideo(SDL_Window* window)
{
    mgswap();
}

int SetSwapInterval(int interval)
{
    return interval == 0 ? 0 : -1;
}

int GetSwapInterval()
{
    return 0;
}

std::unique_ptr<CDevice> CreateDevice(const DeviceConfig &config, const std::string& name)
{
    if (name == "default" || name == "minigl" || name == "opengl")
        return std::make_unique<CMGDevice>(config);
    return nullptr;
}

// The default framebuffer, the only one (minigl has no offscreen
// targets yet), is graphics/core/framebuffer.cpp's CDefaultFramebuffer

class CMGFrameBufferPixels : public CFrameBufferPixels
{
public:
    explicit CMGFrameBufferPixels(size_t size) : m_pixels(size) {}
    void* GetPixelsData() override { return m_pixels.data(); }
private:
    std::vector<unsigned char> m_pixels;
};

CMGDevice::CMGDevice(const DeviceConfig &config)
    : m_config(config)
{
}

CMGDevice::~CMGDevice()
{
}

std::string CMGDevice::GetName()
{
    return "minigl";
}

bool CMGDevice::Create()
{
    GetLogger()->Info("Creating CDevice - minigl over draw3d");
    GetLogger()->Info("%% %% %%",
        reinterpret_cast<const char*>(glGetString(GL_VENDOR)),
        reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
        reinterpret_cast<const char*>(glGetString(GL_VERSION)));

    m_capabilities.anisotropySupported = false;
    m_capabilities.maxAnisotropy = 1;
    m_capabilities.multisamplingSupported = false;
    m_capabilities.maxSamples = 1;
    m_capabilities.maxLights = 8;
    m_capabilities.maxTextureSize = 4096;
    m_capabilities.multitexturingSupported = false;
    m_capabilities.maxTextures = 1;
    m_capabilities.shadowMappingSupported = IsShadowMappingSupported();
    m_capabilities.framebufferSupported = IsFramebufferSupported();
    // most servers draw on the CPU: shadows make a frame about three times as long
    m_capabilities.shadowMappingByDefault = false;

    glClearColor(0, 0, 0, 0);
    glViewport(0, 0, m_config.size.x, m_config.size.y);
    glEnable(GL_COLOR_MATERIAL);

    m_uiRenderer = std::make_unique<CMGUIRenderer>(this);
    m_terrainRenderer = std::make_unique<CMGTerrainRenderer>(this);
    m_objectRenderer = std::make_unique<CMGObjectRenderer>(this);
    m_particleRenderer = std::make_unique<CMGParticleRenderer>(this);
    m_shadowRenderer = std::make_unique<CMGShadowRenderer>(this);

    FramebufferParams params;
    params.width = m_config.size.x;
    params.height = m_config.size.y;
    params.depth = m_config.depthSize;
    m_framebuffers["default"] = std::make_unique<CDefaultFramebuffer>(params);

    GetLogger()->Info("CDevice created successfully");
    return true;
}

void CMGDevice::Destroy()
{
    m_framebuffers.clear();
    DestroyAllTextures();
    for (auto buffer : m_buffers)
        delete buffer;
    m_buffers.clear();
    m_uiRenderer = nullptr;
    m_terrainRenderer = nullptr;
    m_objectRenderer = nullptr;
    m_particleRenderer = nullptr;
    m_shadowRenderer = nullptr;
}

void CMGDevice::ConfigChanged(const DeviceConfig& newConfig)
{
    m_config = newConfig;
    mgresize(m_config.size.x, m_config.size.y);
#ifdef __plan9__
    // the window was resized (SDL_WINDOWEVENT_SIZE_CHANGED): the frame
    // is its size again, and the pointer maps 1:1
    npe_sdl_setframe(m_config.size.x, m_config.size.y);
#endif
    glViewport(0, 0, m_config.size.x, m_config.size.y);

    FramebufferParams params;
    params.width = m_config.size.x;
    params.height = m_config.size.y;
    params.depth = m_config.depthSize;
    m_framebuffers["default"] = std::make_unique<CDefaultFramebuffer>(params);
}

void CMGDevice::BeginScene()
{
    Clear();
    glDisable(GL_BLEND);
    m_transparency = TransparencyMode::NONE;
    glDisable(GL_DEPTH_TEST);
    m_depthTest = false;
    glDepthMask(GL_TRUE);
    m_depthMask = true;
    glFrontFace(GL_CW);   // as the GL 3.3 device: Colobot's faces are reversed
    m_cullFace = CullFace::NONE;
    glDisable(GL_CULL_FACE);
}

void CMGDevice::EndScene()
{
}

void CMGDevice::Clear()
{
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDepthMask(m_depthMask ? GL_TRUE : GL_FALSE);
}

CUIRenderer* CMGDevice::GetUIRenderer() { return m_uiRenderer.get(); }
CTerrainRenderer* CMGDevice::GetTerrainRenderer() { return m_terrainRenderer.get(); }
CObjectRenderer* CMGDevice::GetObjectRenderer() { return m_objectRenderer.get(); }
CParticleRenderer* CMGDevice::GetParticleRenderer() { return m_particleRenderer.get(); }
CShadowRenderer* CMGDevice::GetShadowRenderer() { return m_shadowRenderer.get(); }

unsigned int CMGDevice::NewName()
{
    if (!m_freeNames.empty())
    {
        unsigned int name = m_freeNames.back();
        m_freeNames.pop_back();
        return name;
    }
    return m_nextName++;
}

// Level 0 and, if wanted, the mipmaps as 2×2 boxes, down to 1×1
void CMGDevice::Upload(unsigned int id, int width, int height, const unsigned char* rgba, bool alpha, bool mipmap)
{
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, alpha ? GL_RGBA : GL_RGB, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    if (!mipmap)
        return;

    std::vector<unsigned char> level(rgba, rgba + 4 * width * height), next;
    int w = width, h = height;
    for (int i = 1; (w > 1 || h > 1) && i <= 12; i++)
    {
        int nw = std::max(w / 2, 1), nh = std::max(h / 2, 1);
        next.assign(4 * nw * nh, 0);
        for (int y = 0; y < nh; y++)
        {
            for (int x = 0; x < nw; x++)
            {
                int x0 = std::min(2 * x, w - 1), x1 = std::min(2 * x + 1, w - 1);
                int y0 = std::min(2 * y, h - 1), y1 = std::min(2 * y + 1, h - 1);
                for (int c = 0; c < 4; c++)
                {
                    int s = level[4 * (y0 * w + x0) + c] + level[4 * (y0 * w + x1) + c]
                          + level[4 * (y1 * w + x0) + c] + level[4 * (y1 * w + x1) + c];
                    next[4 * (y * nw + x) + c] = (s + 2) / 4;
                }
            }
        }
        glTexImage2D(GL_TEXTURE_2D, i, alpha ? GL_RGBA : GL_RGB, nw, nh, 0, GL_RGBA, GL_UNSIGNED_BYTE, next.data());
        level.swap(next);
        w = nw;
        h = nh;
    }
}

// The surface as rows of R, G, B, A bytes
static bool ToRGBA(SDL_Surface* surface, MGTexturePixels& out)
{
    SDL_Surface* rgba = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
    if (rgba == nullptr)
        return false;
    out.width = rgba->w;
    out.height = rgba->h;
    out.rgba.resize(4 * rgba->w * rgba->h);
    SDL_LockSurface(rgba);
    for (int y = 0; y < rgba->h; y++)
        memcpy(&out.rgba[4 * y * rgba->w], static_cast<unsigned char*>(rgba->pixels) + y * rgba->pitch, 4 * rgba->w);
    SDL_UnlockSurface(rgba);
    SDL_FreeSurface(rgba);
    return true;
}

static bool HasAlpha(SDL_Surface* surface, TextureFormat format)
{
    switch (format)
    {
    case TextureFormat::RGB:
    case TextureFormat::BGR:
        return false;
    case TextureFormat::RGBA:
    case TextureFormat::BGRA:
        return true;
    default:
        return surface->format->Amask != 0;
    }
}

Texture CMGDevice::CreateTexture(CImage *image, const TextureCreateParams &params)
{
    ImageData *data = image->GetData();
    if (data == nullptr)
    {
        GetLogger()->Error("Invalid texture data");
        return Texture();
    }
    glm::ivec2 originalSize = image->GetSize();
    if (params.padToNearestPowerOfTwo)
        image->PadToNearestPowerOfTwo();
    Texture tex = CreateTexture(data, params);
    tex.originalSize = originalSize;
    return tex;
}

Texture CMGDevice::CreateTexture(ImageData *data, const TextureCreateParams &params)
{
    Texture result;
    MGTexturePixels px;

    if (data == nullptr || data->surface == nullptr || !ToRGBA(data->surface, px))
    {
        GetLogger()->Error("Invalid texture data");
        return result;
    }
    result.id = NewName();
    result.size = { px.width, px.height };
    result.originalSize = result.size;
    result.alpha = HasAlpha(data->surface, params.format);

    bool mipmap = params.mipmap && params.filter == TextureFilter::TRILINEAR;
    Upload(result.id, px.width, px.height, px.rgba.data(), result.alpha, mipmap);

    GLenum minF = GL_NEAREST, magF = GL_NEAREST;
    switch (params.filter)
    {
    case TextureFilter::NEAREST:
        break;
    case TextureFilter::BILINEAR:
        minF = magF = GL_LINEAR;
        break;
    case TextureFilter::TRILINEAR:
        minF = mipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
        magF = GL_LINEAR;
        break;
    }
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minF);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magF);
    // draw3d always repeats ('T' wraps a replicated src); clamping is not done

    m_pixels[result.id] = std::move(px);
    m_textures.insert(result.id);
    return result;
}

// A shadow map: a depth texture that unit 2 compares with each pixel's
// depth from the light. Pixels in shadow are drawn at ShadowFail of
// their colour; the GL 3.3 shader halves only the sun's light. It is
// held to MaxShadowMap texels a side, drawn by the CPU on most servers.
Texture CMGDevice::CreateDepthTexture(int width, int height, int depth)
{
    const int MaxShadowMap = 1024;
    const float ShadowFail = 0.6f;
    Texture result;

    if (!IsShadowMappingSupported())
        return result;
    result.id = NewName();
    result.size.x = std::min(width, MaxShadowMap);
    result.size.y = std::min(height, MaxShadowMap);
    glBindTexture(GL_TEXTURE_2D, result.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, result.size.x, result.size.y, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FAIL_VALUE_ARB, ShadowFail);
    m_textures.insert(result.id);
    return result;
}

void CMGDevice::UpdateTexture(const Texture& texture, const glm::ivec2& offset, ImageData* data, TextureFormat format)
{
    MGTexturePixels px;

    if (texture.id == 0 || data == nullptr || !ToRGBA(data->surface, px))
        return;
    glBindTexture(GL_TEXTURE_2D, texture.id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, offset.x, offset.y, px.width, px.height, GL_RGBA, GL_UNSIGNED_BYTE, px.rgba.data());

    auto it = m_pixels.find(texture.id);
    if (it == m_pixels.end())
        return;
    MGTexturePixels& all = it->second;
    for (int y = 0; y < px.height && offset.y + y < all.height; y++)
    {
        int n = std::min(px.width, all.width - offset.x);
        if (n > 0)
            memcpy(&all.rgba[4 * ((offset.y + y) * all.width + offset.x)], &px.rgba[4 * y * px.width], 4 * n);
    }
}

void CMGDevice::DestroyTexture(const Texture &texture)
{
    if (m_textures.erase(texture.id) == 0)
        return;
    GLuint name = texture.id;
    glDeleteTextures(1, &name);
    m_freeNames.push_back(name);
    m_pixels.erase(texture.id);
    for (auto it = m_recolored.begin(); it != m_recolored.end(); )
    {
        if (it->id == texture.id)
        {
            name = it->name;
            glDeleteTextures(1, &name);
            m_freeNames.push_back(name);
            it = m_recolored.erase(it);
        }
        else
            ++it;
    }
}

void CMGDevice::DestroyAllTextures()
{
    for (unsigned int id : m_textures)
    {
        GLuint name = id;
        glDeleteTextures(1, &name);
    }
    for (auto& r : m_recolored)
    {
        GLuint name = r.name;
        glDeleteTextures(1, &name);
    }
    m_textures.clear();
    m_recolored.clear();
    m_pixels.clear();
    m_freeNames.clear();
    m_nextName = 1;
}

// The object shader's recolouring, once per texture and colours:
// texels whose hue is within threshold of from's take to's hue and
// saturation shift
unsigned int CMGDevice::GetRecoloredTexture(unsigned int id, const glm::vec3& from, const glm::vec3& to, float threshold)
{
    for (auto& r : m_recolored)
        if (r.id == id && r.from == from && r.to == to && r.threshold == threshold)
            return r.name;

    auto it = m_pixels.find(id);
    if (it == m_pixels.end())
        return id;
    const MGTexturePixels& src = it->second;
    ColorHSV f = RGB2HSV(Color(from.r, from.g, from.b, 1.0f));
    ColorHSV t = RGB2HSV(Color(to.r, to.g, to.b, 1.0f));

    std::vector<unsigned char> out(src.rgba);
    for (size_t i = 0; i < out.size(); i += 4)
    {
        Color c(out[i] / 255.0f, out[i + 1] / 255.0f, out[i + 2] / 255.0f, 1.0f);
        ColorHSV hsv = RGB2HSV(c);
        if (std::fabs(hsv.h - f.h) >= threshold)
            continue;
        hsv.h += t.h - f.h;
        hsv.s += t.s - f.s;
        if (hsv.h < 0.0f) hsv.h += 1.0f;
        if (hsv.h > 1.0f) hsv.h -= 1.0f;
        hsv.s = std::clamp(hsv.s, 0.0f, 1.0f);
        Color n = HSV2RGB(hsv);
        out[i] = static_cast<unsigned char>(std::clamp(n.r, 0.0f, 1.0f) * 255.0f + 0.5f);
        out[i + 1] = static_cast<unsigned char>(std::clamp(n.g, 0.0f, 1.0f) * 255.0f + 0.5f);
        out[i + 2] = static_cast<unsigned char>(std::clamp(n.b, 0.0f, 1.0f) * 255.0f + 0.5f);
    }

    unsigned int name = NewName();
    Upload(name, src.width, src.height, out.data(), true, false);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    m_recolored.push_back({ id, from, to, threshold, name });
    return name;
}

CVertexBuffer* CMGDevice::CreateVertexBuffer(PrimitiveType primitiveType, const Vertex3D* vertices, int vertexCount)
{
    auto buffer = new CMGVertexBuffer(primitiveType, vertexCount);
    buffer->SetData(vertices, 0, vertexCount);
    m_buffers.insert(buffer);
    return buffer;
}

void CMGDevice::DestroyVertexBuffer(CVertexBuffer* buffer)
{
    if (m_buffers.erase(buffer) == 0)
        return;
    delete buffer;
}

void CMGDevice::SetViewport(int x, int y, int width, int height)
{
    glViewport(x, y, width, height);
}

void CMGDevice::SetDepthTest(bool enabled)
{
    if (m_depthTest == enabled) return;
    m_depthTest = enabled;
    if (enabled)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);
}

void CMGDevice::SetDepthMask(bool enabled)
{
    if (m_depthMask == enabled) return;
    m_depthMask = enabled;
    glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}

void CMGDevice::SetCullFace(CullFace mode)
{
    if (m_cullFace == mode) return;
    m_cullFace = mode;
    switch (mode)
    {
    case CullFace::NONE:
        glDisable(GL_CULL_FACE);
        break;
    case CullFace::BACK:
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        break;
    case CullFace::FRONT:
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
        break;
    case CullFace::BOTH:
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT_AND_BACK);
        break;
    }
}

void CMGDevice::SetTransparency(TransparencyMode mode)
{
    if (m_transparency == mode) return;
    m_transparency = mode;
    switch (mode)
    {
    case TransparencyMode::NONE:
        glDisable(GL_BLEND);
        break;
    case TransparencyMode::ALPHA:
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        break;
    case TransparencyMode::BLACK:
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
        break;
    case TransparencyMode::WHITE:
        glEnable(GL_BLEND);
        glBlendFunc(GL_DST_COLOR, GL_ZERO);
        break;
    }
}

void CMGDevice::SetColorMask(bool red, bool green, bool blue, bool alpha)
{
    // used only around shadow maps, whose framebuffer has no colour
}

void CMGDevice::SetClearColor(const Color &color)
{
    glClearColor(color.r, color.g, color.b, color.a);
}

void CMGDevice::CopyFramebufferToTexture(Texture& texture, int xOffset, int yOffset, int x, int y, int width, int height)
{
    if (texture.id == 0 || width <= 0 || height <= 0)
        return;
    std::vector<unsigned char> px(4 * width * height);
    glReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glBindTexture(GL_TEXTURE_2D, texture.id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, xOffset, yOffset, width, height, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
}

std::unique_ptr<CFrameBufferPixels> CMGDevice::GetFrameBufferPixels() const
{
    auto pixels = std::make_unique<CMGFrameBufferPixels>(4 * m_config.size.x * m_config.size.y);
    glReadPixels(0, 0, m_config.size.x, m_config.size.y, GL_RGBA, GL_UNSIGNED_BYTE, pixels->GetPixelsData());
    auto p = static_cast<unsigned char*>(pixels->GetPixelsData());
    for (int i = 0; i < m_config.size.x * m_config.size.y; ++i)
        p[4 * i + 3] = 0xFF;
    return pixels;
}

CFramebuffer* CMGDevice::GetFramebuffer(std::string name)
{
    auto it = m_framebuffers.find(name);
    if (it == m_framebuffers.end())
        return nullptr;
    return it->second.get();
}

CFramebuffer* CMGDevice::CreateFramebuffer(std::string name, const FramebufferParams& params)
{
    return nullptr;     // no offscreen targets yet
}

void CMGDevice::DeleteFramebuffer(std::string name)
{
    if (name != "default")
        m_framebuffers.erase(name);
}

bool CMGDevice::IsAnisotropySupported() { return false; }
int CMGDevice::GetMaxAnisotropyLevel() { return 1; }
int CMGDevice::GetMaxSamples() { return 1; }
// shadow maps where minigl has ARB_shadow: a server that runs programs
bool CMGDevice::IsShadowMappingSupported()
{
    auto e = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
    return e != nullptr && std::strstr(e, "GL_ARB_shadow ") != nullptr;
}
int CMGDevice::GetMaxTextureSize() { return 4096; }
// a framebuffer of a depth texture alone, for shadow maps
bool CMGDevice::IsFramebufferSupported() { return IsShadowMappingSupported(); }

} // namespace Gfx
