#include "steam.hpp"

#include <windows.h>
#include <shellapi.h>

#include <algorithm>
#include <cctype>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>

namespace fs = std::filesystem;

namespace steam
{
namespace
{
std::wstring RegistrySteamPath()
{
    wchar_t buffer[MAX_PATH * 2]{};
    DWORD size = sizeof(buffer);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, buffer,
                     &size) == ERROR_SUCCESS)
    {
        return buffer;
    }

    DWORD type = 0;
    size = sizeof(buffer);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath",
                     RRF_RT_REG_SZ, &type, buffer, &size) == ERROR_SUCCESS)
    {
        return buffer;
    }
    return {};
}

// Pulls every "path" value out of libraryfolders.vdf.
std::vector<std::wstring> ParseLibraryFolders(const fs::path& vdf)
{
    std::vector<std::wstring> folders;
    std::ifstream input(vdf);
    if (!input)
        return folders;

    const std::regex pathPattern("\"path\"\\s+\"([^\"]+)\"");
    std::string line;
    while (std::getline(input, line))
    {
        std::smatch match;
        if (std::regex_search(line, match, pathPattern))
        {
            std::string raw = match[1].str();
            std::replace(raw.begin(), raw.end(), '/', '\\');
            folders.push_back(fs::path(raw).wstring());
        }
    }
    return folders;
}

std::string ReadTextFile(const fs::path& file)
{
    std::ifstream input(file, std::ios::binary);
    if (!input)
        return {};
    return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

std::string LowerAscii(std::string text)
{
    for (char& character : text)
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    return text;
}

// The 32-bit account id of whoever Steam has signed in, the way Steam writes it in
// config\loginusers.vdf: "MostRecent" 1 on the active account, otherwise the newest
// timestamp. Empty when the file cannot be read.
std::string CurrentSteamUser(const fs::path& steamRoot)
{
    const std::string text = ReadTextFile(steamRoot / L"config" / L"loginusers.vdf");
    if (text.empty())
        return {};

    static const std::regex userPattern("\"([0-9]{17})\"\\s*\\{([^}]*)\\}");
    static const std::regex recentPattern("\"MostRecent\"\\s*\"([0-9])\"", std::regex::icase);
    static const std::regex stampPattern("\"Timestamp\"\\s*\"([0-9]+)\"", std::regex::icase);
    unsigned long long bestId = 0;
    double bestRank = -1.0;
    for (std::sregex_iterator it(text.begin(), text.end(), userPattern), end; it != end; ++it)
    {
        const std::string body = (*it)[2].str();
        std::smatch recent;
        std::smatch stamp;
        double rank = 0.0;
        if (std::regex_search(body, recent, recentPattern) && recent[1].str() == "1")
            rank = 1e300;
        else if (std::regex_search(body, stamp, stampPattern))
            rank = std::stod(stamp[1].str());
        if (rank > bestRank)
        {
            bestRank = rank;
            bestId = std::stoull((*it)[1].str());
        }
    }
    if (bestId == 0)
        return {};
    // Steam's 64-bit id minus the individual-account offset is the userdata folder name.
    constexpr unsigned long long kIndividualBase = 76561197960265728ULL;
    if (bestId <= kIndividualBase)
        return {};
    return std::to_string(bestId - kIndividualBase);
}

// The LaunchOptions string inside the "570" block of one account's localconfig.vdf,
// with the escapes of the format undone. Empty when the file or the block is missing.
std::string LaunchOptionsOf(const fs::path& localConfig)
{
    const std::string text = ReadTextFile(localConfig);
    if (text.empty())
        return {};

    static const std::regex blockPattern(
        "\"570\"\\s*\\{[\\s\\S]{0,4000}?\"LaunchOptions\"\\s*\"((?:\\\\.|[^\"\\\\])*)\"",
        std::regex::icase | std::regex::optimize);
    std::smatch match;
    if (!std::regex_search(text, match, blockPattern))
        return {};

    const std::string raw = match[1].str();
    std::string out;
    out.reserve(raw.size());
    for (std::size_t index = 0; index < raw.size(); ++index)
    {
        if (raw[index] == '\\' && index + 1 < raw.size())
            ++index;
        out.push_back(raw[index]);
    }
    return out;
}

std::string LanguageOfOptions(const std::string& options)
{
    static const std::regex languagePattern("-language\\s+\"?([A-Za-z]+)", std::regex::icase);
    std::smatch match;
    if (!std::regex_search(options, match, languagePattern))
        return {};
    return LowerAscii(match[1].str());
}
} // namespace

std::wstring SteamPath()
{
    std::wstring path = RegistrySteamPath();
    std::error_code error;
    if (!path.empty() && fs::is_directory(path, error))
        return path;

    for (const wchar_t* drive : {L"C:\\", L"D:\\", L"E:\\", L"F:\\"})
    {
        fs::path candidate = fs::path(drive) / L"Program Files (x86)" / L"Steam";
        if (fs::is_directory(candidate, error))
            return candidate.wstring();
    }
    return {};
}

