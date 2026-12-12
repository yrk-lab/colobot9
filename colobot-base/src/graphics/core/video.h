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
 * \file graphics/core/video.h
 * \brief What the application needs from the graphics back end around the
 * window: the device, the context and the swap. Each back end (opengl33,
 * minigl) has its own implementation, chosen by the build.
 */

#pragma once

#include <memory>
#include <string>

struct SDL_Window;

namespace Gfx
{

class CDevice;
struct DeviceConfig;

//! Creates the back end's device; name selects among several, if any
std::unique_ptr<CDevice> CreateDevice(const DeviceConfig &config, const std::string& name);

//! Window flags the back end needs (SDL_WINDOW_OPENGL for GL)
unsigned int VideoWindowFlags();

//! Sets a window attribute before the window is made (SDL_GL_SetAttribute for GL)
void SetVideoAttribute(int attribute, int value);

//! Makes the drawing context for the window; false on failure
bool CreateVideoContext(SDL_Window* window);

//! Frees the drawing context
void DestroyVideoContext();

//! Shows the frame drawn
void SwapVideo(SDL_Window* window);

//! Sets and gets the swap interval (vsync); -1 from Set if not supported
int SetSwapInterval(int interval);
int GetSwapInterval();

} // namespace Gfx
