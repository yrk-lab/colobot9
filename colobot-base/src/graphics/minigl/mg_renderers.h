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
 * \file graphics/minigl/mg_renderers.h
 * \brief The five renderers on minigl's GL 1.1 subset
 *
 * What the GL 3.3 shaders do per pixel is done per vertex or in passes:
 * lighting per vertex, fog as minigl's scale and add, the detail texture
 * as a second pass multiplying at equal depth, or on unit 1, and the
 * shadow map compared on unit 2 at places in it found per vertex. See
 * draw3d doc/colobot.md.
 */

#pragma once

#include "graphics/core/color.h"
#include "graphics/core/renderers.h"
#include "graphics/core/vertex.h"

#include <glm/glm.hpp>

#include <vector>

namespace Gfx
{

class CMGDevice;

//! The matrices, as each 3D renderer has them
struct MGMatrices
{
    glm::mat4 projection{ 1.0f };
    glm::mat4 view{ 1.0f };     // with Colobot's z flipped, as the GL 3.3 shaders have it
    glm::mat4 model{ 1.0f };

    void SetView(const glm::mat4& matrix);
    void Load() const;
};

//! Lighting and fog, shared by the terrain and object renderers
struct MGLighting
{
    bool enabled = true;
    glm::vec4 lightPosition{ 0.0f, 1.0f, 0.0f, 0.0f };
    float lightIntensity = 1.0f;
    glm::vec3 lightColor{ 1.0f };
    Color skyColor{ 1.0f, 1.0f, 1.0f, 1.0f };
    float skyIntensity = 1.0f;
    Color albedo{ 1.0f, 1.0f, 1.0f, 1.0f };
    Color emissive{ 0.0f, 0.0f, 0.0f, 0.0f };
    float fogMin = 1e6f, fogMax = 1e6f;
    glm::vec3 fogColor{ 0.0f };

    void Apply(const MGMatrices& m) const;
};

/**
 * The shadow map and the light's regions in it, as the terrain and
 * object renderers get them: Draw draws with the map on unit 2, each
 * triangle by the smallest region that holds it, or lit where none does
 */
class MGShadows
{
public:
    void SetMap(const Texture& texture);
    void SetParams(int count, const ShadowParam* params);
    void Draw(int mode, int count, const Vertex3D* v, const glm::mat4& model);

private:
    int Region(const glm::vec4& p) const;
    void Triangles(int mode, int count);
    void DrawRegion(int region, const Vertex3D* v);

    unsigned int m_map = 0;
    int m_count = 0;
    ShadowParam m_params[4];
    std::vector<glm::vec4> m_world;
    std::vector<int> m_region;
    std::vector<unsigned int> m_index[5];   // each region's triangles, then the lit ones
    std::vector<float> m_coords;
};

class CMGUIRenderer : public CUIRenderer
{
public:
    explicit CMGUIRenderer(CMGDevice* device);

    void SetProjection(float left, float right, float bottom, float top) override;
    void SetTexture(const Texture& texture) override;
    void SetColor(const glm::vec4& color) override;
    void SetTransparency(TransparencyMode mode) override;

    Vertex2D* BeginPrimitive(PrimitiveType type, int count) override;
    Vertex2D* BeginPrimitives(PrimitiveType type, int drawCount, const int* counts) override;
    bool EndPrimitive() override;

private:
    CMGDevice* const m_device;
    glm::mat4 m_projection{ 1.0f };
    unsigned int m_texture = 0;
    glm::vec4 m_color{ 1.0f };
    PrimitiveType m_type{};
    std::vector<int> m_counts;
    std::vector<Vertex2D> m_buffer;
    std::vector<unsigned char> m_colors;
};

class CMGTerrainRenderer : public CTerrainRenderer
{
public:
    explicit CMGTerrainRenderer(CMGDevice* device);

    void Begin() override;
    void End() override;

    void SetProjectionMatrix(const glm::mat4& matrix) override;
    void SetViewMatrix(const glm::mat4& matrix) override;
    void SetModelMatrix(const glm::mat4& matrix) override;

    void SetAlbedoColor(const Color& color) override;
    void SetAlbedoTexture(const Texture& texture) override;
    void SetEmissiveColor(const Color& color) override;
    void SetEmissiveTexture(const Texture& texture) override;
    void SetMaterialParams(float roughness, float metalness, float aoStrength) override;
    void SetMaterialTexture(const Texture& texture) override;
    void SetDetailTexture(const Texture& texture) override;
    void SetShadowMap(const Texture& texture) override;

    void SetLight(const glm::vec4& position, const float& intensity, const glm::vec3& color) override;
    void SetSky(const Color& color, float intensity) override;
    void SetShadowParams(int count, const ShadowParam* params) override;
    void SetFog(float min, float max, const glm::vec3& color) override;

