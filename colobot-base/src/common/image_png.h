/*
 * This file is part of the Colobot: Gold Edition source code
 * Copyright (C) 2001-2023, Daniel Roux, EPSITEC SA & TerranovaTeam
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
 * \file common/image_png.h
 * \brief Saving an SDL surface as PNG: image_png.cpp with libpng,
 * image_png_sdl.cpp with SDL_image
 */

#pragma once

#include <string>

struct SDL_Surface;

/// Writes \a surf to \a filename in the save directory; on failure, says why in \a error
bool PNGSaveSurface(const char *filename, SDL_Surface *surf, std::string& error);
