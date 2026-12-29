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

#include "graphics/minigl/mg_renderers.h"

#include "graphics/minigl/mg_device.h"
#include "graphics/minigl/mgl.h"

#include "graphics/core/texture.h"
#include "graphics/core/transparency.h"

#include <glm/ext.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstddef>
#include <cstring>

using namespace Gfx;

namespace
{

GLenum Mode(PrimitiveType type)
{
    switch (type)
    {
    case PrimitiveType::TRIANGLES:      return GL_TRIANGLES;
    case PrimitiveType::TRIANGLE_STRIP: return GL_TRIANGLE_STRIP;
    case PrimitiveType::TRIANGLE_FAN:   return GL_TRIANGLE_FAN;
    default:                            return 0;   // no lines or points in 'T'
    }
}

void BindTexture(unsigned int id)
{
    if (id == 0)
    {
        glDisable(GL_TEXTURE_2D);
        return;
    }
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, id);
}

void Unlit()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
}

//! Colours as bytes: the vertices' times a uniform colour
template<typename V>
const unsigned char* Modulate(std::vector<unsigned char>& out, const V* v, int count, const glm::vec4& c)
{
    out.resize(4 * count);
    for (int i = 0; i < count; i++)
        for (int k = 0; k < 4; k++)
            out[4*i + k] = static_cast<unsigned char>(v[i].color[k] * glm::clamp(c[k], 0.0f, 1.0f) + 0.5f);
    return out.data();
}

void Arrays3D(const Vertex3D* v, bool normals, bool colors)
{
    const GLsizei stride = sizeof(Vertex3D);
    auto base = reinterpret_cast<const char*>(v);

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, stride, base + offsetof(Vertex3D, position));
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, stride, base + offsetof(Vertex3D, uv));
    if (normals)
    {
        glEnableClientState(GL_NORMAL_ARRAY);
        glNormalPointer(GL_FLOAT, stride, base + offsetof(Vertex3D, normal));
    }
    else
        glDisableClientState(GL_NORMAL_ARRAY);
    if (colors)
    {
        glEnableClientState(GL_COLOR_ARRAY);
        glColorPointer(4, GL_UNSIGNED_BYTE, stride, base + offsetof(Vertex3D, color));
    }
    else
        glDisableClientState(GL_COLOR_ARRAY);
}

//! true if minigl draws two textures at once (a server with 'G')
bool TwoUnits()
{
    static int two = -1;
    if (two < 0)
    {
        auto e = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        two = e != nullptr && std::strstr(e, "GL_ARB_multitexture") != nullptr;
    }
    return two != 0;
}

bool WantDetail(CMGDevice* device, unsigned int detail)
{
    return detail != 0 && device->GetTransparency() == TransparencyMode::NONE;
}

/**
 * The detail texture on unit 1, multiplied in as the albedo is drawn,
 * as the GL 3.3 shader does; false where minigl has one unit, and
 * DetailPass is to follow instead
 */
bool DetailUnit(CMGDevice* device, unsigned int detail, const Vertex3D* v)
{
    if (!WantDetail(device, detail) || !TwoUnits())
        return false;

    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, detail);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glActiveTexture(GL_TEXTURE0);
    glClientActiveTexture(GL_TEXTURE1);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex3D), reinterpret_cast<const char*>(v) + offsetof(Vertex3D, uv2));
    glClientActiveTexture(GL_TEXTURE0);
    return true;
}

void DetailUnitOff()
{
    glActiveTexture(GL_TEXTURE1);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
    glClientActiveTexture(GL_TEXTURE1);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}

//! The detail texture, multiplied in by a second pass at equal depth
void DetailPass(CMGDevice* device, unsigned int detail, GLenum mode, int count, const Vertex3D* v)
{
    if (!WantDetail(device, detail))
        return;

    Unlit();
    glDisableClientState(GL_COLOR_ARRAY);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex3D), reinterpret_cast<const char*>(v) + offsetof(Vertex3D, uv2));
    BindTexture(detail);
    glEnable(GL_BLEND);
    glBlendFunc(GL_DST_COLOR, GL_ZERO);
    glDepthFunc(GL_EQUAL);
    glDepthMask(GL_FALSE);

    glDrawArrays(mode, 0, count);

    glDepthFunc(GL_LESS);
    glDepthMask(device->GetDepthMask() ? GL_TRUE : GL_FALSE);
    glDisable(GL_BLEND);
}

