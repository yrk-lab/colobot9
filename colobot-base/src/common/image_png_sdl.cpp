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


// common/image_png_sdl.cpp: PNGSaveSurface with SDL_image's
// IMG_SavePNG_RW, for systems without libpng

#include "common/image_png.h"

#include "common/resources/outputstream.h"

#include <SDL.h>
#include <SDL_image.h>

namespace
{

size_t WriteStream(SDL_RWops *context, const void *ptr, size_t size, size_t num)
{
    auto* file = static_cast<COutputStream*>(context->hidden.unknown.data1);
    file->write(static_cast<const char*>(ptr), size * num);
    return file->good() ? num : 0;
}

int CloseStream(SDL_RWops *context)
{
    SDL_FreeRW(context);
    return 0;
}

} // namespace

bool PNGSaveSurface(const char *filename, SDL_Surface *surf, std::string& error)
{
    COutputStream ostr(filename);
    if (!ostr.is_open())
    {
        error = std::string("Could not open file '") + filename + "' for saving";
        return false;
    }

    SDL_RWops *rw = SDL_AllocRW();
    if (rw == nullptr)
    {
        error = SDL_GetError();
        return false;
    }
    rw->type = SDL_RWOPS_UNKNOWN;
    rw->hidden.unknown.data1 = &ostr;
    rw->write = WriteStream;
    rw->close = CloseStream;

    bool ok = IMG_SavePNG_RW(surf, rw, 1) == 0;
    if (!ok)
        error = IMG_GetError();
    ostr.close();
    return ok;
}
