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
#include <filesystem>
#include <system_error>
#include <fcntl.h>
#include <unistd.h>


// libc's: dup(old, new) makes new a copy of old
extern "C" int dup(int, int);

std::unique_ptr<CSystemUtils> CSystemUtils::Create()
{
    return std::make_unique<CSystemUtilsPlan9>();
}

/*
 * Plain `colobot` in a rio (or riva) window works as it is: the game
 * runs in that window at its size, its files are in $home/lib/colobot
 * (the data in data/ there if it is installed there), and its output
 * goes to $home/lib/colobot/log rather than over the window.
 * -resolution and -datadir still say otherwise.
 */
void CSystemUtilsPlan9::Init(const std::vector<std::string>& args)
{
    m_arguments = args;

    if (access("/dev/winname", F_OK) < 0 || access("/dev/wctl", F_OK) < 0)
    {
        fprintf(stderr, "colobot: run it in a rio or riva window\n");
        exit(1);
    }

    std::string home = GetEnvVar("home");
    if (home.empty())
        return;
    std::string dir = home + "/lib/colobot";
    std::error_code ec;
    std::filesystem::create_directories(StrUtils::ToPath(dir) / "saves", ec);

    // The game's output (the logger writes to stderr) goes to the log
    int fd = open((dir + "/log").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0664);
    if (fd >= 0)
    {
        dup(fd, 1);
        dup(fd, 2);
        if (fd > 2)
            close(fd);
    }
    // log.txt, the logger's own file, beside it
    chdir(dir.c_str());

    bool hasRes = false, hasData = false;
    for (const auto& a : args)
    {
        if (a == "-resolution")
            hasRes = true;
        if (a == "-datadir")
            hasData = true;
    }

    // The window's size inside its border; /dev/wctl reads as its
    // rectangle: minx miny maxx maxy, then its state
    if (!hasRes)
    {
        char buf[128];
        int w = open("/dev/wctl", O_RDONLY);
        long n = w >= 0 ? read(w, buf, sizeof buf - 1) : -1;
        if (w >= 0)
            close(w);
        if (n > 0)
        {
            buf[n] = '\0';
            int r[4];
            if (sscanf(buf, "%d %d %d %d", &r[0], &r[1], &r[2], &r[3]) == 4)
            {
                const int border = 4;	// draw.h's Borderwidth
                int dx = r[2] - r[0] - 2*border, dy = r[3] - r[1] - 2*border;
                if (dx > 0 && dy > 0)
                {
                    m_arguments.push_back("-resolution");
                    m_arguments.push_back(std::to_string(dx) + "x" + std::to_string(dy));
                }
            }
        }
    }

    // The data where a user's install puts it, else Config::DATA_DIR
    if (!hasData && std::filesystem::is_directory(StrUtils::ToPath(dir) / "data", ec))
    {
        m_arguments.push_back("-datadir");
        m_arguments.push_back(dir + "/data");
    }
}

SystemDialogResult CSystemUtilsPlan9::SystemDialog(SystemDialogType type, const std::string& title, const std::string& message)
{
    return ConsoleSystemDialog(type, title, message);
}

std::filesystem::path CSystemUtilsPlan9::GetSaveDir() const
{
    // Per-user files live in $home/lib on Plan 9: settings and saved
    // games in $home/lib/colobot/saves, wherever the game is started
    auto home = GetEnvVar("home");
    if (home.empty())
    {
        GetLogger()->Warn("Unable to find directory for saves - using default directory");
        return CSystemUtils::GetSaveDir();
    }
    std::filesystem::path savegameDir = StrUtils::ToPath(home) / "lib/colobot/saves";
    GetLogger()->Trace("Saved game files are going to %%", savegameDir);
    return savegameDir;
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