//! The albedo drawn, and the detail texture with it or after it
void DrawWithDetail(CMGDevice* device, unsigned int detail, GLenum mode, int count, const Vertex3D* v)
{
    if (DetailUnit(device, detail, v))
    {
        glDrawArrays(mode, 0, count);
        DetailUnitOff();
        return;
    }
    glDrawArrays(mode, 0, count);
    DetailPass(device, detail, mode, count, v);
}

} // namespace

void MGMatrices::SetView(const glm::mat4& matrix)
{
    glm::mat4 scale(1.0f);
    scale[2][2] = -1.0f;
    view = scale * matrix;
}

void MGMatrices::Load() const
{
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(glm::value_ptr(projection));
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(glm::value_ptr(view * model));
}

void MGLighting::Apply(const MGMatrices& m) const
{
    float zero[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

    glEnable(GL_LIGHTING);

    if (enabled)
    {
        // the light's direction is in world space: transform it by the view only
        glMatrixMode(GL_MODELVIEW);
        glLoadMatrixf(glm::value_ptr(m.view));
        glm::vec4 dir(glm::normalize(glm::vec3(lightPosition)), 0.0f);
        glLightfv(GL_LIGHT0, GL_POSITION, glm::value_ptr(dir));
        glLoadMatrixf(glm::value_ptr(m.view * m.model));

        float dif[4], amb[4], emi[4];
        for (int k = 0; k < 3; k++)
        {
            dif[k] = lightColor[k] * lightIntensity * albedo[k];
            amb[k] = skyColor[k] * skyIntensity * albedo[k];
            emi[k] = emissive[k];
        }
        dif[3] = amb[3] = emi[3] = 1.0f;

        glEnable(GL_LIGHT0);
        glLightfv(GL_LIGHT0, GL_AMBIENT, zero);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emi);
    }
    else
    {
        // unlit: the colour times the albedo colour
        float amb[4] = { albedo.r, albedo.g, albedo.b, 1.0f };
        glDisable(GL_LIGHT0);
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, zero);
    }

    if (fogMax > fogMin && fogMin < 1e5f)
    {
        float col[4] = { fogColor.r, fogColor.g, fogColor.b, 1.0f };
        glEnable(GL_FOG);
        glFogf(GL_FOG_START, fogMin);
        glFogf(GL_FOG_END, fogMax);
        glFogfv(GL_FOG_COLOR, col);
    }
    else
        glDisable(GL_FOG);
}

// UI

CMGUIRenderer::CMGUIRenderer(CMGDevice* device)
    : m_device(device)
{
    m_projection = glm::ortho(0.0f, 1.0f, 0.0f, 1.0f);
}

void CMGUIRenderer::SetProjection(float left, float right, float bottom, float top)
{
    m_projection = glm::ortho(left, right, bottom, top);
}

void CMGUIRenderer::SetTexture(const Texture& texture)
{
    m_texture = texture.id;
}

void CMGUIRenderer::SetColor(const glm::vec4& color)
{
    m_color = color;
}

void CMGUIRenderer::SetTransparency(TransparencyMode mode)
{
    m_device->SetTransparency(mode);
}

Vertex2D* CMGUIRenderer::BeginPrimitive(PrimitiveType type, int count)
{
    return BeginPrimitives(type, 1, &count);
}

Vertex2D* CMGUIRenderer::BeginPrimitives(PrimitiveType type, int drawCount, const int* counts)
{
    int total = 0;
    m_counts.assign(counts, counts + drawCount);
    for (int i = 0; i < drawCount; i++)
        total += counts[i];
    m_type = type;
    m_buffer.assign(total, Vertex2D{});
    return m_buffer.data();
}

