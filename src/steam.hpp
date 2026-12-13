// steam.hpp - find Steam, Dota 2 and the folders the game loads mods from.
#pragma once

#include <string>
#include <vector>

namespace steam
{
// HKEY_CURRENT_USER\\Software\\Valve\\Steam\\SteamPath, falling back to Program Files.
std::wstring SteamPath();

// Every library listed in steamapps\\libraryfolders.vdf.
std::vector<std::wstring> LibraryFolders();

// "<library>\\steamapps\\common\\dota 2 beta\\game\\dota", or an empty string.
std::wstring FindDotaFolder();

// The exact process name to look for while the game is up ("dota2" for the usual
// install, "dota2_legacy" for older Linux builds). Empty when the folder is unknown.
std::wstring ProcessNameFor(const std::wstring& dotaFolder);

// Starts the game through Steam.
bool LaunchDota(const std::wstring& extraArguments);

// The -language value Steam would start Dota with, lowercased ("russian", "english").
// Empty when no launch option sets one. Dota's audio language decides which dota_<lang>
// folder the engine mounts, and a launch option overrides that setting.
std::string LaunchLanguage();

// The language Steam has the depot set to, from appmanifest_570.acf. Used only when
// the game has never written boot.vcfg yet. Empty when the manifest cannot be read.
std::string AppLanguage(const std::wstring& dotaFolder);
} // namespace steam
