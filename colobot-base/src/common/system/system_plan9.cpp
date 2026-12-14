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


#include "common/system/system_plan9.h"

#include "common/logger.h"
#include "common/stringutils.h"
#include "common/version.h"

#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>


std::unique_ptr<CSystemUtils> CSystemUtils::Create()
{
    return std::make_unique<CSystemUtilsPlan9>();
}

void CSystemUtilsPlan9::Init(const std::vector<std::string>& args)
{
    m_arguments = args;
}

SystemDialogResult CSystemUtilsPlan9::SystemDialog(SystemDialogType type, const std::string& title, const std::string& message)
{
    return ConsoleSystemDialog(type, title, message);
}

std::filesystem::path CSystemUtilsPlan9::GetSaveDir() const
{
    if constexpr (Version::PORTABLE_SAVES || Version::DEVELOPMENT_BUILD)
    {
        return CSystemUtils::GetSaveDir();
    }
    else
    {
        // Per-user files live in $home/lib on Plan 9
        auto home = GetEnvVar("home");
        if (home.empty())
        {
            GetLogger()->Warn("Unable to find directory for saves - using default directory");
            return CSystemUtils::GetSaveDir();
        }
        std::filesystem::path savegameDir = StrUtils::ToPath(home) / "lib/colobot";
        GetLogger()->Trace("Saved game files are going to %%", savegameDir);
        return savegameDir;
    }
}

std::string CSystemUtilsPlan9::GetEnvVar(const std::string& name) const
{
    char* envVar = getenv(name.c_str());
    if (envVar != nullptr)
    {
        GetLogger()->Trace("Detected environment variable %% = %%", name, envVar);
        return std::string(envVar);
    }
    return "";
}

// Sends data to the plumber, which opens it as its rules say
bool CSystemUtilsPlan9::Plumb(const std::string& data)
{
    char wd[1024];
    if (getcwd(wd, sizeof(wd)) == nullptr)
        wd[0] = '\0';

    std::string msg = "colobot\n\n" + std::string(wd) + "\ntext\n\n" +
        std::to_string(data.size()) + "\n" + data;

    // The plumber takes a message in one write
    int fd = open("/mnt/plumb/send", O_WRONLY);
    if (fd < 0)
    {
        GetLogger()->Error("Failed to open the plumber's send file");
        return false;
    }
    bool ok = write(fd, msg.data(), msg.size()) == static_cast<long>(msg.size());
    close(fd);
    if (!ok)
        GetLogger()->Error("The plumber refused: %%", data);
    return ok;
}

bool CSystemUtilsPlan9::OpenPath(const std::filesystem::path& path)
{
    return Plumb(StrUtils::ToString(path));
}

bool CSystemUtilsPlan9::OpenWebsite(const std::string& url)
{
    return Plumb(url);
}