bool CMGUIRenderer::EndPrimitive()
{
    GLenum mode = Mode(m_type);
    int total = static_cast<int>(m_buffer.size());

    if (mode == 0 || total == 0)
        return true;

    m_device->SetDepthTest(false);
    m_device->SetCullFace(CullFace::NONE);
    Unlit();
    glDisable(GL_ALPHA_TEST);
    BindTexture(m_texture);

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(glm::value_ptr(m_projection));
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const GLsizei stride = sizeof(Vertex2D);
    auto base = reinterpret_cast<const char*>(m_buffer.data());
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, stride, base + offsetof(Vertex2D, position));
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, stride, base + offsetof(Vertex2D, uv));
    glDisableClientState(GL_NORMAL_ARRAY);
    // the vertices' colours only: the GL 3.3 UI shader ignores SetColor too
    glEnableClientState(GL_COLOR_ARRAY);
    glColorPointer(4, GL_UNSIGNED_BYTE, stride, base + offsetof(Vertex2D, color));

    int first = 0;
    for (int n : m_counts)
    {
        glDrawArrays(mode, first, n);
        first += n;
    }
    return true;
}

// Terrain

CMGTerrainRenderer::CMGTerrainRenderer(CMGDevice* device)
    : m_device(device)
{
}

void CMGTerrainRenderer::Begin()
{
    m_device->SetDepthTest(true);
    m_device->SetDepthMask(true);
    m_device->SetCullFace(CullFace::BACK);
    m_device->SetTransparency(TransparencyMode::NONE);
    glDisable(GL_ALPHA_TEST);
    m_albedoTexture = 0;
    m_detailTexture = 0;
}

void CMGTerrainRenderer::End()
{
    m_albedoTexture = 0;
    m_detailTexture = 0;
}

void CMGTerrainRenderer::SetProjectionMatrix(const glm::mat4& matrix) { m_matrices.projection = matrix; }
void CMGTerrainRenderer::SetViewMatrix(const glm::mat4& matrix) { m_matrices.SetView(matrix); }
void CMGTerrainRenderer::SetModelMatrix(const glm::mat4& matrix) { m_matrices.model = matrix; }
void CMGTerrainRenderer::SetAlbedoColor(const Color& color) { m_lighting.albedo = color; }
void CMGTerrainRenderer::SetAlbedoTexture(const Texture& texture) { m_albedoTexture = texture.id; }
void CMGTerrainRenderer::SetEmissiveColor(const Color& color) { m_lighting.emissive = color; }
void CMGTerrainRenderer::SetEmissiveTexture(const Texture& texture) {}
void CMGTerrainRenderer::SetMaterialParams(float roughness, float metalness, float aoStrength) {}
void CMGTerrainRenderer::SetMaterialTexture(const Texture& texture) {}
void CMGTerrainRenderer::SetDetailTexture(const Texture& texture) { m_detailTexture = texture.id; }
void CMGTerrainRenderer::SetShadowMap(const Texture& texture) {}
void CMGTerrainRenderer::SetShadowParams(int count, const ShadowParam* params) {}

void CMGTerrainRenderer::SetLight(const glm::vec4& position, const float& intensity, const glm::vec3& color)
{
    m_lighting.lightPosition = position;
    m_lighting.lightIntensity = intensity;
    m_lighting.lightColor = color;
}

void CMGTerrainRenderer::SetSky(const Color& color, float intensity)
{
    m_lighting.skyColor = color;
    m_lighting.skyIntensity = intensity;
}

void CMGTerrainRenderer::SetFog(float min, float max, const glm::vec3& color)
{
    m_lighting.fogMin = min;
    m_lighting.fogMax = max;
    m_lighting.fogColor = color;
}

void CMGTerrainRenderer::DrawObject(const glm::mat4& matrix, const CVertexBuffer* buffer)
{
    GLenum mode = Mode(buffer->GetType());
    int count = static_cast<int>(buffer->Size());

    if (mode == 0 || count == 0)
        return;

    m_matrices.model = matrix;
    m_matrices.Load();
    m_lighting.Apply(m_matrices);
    BindTexture(m_albedoTexture);
    Arrays3D(buffer->Data(), true, true);
    DrawWithDetail(m_device, m_detailTexture, mode, count, buffer->Data());
}