std::vector<std::wstring> LibraryFolders()
{
    std::vector<std::wstring> folders;
    const std::wstring steamPath = SteamPath();
    if (!steamPath.empty())
    {
        folders.push_back(steamPath);
        const std::vector<std::wstring> extra =
            ParseLibraryFolders(fs::path(steamPath) / L"steamapps" / L"libraryfolders.vdf");
        for (const std::wstring& folder : extra)
            folders.push_back(folder);
    }

    // Last resort: look for obvious library folders on every fixed drive.
    std::error_code error;
    for (const wchar_t* drive : {L"C:\\", L"D:\\", L"E:\\", L"F:\\"})
    {
        fs::path candidate = fs::path(drive) / L"SteamLibrary";
        if (fs::is_directory(candidate / L"steamapps" / L"common", error))
            folders.push_back(candidate.wstring());
    }

    std::sort(folders.begin(), folders.end());
    folders.erase(std::unique(folders.begin(), folders.end()), folders.end());
    return folders;
}

std::wstring FindDotaFolder()
{
    std::error_code error;
    for (const std::wstring& library : LibraryFolders())
    {
        const fs::path dota = fs::path(library) / L"steamapps" / L"common" / L"dota 2 beta" / L"game" / L"dota";
        if (fs::is_directory(dota, error))
            return dota.wstring();
    }
    // Last resort: the game folder directly under a drive root.
    for (const wchar_t* drive : {L"C:\\", L"D:\\", L"E:\\", L"F:\\"})
    {
        const fs::path dota = fs::path(drive) / L"dota 2 beta" / L"game" / L"dota";
        if (fs::is_directory(dota, error))
            return dota.wstring();
    }
    return {};
}

std::wstring ProcessNameFor(const std::wstring& dotaFolder)
{
    if (dotaFolder.empty())
        return {};

    // <game>\dota\.. \bin\win64\dota2.exe sits two levels above the dota folder
    std::error_code error;
    const fs::path game = fs::path(dotaFolder).parent_path();
    for (const wchar_t* relative : {L"bin\\win64\\dota2.exe", L"bin\\win64\\dota2_legacy.exe",
                                    L"..\\bin\\win64\\dota2.exe"})
    {
        const fs::path candidate = game / relative;
        if (fs::is_regular_file(candidate, error))
        {
            std::wstring name = candidate.stem().wstring();
            std::wstring lower = name;
            for (wchar_t& c : lower)
                c = static_cast<wchar_t>(::towlower(c));
            return lower;
        }
    }
    return L"dota2";
}

bool LaunchDota(const std::wstring& extraArguments)
{
    std::wstring url = L"steam://rungameid/570";
    if (!extraArguments.empty())
        url += L"//" + extraArguments + L"%command%";

    const HINSTANCE result = ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(result) > 32;
}

std::string LaunchLanguage()
{
    const std::wstring steamPath = SteamPath();
    if (steamPath.empty())
        return {};

    std::error_code error;
    const fs::path userdata = fs::path(steamPath) / L"userdata";
    const std::string current = CurrentSteamUser(fs::path(steamPath));
    if (!current.empty())
    {
        // The signed-in account is the only one whose options Steam will use. An empty
        // answer here means its options exist and name no language.
        return LanguageOfOptions(LaunchOptionsOf(userdata / fs::path(current) / L"config" / L"localconfig.vdf"));
    }

    // Nobody could be identified: only trust an answer every account that has played
    // Dota agrees on, rather than picking one at random.
    std::set<std::string> answers;
    if (fs::is_directory(userdata, error))
    {
        for (const fs::directory_entry& entry : fs::directory_iterator(userdata, error))
        {
            if (error || !entry.is_directory(error))
                continue;
            const std::wstring name = entry.path().filename().wstring();
            if (name.empty() || name.find_first_not_of(L"0123456789") != std::wstring::npos)
                continue;
            if (!fs::is_directory(entry.path() / L"570", error))
                continue;
            const std::string language =
                LanguageOfOptions(LaunchOptionsOf(entry.path() / L"config" / L"localconfig.vdf"));
            if (!language.empty())
                answers.insert(language);
        }
    }
    return answers.size() == 1 ? *answers.begin() : std::string();
}

std::string AppLanguage(const std::wstring& dotaFolder)
{
    if (dotaFolder.empty())
        return {};
    fs::path manifest = fs::path(dotaFolder);
    // <library>\steamapps\common\dota 2 beta\game\dota -> <library>\steamapps
    for (int level = 0; level < 4; ++level)
        manifest = manifest.parent_path();
    const std::string text = ReadTextFile(manifest / L"appmanifest_570.acf");
    if (text.empty())
        return {};
    static const std::regex languagePattern("\"language\"\\s+\"([^\"]+)\"", std::regex::icase);
    std::smatch match;
    if (!std::regex_search(text, match, languagePattern))
        return {};
    return LowerAscii(match[1].str());
}
} // namespace steam
