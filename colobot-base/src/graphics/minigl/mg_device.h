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

/**
 * \file graphics/minigl/mg_device.h
 * \brief The device on minigl: OpenGL 1.1's subset drawn with draw3d's 'T'
 */

#pragma once

#include "graphics/core/device.h"
#include "graphics/core/framebuffer.h"
#include "graphics/core/material.h"
#include "graphics/core/transparency.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace Gfx
{

//! Vertices stay in client memory; minigl reads them from there
class CMGVertexBuffer : public CVertexBuffer
{
public:
    CMGVertexBuffer(PrimitiveType type, size_t size)
        : CVertexBuffer(type, size) {}
    void Update() override {}
};

class CMGUIRenderer;
class CMGTerrainRenderer;
class CMGObjectRenderer;
class CMGParticleRenderer;
class CMGShadowRenderer;

//! A texture's level 0 as RGBA bytes, kept for copies (recolouring)
struct MGTexturePixels
{
    int width = 0;
    int height = 0;
    std::vector<unsigned char> rgba;
};

class CMGDevice : public CDevice
{
public:
    explicit CMGDevice(const DeviceConfig &config);
    ~CMGDevice() override;

    std::string GetName() override;
    bool Create() override;
    void Destroy() override;
    void ConfigChanged(const DeviceConfig &newConfig) override;

    void BeginScene() override;
    void EndScene() override;
    void Clear() override;

    CUIRenderer* GetUIRenderer() override;
    CTerrainRenderer* GetTerrainRenderer() override;
    CObjectRenderer* GetObjectRenderer() override;
    CParticleRenderer* GetParticleRenderer() override;
    CShadowRenderer* GetShadowRenderer() override;

    Texture CreateTexture(CImage *image, const TextureCreateParams &params) override;
    Texture CreateTexture(ImageData *data, const TextureCreateParams &params) override;
    Texture CreateDepthTexture(int width, int height, int depth) override;
    void UpdateTexture(const Texture& texture, const glm::ivec2& offset, ImageData* data, TextureFormat format) override;
    void DestroyTexture(const Texture &texture) override;
    void DestroyAllTextures() override;

    CVertexBuffer* CreateVertexBuffer(PrimitiveType primitiveType, const Vertex3D* vertices, int vertexCount) override;
    void DestroyVertexBuffer(CVertexBuffer*) override;

    void SetViewport(int x, int y, int width, int height) override;
    void SetDepthTest(bool enabled) override;
    void SetDepthMask(bool enabled) override;
    void SetCullFace(CullFace mode) override;
    void SetTransparency(TransparencyMode mode) override;
    void SetColorMask(bool red, bool green, bool blue, bool alpha) override;
    void SetClearColor(const Color &color) override;

    void CopyFramebufferToTexture(Texture& texture, int xOffset, int yOffset, int x, int y, int width, int height) override;
    std::unique_ptr<CFrameBufferPixels> GetFrameBufferPixels() const override;

    CFramebuffer* GetFramebuffer(std::string name) override;
    CFramebuffer* CreateFramebuffer(std::string name, const FramebufferParams& params) override;
    void DeleteFramebuffer(std::string name) override;

    bool IsAnisotropySupported() override;
    int GetMaxAnisotropyLevel() override;
    int GetMaxSamples() override;
    bool IsShadowMappingSupported() override;
    int GetMaxTextureSize() override;
    bool IsFramebufferSupported() override;

    //! The texture as a minigl name of its own, recoloured; made once and kept
    unsigned int GetRecoloredTexture(unsigned int id, const glm::vec3& from, const glm::vec3& to, float threshold);

    bool GetDepthTest() const { return m_depthTest; }
    bool GetDepthMask() const { return m_depthMask; }
    CullFace GetCullFace() const { return m_cullFace; }
    TransparencyMode GetTransparency() const { return m_transparency; }

private:
    unsigned int NewName();
    void Upload(unsigned int id, int width, int height, const unsigned char* rgba, bool alpha, bool mipmap);

    DeviceConfig m_config;

    std::unique_ptr<CMGUIRenderer> m_uiRenderer;
    std::unique_ptr<CMGTerrainRenderer> m_terrainRenderer;
    std::unique_ptr<CMGObjectRenderer> m_objectRenderer;
    std::unique_ptr<CMGParticleRenderer> m_particleRenderer;
    std::unique_ptr<CMGShadowRenderer> m_shadowRenderer;

    std::map<std::string, std::unique_ptr<CFramebuffer>> m_framebuffers;
    std::set<CVertexBuffer*> m_buffers;

    std::set<unsigned int> m_textures;
    std::vector<unsigned int> m_freeNames;
    unsigned int m_nextName = 1;
    std::map<unsigned int, MGTexturePixels> m_pixels;
    struct Recolored
    {
        unsigned int id;
        glm::vec3 from, to;
        float threshold;
        unsigned int name;
    };
    std::vector<Recolored> m_recolored;

    bool m_depthTest = false;
    bool m_depthMask = true;
    CullFace m_cullFace = CullFace::NONE;
    TransparencyMode m_transparency = TransparencyMode::NONE;
};

} // namespace Gfx