// Objects

CMGObjectRenderer::CMGObjectRenderer(CMGDevice* device)
    : m_device(device)
{
}

void CMGObjectRenderer::Begin()
{
    m_device->SetDepthTest(true);
    m_device->SetDepthMask(true);
    m_device->SetTransparency(TransparencyMode::NONE);
    m_device->SetCullFace(CullFace::BACK);
    SetUVTransform({ 0.0f, 0.0f }, { 1.0f, 1.0f });
    SetAlphaScissor(0.0f);
    SetFog(1e+6f, 1e+6f, {});
    SetEmissiveColor({ 0, 0, 0, 0 });
    SetAlbedoColor({ 1, 1, 1, 1 });
    SetRecolor(false);
    m_albedoTexture = 0;
    m_detailTexture = 0;
}

void CMGObjectRenderer::End()
{
    glDisable(GL_ALPHA_TEST);
}

void CMGObjectRenderer::SetProjectionMatrix(const glm::mat4& matrix) { m_matrices.projection = matrix; }
void CMGObjectRenderer::SetViewMatrix(const glm::mat4& matrix) { m_matrices.SetView(matrix); }
void CMGObjectRenderer::SetModelMatrix(const glm::mat4& matrix) { m_matrices.model = matrix; }
void CMGObjectRenderer::SetAlbedoColor(const Color& color) { m_lighting.albedo = color; }
void CMGObjectRenderer::SetAlbedoTexture(const Texture& texture) { m_albedoTexture = texture.id; }
void CMGObjectRenderer::SetEmissiveColor(const Color& color) { m_lighting.emissive = color; }
void CMGObjectRenderer::SetEmissiveTexture(const Texture& texture) {}
void CMGObjectRenderer::SetMaterialParams(float roughness, float metalness, float aoStrength) {}
void CMGObjectRenderer::SetMaterialTexture(const Texture& texture) {}
void CMGObjectRenderer::SetDetailTexture(const Texture& texture) { m_detailTexture = texture.id; }
void CMGObjectRenderer::SetShadowMap(const Texture& texture) {}
void CMGObjectRenderer::SetShadowParams(int count, const ShadowParam* params) {}
void CMGObjectRenderer::SetLighting(bool enabled) { m_lighting.enabled = enabled; }

void CMGObjectRenderer::SetLight(const glm::vec4& position, const float& intensity, const glm::vec3& color)
{
    m_lighting.lightPosition = position;
    m_lighting.lightIntensity = intensity;
    m_lighting.lightColor = color;
}

void CMGObjectRenderer::SetSky(const Color& color, float intensity)
{
    m_lighting.skyColor = color;
    m_lighting.skyIntensity = intensity;
}

void CMGObjectRenderer::SetFog(float min, float max, const glm::vec3& color)
{
    m_lighting.fogMin = min;
    m_lighting.fogMax = max;
    m_lighting.fogColor = color;
}

void CMGObjectRenderer::SetAlphaScissor(float alpha)
{
    m_alphaScissor = alpha;
}

void CMGObjectRenderer::SetRecolor(bool enabled, const glm::vec3& from, const glm::vec3& to, float threshold)
{
    m_recolor = enabled;
    m_recolorFrom = from;
    m_recolorTo = to;
    m_recolorThreshold = threshold;
}

void CMGObjectRenderer::SetDepthTest(bool enabled) { m_device->SetDepthTest(enabled); }
void CMGObjectRenderer::SetDepthMask(bool enabled) { m_device->SetDepthMask(enabled); }
void CMGObjectRenderer::SetCullFace(CullFace mode) { m_device->SetCullFace(mode); }
void CMGObjectRenderer::SetTransparency(TransparencyMode mode) { m_device->SetTransparency(mode); }

void CMGObjectRenderer::SetUVTransform(const glm::vec2& offset, const glm::vec2& scale)
{
    m_uvOffset = offset;
    m_uvScale = scale;
}

