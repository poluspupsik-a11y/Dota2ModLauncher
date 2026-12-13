// settings.hpp - what the window remembers between runs, in one small ini next to
// the exe. Plain text, so a user can fix a broken row by hand.
#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "embedded_resources.hpp"

struct AppSettings
{
    std::string language = "en";
    std::string accent = "lavender";
    bool animations = true;
    bool gridView = true;
    int sortMode = 0;
    bool installedOnly = false;
    std::string launchOptions = "-novid -console -high";
    std::string gameFolder;
};

inline std::filesystem::path SettingsPath(const std::filesystem::path& exeDir)
{
    return exeDir / L"launcher.ini";
}

inline void ParseSettingsLine(AppSettings& settings, std::string line)
{
    // A file saved by an editor may open with a UTF-8 mark; without this the first key
    // would never match and the language would silently fall back to English.
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
        line.erase(0, 3);
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    const std::size_t separator = line.find('=');
    if (separator == std::string::npos)
        return;
    const std::string key = line.substr(0, separator);
    const std::string value = line.substr(separator + 1);
    if (key == "language") settings.language = value;
    else if (key == "accent") settings.accent = value;
    else if (key == "animations") settings.animations = value != "0";
    else if (key == "gridView") settings.gridView = value != "0";
    else if (key == "sortMode") settings.sortMode = std::atoi(value.c_str());
    else if (key == "installedOnly") settings.installedOnly = value != "0";
    else if (key == "launchOptions") settings.launchOptions = value;
    else if (key == "gameFolder") settings.gameFolder = value;
}

inline void ParseSettingsFromString(const std::string& text, AppSettings& settings)
{
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line))
        ParseSettingsLine(settings, line);
}

inline AppSettings LoadSettings(const std::filesystem::path& exeDir)
{
    AppSettings settings;
    std::ifstream input(SettingsPath(exeDir));
    if (input)
    {
        std::string line;
        while (std::getline(input, line))
            ParseSettingsLine(settings, line);
    }
    else
    {
        // No launcher.ini next to the exe: use the one embedded in the build.
        ParseSettingsFromString(kEmbeddedLauncherIni, settings);
    }
    return settings;
}

inline void SaveSettings(const AppSettings& settings, const std::filesystem::path& exeDir)
{
    std::ofstream output(SettingsPath(exeDir), std::ios::trunc);
    output << "language=" << settings.language << '\n';
    output << "accent=" << settings.accent << '\n';
    output << "animations=" << (settings.animations ? 1 : 0) << '\n';
    output << "gridView=" << (settings.gridView ? 1 : 0) << '\n';
    output << "sortMode=" << settings.sortMode << '\n';
    output << "installedOnly=" << (settings.installedOnly ? 1 : 0) << '\n';
    output << "launchOptions=" << settings.launchOptions << '\n';
    output << "gameFolder=" << settings.gameFolder << '\n';
}