    void DrawObject(const glm::mat4& matrix, const CVertexBuffer* buffer) override;

private:
    CMGDevice* const m_device;
    MGMatrices m_matrices;
    MGLighting m_lighting;
    unsigned int m_albedoTexture = 0;
    unsigned int m_detailTexture = 0;
    MGShadows m_shadows;
};

class CMGObjectRenderer : public CObjectRenderer
{
public:
    explicit CMGObjectRenderer(CMGDevice* device);

    void Begin() override;
    void End() override;

    void SetProjectionMatrix(const glm::mat4& matrix) override;
    void SetViewMatrix(const glm::mat4& matrix) override;
    void SetModelMatrix(const glm::mat4& matrix) override;

    void SetAlbedoColor(const Color& color) override;
    void SetAlbedoTexture(const Texture& texture) override;
    void SetEmissiveColor(const Color& color) override;
    void SetEmissiveTexture(const Texture& texture) override;
    void SetMaterialParams(float roughness, float metalness, float aoStrength) override;
    void SetMaterialTexture(const Texture& texture) override;
    void SetDetailTexture(const Texture& texture) override;
    void SetShadowMap(const Texture& texture) override;

    void SetLighting(bool enabled) override;
    void SetLight(const glm::vec4& position, const float& intensity, const glm::vec3& color) override;
    void SetSky(const Color& color, float intensity) override;
    void SetShadowParams(int count, const ShadowParam* params) override;
    void SetFog(float min, float max, const glm::vec3& color) override;

    void SetAlphaScissor(float alpha) override;
    void SetRecolor(bool enabled, const glm::vec3& from = {}, const glm::vec3& to = {}, float threshold = {}) override;

    void SetDepthTest(bool enabled) override;
    void SetDepthMask(bool enabled) override;
    void SetCullFace(CullFace mode) override;
    void SetTransparency(TransparencyMode mode) override;

    void SetUVTransform(const glm::vec2& offset, const glm::vec2& scale) override;
    void SetTriplanarMode(bool enabled) override;
    void SetTriplanarScale(float scale) override;

    void DrawObject(const CVertexBuffer* buffer) override;
    void DrawPrimitive(PrimitiveType type, int count, const Vertex3D* vertices) override;
    void DrawPrimitives(PrimitiveType type, int drawCount, int count[], const Vertex3D* vertices) override;

private:
    void Draw(PrimitiveType type, int count, const Vertex3D* vertices);

    CMGDevice* const m_device;
    MGMatrices m_matrices;
    MGLighting m_lighting;
    unsigned int m_albedoTexture = 0;
    unsigned int m_detailTexture = 0;
    float m_alphaScissor = 0.0f;
    bool m_recolor = false;
    glm::vec3 m_recolorFrom{}, m_recolorTo{};
    float m_recolorThreshold = 0.0f;
    glm::vec2 m_uvOffset{ 0.0f }, m_uvScale{ 1.0f };
    bool m_triplanar = false;
    std::vector<Vertex3D> m_copy;
    MGShadows m_shadows;
};

class CMGParticleRenderer : public CParticleRenderer
{
public:
    explicit CMGParticleRenderer(CMGDevice* device);

    void Begin() override;
    void End() override;

    void SetProjectionMatrix(const glm::mat4& matrix) override;
    void SetViewMatrix(const glm::mat4& matrix) override;
    void SetModelMatrix(const glm::mat4& matrix) override;

    void SetColor(const glm::vec4& color) override;
    void SetTexture(const Texture& texture) override;
    void SetTransparency(TransparencyMode mode) override;

    void DrawParticle(PrimitiveType type, int count, const VertexParticle* vertices) override;

private:
    CMGDevice* const m_device;
    MGMatrices m_matrices;
    glm::vec4 m_color{ 1.0f };
    unsigned int m_texture = 0;
    std::vector<unsigned char> m_colors;
};

//! Depth from the light into the shadow map, through a framebuffer of it
class CMGShadowRenderer : public CShadowRenderer
{
public:
    explicit CMGShadowRenderer(CMGDevice* device);

    void Begin() override;
    void End() override;
    void SetProjectionMatrix(const glm::mat4& matrix) override;
    void SetViewMatrix(const glm::mat4& matrix) override;
    void SetModelMatrix(const glm::mat4& matrix) override;
    void SetTexture(const Texture& texture) override;
    void SetShadowMap(const Texture& texture) override;
    void SetShadowRegion(const glm::vec2& offset, const glm::vec2& scale) override;
    void DrawObject(const CVertexBuffer* buffer, bool transparent) override;

private:
    CMGDevice* const m_device;
    MGMatrices m_matrices;
    unsigned int m_framebuffer = 0;
    unsigned int m_texture = 0;
    int m_width = 0, m_height = 0;
};

} // namespace Gfx