void CMGObjectRenderer::SetTriplanarMode(bool enabled) { m_triplanar = enabled; }
void CMGObjectRenderer::SetTriplanarScale(float scale) {}

void CMGObjectRenderer::DrawObject(const CVertexBuffer* buffer)
{
    Draw(buffer->GetType(), static_cast<int>(buffer->Size()), buffer->Data());
}

void CMGObjectRenderer::DrawPrimitive(PrimitiveType type, int count, const Vertex3D* vertices)
{
    Draw(type, count, vertices);
}

void CMGObjectRenderer::DrawPrimitives(PrimitiveType type, int drawCount, int count[], const Vertex3D* vertices)
{
    for (int i = 0; i < drawCount; i++)
    {
        Draw(type, count[i], vertices);
        vertices += count[i];
    }
}

void CMGObjectRenderer::Draw(PrimitiveType type, int count, const Vertex3D* v)
{
    GLenum mode = Mode(type);

    if (mode == 0 || count <= 0)
        return;

    unsigned int id = m_albedoTexture;
    if (id != 0 && m_recolor)
        id = m_device->GetRecoloredTexture(id, m_recolorFrom, m_recolorTo, m_recolorThreshold);
    BindTexture(id);

    if (m_alphaScissor > 0.0f)
    {
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GEQUAL, m_alphaScissor);
    }
    else
        glDisable(GL_ALPHA_TEST);

    // the uv transform and the albedo's alpha go in a copy
    bool uv = m_uvOffset != glm::vec2(0.0f) || m_uvScale != glm::vec2(1.0f);
    float a = glm::clamp(m_lighting.albedo.a, 0.0f, 1.0f);
    if (uv || a != 1.0f)
    {
        m_copy.assign(v, v + count);
        for (auto& c : m_copy)
        {
            c.uv = c.uv * m_uvScale + m_uvOffset;
            c.color.a = static_cast<unsigned char>(c.color.a * a + 0.5f);
        }
        v = m_copy.data();
    }

    m_matrices.Load();
    m_lighting.Apply(m_matrices);
    Arrays3D(v, true, true);
    DrawWithDetail(m_device, m_triplanar ? 0 : m_detailTexture, mode, count, v);
}

// Particles

CMGParticleRenderer::CMGParticleRenderer(CMGDevice* device)
    : m_device(device)
{
}

void CMGParticleRenderer::Begin()
{
    m_texture = 0;
    m_color = glm::vec4(1.0f);
    m_device->SetDepthTest(true);
    m_device->SetDepthMask(false);
    m_device->SetCullFace(CullFace::NONE);
}

void CMGParticleRenderer::End()
{
    m_texture = 0;
}

void CMGParticleRenderer::SetProjectionMatrix(const glm::mat4& matrix) { m_matrices.projection = matrix; }
void CMGParticleRenderer::SetViewMatrix(const glm::mat4& matrix) { m_matrices.SetView(matrix); }
void CMGParticleRenderer::SetModelMatrix(const glm::mat4& matrix) { m_matrices.model = matrix; }
void CMGParticleRenderer::SetColor(const glm::vec4& color) { m_color = color; }
void CMGParticleRenderer::SetTexture(const Texture& texture) { m_texture = texture.id; }
void CMGParticleRenderer::SetTransparency(TransparencyMode mode) { m_device->SetTransparency(mode); }

void CMGParticleRenderer::DrawParticle(PrimitiveType type, int count, const VertexParticle* v)
{
    GLenum mode = Mode(type);

    if (mode == 0 || count <= 0)
        return;

    Unlit();
    glDisable(GL_ALPHA_TEST);
    BindTexture(m_texture);
    m_matrices.Load();

    const GLsizei stride = sizeof(VertexParticle);
    auto base = reinterpret_cast<const char*>(v);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, stride, base + offsetof(VertexParticle, position));
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glTexCoordPointer(2, GL_FLOAT, stride, base + offsetof(VertexParticle, uv));
    glDisableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glColorPointer(4, GL_UNSIGNED_BYTE, 4, Modulate(m_colors, v, count, m_color));

    glDrawArrays(mode, 0, count);
}
