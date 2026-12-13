# Dota 2 Mod Launcher - source listing

Built in this folder. This file lists the hand-written sources and the packaging files; the generated preview table (`src/embedded_previews.cpp`, about 8.5 MB) is intentionally left out, because it is a machine-generated blob of the 300 catalog images.

Build: `cmake -S . -B build -G "Visual Studio 18 2026" -A x64`, then `cmake --build build --config Release`. Installer: `ISCC.exe installer\Dota2ModLauncher.iss`.

## How the pieces fit

- `app.cpp` owns the window, the library, the install manifest and the game folder. Dota 2 mounts `game\dota` plus one language layer named by the audio language, so mods go to `game\dota_<language>\pakNN_dir.vpk`; `SelectModFolder` decides the layer, `FreePakSlot` picks 02-99, and `MigrateInstalledFiles` moves installs made by older builds.
- `ui.cpp` draws every screen: header, rail, library, mod card, store, settings, toasts and the update prompt. Text comes through `Tr()` from `i18n.cpp`.
- `steam.cpp` finds Steam and Dota 2, reads the active account's launch options and starts the game.
- `catalog.cpp` loads the catalog, downloads archives and unpacks them with `tar.exe`.
- `update.cpp` checks the HTTPS manifest, verifies the downloaded PE and swaps the running exe on exit.

## CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.21)
project(Dota2ModLauncher LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")

if(MSVC)
    add_compile_options(/utf-8 /permissive-)
    add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR})

add_executable(Launcher WIN32
    src/main.cpp
    src/app.cpp
    src/ui.cpp
    src/i18n.cpp
    src/catalog.cpp
    src/steam.cpp
    src/texture.cpp
    src/embedded_resources.cpp
    src/embedded_previews.cpp
    src/update.cpp
    src/resource.rc
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(Launcher PRIVATE src ${IMGUI_DIR}/backends)
target_link_libraries(Launcher PRIVATE imgui d3d11 dxgi d3dcompiler shell32 advapi32 ole32 windowscodecs comdlg32 winhttp)
set_target_properties(Launcher PROPERTIES OUTPUT_NAME "Launcher")

source_group("src" FILES src/main.cpp src/app.cpp src/ui.cpp src/i18n.cpp src/catalog.cpp
    src/steam.cpp src/texture.cpp src/embedded_resources.cpp src/embedded_previews.cpp src/update.cpp
    src/app.hpp src/theme.hpp src/i18n.hpp src/catalog.hpp src/settings.hpp src/steam.hpp src/texture.hpp src/embedded_resources.hpp src/embedded_previews.hpp src/update.hpp)
```

## installer\Dota2ModLauncher.iss

```ini
; Dota2ModLauncher.iss - per-user installer built with Inno Setup 6.
; Compile: ISCC.exe installer\Dota2ModLauncher.iss

#define AppName "Dota 2 Mod Launcher"
#define AppVersion "1.3.0"
#define AppExe "Launcher.exe"
#define ProjectDir ".."

[Setup]
AppId={{590807EE-D0D7-4A6E-8E09-8394C967DB64}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=Dota 2 Mod Launcher
AppPublisherURL=https://github.com/poluspupsik-a11y/Dota2ModLauncher
AppSupportURL=https://github.com/poluspupsik-a11y/Dota2ModLauncher
AppUpdatesURL=https://github.com/poluspupsik-a11y/Dota2ModLauncher
DefaultDirName={localappdata}\Programs\Dota2ModLauncher
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
DisableWelcomePage=no
PrivilegesRequired=lowest
UsePreviousAppDir=yes
UsePreviousLanguage=yes
UsePreviousTasks=yes
OutputDir={#ProjectDir}\dist
OutputBaseFilename=Setup-Dota2ModLauncher-{#AppVersion}
SetupIconFile={#ProjectDir}\src\launcher.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
english.CreateDesktopIcon=Create a &desktop shortcut
russian.CreateDesktopIcon=Р РЋР С•Р В·Р Т‘Р В°РЎвЂљРЎРЉ РЎРЏРЎР‚Р В»РЎвЂ№Р С” Р Р…Р В° &РЎР‚Р В°Р В±Р С•РЎвЂЎР ВµР С РЎРѓРЎвЂљР С•Р В»Р Вµ
english.LaunchApp=Launch {#AppName}
russian.LaunchApp=Р вЂ”Р В°Р С—РЎС“РЎРѓРЎвЂљР С‘РЎвЂљРЎРЉ {#AppName}

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#ProjectDir}\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ProjectDir}\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#ProjectDir}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion

[Dirs]
Name: "{app}\mods"

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchApp}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
; the launcher is closed by Restart Manager before files are removed


```

## src\resource.rc

```c
// resource.rc - the window icon Explorer, the taskbar and shortcuts show.
#include <windows.h>

IDI_ICON1 ICON "launcher.ico"

```

## src\main.cpp

```cpp
// main.cpp - entry point of the Dota 2 Mod Launcher.
#include <windows.h>

#include <string>

#include "app.hpp"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    const std::wstring commandLine = GetCommandLineW();
    const bool selfTest = commandLine.find(L"--selftest") != std::wstring::npos;

    LauncherApp app;
    if (!app.Initialize(instance, 1560, 940, selfTest))
    {
        MessageBoxW(nullptr, L"Could not create the Direct3D 11 window.", L"Dota 2 Mod Launcher", MB_ICONERROR);
        return 1;
    }

    if (selfTest)
    {
        const int result = app.RunSelfTest();
        app.Shutdown();
        return result;
    }

    while (app.Frame())
    {
    }

    app.Shutdown();
    return 0;
}

```

## src\app.hpp

```cpp
// app.hpp - the launcher window: the library, the catalog store, settings, PLAY.
#pragma once

#include <windows.h>
#include <shellapi.h>
#include <d3d11.h>
#include <imgui.h>

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "catalog.hpp"
#include "settings.hpp"
#include "texture.hpp"
#include "theme.hpp"
#include "update.hpp"

struct ModEntry
{
    std::filesystem::path vpk;
    std::filesystem::path preview;
    std::string title;
    std::string category;
    std::string fileName;
    std::string categoryId;
    std::string author;
    std::string description;
    std::string modified;
    std::uint64_t modifiedStamp = 0;
    std::uint64_t size = 0;
    Texture thumbnail;
};

enum class Page
{
    Library,
    Store,
    Settings
};

class LauncherApp
{
public:
    ~LauncherApp();

    // Creates the window and the D3D11 device. Returns false on failure.
    bool Initialize(HINSTANCE instance, int width, int height, bool headless = false);

    // Installs and removes every mod once and writes selftest.log next to the
    // exe. Returns 0 when every step succeeded.
    int RunSelfTest();
    void Shutdown();

    // Runs one frame. Returns false once the window has been closed.
    bool Frame();

    HWND Window() const { return window_; }

private:
    struct CardState
    {
        std::string status;
        float statusTime = 0.0f;
        bool failed = false;
        bool copiedPreview = false;
        float hover = 0.0f;
        ui::Spring hoverSpring;
    };

    bool CreateDevice();
    void CreateRenderTarget();
    void CleanupRenderTarget();
    void LoadFonts();
    void ApplyTheme();
    void DrawUpdatePrompt();

    bool ResolveGameFolders();
    void SelectModFolder();
    void MigrateInstalledFiles();
    void LoadInstallManifest();
    void SaveInstallManifest() const;
    std::string FreePakSlot() const;
    void ScanMods();
    void LoadPreviews();

    // Drawing, all of it in ui.cpp.
    void Draw();
    void DrawBackdrop();
    void DrawHeader();
    void DrawRail();
    void DrawToolbar();
    void DrawGrid(float viewportHeight, float viewportWidth);
    void DrawCard(const ModEntry& mod, std::size_t index, const ImVec2& position, float cardWidth,
                  float cardHeight);
    void DrawCards(float viewportHeight, float viewportWidth);
    void DrawRow(const ModEntry& mod, std::size_t index, const ImVec2& position, float width, float height);
    void DrawEmptyState(const ImVec2& origin, float width, float height);
    void DrawFooter();
    void DrawDetails();
    void DrawStore();
    void DrawStoreCard(StoreEntry& entry, std::size_t index, const ImVec2& position, float width, float height);
    void DrawSettings();
    void DrawToasts(float deltaTime);
    void DrawBackdropPieces();
    void DrawPiece(ImVec2 centre, float size, float rotation, float alpha, ImU32 colour);
    void DrawToastIcon(const ImVec2& min, float size, bool error, float alpha);
    void DrawPill(const char* label, const ImVec2& position, const ImVec2& size, bool active, bool accent);
    void DrawIconButton(const char* id, int icon, const ImVec2& position, const char* tooltip);

    std::vector<std::size_t> VisibleMods() const;
    std::size_t CountVisible() const;
    void RebuildCategoryCounts();

    bool IsInstalled(const ModEntry& mod) const;
    const std::string& SlotOf(const ModEntry& mod) const;
    void InstallMod(std::size_t index);
    void RemoveMod(std::size_t index, bool quiet = false);
    void ToggleInstalled(std::size_t index);
    void ToggleFavorite(std::size_t index);
    bool IsFavorite(std::size_t index) const;
    void RemoveAll();
    void ReloadEverything();
    void ImportFromClipboard();
    void ImportFromFile();
    void ImportDroppedFiles(HDROP drop);
    bool AddLocalMod(const std::filesystem::path& source);
    void OpenFolder(const std::wstring& folder);
    void Play();
    void Notification(const char* text, bool error = false);
    void FollowImage();

    void SetPage(Page page);
    void SaveSettingsNow();
    void DownloadCatalog(std::size_t index);
    void PollCatalogDownload();

    // Win32 / D3D11
    HWND window_ = nullptr;
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    IDXGISwapChain* swapChain_ = nullptr;
    ID3D11RenderTargetView* renderTarget_ = nullptr;
    bool running_ = true;
    bool headless_ = false;

    // Game folders
    std::filesystem::path exePath_;
    std::wstring dotaFolder_;
    std::wstring modFolder_;
    std::string modSuffix_;
    bool modAudioSwitched_ = false;
    bool modAudioBlocked_ = false;
    bool modAudioWriteFailed_ = false;
    std::wstring steamFolder_;

    // Content
    std::filesystem::path exeDir_;
    std::filesystem::path modsRoot_;
    std::vector<ModEntry> mods_;
    std::vector<CardState> cards_;
    // mod file name -> pakNN_dir.vpk it was installed as
    std::map<std::string, std::string> installed_;
    bool previewsLoaded_ = false;

    // Store
    Store store_;
    bool storeLoaded_ = false;
    char storeSearch_[64]{};
    int storeCategory_ = 0;
    float storeScroll_ = 0.0f;

    // Settings
    AppSettings settings_;
    bool settingsFileExisted_ = false;
    char launchOptionsBuf_[256]{};
    char gameFolderBuf_[512]{};

    // The DPI factor the window is drawn at. Layout stays in logical units and every
    // frame is scaled once, right before Present, so fonts stay crisp at any scale.
    float uiScale_ = 1.0f;
    bool reloadFonts_ = false;

    // UI state
    Page page_ = Page::Library;
    float pageAnim_ = 0.0f;
    float detailsAnim_ = 0.0f;
    float openAnim_ = 0.0f;
    float railIndicatorY_ = 0.0f;
    bool railIndicatorReady_ = false;
    int railActiveId_ = 0;
    char search_[64]{};
    int categoryFilter_ = 0;
    int sortMode_ = 0;
    bool gridView_ = true;
    bool focusSearch_ = false;
    bool installedOnly_ = false;
    bool favoritesOnly_ = false;
    bool detailsOpen_ = false;
    int detailsMod_ = -1;
    std::map<std::string, int> categoryCounts_;
    bool gameRunning_ = false;
    double gameCheckTime_ = 0.0;
    std::wstring dotaProcess_ = L"dota2";
    std::set<std::string> favorites_;
    float toastTimer_[4]{};
    std::string toastText_[4];
    bool toastError_[4]{};

    std::string gameStatus_;
    float gameStatusTime_ = 0.0f;

    // Self-update state
    updater::Updater updater_;
    bool updatePrompt_ = false;
    bool updateDownloading_ = false;
    std::string updateVersion_;
    float updatePromptAnim_ = 0.0f;
};

```

## src\app.cpp

```cpp
// app.cpp - the launcher's logic: device, folders, scanning, install / remove,
// PLAY, settings and the two background jobs (previews, catalog downloads).
// Every pixel lives in ui.cpp.
#include "app.hpp"

#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

// The Win32 backend keeps its handler in the .cpp, and the wndproc needs it.
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

#include "embedded_previews.hpp"
#include "i18n.hpp"
#include "steam.hpp"
#include "theme.hpp"

namespace
{
namespace fs = std::filesystem;

std::wstring ExecutablePath()
{
    wchar_t buffer[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    return buffer;
}

// "pak100_dir.vpk": the only kind of file the launcher ever deletes from the game
// folder. A manifest edited by hand can never make it touch anything else. Slots
// below 100 are normal now, so both pak02_dir.vpk and pak100_dir.vpk are accepted.
bool IsPakSlotName(const std::string& name)
{
    if (name.size() < 13 || name.compare(name.size() - 8, 8, "_dir.vpk") != 0)
        return false;
    if (name.compare(0, 3, "pak") != 0)
        return false;
    const std::size_t digits = name.size() - 11; // 3 ("pak") + digits + 8 ("_dir.vpk")
    if (digits < 2 || digits > 3)
        return false;
    for (std::size_t index = 3; index < 3 + digits; ++index)
        if (name[index] < '0' || name[index] > '9')
            return false;
    return true;
}

std::string ReadTextFile(const std::filesystem::path& file)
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

std::size_t FindIgnoreCase(const std::string& text, const std::string& needle)
{
    if (needle.empty())
        return std::string::npos;
    const auto found = std::search(text.begin(), text.end(), needle.begin(), needle.end(),
                                   [](char left, char right) {
                                       return std::tolower(static_cast<unsigned char>(left)) ==
                                              std::tolower(static_cast<unsigned char>(right));
                                   });
    return found == text.end() ? std::string::npos : static_cast<std::size_t>(found - text.begin());
}

// One "key" "value" pair out of a Valve KeyValues text: the first "value" after
// "key", lowercased. Works for boot.vcfg, which is tiny and hand-edited.
std::string KeyValuesValue(const std::string& text, const char* key)
{
    const std::size_t keyAt = FindIgnoreCase(text, std::string("\"") + key + "\"");
    if (keyAt == std::string::npos)
        return {};
    const std::size_t open = text.find('"', keyAt + std::strlen(key) + 2);
    if (open == std::string::npos)
        return {};
    const std::size_t close = text.find('"', open + 1);
    if (close == std::string::npos)
        return {};
    return LowerAscii(text.substr(open + 1, close - open - 1));
}

// Patches AudioLanguage in game\dota\cfg\boot.vcfg, adding the key or creating Valve's
// own shape when needed. Everything else in the file is left exactly as it was. This
// is what makes the engine mount game\dota_<language> when the audio language is
// English, which has no folder of its own.
bool SetBootAudioLanguage(const std::filesystem::path& dotaFolder, const std::string& language)
{
    namespace fs = std::filesystem;
    const fs::path file = dotaFolder / L"cfg" / L"boot.vcfg";
    std::string text = ReadTextFile(file);
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF)
        text.erase(0, 3);

    const std::size_t keyAt = FindIgnoreCase(text, "\"AudioLanguage\"");
    if (keyAt != std::string::npos)
    {
        const std::size_t open = text.find('"', keyAt + 15);
        const std::size_t close = open == std::string::npos ? std::string::npos : text.find('"', open + 1);
        if (close != std::string::npos)
        {
            text.replace(open + 1, close - open - 1, language);
            std::ofstream output(file, std::ios::binary | std::ios::trunc);
            output << text;
            return static_cast<bool>(output);
        }
    }

    std::error_code error;
    fs::create_directories(file.parent_path(), error);
    if (text.empty() || FindIgnoreCase(text, "\"boot\"") == std::string::npos)
    {
        std::ofstream output(file, std::ios::binary | std::ios::trunc);
        output << "\"boot\"\n{\n\t\"AudioLanguage\"\t\t\"" << language << "\"\n}\n";
        return static_cast<bool>(output);
    }

    const std::size_t close = text.rfind('}');
    if (close == std::string::npos)
        return false;
    text.insert(close, "\t\"AudioLanguage\"\t\t\"" + language + "\"\n");
    std::ofstream output(file, std::ios::binary | std::ios::trunc);
    output << text;
    return static_cast<bool>(output);
}

bool IsVoiceFolder(const std::string& language)
{
    return language == "russian" || language == "schinese" || language == "koreana";
}

// Every language Dota accepts as its audio setting. A name outside this list (a
// made-up "mods" folder, "tempcontent") mounts nothing at all since July 2026.
bool IsKnownDotaLanguage(const std::string& language)
{
    static const char* const kLanguages[] = {
        "brazilian", "bulgarian", "czech",   "danish",  "dutch",     "english",   "finnish",
        "french",    "german",    "greek",   "hungarian", "italian", "japanese",  "koreana",
        "latam",     "norwegian", "polish",  "portuguese", "romanian", "russian", "schinese",
        "spanish",   "swedish",   "tchinese", "thai",   "turkish",   "ukrainian", "vietnamese"};
    for (const char* known : kLanguages)
        if (language == known)
            return true;
    return false;
}

// A dota_<language> folder is a Game search path with its own gameinfo.gi. Valve ships
// one for each voice language; a folder the launcher has to create (a -language value
// with no folder) gets the same stub Minify and the reference manager use.
std::filesystem::path EnsureLanguageFolder(const std::filesystem::path& gameRoot, const std::string& language)
{
    namespace fs = std::filesystem;
    const fs::path folder = gameRoot / ("dota_" + language);
    std::error_code error;
    if (fs::is_directory(folder, error))
        return folder;

    fs::create_directories(folder, error);
    if (error)
        return folder;

    const fs::path gameinfo = folder / L"gameinfo.gi";
    if (fs::exists(gameinfo, error))
        return folder;
    std::ofstream output(gameinfo, std::ios::binary | std::ios::trunc);
    output << "\"GameInfo\"\n{\n\tLayeredOnMod\tdota\n\n\tFileSystem\n\t{\n\t\tSearchPaths\n\t\t{\n"
              "\t\t\tGame\t\t\t\tdota_"
           << language
           << "\n\t\t\tGame\t\t\t\tdota\n\t\t\tGame\t\t\t\tcore\n\n"
              "\t\t\tMod\t\t\t\tdota_"
           << language
           << "\n\t\t\tMod\t\t\t\tdota\n\n"
              "\t\t\tAddonRoot\t\t\tdota_addons\n\n"
              "\t\t\t// Note: addon content is included in publiccontent by default.\n"
              "\t\t\tPublicContent\t\tcore\n\t\t}\n\t}\n}\n";
    return folder;
}

bool MoveFileInto(const std::filesystem::path& source, const std::filesystem::path& target)
{
    std::error_code error;
    std::filesystem::rename(source, target, error);
    if (!error)
        return true;
    error.clear();
    std::filesystem::copy_file(source, target, std::filesystem::copy_options::overwrite_existing, error);
    if (error)
        return false;
    std::filesystem::remove(source, error);
    return true;
}

// Unpacks one .zip / .vpk archive with the tar.exe that ships with Windows, the same
// tool the store uses. Returns false when tar is missing or the archive is unreadable.
bool UnpackArchive(const std::filesystem::path& archive, const std::filesystem::path& destination)
{
    wchar_t system[MAX_PATH]{};
    GetSystemDirectoryW(system, MAX_PATH);
    const std::wstring tar = std::wstring(system) + L"\\tar.exe";
    std::error_code error;
    if (!std::filesystem::is_regular_file(tar, error))
        return false;

    const std::wstring command =
        L"\"" + tar + L"\" -xf \"" + archive.wstring() + L"\" -C \"" + destination.wstring() + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    std::wstring mutableCommand = command;
    if (!CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr,
                        &startup, &process))
        return false;
    const DWORD wait = WaitForSingleObject(process.hProcess, 120000);
    if (wait != WAIT_OBJECT_0)
        TerminateProcess(process.hProcess, 1);
    DWORD code = 1;
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    return wait == WAIT_OBJECT_0 && code == 0;
}

// The window is laid out in logical units and scaled here, once per frame, right
// before Present. Fonts are rasterised at size * scale, so text stays sharp while
// every spacing and card size gets the same multiplier.
void ScaleDrawData(ImDrawData* data, float scale)
{
    if (data == nullptr || scale == 1.0f)
        return;
    for (int list = 0; list < data->CmdListsCount; ++list)
    {
        ImDrawList* drawList = data->CmdLists[list];
        for (ImDrawVert& vertex : drawList->VtxBuffer)
            vertex.pos = ImVec2(vertex.pos.x * scale, vertex.pos.y * scale);
        for (ImDrawCmd& command : drawList->CmdBuffer)
        {
            command.ClipRect.x *= scale;
            command.ClipRect.y *= scale;
            command.ClipRect.z *= scale;
            command.ClipRect.w *= scale;
        }
    }
    data->DisplayPos = ImVec2(data->DisplayPos.x * scale, data->DisplayPos.y * scale);
    data->DisplaySize = ImVec2(data->DisplaySize.x * scale, data->DisplaySize.y * scale);
    // The geometry is now in real pixels, so no further framebuffer scale applies.
    data->FramebufferScale = ImVec2(1.0f, 1.0f);
}

// Ctrl+Shift+S anywhere brings the window back, the shortcut the reference manager
// teaches on its welcome screen.
bool NeedsAttention()
{
    const bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    const bool control = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    return shift && control && (GetAsyncKeyState('S') & 0x8000) != 0;
}
} // namespace

LauncherApp::~LauncherApp()
{
    Shutdown();
}

bool LauncherApp::Initialize(HINSTANCE instance, int width, int height, bool headless)
{
    headless_ = headless;
    exePath_ = fs::path(ExecutablePath());
    exeDir_ = exePath_.parent_path();

    // A build started by the updater waits for the old process to finish, so the
    // two instances never race over the settings file or show two windows.
    {
        const std::wstring commandLine = GetCommandLineW();
        const std::wstring flag = L"--wait-pid=";
        const std::size_t position = commandLine.find(flag);
        if (position != std::wstring::npos)
        {
            const DWORD pid = static_cast<DWORD>(_wtoi(commandLine.c_str() + position + flag.size()));
            if (pid != 0)
            {
                const HANDLE previous = OpenProcess(SYNCHRONIZE, FALSE, pid);
                if (previous != nullptr)
                {
                    WaitForSingleObject(previous, 5000);
                    CloseHandle(previous);
                }
            }
        }
    }

    // Leftovers from an earlier self-update: a renamed previous build, or a staged
    // one that never made it into place. Safe to drop now that the old process is gone.
    {
        std::error_code ignored;
        fs::remove(exeDir_ / L"Launcher.exe.old", ignored);
        fs::remove(exeDir_ / L"Launcher.exe.new", ignored);
    }

    // First run speaks the language Windows is set to, the way a desktop mod manager
    // would; after that the ini decides, and the settings screen can change it.
    settingsFileExisted_ = fs::exists(SettingsPath(exeDir_));
    settings_ = LoadSettings(exeDir_);
    if (!settingsFileExisted_)
    {
        switch (PRIMARYLANGID(GetUserDefaultUILanguage()))
        {
        case LANG_RUSSIAN:
            settings_.language = "ru";
            break;
        case LANG_CHINESE:
            settings_.language = "zh";
            break;
        default:
            settings_.language = "en";
            break;
        }
    }
    SetLanguage(LanguageFromCode(settings_.language));
    ui::SetAccent(settings_.accent);
    gridView_ = settings_.gridView;
    sortMode_ = settings_.sortMode;
    installedOnly_ = settings_.installedOnly;
    strncpy_s(launchOptionsBuf_, settings_.launchOptions.c_str(), _TRUNCATE);
    strncpy_s(gameFolderBuf_, settings_.gameFolder.c_str(), _TRUNCATE);

    // Per-monitor DPI awareness, before the window exists: without it Windows renders the
    // window at 125% into a bitmap and stretches it, so text is soft and the mouse lands
    // in the wrong place. With it DisplaySize is the real pixel size and fonts are crisp.
    ImGui_ImplWin32_EnableDpiAwareness();

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_CLASSDC;
    windowClass.lpfnWndProc = [](HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) -> LRESULT {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, message, wParam, lParam))
            return true;
        switch (message)
        {
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED)
            {
                LauncherApp* app = reinterpret_cast<LauncherApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
                if (app != nullptr)
                {
                    app->CleanupRenderTarget();
                    app->swapChain_->ResizeBuffers(0, static_cast<UINT>(LOWORD(lParam)),
                                                   static_cast<UINT>(HIWORD(lParam)), DXGI_FORMAT_UNKNOWN, 0);
                    app->CreateRenderTarget();
                }
            }
            return 0;
        case WM_DPICHANGED:
        {
            // Windows hands the window a rectangle that keeps its logical size on the
            // new monitor; the next frame reloads the fonts for the new scale.
            LauncherApp* app = reinterpret_cast<LauncherApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            if (app != nullptr)
            {
                app->uiScale_ = static_cast<float>(HIWORD(wParam)) / 96.0f;
                app->reloadFonts_ = true;
                if (ImGui::GetCurrentContext() != nullptr)
                {
                    ImGuiIO& io = ImGui::GetIO();
                    io.DisplayFramebufferScale = ImVec2(app->uiScale_, app->uiScale_);
                }
            }
            const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
            if (suggested != nullptr)
                SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                             suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_DROPFILES:
        {
            LauncherApp* app = reinterpret_cast<LauncherApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            if (app != nullptr)
                app->ImportDroppedFiles(reinterpret_cast<HDROP>(wParam));
            else
                DragFinish(reinterpret_cast<HDROP>(wParam));
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
        }
        return DefWindowProcW(hwnd, message, wParam, lParam);
    };
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    windowClass.hIconSm = LoadIconW(instance, MAKEINTRESOURCEW(1));
    windowClass.lpszClassName = L"Dota2ModLauncher";
    RegisterClassExW(&windowClass);

    window_ = CreateWindowExW(0, windowClass.lpszClassName, L"Dota 2 Mod Launcher", WS_OVERLAPPEDWINDOW,
                              CW_USEDEFAULT, CW_USEDEFAULT, width, height, nullptr, nullptr, instance, nullptr);
    if (window_ == nullptr)
        return false;

    SetWindowLongPtrW(window_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    DragAcceptFiles(window_, TRUE);

    if (!CreateDevice())
        return false;

    // The design size is logical: a 1560 x 940 window at 150% is 2340 x 1410 real
    // pixels, and the whole layout is scaled once per frame while drawing.
    uiScale_ = ImGui_ImplWin32_GetDpiScaleForHwnd(window_);
    if (uiScale_ < 0.5f)
        uiScale_ = 1.0f;
    if (uiScale_ != 1.0f)
    {
        RECT frame{0, 0, static_cast<LONG>(width * uiScale_), static_cast<LONG>(height * uiScale_)};
        AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0);
        SetWindowPos(window_, nullptr, 0, 0, frame.right - frame.left, frame.bottom - frame.top,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    if (!headless)
    {
        ShowWindow(window_, SW_SHOWNORMAL);
        UpdateWindow(window_);
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    LoadFonts();
    ApplyTheme();

    ImGui_ImplWin32_Init(window_);
    ImGui_ImplDX11_Init(device_, context_);

    modsRoot_ = exeDir_ / L"mods";
    ResolveGameFolders();
    ScanMods();

    // The catalog ships beside the exe: catalog/catalog.txt plus its previews.
    storeLoaded_ = store_.Load(exeDir_);

    // A first run keeps the detected language, but writes the ini so the next run
    // starts on the same screen instead of guessing again.
    if (!settingsFileExisted_)
        SaveSettingsNow();

    // Update URL: --update-url=<manifest> on the command line, then the
    // DOTA2_LAUNCHER_UPDATE_URL environment variable, then the built-in default.
    {
        const std::wstring commandLine = GetCommandLineW();
        const std::wstring flag = L"--update-url=";
        const std::size_t position = commandLine.find(flag);
        if (position != std::wstring::npos)
        {
            std::wstring value = commandLine.substr(position + flag.size());
            value.erase(std::find_if(value.begin(), value.end(),
                                     [](wchar_t character) { return character == L' ' || character == L'\t'; }),
                        value.end());
            updater_.SetManifestUrl(ui::ToUtf8(value));
        }
        else
        {
            wchar_t buffer[2048]{};
            const DWORD length = GetEnvironmentVariableW(L"DOTA2_LAUNCHER_UPDATE_URL", buffer, 2048);
            if (length > 0 && length < 2048)
                updater_.SetManifestUrl(ui::ToUtf8(std::wstring(buffer)));
        }
    }
    if (!headless)
        updater_.Check();

    return true;
}

int LauncherApp::RunSelfTest()
{
    std::ofstream log(exeDir_ / L"selftest.log", std::ios::trunc);
    auto line = [&log](const std::string& text) {
        log << text << '\n';
        log.flush();
    };

    line("dota folder: " + ui::ToUtf8(dotaFolder_));
    line("free slot before: " + FreePakSlot());
    line("mods scanned: " + std::to_string(mods_.size()));
    if (!mods_.empty())
        line("preview: " + ui::ToUtf8(mods_[0].preview));
    line("catalog entries: " + std::to_string(store_.Entries().size()));

    if (dotaFolder_.empty())
    {
        line("FAIL: Dota 2 folder not found");
        return 3;
    }
    if (mods_.empty())
    {
        line("FAIL: no .vpk files in mods\\");
        return 4;
    }

    int failures = 0;
    for (std::size_t index = 0; index < mods_.size(); ++index)
    {
        InstallMod(index);
        const bool installed = IsInstalled(mods_[index]);
        const auto slot = installed_.find(mods_[index].vpk.filename().string());
        const std::string slotName = slot != installed_.end() ? slot->second : std::string("?");
        line(std::string(installed ? "OK   install " : "FAIL install ") + mods_[index].title + " -> " + slotName);
        if (!installed)
        {
            ++failures;
            continue;
        }

        RemoveMod(index);
        const bool gone = !IsInstalled(mods_[index]);
        line(std::string(gone ? "OK   remove " : "FAIL remove ") + mods_[index].title);
        if (!gone)
            ++failures;
    }

    line("failures: " + std::to_string(failures));
    return failures == 0 ? 0 : 2;
}

void LauncherApp::Shutdown()
{
    if (window_ == nullptr)
        return;

    // Whatever was toggled on the toolbar, the rail or the store is written once, on
    // the way out, so closing the window never loses the view.
    SaveSettingsNow();

    store_.Shutdown();
    updater_.Shutdown();

    for (ModEntry& mod : mods_)
        ReleaseTexture(mod.thumbnail);
    mods_.clear();
    for (StoreEntry& entry : store_.Entries())
        ReleaseTexture(entry.thumbnail);

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupRenderTarget();
    if (swapChain_ != nullptr) swapChain_->Release();
    if (context_ != nullptr) context_->Release();
    if (device_ != nullptr) device_->Release();
    swapChain_ = nullptr;
    context_ = nullptr;
    device_ = nullptr;

    DestroyWindow(window_);
    window_ = nullptr;
}

bool LauncherApp::CreateDevice()
{
    DXGI_SWAP_CHAIN_DESC description{};
    description.BufferCount = 2;
    description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.BufferDesc.RefreshRate.Numerator = 60;
    description.BufferDesc.RefreshRate.Denominator = 1;
    description.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.OutputWindow = window_;
    description.SampleDesc.Count = 1;
    description.Windowed = TRUE;
    description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL obtained = D3D_FEATURE_LEVEL_11_0;

    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
                                      D3D11_SDK_VERSION, &description, &swapChain_, &device_, &obtained,
                                      &context_) != S_OK)
    {
        if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
                                          &description, &swapChain_, &device_, &obtained, &context_) != S_OK)
            return false;
    }

    CreateRenderTarget();
    return renderTarget_ != nullptr;
}

void LauncherApp::CreateRenderTarget()
{
    ID3D11Texture2D* backBuffer = nullptr;
    if (SUCCEEDED(swapChain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
    {
        device_->CreateRenderTargetView(backBuffer, nullptr, &renderTarget_);
        backBuffer->Release();
    }
}

void LauncherApp::CleanupRenderTarget()
{
    if (renderTarget_ != nullptr)
    {
        renderTarget_->Release();
        renderTarget_ = nullptr;
    }
}

void LauncherApp::LoadFonts()
{
    ImGuiIO& io = ImGui::GetIO();
    const fs::path windows = L"C:\\Windows\\Fonts";

    // The atlas is rasterised at the real pixel size (so text is crisp) while the
    // layout speaks logical units: FontGlobalScale pulls the measured height back to
    // the design size and ScaleDrawData multiplies every frame by uiScale_.
    if (uiScale_ <= 0.01f)
        uiScale_ = 1.0f;
    io.FontGlobalScale = 1.0f / uiScale_;
    // The Win32 backend reads this to translate pointer pixels into logical units.
    io.DisplayFramebufferScale = ImVec2(uiScale_, uiScale_);

    // A text scale: seven steps, no half pixels, so a caption, a card title and the one
    // heading a screen is about can never be subtly the wrong size relative to each other.
    struct Step
    {
        const wchar_t* file;
        float size;
    };
    const Step steps[] = {
        {L"segoeui.ttf", 13.0f},  {L"segoeui.ttf", 15.0f},  {L"segoeuib.ttf", 15.0f}, {L"segoeuib.ttf", 18.0f},
        {L"segoeuib.ttf", 22.0f}, {L"segoeuib.ttf", 28.0f}, {L"segoeuib.ttf", 34.0f},
    };

    for (const Step& step : steps)
    {
        ImFontConfig config;
        config.OversampleH = 2;
        config.OversampleV = 1;
        config.PixelSnapH = true;
        ImFont* font = io.Fonts->AddFontFromFileTTF((windows / step.file).string().c_str(), step.size * uiScale_,
                                                    &config, io.Fonts->GetGlyphRangesCyrillic());
        if (font == nullptr)
        {
            io.Fonts->AddFontDefault();
            continue;
        }

        // Segoe UI carries Latin and Cyrillic; the CJK face is merged so a mod named in
        // Chinese or Japanese still reads instead of turning into boxes.
        ImFontConfig merge;
        merge.MergeMode = true;
        merge.PixelSnapH = true;
        merge.OversampleH = 1;
        merge.OversampleV = 1;
        io.Fonts->AddFontFromFileTTF((windows / L"msyh.ttc").string().c_str(), step.size * uiScale_, &merge,
                                     io.Fonts->GetGlyphRangesChineseSimplifiedCommon());
    }
}

void LauncherApp::ApplyTheme()
{
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.WindowPadding = ImVec2(0.0f, 0.0f);
    style.FrameRounding = 9.0f;
    style.FramePadding = ImVec2(12.0f, 8.0f);
    style.ItemSpacing = ImVec2(10.0f, 10.0f);
    style.ScrollbarRounding = 12.0f;
    style.GrabRounding = 12.0f;
    style.ChildRounding = 16.0f;
    style.PopupRounding = 14.0f;
    style.ScrollbarSize = 9.0f;
    style.CurveTessellationTol = 1.15f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ui::ToVec4(ui::kBase);
    colors[ImGuiCol_ChildBg] = ui::ToVec4(0x00000000);
    colors[ImGuiCol_PopupBg] = ui::ToVec4(ui::kSurfaceSolid);
    colors[ImGuiCol_Border] = ui::ToVec4(ui::kBorder);
    colors[ImGuiCol_FrameBg] = ui::ToVec4(ui::kSurfaceLow);
    colors[ImGuiCol_FrameBgHovered] = ui::ToVec4(ui::kSurfaceHover);
    colors[ImGuiCol_FrameBgActive] = ui::ToVec4(ui::kSurface);
    colors[ImGuiCol_TitleBgActive] = ui::ToVec4(ui::kDeep);
    colors[ImGuiCol_Button] = ui::ToVec4(ui::kSurface);
    colors[ImGuiCol_ButtonHovered] = ui::ToVec4(ui::kSurfaceHover);
    colors[ImGuiCol_ButtonActive] = ui::ToVec4(ui::Mix(ui::kSurfaceHover, ui::Primary(), 0.2f));
    colors[ImGuiCol_Header] = ui::ToVec4(ui::PrimaryDim());
    colors[ImGuiCol_HeaderHovered] = ui::ToVec4(ui::kSurfaceHover);
    colors[ImGuiCol_HeaderActive] = ui::ToVec4(ui::kSurface);
    colors[ImGuiCol_CheckMark] = ui::ToVec4(ui::Primary());
    colors[ImGuiCol_SliderGrab] = ui::ToVec4(ui::Primary());
    colors[ImGuiCol_SliderGrabActive] = ui::ToVec4(ui::PrimarySoft());
    colors[ImGuiCol_Separator] = ui::ToVec4(ui::kBorder);
    colors[ImGuiCol_Text] = ui::ToVec4(ui::kText);
    colors[ImGuiCol_TextDisabled] = ui::ToVec4(ui::kTextFaint);
    colors[ImGuiCol_ScrollbarBg] = ui::ToVec4(0x00000000);
    colors[ImGuiCol_ScrollbarGrab] = ui::ToVec4(ui::Fade(ui::Primary(), 0.26f));
    colors[ImGuiCol_ScrollbarGrabHovered] = ui::ToVec4(ui::Fade(ui::Primary(), 0.55f));
    colors[ImGuiCol_ScrollbarGrabActive] = ui::ToVec4(ui::Primary());
    colors[ImGuiCol_PopupBg] = ui::ToVec4(ui::kGlassStrong);
    colors[ImGuiCol_Border] = ui::ToVec4(ui::kGlassEdge);
    colors[ImGuiCol_NavHighlight] = ui::ToVec4(ui::Primary());
}

bool LauncherApp::ResolveGameFolders()
{
    steamFolder_ = steam::SteamPath();
    dotaFolder_ = steam::FindDotaFolder();

    // A folder chosen on the settings screen wins over the registry, so a moved library
    // can be pointed at by hand.
    const fs::path chosen(ui::ToWide(settings_.gameFolder));
    std::error_code error;
    if (!settings_.gameFolder.empty() && fs::is_directory(chosen, error))
        dotaFolder_ = chosen.wstring();

    if (dotaFolder_.empty())
    {
        modFolder_.clear();
        modSuffix_.clear();
        modAudioSwitched_ = false;
        modAudioBlocked_ = false;
        installed_.clear();
        favorites_.clear();
        return false;
    }

    const std::wstring process = steam::ProcessNameFor(dotaFolder_);
    if (!process.empty())
        dotaProcess_ = process;

    SelectModFolder();
    LoadInstallManifest();
    return true;
}

// Source 2 mounts game\dota, game\core and one language layer named after the audio
// language. A loose pakNN_dir.vpk put in game\dota sits behind Valve's own pak01 and
// can never win; the language folder is mounted in front of it, so that is where mods
// go. English mounts no folder at all, so the game borrows one Valve ships (the same
// trade the reference manager makes: the speech falls back to English when the voice
// pack is absent, and the text language is left alone).
void LauncherApp::SelectModFolder()
{
    modSuffix_.clear();
    modAudioSwitched_ = false;
    modAudioBlocked_ = false;
    modAudioWriteFailed_ = false;
    if (dotaFolder_.empty())
    {
        modFolder_.clear();
        return;
    }

    const fs::path dota(dotaFolder_);
    const std::string bootText = ReadTextFile(dota / L"cfg" / L"boot.vcfg");
    std::string bootAudio = KeyValuesValue(bootText, "AudioLanguage");
    const std::string bootUi = KeyValuesValue(bootText, "UILanguage");
    if (bootAudio.empty())
        bootAudio = bootUi;
    if (bootAudio.empty())
        bootAudio = steam::AppLanguage(dotaFolder_);

    // A -language launch option outranks boot.vcfg completely, so follow the folder
    // it names instead of writing a setting the engine will ignore. English is the
    // exception: it mounts no folder, so the voice setting decides where mods live and
    // the window asks for the option to be taken out.
    const std::string launched = steam::LaunchLanguage();
    const bool followLaunch =
        !launched.empty() && launched != "english" && IsKnownDotaLanguage(launched);
    std::string suffix;
    if (followLaunch)
    {
        suffix = launched;
    }
    else
    {
        if (!launched.empty())
            modAudioBlocked_ = true;
        suffix = IsVoiceFolder(bootAudio) ? bootAudio : (IsVoiceFolder(bootUi) ? bootUi : "russian");
    }
    if (suffix.empty())
        suffix = "russian";

    // Changing the audio language makes the engine mount dota_<suffix>; for a player
    // whose voice pack is English that folder carries nothing but mods, and the speech
    // falls back to English from game\dota. A launch option is not overruled: one that
    // names another language is followed above, and one for English is only a reason
    // to warn, so the setting is written for the start after it is removed.
    if (!followLaunch && !ui::IsProcessRunning(dotaProcess_))
    {
        const std::string previous = KeyValuesValue(bootText, "AudioLanguage");
        if (previous != suffix)
        {
            if (SetBootAudioLanguage(dota, suffix))
                modAudioSwitched_ = true;
            else
                modAudioWriteFailed_ = true;
        }
    }

    modSuffix_ = suffix;
    modFolder_ = EnsureLanguageFolder(dota.parent_path(), suffix).wstring();
}

void LauncherApp::LoadInstallManifest()
{
    installed_.clear();
    favorites_.clear();
    std::ifstream input(modsRoot_ / L"installed.txt");
    std::string line;
    while (std::getline(input, line))
    {
        // "mod.vpk=pakNN_dir.vpk" is an install, "*mod.vpk" a favourite.
        if (!line.empty() && line[0] == '*')
        {
            favorites_.insert(line.substr(1));
            continue;
        }
        const std::size_t separator = line.find('=');
        if (separator == std::string::npos)
            continue;
        installed_[line.substr(0, separator)] = line.substr(separator + 1);
    }
}

void LauncherApp::SaveInstallManifest() const
{
    std::ofstream output(modsRoot_ / L"installed.txt", std::ios::trunc);
    for (const auto& entry : installed_)
        output << entry.first << '=' << entry.second << '\n';
    for (const std::string& favorite : favorites_)
        output << '*' << favorite << '\n';
}

std::string LauncherApp::FreePakSlot() const
{
    if (modFolder_.empty())
        return {};

    for (int slot = 2; slot < 100; ++slot)
    {
        char name[32]{};
        sprintf_s(name, "pak%02d_dir.vpk", slot);
        bool taken = false;
        for (const auto& entry : installed_)
        {
            if (entry.second == name)
            {
                taken = true;
                break;
            }
        }
        std::error_code error;
        if (taken || fs::exists(fs::path(modFolder_) / name, error))
            continue;
        return name;
    }
    return {};
}

// Files installed by older builds sit in game\dota under pak100+ and never loaded;
// files installed before an audio language change sit in the previous dota_<lang>
// folder. Both are moved into the folder the game mounts now, using the manifest so
// only files this launcher put there are ever touched.
void LauncherApp::MigrateInstalledFiles()
{
    if (modFolder_.empty() || !fs::is_directory(modsRoot_))
        return;
    if (ui::IsProcessRunning(dotaProcess_))
        return; // the game holds the folder's paks open; try again on the next start

    std::error_code error;
    const fs::path current(modFolder_);
    const fs::path gameRoot = fs::path(dotaFolder_).parent_path();

    std::vector<fs::path> elsewhere;
    const auto consider = [&](const fs::path& folder) {
        std::error_code local;
        if (!fs::is_directory(folder, local))
            return;
        if (fs::equivalent(folder, current, local))
            return;
        elsewhere.push_back(folder);
    };
    consider(fs::path(dotaFolder_));
    if (fs::is_directory(gameRoot, error))
    {
        for (const fs::directory_entry& entry : fs::directory_iterator(gameRoot, error))
        {
            if (error || !entry.is_directory(error))
                continue;
            const std::wstring name = entry.path().filename().wstring();
            if (name.rfind(L"dota_", 0) != 0)
                continue;
            std::string tail = ui::Lowercase(ui::ToUtf8(name.substr(5)));
            // Only language layers are searched; dota_lv/addons/mods and a parked backup
            // are not folders the game would ever mount.
            if (tail == "english" || !IsKnownDotaLanguage(tail))
                continue;
            consider(entry.path());
        }
    }

    bool changed = false;
    int moved = 0;
    std::vector<std::string> dropped;
    std::vector<std::pair<std::string, fs::path>> found;
    for (const auto& entry : installed_)
    {
        const std::string& key = entry.first;
        const std::string& pak = entry.second;
        if (!IsPakSlotName(pak))
        {
            dropped.push_back(key);
            continue;
        }
        if (fs::is_regular_file(current / pak, error))
            continue;
        bool located = false;
        for (const fs::path& folder : elsewhere)
        {
            if (fs::is_regular_file(folder / pak, error))
            {
                found.emplace_back(key, folder / pak);
                located = true;
                break;
            }
        }
        if (!located)
            dropped.push_back(key); // the file is gone from every folder we know
    }
    for (const std::string& key : dropped)
    {
        installed_.erase(key);
        changed = true;
    }
    for (const auto& item : found)
    {
        const std::string slot = FreePakSlot();
        if (slot.empty() || !MoveFileInto(item.second, current / slot))
            continue;
        installed_[item.first] = slot;
        changed = true;
        ++moved;
    }

    if (changed)
        SaveInstallManifest();
    if (moved > 0)
        Notification(Tr("Installed mods moved into the game's language folder."));
}

void LauncherApp::ScanMods()
{
    for (ModEntry& mod : mods_)
        ReleaseTexture(mod.thumbnail);
    mods_.clear();
    cards_.clear();
    previewsLoaded_ = false;

    std::error_code error;
    if (!fs::is_directory(modsRoot_, error))
    {
        fs::create_directories(modsRoot_, error);
        return;
    }

    for (const fs::directory_entry& entry : fs::directory_iterator(modsRoot_, error))
    {
        if (error)
            break;
        if (!entry.is_regular_file() || entry.path().extension() != L".vpk")
            continue;

        ModEntry mod;
        mod.vpk = entry.path();
        mod.title = ui::PrettyName(entry.path().stem().string());
        mod.fileName = entry.path().filename().string();
        mod.size = entry.file_size(error);

        // Modified date, shown under the name the way a catalog card carries its meta line.
        FILETIME written{};
        const HANDLE handle = CreateFileW(entry.path().c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                          nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (handle != INVALID_HANDLE_VALUE)
        {
            GetFileTime(handle, nullptr, nullptr, &written);
            CloseHandle(handle);
            SYSTEMTIME utc{};
            SYSTEMTIME local{};
            if (FileTimeToSystemTime(&written, &utc) && SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local))
            {
                char buffer[32]{};
                sprintf_s(buffer, "%02d.%02d.%04d", local.wDay, local.wMonth, local.wYear);
                mod.modified = buffer;
            }
            mod.modifiedStamp = (static_cast<std::uint64_t>(written.dwHighDateTime) << 32) |
                                static_cast<std::uint64_t>(written.dwLowDateTime);
        }

        const char* extensions[] = {".jpg", ".jpeg", ".png", ".bmp"};
        for (const char* extension : extensions)
        {
            fs::path candidate = entry.path();
            candidate.replace_extension(extension);
            if (fs::is_regular_file(candidate, error))
            {
                mod.preview = candidate;
                break;
            }
        }

        if (mod.preview.empty())
        {
            fs::path fallback = modsRoot_ / L"preview.png";
            if (fs::is_regular_file(fallback, error))
                mod.preview = fallback;
        }

        // A single exe carries no jpg files next to the mods: decode the preview
        // embedded in the build into a temp folder so the library still shows art.
        if (mod.preview.empty())
        {
            std::vector<unsigned char> bytes;
            if (GetEmbeddedPreview(entry.path().stem().string(), bytes))
            {
                const fs::path cache = fs::temp_directory_path() / L"Dota2ModLauncher-previews";
                std::error_code cacheError;
                fs::create_directories(cache, cacheError);
                const fs::path target = cache / (entry.path().stem().wstring() + L".jpg");
                std::ofstream output(target, std::ios::binary | std::ios::trunc);
                if (output)
                {
                    output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
                    output.close();
                    if (!output.fail())
                        mod.preview = target;
                }
            }
        }

        // The category comes from a small sidecar file: <name>.meta with one word,
        // either the catalog id ("terrain") or its label ("Terrain").
        fs::path meta = entry.path();
        meta.replace_extension(".meta");
        if (fs::is_regular_file(meta, error))
        {
            std::ifstream input(meta);
            std::string word;
            if (input >> word)
                mod.categoryId = ui::CategoryIdOf(word);
            std::string authorLine;
            if (std::getline(input, authorLine))
            {
                const std::size_t separator = authorLine.find('=');
                if (separator != std::string::npos &&
                    ui::Lowercase(authorLine.substr(0, separator)).find("author") != std::string::npos)
                    mod.author = authorLine.substr(separator + 1);
            }
        }
        if (mod.categoryId.empty() || mod.categoryId == "other")
        {
            const std::string guessed = ui::CategoryFromName(mod.title);
            if (mod.categoryId.empty() || guessed != "Other")
                mod.categoryId = ui::CategoryIdOf(guessed);
        }
        mod.category = ui::LabelFor(mod.categoryId);

        mods_.push_back(std::move(mod));
    }

    std::sort(mods_.begin(), mods_.end(), [](const ModEntry& a, const ModEntry& b) { return a.title < b.title; });
    cards_.resize(mods_.size());

    // After a rescan the manifest may name a mod whose file is gone; drop the row and
    // take its pak out of the game folder, so a deleted library entry cannot leave a
    // file behind that no button can uninstall.
    bool manifestChanged = false;
    for (auto it = installed_.begin(); it != installed_.end();)
    {
        bool found = false;
        for (const ModEntry& mod : mods_)
            if (mod.fileName == it->first)
            {
                found = true;
                break;
            }
        if (found)
        {
            ++it;
            continue;
        }
        if (!modFolder_.empty() && IsPakSlotName(it->second))
        {
            std::error_code removeError;
            fs::remove(fs::path(modFolder_) / it->second, removeError);
        }
        it = installed_.erase(it);
        manifestChanged = true;
    }
    if (manifestChanged)
        SaveInstallManifest();

    MigrateInstalledFiles();

    RebuildCategoryCounts();
}

void LauncherApp::RebuildCategoryCounts()
{
    categoryCounts_.clear();
    for (const ModEntry& mod : mods_)
        ++categoryCounts_[mod.categoryId];
}

void LauncherApp::LoadPreviews()
{
    if (previewsLoaded_)
        return;
    for (ModEntry& mod : mods_)
    {
        if (!mod.preview.empty())
            mod.thumbnail = LoadTexture(device_, mod.preview.wstring());
    }
    previewsLoaded_ = true;
}

bool LauncherApp::IsInstalled(const ModEntry& mod) const
{
    return installed_.find(mod.fileName) != installed_.end();
}

const std::string& LauncherApp::SlotOf(const ModEntry& mod) const
{
    static const std::string empty;
    const auto entry = installed_.find(mod.fileName);
    return entry != installed_.end() ? entry->second : empty;
}

bool LauncherApp::IsFavorite(std::size_t index) const
{
    return index < mods_.size() && favorites_.count(mods_[index].fileName) != 0;
}

void LauncherApp::ToggleFavorite(std::size_t index)
{
    if (index >= mods_.size())
        return;
    const std::string key = mods_[index].fileName;
    if (favorites_.erase(key) == 0)
    {
        favorites_.insert(key);
        Notification((mods_[index].title + " " + Tr("added to favourites")).c_str());
    }
    else
    {
        Notification((mods_[index].title + " " + Tr("removed from favourites")).c_str());
    }
    SaveInstallManifest();
}

void LauncherApp::ToggleInstalled(std::size_t index)
{
    if (index >= mods_.size())
        return;
    if (IsInstalled(mods_[index]))
        RemoveMod(index);
    else
        InstallMod(index);
}

void LauncherApp::InstallMod(std::size_t index)
{
    if (index >= mods_.size())
        return;
    if (modFolder_.empty())
    {
        Notification(Tr("Dota 2 folder not found - start Steam once, then rescan."), true);
        return;
    }
    // Dota keeps the pak files open; copying into a running game fails halfway and
    // leaves a partial file behind, so refuse the operation instead.
    if (ui::IsProcessRunning(dotaProcess_))
    {
        Notification(Tr("Close Dota 2 before installing or removing mods."), true);
        return;
    }

    ModEntry& mod = mods_[index];
    const std::string key = mod.vpk.filename().string();

    // Reinstalling keeps the slot the mod already owns, so it never piles up.
    std::string pakName;
    const auto existing = installed_.find(key);
    if (existing != installed_.end())
        pakName = existing->second;
    else
        pakName = FreePakSlot();

    if (pakName.empty())
    {
        Notification(Tr("No free pak slot left in the game folder."), true);
        return;
    }

    std::error_code error;
    fs::copy_file(mod.vpk, fs::path(modFolder_) / pakName, fs::copy_options::overwrite_existing, error);
    if (error)
    {
        const std::string message =
            ui::Format("%s: %s - %s", mod.title.c_str(), Tr("install failed"), error.message().c_str());
        Notification(message.c_str(), true);
        cards_[index].status = Tr("Failed");
        cards_[index].statusTime = 4.0f;
        cards_[index].failed = true;
        return;
    }

    installed_[key] = pakName;
    SaveInstallManifest();

    cards_[index].status = Tr("Installed");
    cards_[index].statusTime = 4.0f;
    cards_[index].failed = false;
    const std::string message = ui::Format("%s -> %s", mod.title.c_str(), pakName.c_str());
    Notification(message.c_str());
}

void LauncherApp::RemoveMod(std::size_t index, bool quiet)
{
    if (index >= mods_.size())
        return;
    if (ui::IsProcessRunning(dotaProcess_))
    {
        Notification(Tr("Close Dota 2 before installing or removing mods."), true);
        return;
    }

    ModEntry& mod = mods_[index];
    const std::string key = mod.vpk.filename().string();
    const auto entry = installed_.find(key);
    if (entry == installed_.end())
    {
        const std::string message = ui::Format("%s %s.", mod.title.c_str(), Tr("is not installed"));
        Notification(message.c_str(), true);
        return;
    }

    std::error_code error;
    fs::remove(fs::path(modFolder_) / entry->second, error);
    if (error)
    {
        const std::string message =
            ui::Format("%s: %s - %s", mod.title.c_str(), Tr("remove failed"), error.message().c_str());
        Notification(message.c_str(), true);
        return;
    }

    installed_.erase(entry);
    SaveInstallManifest();

    cards_[index].status = Tr("Removed");
    cards_[index].statusTime = 4.0f;
    cards_[index].failed = false;
    if (!quiet)
        Notification((mod.title + " " + Tr("removed from the game folder")).c_str());
}

void LauncherApp::RemoveAll()
{
    int removed = 0;
    for (std::size_t index = 0; index < mods_.size(); ++index)
    {
        if (!IsInstalled(mods_[index]))
            continue;
        RemoveMod(index, true);
        ++removed;
    }
    Notification(removed == 0 ? Tr("Nothing was installed.") : Tr("Every installed mod was removed."));
}

void LauncherApp::ReloadEverything()
{
    ResolveGameFolders();
    ScanMods();
    Notification(Tr("The mods folder was rescanned"));
}

void LauncherApp::ImportFromClipboard()
{
    const fs::path target = modsRoot_ / L"preview.png";
    std::error_code error;
    fs::create_directories(modsRoot_, error);
    if (!LoadClipboardImage(target.wstring()))
    {
        Notification(Tr("The clipboard has no picture. Win+Shift+S, then paste."), true);
        return;
    }
    Notification(Tr("Preview.png saved into mods - rename it to the .vpk name if needed."));
    ScanMods();
}

bool LauncherApp::AddLocalMod(const std::filesystem::path& source)
{
    std::error_code error;
    fs::create_directories(modsRoot_, error);

    const std::wstring extension = source.extension().wstring();
    if (_wcsicmp(extension.c_str(), L".vpk") == 0)
    {
        const fs::path target = modsRoot_ / source.filename();
        // Re-adding a file that already sits in the library must not copy it onto
        // itself; CopyFile is allowed to fail loudly on identical paths.
        if (fs::exists(target, error) && fs::equivalent(source, target, error))
            return true;

        fs::copy_file(source, target, fs::copy_options::overwrite_existing, error);
        if (error)
            return false;

        // A picture or a category sidecar next to the .vpk travels with it.
        const fs::path stem = source.stem();
        for (const wchar_t* companion : {L".jpg", L".jpeg", L".png", L".bmp", L".meta"})
        {
            const fs::path candidate = source.parent_path() / (stem.wstring() + companion);
            if (fs::is_regular_file(candidate, error))
                fs::copy_file(candidate, modsRoot_ / candidate.filename(), fs::copy_options::overwrite_existing,
                              error);
        }
        return true;
    }

    if (_wcsicmp(extension.c_str(), L".zip") != 0)
        return false;

    // A zip is unpacked into a private folder first: the mod inside is usually called
    // pakNN_dir.vpk, while the library wants a file named after the mod itself.
    const fs::path unpack = modsRoot_ / (L".import-" + source.stem().wstring());
    fs::remove_all(unpack, error);
    fs::create_directories(unpack, error);
    if (!UnpackArchive(source, unpack))
    {
        fs::remove_all(unpack, error);
        return false;
    }

    fs::path vpk;
    fs::path preview;
    int dirCount = 0;
    int vpkCount = 0;
    for (const fs::directory_entry& item :
         fs::recursive_directory_iterator(unpack, fs::directory_options::skip_permission_denied, error))
    {
        if (error)
            break;
        if (!item.is_regular_file(error))
            continue;
        const std::string name = ui::Lowercase(item.path().filename().string());
        const std::string suffix = ui::Lowercase(item.path().extension().string());
        if (suffix == ".vpk")
        {
            ++vpkCount;
            const bool isDir = name.size() > 8 && name.compare(name.size() - 8, 8, "_dir.vpk") == 0;
            if (isDir)
            {
                ++dirCount;
                vpk = item.path();
            }
            else if (vpk.empty())
            {
                vpk = item.path();
            }
        }
        else if (suffix == ".jpg" || suffix == ".jpeg" || suffix == ".png" || suffix == ".bmp")
        {
            if (preview.empty())
                preview = item.path();
        }
    }

    // One installable archive, or nothing: a zip holding several unrelated mods is
    // ambiguous, so it is refused rather than guessed at.
    const bool usable = dirCount == 1 || (dirCount == 0 && vpkCount == 1);
    if (!usable)
    {
        fs::remove_all(unpack, error);
        return false;
    }

    const fs::path target = modsRoot_ / (source.stem().wstring() + L".vpk");
    fs::copy_file(vpk, target, fs::copy_options::overwrite_existing, error);
    if (error)
    {
        fs::remove_all(unpack, error);
        return false;
    }

    if (!preview.empty())
        fs::copy_file(preview, modsRoot_ / (source.stem().wstring() + L".jpg"),
                      fs::copy_options::overwrite_existing, error);

    fs::remove_all(unpack, error);
    return true;
}

void LauncherApp::ImportFromFile()
{
    wchar_t buffer[MAX_PATH * 2]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window_;
    dialog.lpstrFilter = L"Dota 2 mods (*.vpk;*.zip)\0*.vpk;*.zip\0All files (*.*)\0*.*\0\0";
    dialog.lpstrFile = buffer;
    dialog.nMaxFile = MAX_PATH * 2;
    dialog.lpstrTitle = L"Add a mod";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_ALLOWMULTISELECT;
    if (!GetOpenFileNameW(&dialog))
        return;

    int added = 0;
    const wchar_t* first = buffer;
    const wchar_t* second = buffer + wcslen(buffer) + 1;
    if (*second == L'\0')
    {
        added = AddLocalMod(fs::path(first)) ? 1 : 0;
    }
    else
    {
        const fs::path folder(first);
        for (const wchar_t* name = second; *name != L'\0'; name += wcslen(name) + 1)
            if (AddLocalMod(folder / name))
                ++added;
    }

    const std::string message = ui::Format("%d %s", added, Tr("added to the library"));
    Notification(message.c_str(), added == 0);
    if (added > 0)
        ScanMods();
}

void LauncherApp::ImportDroppedFiles(HDROP drop)
{
    if (drop == nullptr)
        return;

    const UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    std::error_code error;
    fs::create_directories(modsRoot_, error);
    int added = 0;
    for (UINT index = 0; index < count; ++index)
    {
        wchar_t pathBuffer[32768]{};
        const UINT length = DragQueryFileW(drop, index, pathBuffer, 32768);
        if (length == 0)
            continue;
        if (AddLocalMod(fs::path(pathBuffer)))
            ++added;
    }

    DragFinish(drop);
    if (added > 0)
        ScanMods();
    const std::string message = ui::Format("%d %s", added, Tr("added to the library"));
    Notification(message.c_str(), added == 0);
}

void LauncherApp::OpenFolder(const std::wstring& folder)
{
    if (folder.empty())
    {
        Notification(Tr("No game folder"), true);
        return;
    }

    wchar_t expanded[1024]{};
    if (ExpandEnvironmentStringsW(folder.c_str(), expanded, 1024) == 0)
        wcsncpy_s(expanded, folder.c_str(), _TRUNCATE);
    ShellExecuteW(nullptr, L"open", expanded, nullptr, nullptr, SW_SHOWNORMAL);
}

void LauncherApp::Play()
{
    const std::wstring arguments =
        ui::ToWide(settings_.launchOptions.empty() ? std::string("-novid -console -high") : settings_.launchOptions);
    if (steam::LaunchDota(arguments))
    {
        Notification(Tr("Dota 2 is starting through Steam"));
        gameStatus_ = Tr("Dota 2 is starting through Steam");
        gameStatusTime_ = 4.0f;
    }
    else
    {
        Notification(Tr("Steam did not accept the launch request"), true);
    }
}

void LauncherApp::Notification(const char* text, bool error)
{
    for (int slot = 3; slot > 0; --slot)
    {
        toastTimer_[slot] = toastTimer_[slot - 1];
        toastText_[slot] = toastText_[slot - 1];
        toastError_[slot] = toastError_[slot - 1];
    }
    toastTimer_[0] = 4.5f;
    toastText_[0] = text != nullptr ? text : "";
    toastError_[0] = error;
}

void LauncherApp::FollowImage()
{
    if (detailsMod_ < 0 || detailsMod_ >= static_cast<int>(mods_.size()))
        return;
    const ModEntry& mod = mods_[static_cast<std::size_t>(detailsMod_)];
    if (!mod.preview.empty())
        ShellExecuteW(nullptr, L"open", mod.preview.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void LauncherApp::SetPage(Page page)
{
    if (page == page_)
        return;
    // Leaving Settings discards its widgets, so commit the folder field here as well;
    // clicking the rail does not give the input a chance to report deactivation.
    if (page_ == Page::Settings)
    {
        const bool folderChanged = settings_.gameFolder != gameFolderBuf_;
        settings_.gameFolder = gameFolderBuf_;
        SaveSettingsNow();
        if (folderChanged)
            ResolveGameFolders();
    }
    page_ = page;
    pageAnim_ = 0.0f;
    if (page == Page::Store)
    {
        if (!storeLoaded_)
            storeLoaded_ = store_.Load(exeDir_);
        if (storeLoaded_)
        {
            std::vector<std::string> titles;
            titles.reserve(mods_.size());
            for (const ModEntry& mod : mods_)
                titles.push_back(mod.title);
            store_.MarkInstalled(titles);
        }
    }
    if (page == Page::Settings)
    {
        strncpy_s(launchOptionsBuf_, settings_.launchOptions.c_str(), _TRUNCATE);
        strncpy_s(gameFolderBuf_, settings_.gameFolder.c_str(), _TRUNCATE);
    }
}

void LauncherApp::SaveSettingsNow()
{
    settings_.gridView = gridView_;
    settings_.sortMode = sortMode_;
    settings_.installedOnly = installedOnly_;
    // The text fields hold whatever was typed even if focus never left them, and an
    // exit or a page change can happen in the same frame as the last keystroke.
    settings_.launchOptions = launchOptionsBuf_;
    settings_.gameFolder = gameFolderBuf_;
    SaveSettings(settings_, exeDir_);
    settingsFileExisted_ = true;
}

void LauncherApp::DownloadCatalog(std::size_t index)
{
    if (!storeLoaded_ || index >= store_.Entries().size())
        return;
    if (store_.Busy())
    {
        Notification(Tr("Waiting for the archive..."), true);
        return;
    }

    StoreEntry& entry = store_.Entries()[index];
    if (!store_.Start(index, modsRoot_))
    {
        Notification(Tr("Could not start the download"), true);
        return;
    }
    const std::string message = ui::Format("%s: %s", entry.title.c_str(), Tr("Downloading..."));
    Notification(message.c_str());
}

void LauncherApp::PollCatalogDownload()
{
    if (!storeLoaded_)
        return;

    bool failed = false;
    const std::string result = store_.Poll(failed);
    if (result.empty())
        return;

    if (failed)
    {
        for (StoreEntry& entry : store_.Entries())
            if (entry.state == 1)
            {
                entry.state = 3;
                entry.message = result;
            }
        Notification(result.c_str(), true);
        return;
    }

    for (StoreEntry& entry : store_.Entries())
        if (entry.state == 1)
        {
            entry.state = 2;
            entry.progress = 100;
        }

    ScanMods();
    const std::string message = ui::Format("%s %s", result.c_str(), Tr("was added to the library"));
    Notification(message.c_str());

    // The store's install button is one click, so a downloaded mod goes straight into
    // the game rather than asking for a second click in the library.
    for (std::size_t index = 0; index < mods_.size(); ++index)
    {
        if (mods_[index].vpk.stem().string() == result)
        {
            InstallMod(index);
            break;
        }
    }
}

bool LauncherApp::Frame()
{
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
        if (message.message == WM_QUIT)
            running_ = false;
    }
    if (!running_)
        return false;

    if (NeedsAttention())
        SetForegroundWindow(window_);

    // Dota's process is only looked for twice a second: the check walks the process list,
    // and the footer's dot does not need it on every frame.
    const double now = ImGui::GetTime();
    if (now - gameCheckTime_ > 0.5)
    {
        gameCheckTime_ = now;
        gameRunning_ = ui::IsProcessRunning(dotaProcess_);
    }
    if (gameStatusTime_ > 0.0f)
        gameStatusTime_ -= ImGui::GetIO().DeltaTime;

    PollCatalogDownload();

    switch (updater_.Poll())
    {
    case updater::Event::Available:
        updateVersion_ = updater_.AvailableVersion();
        updatePrompt_ = true;
        Notification(ui::Format(Tr("Update available: v%s"), updateVersion_.c_str()).c_str(), false);
        break;
    case updater::Event::Downloaded:
        if (updater_.Apply(exePath_, GetCurrentProcessId()))
        {
            running_ = false;
            return false;
        }
        updateDownloading_ = false;
        updatePrompt_ = false;
        Notification(Tr("Could not replace the launcher - try running from a folder you can write to."), true);
        break;
    case updater::Event::Error:
        if (updateDownloading_)
            Notification(ui::Format(Tr("Update failed: %s"), updater_.ErrorMessage().c_str()).c_str(), true);
        updateDownloading_ = false;
        break;
    default:
        break;
    }

    if (storeLoaded_ && store_.Busy() && store_.Current() < store_.Entries().size())
        store_.Entries()[store_.Current()].progress = store_.Progress();
    LoadPreviews();
    if (device_ != nullptr && page_ == Page::Store)
        store_.LoadThumbnails(device_, 12);

    // A monitor change rasterises the atlas again for the new pixel density.
    if (reloadFonts_)
    {
        reloadFonts_ = false;
        ImGuiIO& io = ImGui::GetIO();
        ImGui_ImplDX11_InvalidateDeviceObjects();
        io.Fonts->Clear();
        LoadFonts();
        io.Fonts->Build();
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();

    // The window is laid out in logical units. The backend reports the real client
    // rectangle; fold it back by the DPI factor before ImGui measures anything. The
    // patched Win32 backend divides pointer events by DisplayFramebufferScale too, so
    // hover and clicks land on the same logical coordinates. ScaleDrawData later blows
    // the finished frame up to real pixels again.
    if (uiScale_ > 0.01f && uiScale_ != 1.0f)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(io.DisplaySize.x / uiScale_, io.DisplaySize.y / uiScale_);
    }
    ImGui::NewFrame();

    Draw();

    ImGui::Render();
    ScaleDrawData(ImGui::GetDrawData(), uiScale_);
    const float clear[4] = {0.04f, 0.032f, 0.06f, 1.0f};
    context_->OMSetRenderTargets(1, &renderTarget_, nullptr);
    context_->ClearRenderTargetView(renderTarget_, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    swapChain_->Present(1, 0);
    return true;
}

```

## src\ui.cpp

```cpp
// ui.cpp - every pixel of the window: backdrop, header, rail, toolbar, library grid,
// card, row, the mod window, the catalog store, the settings screen, toasts.
//
// House rules, taken from the desktop mod manager this one is modelled on:
//   * surfaces are glass - a translucent fill, a 1 px border, an inner top highlight;
//   * motion is 120-400 ms, ease-out on the way in, shorter on the way out;
//   * nothing jumps: hover lifts 4 px, the rail indicator travels, cards fade in with a
//     small stagger so a screen assembles itself instead of appearing.
#include "app.hpp"

#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>

#include "i18n.hpp"
#include "theme.hpp"

using namespace ui;

namespace
{
constexpr float kHeaderHeight = 96.0f;
constexpr float kFooterHeight = 80.0f;
constexpr float kRailWidth = 236.0f;
constexpr float kToolbarHeight = 62.0f;
constexpr float kCardWidthMin = 214.0f;
constexpr float kCardGap = 16.0f;

float Saturate(float t)
{
    return std::clamp(t, 0.0f, 1.0f);
}

// A card's entrance: delayed by its place in the grid, so the eye is led left to right.
float Entrance(float time, int index)
{
    return EaseOut(Saturate((time - static_cast<float>(index % 24) * 0.012f) / kDurSlow));
}

static void DrawHeart(const ImVec2& centre, float size, ImU32 colour)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 left(centre.x, centre.y + size * 0.30f);
    const ImVec2 right(centre.x + size, centre.y + size * 0.30f);
    drawList->AddCircleFilled(ImVec2(centre.x - size * 0.26f, centre.y - size * 0.18f), size * 0.34f, colour, 16);
    drawList->AddCircleFilled(ImVec2(centre.x + size * 0.26f, centre.y - size * 0.18f), size * 0.34f, colour, 16);
    drawList->AddTriangleFilled(ImVec2(left.x - size * 0.62f, centre.y - size * 0.02f),
                                ImVec2(right.x + size * 0.62f, centre.y - size * 0.02f),
                                ImVec2(centre.x, centre.y + size), colour);
}

constexpr int kIconAdd = 0;
constexpr int kIconGrid = 1;
constexpr int kIconList = 2;
constexpr int kIconRescan = 3;
constexpr int kIconClose = 4;
constexpr int kIconTrash = 5;
constexpr int kIconExternal = 6;
constexpr int kIconRefresh = 7;
constexpr int kIconFolder = 8;
} // namespace

// ---- small widgets ---------------------------------------------------------------

void LauncherApp::DrawIconButton(const char* id, int icon, const ImVec2& position, const char* tooltip)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton(id, ImVec2(36.0f, 36.0f));
    const bool hovered = ImGui::IsItemHovered();
    if (tooltip != nullptr && *tooltip != '\0' && hovered)
        ImGui::SetTooltip("%s", tooltip);

    const ImVec2 centre(position.x + 18.0f, position.y + 18.0f);
    drawList->AddCircleFilled(centre, 18.0f, hovered ? kSurfaceHover : IM_COL32(255, 255, 255, 10), 32);
    const ImU32 colour = hovered ? Primary() : kTextMuted;

    switch (icon)
    {
    case kIconAdd:
        drawList->AddLine(ImVec2(centre.x - 6.0f, centre.y), ImVec2(centre.x + 6.0f, centre.y), colour, 1.6f);
        drawList->AddLine(ImVec2(centre.x, centre.y - 6.0f), ImVec2(centre.x, centre.y + 6.0f), colour, 1.6f);
        break;
    case kIconGrid:
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x)
                drawList->AddRectFilled(ImVec2(centre.x - 6.0f + x * 7.0f, centre.y - 6.0f + y * 7.0f),
                                        ImVec2(centre.x - 1.0f + x * 7.0f, centre.y - 1.0f + y * 7.0f), colour, 2.0f);
        break;
    case kIconList:
        for (int row = 0; row < 3; ++row)
        {
            const float y = centre.y - 5.0f + row * 5.0f;
            drawList->AddCircleFilled(ImVec2(centre.x - 6.0f, y), 1.6f, colour);
            drawList->AddLine(ImVec2(centre.x - 2.0f, y), ImVec2(centre.x + 6.0f, y), colour, 1.6f);
        }
        break;
    case kIconRescan:
    case kIconRefresh:
        drawList->PathArcTo(centre, 6.5f, 0.6f, 5.6f, 18);
        drawList->PathStroke(colour, ImDrawFlags_None, 1.6f);
        drawList->AddTriangleFilled(ImVec2(centre.x + 3.0f, centre.y - 8.5f), ImVec2(centre.x + 9.0f, centre.y - 6.0f),
                                    ImVec2(centre.x + 4.0f, centre.y - 1.0f), colour);
        break;
    case kIconFolder:
        drawList->AddRectFilled(ImVec2(centre.x - 7.0f, centre.y - 5.0f), ImVec2(centre.x + 7.0f, centre.y + 5.5f),
                                colour, 2.0f);
        drawList->AddRectFilled(ImVec2(centre.x - 7.0f, centre.y - 7.0f), ImVec2(centre.x - 1.0f, centre.y - 4.0f),
                                colour, 1.5f);
        break;
    case kIconTrash:
        drawList->AddRect(ImVec2(centre.x - 5.0f, centre.y - 4.0f), ImVec2(centre.x + 5.0f, centre.y + 7.0f), colour,
                          2.0f, 0, 1.4f);
        drawList->AddLine(ImVec2(centre.x - 7.0f, centre.y - 6.0f), ImVec2(centre.x + 7.0f, centre.y - 6.0f), colour,
                          1.4f);
        break;
    case kIconClose:
        drawList->AddLine(ImVec2(centre.x - 5.0f, centre.y - 5.0f), ImVec2(centre.x + 5.0f, centre.y + 5.0f), colour,
                          1.6f);
        drawList->AddLine(ImVec2(centre.x + 5.0f, centre.y - 5.0f), ImVec2(centre.x - 5.0f, centre.y + 5.0f), colour,
                          1.6f);
        break;
    case kIconExternal:
        drawList->AddRect(ImVec2(centre.x - 6.0f, centre.y - 3.0f), ImVec2(centre.x + 3.0f, centre.y + 6.0f), colour,
                          2.0f, 0, 1.4f);
        drawList->AddLine(ImVec2(centre.x, centre.y - 6.0f), ImVec2(centre.x + 6.0f, centre.y - 6.0f), colour, 1.4f);
        drawList->AddLine(ImVec2(centre.x + 6.0f, centre.y - 6.0f), ImVec2(centre.x + 6.0f, centre.y), colour, 1.4f);
        drawList->AddLine(ImVec2(centre.x + 6.0f, centre.y - 6.0f), ImVec2(centre.x - 1.0f, centre.y + 1.0f), colour,
                          1.4f);
        break;
    default:
        drawList->AddCircleFilled(centre, 4.0f, colour);
        break;
    }
}

void LauncherApp::DrawPill(const char* label, const ImVec2& position, const ImVec2& size, bool active, bool accent)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton(label, size);
    const bool hovered = ImGui::IsItemHovered();

    const ImU32 text = active ? kOnPrimary : (hovered ? kText : kTextMuted);
    const float rounding = size.y * 0.5f;
    const ImVec2 pillMax(position.x + size.x, position.y + size.y);
    if (active)
    {
        AddGlass(drawList, position, pillMax, rounding, Primary(), Primary(), 0.035f);
        drawList->AddRectFilled(ImVec2(position.x + 3.0f, position.y + 3.0f),
                                ImVec2(pillMax.x - 3.0f, position.y + size.y * 0.55f), Fade(IM_COL32_WHITE, 0.12f),
                                rounding, ImDrawFlags_RoundCornersTop);
    }
    else
        AddGlass(drawList, position, pillMax, rounding, hovered ? kGlassStrong : kGlass,
                 hovered ? Primary() : kGlassEdge, hovered ? 0.022f : 0.0f);
    if (accent && !active)
        drawList->AddCircleFilled(ImVec2(position.x + 12.0f, position.y + size.y * 0.5f), 3.0f, Primary());

    const ImVec2 textSize = ImGui::CalcTextSize(label);
    const float textX = position.x + (size.x - textSize.x) * 0.5f + (accent && !active ? 5.0f : 0.0f);
    drawList->AddText(ImVec2(textX, position.y + (size.y - textSize.y) * 0.5f), text, label);
}

// ---- backdrop --------------------------------------------------------------------

void LauncherApp::DrawPiece(ImVec2 centre, float size, float rotation, float alpha, ImU32 colour)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float cosine = std::cos(rotation);
    const float sine = std::sin(rotation);
    const ImVec2 corner[4] = {ImVec2(0.0f, -1.0f), ImVec2(1.0f, 0.0f), ImVec2(0.0f, 1.0f), ImVec2(-1.0f, 0.0f)};
    ImVec2 points[4];
    for (int index = 0; index < 4; ++index)
    {
        const float x = (corner[index].x * cosine - corner[index].y * sine) * size * 0.5f;
        const float y = (corner[index].x * sine + corner[index].y * cosine) * size * 0.5f;
        points[index] = ImVec2(centre.x + x, centre.y + y);
    }
    drawList->AddConvexPolyFilled(points, 4, Fade(colour, alpha));
    drawList->AddPolyline(points, 4, Fade(colour, alpha * 0.8f), ImDrawFlags_Closed, 1.2f);
}

// The brand mark: a cut crystal instead of a spinning square. It is drawn from
// facets, so it stays sharp at any DPI and picks up the chosen accent colour.
static void DrawBrandMark(ImDrawList* drawList, const ImVec2& centre, float size, ImU32 accent, float breathe)
{
    const ImVec2 top(centre.x, centre.y - size * 0.52f);
    const ImVec2 right(centre.x + size * 0.34f, centre.y - size * 0.02f);
    const ImVec2 bottom(centre.x, centre.y + size * 0.50f);
    const ImVec2 left(centre.x - size * 0.34f, centre.y - size * 0.02f);
    const ImVec2 heart(centre.x, centre.y - size * 0.02f);

    AddGlow(drawList, centre, size * 1.15f, accent, 10, 0.038f + breathe * 0.018f);

    // Four facets: lit top, saturated left, deep right, dark base.
    drawList->AddTriangleFilled(top, right, heart, Fade(Mix(accent, IM_COL32_WHITE, 0.55f), 0.96f));
    drawList->AddTriangleFilled(top, heart, left, Fade(accent, 0.94f));
    drawList->AddTriangleFilled(left, heart, bottom, Fade(Mix(accent, kDeep, 0.42f), 0.96f));
    drawList->AddTriangleFilled(heart, right, bottom, Fade(Mix(accent, kDeep, 0.18f), 0.96f));

    // A smaller cut inside the stone catches a brighter light.
    const ImVec2 innerTop(centre.x, centre.y - size * 0.27f);
    const ImVec2 innerRight(centre.x + size * 0.15f, centre.y - size * 0.02f);
    const ImVec2 innerBottom(centre.x, centre.y + size * 0.25f);
    const ImVec2 innerLeft(centre.x - size * 0.15f, centre.y - size * 0.02f);
    drawList->AddTriangleFilled(innerTop, innerRight, heart, Fade(IM_COL32_WHITE, 0.52f));
    drawList->AddTriangleFilled(innerTop, heart, innerLeft, Fade(IM_COL32_WHITE, 0.30f));
    drawList->AddTriangleFilled(innerLeft, heart, innerBottom, Fade(IM_COL32_WHITE, 0.10f));
    drawList->AddTriangleFilled(heart, innerRight, innerBottom, Fade(IM_COL32_WHITE, 0.20f));

    const ImVec2 outline[4] = {top, right, bottom, left};
    drawList->AddPolyline(outline, 4, Fade(IM_COL32_WHITE, 0.62f), ImDrawFlags_Closed, 1.3f);
    drawList->AddCircleFilled(centre, size * 0.045f, Fade(IM_COL32_WHITE, 0.92f), 12);

    // One small satellite sparkle, orbiting slowly around the stone.
    const float angle = breathe * 6.2831853f;
    const ImVec2 spark(centre.x + std::cos(angle) * size * 0.62f, centre.y + std::sin(angle) * size * 0.46f);
    AddGlow(drawList, spark, size * 0.16f, kNeonCyan, 5, 0.07f);
    drawList->AddCircleFilled(spark, 1.6f, Fade(IM_COL32_WHITE, 0.9f), 8);
}

void LauncherApp::DrawBackdropPieces()
{
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 size = io.DisplaySize;
    const ImVec2 mouse = io.MousePos;
    const ImVec2 centre(size.x * 0.5f, size.y * 0.5f);
    // The whole background leans towards the pointer: a quiet parallax, never a jolt.
    const ImVec2 parallax((mouse.x - centre.x) / size.x, (mouse.y - centre.y) / size.y);
    const float time = static_cast<float>(ImGui::GetTime());
    const float breathing = static_cast<float>(std::sin(time * 1.6)) * 0.5f + 0.5f;
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    // Auroras: three slow bands of light drifting behind the interface.
    for (int band = 0; band < 3; ++band)
    {
        const float phase = time * (0.09f + static_cast<float>(band) * 0.025f) + static_cast<float>(band) * 2.2f;
        const ImVec2 glowCentre(size.x * (0.22f + 0.56f * (0.5f + 0.5f * std::sin(phase))),
                                size.y * (0.14f + static_cast<float>(band) * 0.30f));
        const ImVec2 drift90(parallax.x * 90.0f, parallax.y * 90.0f);
        AddGlow(drawList, ImVec2(glowCentre.x + drift90.x, glowCentre.y + drift90.y), size.x * 0.36f,
                band == 1 ? kNeonCyan : Primary(), 11, 0.013f);
    }

    // A halo that follows the cursor вЂ” the one piece of the background that reacts to it.
    if (mouse.x >= 0.0f && mouse.y >= 0.0f)
    {
        AddGlow(drawList, mouse, 310.0f + breathing * 36.0f, Primary(), 14, 0.022f);
        AddGlow(drawList, mouse, 118.0f, kNeonCyan, 9, 0.014f);
    }

    // Four pale polygons, turning at different speeds: the shape the reference app uses
    // for its own mark, blown up so large that only the motion is read.
    const float reference = std::max(size.x, size.y);
    struct Blob
    {
        float x, y, scale, speed, phase, alpha;
    };
    const Blob blobs[] = {
        {0.12f, 0.18f, 0.42f, 0.06f, 0.0f, 0.055f},
        {0.92f, 0.12f, 0.34f, -0.045f, 1.3f, 0.045f},
        {0.78f, 0.92f, 0.46f, 0.035f, 2.4f, 0.05f},
        {0.05f, 0.88f, 0.30f, -0.03f, 0.7f, 0.035f},
    };
    for (int index = 0; index < 4; ++index)
    {
        const Blob& blob = blobs[index];
        const float driftAmount = 24.0f + static_cast<float>(index) * 12.0f;
        const ImVec2 drift(parallax.x * driftAmount, parallax.y * driftAmount);
        DrawPiece(ImVec2(size.x * blob.x + drift.x, size.y * blob.y + drift.y), reference * blob.scale,
                  time * blob.speed + blob.phase, blob.alpha * (0.7f + breathing * 0.3f),
                  index % 2 == 0 ? Primary() : kNeonCyan);
    }

    drawList->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(size.x, 320.0f), Fade(Primary(), 0.09f),
                                      Fade(kNeonCyan, 0.04f), 0, 0);
    AddGlow(drawList, ImVec2(size.x - 150.0f, size.y - 40.0f), 100.0f + breathing * 10.0f, kPlay, 9, 0.012f);
}

void LauncherApp::DrawBackdrop()
{
    const ImVec2 size = ImGui::GetIO().DisplaySize;
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float wave = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 0.4f);
    drawList->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), size, Mix(IM_COL32(27, 21, 46, 255), Primary(), 0.07f + wave * 0.03f), Mix(IM_COL32(20, 16, 35, 255), kNeonCyan, 0.035f),
                                      IM_COL32(13, 11, 25, 255), Mix(IM_COL32(23, 18, 39, 255), Primary(), 0.05f));
    DrawBackdropPieces();
}

// ---- header ----------------------------------------------------------------------

// Russian counts need three forms; English and Chinese need one, so the same helper serves all.
static const char* ModsWord(int count)
{
    if (Language() != Lang::Ru)
        return Tr("mods");
    const int hundred = count % 100;
    if (hundred > 10 && hundred < 20)
        return "РјРѕРґРѕРІ";
    switch (hundred % 10)
    {
    case 1:
        return "РјРѕРґ";
    case 2:
    case 3:
    case 4:
        return "РјРѕРґР°";
    default:
        return "РјРѕРґРѕРІ";
    }
}

void LauncherApp::DrawHeader()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float height = kHeaderHeight;

    drawList->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(io.DisplaySize.x, height), Mix(IM_COL32(30, 24, 48, 240), Primary(), 0.10f),
                                      Mix(IM_COL32(24, 19, 39, 232), kNeonCyan, 0.05f), IM_COL32(20, 16, 34, 200),
                                      IM_COL32(24, 19, 39, 226));
    drawList->AddRectFilled(ImVec2(0.0f, height - 1.0f), ImVec2(io.DisplaySize.x, height), kBorder);
    drawList->AddRectFilledMultiColor(ImVec2(0.0f, height), ImVec2(io.DisplaySize.x, height + 1.0f),
                                      Fade(Primary(), 0.32f), IM_COL32(140, 200, 255, 40), IM_COL32(140, 200, 255, 40),
                                      Fade(Primary(), 0.32f));

    // The mark: the same rhombus as the backdrop, small and turning slowly.
    const ImVec2 markCentre(50.0f, height * 0.5f);
    const float time = static_cast<float>(ImGui::GetTime());
    const float breathe = 0.5f + 0.5f * std::sin(time * 1.8f);
    DrawBrandMark(drawList, markCentre, 44.0f, Primary(), breathe);

    const float titleAlpha = EaseOut(openAnim_);
    ImGui::PushFont(io.Fonts->Fonts[4]);
    DrawSpacedText(drawList, ImVec2(84.0f, 20.0f), "Dota 2 Mod Launcher", Fade(kText, titleAlpha), 1.1f);
    ImGui::PopFont();

    const std::string status = dotaFolder_.empty() ? std::string(Tr("Dota 2 not found"))
                                                   : (gameRunning_ ? std::string(Tr("Dota 2 is running"))
                                                                    : std::string(Tr("Dota 2 is closed")));
    const std::string summary = Format("%d %s   -   %d %s   -   %s", static_cast<int>(mods_.size()),
                                       ModsWord(static_cast<int>(mods_.size())), static_cast<int>(installed_.size()),
                                       Tr("installed"), status.c_str());
    drawList->AddText(ImVec2(85.0f, 58.0f), Fade(kTextFaint, titleAlpha), summary.c_str());

    // Page switch: Library / Store / Settings.
    struct Tab
    {
        const char* label;
        Page page;
    };
    const Tab tabs[] = {
        {Tr("Library"), Page::Library},
        {Tr("Store"), Page::Store},
        {Tr("Settings"), Page::Settings},
    };

    const float tabWidth = 128.0f;
    float tabX = io.DisplaySize.x - 3.0f * (tabWidth + 8.0f) - 26.0f;
    const float tabY = height * 0.5f - 19.0f;
    for (int index = 0; index < 3; ++index)
    {
        const Tab& tab = tabs[index];
        const bool active = page_ == tab.page;
        ImGui::PushID(index + 500);
        ImGui::SetCursorScreenPos(ImVec2(tabX, tabY));
        ImGui::InvisibleButton("##tab", ImVec2(tabWidth, 38.0f));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked())
            SetPage(tab.page);
        ImGui::PopID();

        const ImVec2 min(tabX, tabY);
        const ImVec2 max(tabX + tabWidth, tabY + 38.0f);
        const ImU32 text = active ? kOnPrimary : (hovered ? kText : kTextMuted);
        if (active)
        {
            AddGlass(drawList, min, max, 19.0f, Primary(), Primary(), 0.05f);
            drawList->AddRectFilled(ImVec2(min.x + 3.0f, min.y + 3.0f), ImVec2(max.x - 3.0f, min.y + 21.0f),
                                    Fade(IM_COL32_WHITE, 0.11f), 16.0f, ImDrawFlags_RoundCornersTop);
        }
        else
            AddGlass(drawList, min, max, 19.0f, hovered ? kGlassStrong : IM_COL32(255, 255, 255, 14),
                     hovered ? Primary() : kGlassEdge, hovered ? 0.022f : 0.0f);

        const ImVec2 label = ImGui::CalcTextSize(tab.label);
        drawList->AddCircleFilled(ImVec2(min.x + 20.0f, min.y + 19.0f), 3.5f,
                                  active ? kOnPrimary : (hovered ? Primary() : kTextFaint));
        drawList->AddText(ImVec2(min.x + (tabWidth + 14.0f - label.x) * 0.5f, min.y + 19.0f - label.y * 0.5f), text,
                          tab.label);

        tabX += tabWidth + 8.0f;
    }
}

// ---- rail ------------------------------------------------------------------------

void LauncherApp::DrawRail()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float top = kHeaderHeight;
    const float height = io.DisplaySize.y - top - kFooterHeight;
    const float width = kRailWidth;
    const float pad = 14.0f;
    const float rowWidth = width - pad * 2.0f - 6.0f;
    const float rowHeight = 46.0f;

    drawList->AddRectFilledMultiColor(ImVec2(0.0f, top), ImVec2(width, top + height), IM_COL32(18, 13, 30, 200),
                                      IM_COL32(18, 13, 30, 200), IM_COL32(14, 10, 24, 190),
                                      IM_COL32(14, 10, 24, 190));
    drawList->AddLine(ImVec2(width, top), ImVec2(width, top + height), kBorder);

    // Rows are buttons drawn by hand, so the whole rail scrolls when the window is short.
    ImGui::SetCursorScreenPos(ImVec2(0.0f, top));
    ImGui::BeginChild("##rail", ImVec2(width, height - 96.0f), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar);

    float y = ImGui::GetCursorScreenPos().y + 10.0f;
    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(drawList, ImVec2(pad + 4.0f, y), Tr("LIBRARY"), Mix(kText, Primary(), 0.22f), 2.0f);
    const float sectionHeight = ImGui::GetFontSize();
    ImGui::PopFont();
    drawList->AddRectFilled(ImVec2(pad + 4.0f, y + sectionHeight + 5.0f),
                            ImVec2(pad + 48.0f, y + sectionHeight + 6.0f), Fade(Primary(), 0.7f), 1.0f);
    y += sectionHeight + 16.0f;

    struct Row
    {
        const char* label;
        std::string id;
        int count;
        bool active;
        bool toggle;
        ImU32 dot;
    };

    int installedCount = 0;
    int favoriteCount = 0;
    for (std::size_t index = 0; index < mods_.size(); ++index)
    {
        if (IsInstalled(mods_[index]))
            ++installedCount;
    }
    for (const ModEntry& mod : mods_)
        if (favorites_.count(mod.fileName) != 0)
            ++favoriteCount;

    std::vector<Row> rows;
    rows.push_back({Tr("All mods"), "all", static_cast<int>(mods_.size()),
                    categoryFilter_ == 0 && !installedOnly_ && !favoritesOnly_, false, Primary()});
    rows.push_back({Tr("Installed"), "installed", installedCount, installedOnly_, true, kSuccess});
    rows.push_back({Tr("Favourites"), "favorites", favoriteCount, favoritesOnly_, true, IM_COL32(255, 150, 190, 255)});

    for (std::size_t index = 0; index < rows.size(); ++index)
    {
        const Row& row = rows[index];
        ImGui::SetCursorScreenPos(ImVec2(0.0f, y));
        ImGui::PushID(static_cast<int>(index));
        ImGui::InvisibleButton("##row", ImVec2(width, rowHeight));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked())
        {
            if (row.id == "all")
            {
                categoryFilter_ = 0;
                installedOnly_ = false;
                favoritesOnly_ = false;
            }
            else if (row.id == "installed")
            {
                installedOnly_ = !installedOnly_;
                settings_.installedOnly = installedOnly_;
            }
            else
                favoritesOnly_ = !favoritesOnly_;
            SetPage(Page::Library);
        }
        ImGui::PopID();

        const ImVec2 min(pad, y);
        const ImVec2 max(pad + rowWidth, y + rowHeight);
        if (row.active)
            AddGlass(drawList, min, max, rowHeight * 0.5f, Fade(row.dot, 0.22f), row.dot, hovered ? 0.035f : 0.014f);
        else if (hovered)
            AddGlass(drawList, min, max, rowHeight * 0.5f, IM_COL32(255, 255, 255, 16), Primary(), 0.02f);
        AddGlow(drawList, ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 11.0f, row.dot, 5, 0.06f);
        drawList->AddCircleFilled(ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 5.0f, row.dot);

        ImGui::PushFont(io.Fonts->Fonts[2]);
        const float labelHeight = ImGui::GetFontSize();
        drawList->AddText(ImVec2(min.x + 32.0f, y + (rowHeight - labelHeight) * 0.5f),
                          row.active ? kText : kTextMuted, row.label);
        ImGui::PopFont();

        const std::string count = std::to_string(row.count);
        ImGui::PushFont(io.Fonts->Fonts[1]);
        const ImVec2 countSize = ImGui::CalcTextSize(count.c_str());
        ImGui::PopFont();
        const ImVec2 countMin(max.x - countSize.x - 24.0f, y + (rowHeight - 24.0f) * 0.5f);
        const ImVec2 countMax(max.x, countMin.y + 24.0f);
        AddGlass(drawList, countMin, countMax, 12.0f, Fade(row.dot, 0.10f), Fade(row.dot, 0.38f), 0.0f);
        ImGui::PushFont(io.Fonts->Fonts[1]);
        drawList->AddText(ImVec2(countMin.x + 12.0f, countMin.y + (24.0f - countSize.y) * 0.5f),
                          Fade(row.dot, 0.95f), count.c_str());
        ImGui::PopFont();

        if (row.active)
        {
            // One indicator that travels between rows instead of five that blink.
            if (!railIndicatorReady_)
            {
                railIndicatorY_ = y;
                railIndicatorReady_ = true;
            }
            else
            {
                railIndicatorY_ = Approach(railIndicatorY_, y, io.DeltaTime, settings_.animations ? kDurBase : 0.0f);
            }
            AddGlow(drawList, ImVec2(2.0f, railIndicatorY_ + rowHeight * 0.5f), 16.0f, row.dot, 5, 0.05f);
            drawList->AddRectFilled(ImVec2(0.0f, railIndicatorY_ + 9.0f),
                                    ImVec2(3.0f, railIndicatorY_ + rowHeight - 9.0f), row.dot, 2.0f);
        }

        y += rowHeight + 2.0f;
    }

    y += 18.0f;
    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(drawList, ImVec2(pad + 4.0f, y), Tr("CATEGORIES"), Mix(kText, Primary(), 0.22f), 2.0f);
    const float categorySectionHeight = ImGui::GetFontSize();
    ImGui::PopFont();
    drawList->AddRectFilled(ImVec2(pad + 4.0f, y + categorySectionHeight + 5.0f),
                            ImVec2(pad + 48.0f, y + categorySectionHeight + 6.0f), Fade(Primary(), 0.7f), 1.0f);
    y += categorySectionHeight + 16.0f;

    for (std::size_t index = 0; index < kCategoryCount; ++index)
    {
        const CategoryDef& def = kCategories[index];
        if (def.id == std::string("other"))
            continue;
        const auto counter = categoryCounts_.find(def.id);
        if (counter == categoryCounts_.end() || counter->second <= 0)
            continue;

        ImGui::SetCursorScreenPos(ImVec2(0.0f, y));
        ImGui::PushID(static_cast<int>(index) + 100);
        ImGui::InvisibleButton("##cat", ImVec2(width, rowHeight));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked())
        {
            categoryFilter_ = categoryFilter_ == static_cast<int>(index) + 1 ? 0 : static_cast<int>(index) + 1;
            SetPage(Page::Library);
        }
        ImGui::PopID();

        const bool active = categoryFilter_ == static_cast<int>(index) + 1;
        const ImVec2 min(pad, y);
        const ImVec2 max(pad + rowWidth, y + rowHeight);
        if (active)
            AddGlass(drawList, min, max, rowHeight * 0.5f, Fade(def.accent, 0.23f), def.accent, hovered ? 0.035f : 0.014f);
        else if (hovered)
            AddGlass(drawList, min, max, rowHeight * 0.5f, IM_COL32(255, 255, 255, 16), def.accent, 0.02f);
        AddGlow(drawList, ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 11.0f, def.accent, 5, 0.06f);
        drawList->AddCircleFilled(ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 5.0f, def.accent);

        ImGui::PushFont(io.Fonts->Fonts[1]);
        const float labelHeight = ImGui::GetFontSize();
        drawList->AddText(ImVec2(min.x + 32.0f, y + (rowHeight - labelHeight) * 0.5f),
                          active ? kText : kTextMuted, LabelFor(def.id));
        const std::string count = std::to_string(counter->second);
        const ImVec2 countSize = ImGui::CalcTextSize(count.c_str());
        ImGui::PopFont();
        const ImVec2 countMin(max.x - countSize.x - 24.0f, y + (rowHeight - 24.0f) * 0.5f);
        const ImVec2 countMax(max.x, countMin.y + 24.0f);
        AddGlass(drawList, countMin, countMax, 12.0f, Fade(def.accent, 0.10f), Fade(def.accent, 0.38f), 0.0f);
        ImGui::PushFont(io.Fonts->Fonts[1]);
        drawList->AddText(ImVec2(countMin.x + 12.0f, countMin.y + (24.0f - countSize.y) * 0.5f),
                          Fade(def.accent, 0.95f), count.c_str());
        ImGui::PopFont();

        if (active)
        {
            if (!railIndicatorReady_)
            {
                railIndicatorY_ = y;
                railIndicatorReady_ = true;
            }
            else
            {
                railIndicatorY_ = Approach(railIndicatorY_, y, io.DeltaTime, settings_.animations ? kDurBase : 0.0f);
            }
            AddGlow(drawList, ImVec2(2.0f, railIndicatorY_ + rowHeight * 0.5f), 16.0f, def.accent, 5, 0.05f);
            drawList->AddRectFilled(ImVec2(0.0f, railIndicatorY_ + 9.0f),
                                    ImVec2(3.0f, railIndicatorY_ + rowHeight - 9.0f), def.accent, 2.0f);
        }

        y += rowHeight + 2.0f;
    }

    ImGui::EndChild();

    // The mods folder at the foot of the rail, the way every mod manager shows the
    // folder it installs into so the user can see the target. Dota mounts the
    // language layer, not game\dota, so that is the path worth showing.
    const float cardHeight = 78.0f;
    const ImVec2 min(pad, io.DisplaySize.y - kFooterHeight - cardHeight - 12.0f);
    const ImVec2 max(width - pad, min.y + cardHeight);
    ImGui::SetCursorScreenPos(min);
    ImGui::InvisibleButton("##openfolder", ImVec2(max.x - min.x, cardHeight));
    const bool cardHovered = ImGui::IsItemHovered();
    AddGlass(drawList, min, max, 12.0f, cardHovered ? kGlassStrong : kGlass, cardHovered ? Primary() : kGlassEdge,
             cardHovered ? 0.03f : 0.0f);
    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(drawList, ImVec2(min.x + 14.0f, min.y + 11.0f), Tr("MODS FOLDER"),
                   Mix(kTextFaint, Primary(), 0.25f), 1.6f);
    ImGui::PopFont();

    std::string folder = modFolder_.empty() ? std::string(Tr("not found")) : ToUtf8(modFolder_);
    if (folder.size() > 24)
        folder = "..." + folder.substr(folder.size() - 21);
    ImGui::PushFont(io.Fonts->Fonts[1]);
    drawList->AddText(ImVec2(min.x + 14.0f, min.y + 30.0f), modFolder_.empty() ? kWarning : kTextMuted,
                      folder.c_str());
    ImGui::PopFont();

    const std::string slot = FreePakSlot();
    const std::string slotText = slot.empty() ? std::string("-") : slot;
    ImGui::PushFont(io.Fonts->Fonts[1]);
    drawList->AddText(ImVec2(min.x + 14.0f, min.y + 51.0f), kTextFaint,
                      Format("%s: %s", Tr("next slot"), slotText.c_str()).c_str());
    ImGui::PopFont();

    drawList->AddLine(ImVec2(max.x - 24.0f, min.y + cardHeight * 0.5f - 3.0f),
                      ImVec2(max.x - 20.0f, min.y + cardHeight * 0.5f + 1.0f), kTextFaint, 1.5f);
    drawList->AddLine(ImVec2(max.x - 20.0f, min.y + cardHeight * 0.5f + 1.0f),
                      ImVec2(max.x - 16.0f, min.y + cardHeight * 0.5f - 3.0f), kTextFaint, 1.5f);

    if (cardHovered)
        ImGui::SetTooltip("%s", Tr("Open mods folder"));
    if (ImGui::IsItemClicked())
        OpenFolder(modFolder_);
}
// ---- toolbar ---------------------------------------------------------------------

void LauncherApp::DrawToolbar()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float left = kRailWidth;
    const float right = io.DisplaySize.x;
    const float top = kHeaderHeight;
    drawList->AddLine(ImVec2(left, top + kToolbarHeight), ImVec2(right, top + kToolbarHeight), kBorder);

    // The search field is one pill with a drawn magnifier, so it lines up with the
    // filter chips beside it.
    const ImVec2 fieldPos(left + 22.0f, top + 14.0f);
    const float fieldWidth = std::min(340.0f, (right - left) * 0.30f);
    const float fieldHeight = 34.0f;
    AddGlass(drawList, fieldPos, ImVec2(fieldPos.x + fieldWidth, fieldPos.y + fieldHeight), fieldHeight * 0.5f,
             kGlass, Primary(), 0.012f);
    drawList->AddCircle(ImVec2(fieldPos.x + 16.0f, fieldPos.y + 16.0f), 5.0f, kTextFaint, 16, 1.5f);
    drawList->AddLine(ImVec2(fieldPos.x + 20.0f, fieldPos.y + 20.0f), ImVec2(fieldPos.x + 25.0f, fieldPos.y + 25.0f),
                      kTextFaint, 1.5f);

    ImGui::SetCursorScreenPos(ImVec2(fieldPos.x + 32.0f, fieldPos.y + 7.0f));
    ImGui::SetNextItemWidth(fieldWidth - 48.0f);
    if (focusSearch_)
    {
        ImGui::SetKeyboardFocusHere();
        focusSearch_ = false;
    }
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_NavHighlight, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 4.0f));
    if (ImGui::InputTextWithHint("##search", Tr("Search mods (Ctrl+F)"), search_, sizeof(search_)))
        railIndicatorReady_ = false;
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);

    // Filter chips.
    float chipX = fieldPos.x + fieldWidth + 14.0f;
    const float chipY = fieldPos.y;
    const char* chips[] = {Tr("All mods"), Tr("Installed"), Tr("Favourites")};
    const bool states[] = {!installedOnly_ && !favoritesOnly_, installedOnly_, favoritesOnly_};
    for (int index = 0; index < 3; ++index)
    {
        const ImVec2 labelSize = ImGui::CalcTextSize(chips[index]);
        const float chipWidth = labelSize.x + 26.0f;
        if (chipX + chipWidth < right - 380.0f)
        {
            ImGui::PushID(index + 300);
            DrawPill(chips[index], ImVec2(chipX, chipY), ImVec2(chipWidth, fieldHeight), states[index], false);
            if (ImGui::IsItemClicked())
            {
                installedOnly_ = index == 1 ? !installedOnly_ : false;
                favoritesOnly_ = index == 2 ? !favoritesOnly_ : false;
                settings_.installedOnly = installedOnly_;
                railIndicatorReady_ = false;
            }
            ImGui::PopID();
        }
        chipX += chipWidth + 8.0f;
    }

    // Sort, grid/list, add, rescan: right to left.
    const float rowY = top + 14.0f;
    DrawIconButton("##add", kIconAdd, ImVec2(right - 26.0f - 36.0f, rowY), Tr("Add files"));
    if (ImGui::IsItemClicked())
        ImportFromFile();
    DrawIconButton("##rescan", kIconRescan, ImVec2(right - 26.0f - 36.0f * 2.0f - 16.0f, rowY), Tr("Rescan mods"));
    if (ImGui::IsItemClicked())
        ReloadEverything();

    const float viewX = right - 26.0f - 36.0f * 2.0f - 16.0f - 182.0f;
    DrawPill(Tr("Grid"), ImVec2(viewX, rowY), ImVec2(86.0f, 36.0f), gridView_, false);
    if (ImGui::IsItemClicked())
    {
        gridView_ = true;
        settings_.gridView = true;
    }
    DrawPill(Tr("List"), ImVec2(viewX + 92.0f, rowY), ImVec2(86.0f, 36.0f), !gridView_, false);
    if (ImGui::IsItemClicked())
    {
        gridView_ = false;
        settings_.gridView = false;
    }

    // The sort control: a combo kept on the dark pill so it never looks like a form field.
    ImGui::SetCursorScreenPos(ImVec2(viewX - 200.0f, rowY + 2.0f));
    ImGui::SetNextItemWidth(188.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 1.0f, 1.0f, 0.05f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(1.0f, 1.0f, 1.0f, 0.09f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(1.0f, 1.0f, 1.0f, 0.11f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 17.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 7.0f));
    const char* sorts[] = {Tr("Name A-Z"), Tr("Newest first"), Tr("Largest first"), Tr("Most installed")};
    if (ImGui::BeginCombo("##sort", sorts[std::clamp(sortMode_, 0, 3)]))
    {
        for (int index = 0; index < 4; ++index)
        {
            if (ImGui::Selectable(sorts[index], sortMode_ == index))
            {
                sortMode_ = index;
                settings_.sortMode = index;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
}

// ---- library ---------------------------------------------------------------------

std::vector<std::size_t> LauncherApp::VisibleMods() const
{
    const std::string needle = Lowercase(search_);
    std::vector<std::size_t> visible;
    for (std::size_t index = 0; index < mods_.size(); ++index)
    {
        const ModEntry& mod = mods_[index];
        if (installedOnly_ && !IsInstalled(mod))
            continue;
        if (favoritesOnly_ && !IsFavorite(index))
            continue;
        if (categoryFilter_ > 0 && static_cast<std::size_t>(categoryFilter_ - 1) < kCategoryCount)
        {
            if (mod.categoryId != kCategories[categoryFilter_ - 1].id)
                continue;
        }
        if (!needle.empty())
        {
            const std::string haystack = Lowercase(mod.title + " " + mod.fileName + " " + mod.author + " " +
                                                  LabelFor(mod.categoryId));
            if (haystack.find(needle) == std::string::npos)
                continue;
        }
        visible.push_back(index);
    }

    const int mode = settings_.sortMode;
    std::stable_sort(visible.begin(), visible.end(), [&](std::size_t a, std::size_t b) {
        const ModEntry& left = mods_[a];
        const ModEntry& right = mods_[b];
        switch (mode)
        {
        case 1:
            // File times are 100 ns ticks, so a real number compares correctly across
            // month and year boundaries ("31.12.2025" vs "01.01.2026").
            return left.modifiedStamp > right.modifiedStamp;
        case 2:
            return left.size > right.size;
        case 3:
            return IsInstalled(left) && !IsInstalled(right);
        default:
            return Lowercase(left.title) < Lowercase(right.title);
        }
    });
    return visible;
}

std::size_t LauncherApp::CountVisible() const
{
    return VisibleMods().size();
}

void LauncherApp::DrawEmptyState(const ImVec2& origin, float width, float height)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 centre(origin.x + width * 0.5f, origin.y + height * 0.42f);
    DrawPiece(centre, 90.0f, static_cast<float>(ImGui::GetTime()) * 0.6f, 0.12f, Primary());
    drawList->AddCircle(centre, 34.0f, Fade(Primary(), 0.45f), 48, 1.5f);
    const char* title = Tr("Nothing here yet");
    const ImVec2 titleSize = ImGui::CalcTextSize(title);
    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[3]);
    drawList->AddText(ImVec2(centre.x - titleSize.x * 0.62f, centre.y + 60.0f), kTextMuted, title);
    ImGui::PopFont();
    const char* hint = installedOnly_ ? Tr("Install a mod and it lands here")
                         : favoritesOnly_ ? Tr("Press the heart on a card to keep it")
                                          : Tr("Drop .vpk files onto this window, or add them with the plus");
    const ImVec2 hintSize = ImGui::CalcTextSize(hint);
    drawList->AddText(ImVec2(centre.x - hintSize.x * 0.5f, centre.y + 96.0f), kTextFaint, hint);
}

void LauncherApp::DrawGrid(float viewportHeight, float viewportWidth)
{
    ImGui::BeginChild("##grid", ImVec2(viewportWidth, viewportHeight), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const std::vector<std::size_t> visible = VisibleMods();
    const float width = viewportWidth;
    if (visible.empty())
    {
        DrawEmptyState(origin, width, viewportHeight);
        ImGui::EndChild();
        return;
    }

    // Cards are a fixed height and the columns flow to whatever width the window has,
    // so seven fit at 1920 and five at 1366 without a breakpoint.
    const int columns = std::max(1, static_cast<int>((width + kCardGap) / (kCardWidthMin + kCardGap)));
    const float cardWidth = (width - kCardGap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
    const float cardHeight = cardWidth / 1.6f + 82.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(kCardGap, kCardGap));
    // Only the rows the viewport can show are drawn, so a big library scrolls smoothly.
    const int rows = (static_cast<int>(visible.size()) + columns - 1) / columns;
    const float rowHeight = cardHeight + kCardGap;
    const float scroll = ImGui::GetScrollY();
    const float viewHeight = ImGui::GetWindowHeight();
    const int firstRow = std::max(0, static_cast<int>(scroll / rowHeight) - 1);
    const int lastRow = std::min(rows - 1, firstRow + static_cast<int>(viewHeight / rowHeight) + 2);
    // Card positions are computed from the grid origin. Letting ImGui's cursor and
    // SameLine place them makes every row after the first wrap back to x=0, which
    // slid the cards under the rail.
    if (firstRow > 0)
        ImGui::Dummy(ImVec2(1.0f, static_cast<float>(firstRow) * rowHeight));
    for (int row = firstRow; row <= lastRow; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            const std::size_t index = static_cast<std::size_t>(row) * columns + column;
            if (index >= visible.size())
                break;
            const ImVec2 position(origin.x + static_cast<float>(column) * (cardWidth + kCardGap),
                                  origin.y + static_cast<float>(row) * rowHeight);
            DrawCard(mods_[visible[index]], index, position, cardWidth, cardHeight);
        }
    }
    ImGui::Dummy(ImVec2(1.0f, static_cast<float>(rows - lastRow) * rowHeight));
    ImGui::PopStyleVar();
    ImGui::Dummy(ImVec2(width, 12.0f));
    ImGui::EndChild();
    (void)drawList;
}

void LauncherApp::DrawCard(const ModEntry& mod, std::size_t index, const ImVec2& position, float cardWidth,
                           float cardHeight)
{
    const std::size_t slotIndex = index < cards_.size() ? index : 0;
    CardState& state = cards_[slotIndex];

    ImGui::PushID(static_cast<int>(index));
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton("##card", ImVec2(cardWidth, cardHeight));
    const bool hovered = ImGui::IsItemHovered();
    const bool installed = IsInstalled(mod);

    state.hoverSpring.Update(hovered ? 1.0f : 0.0f, settings_.animations ? ImGui::GetIO().DeltaTime : 0.0f);
    state.hover = state.hoverSpring.value;
    const float lift = state.hover * 6.0f;
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 min(position.x, position.y - lift);
    const ImVec2 max(position.x + cardWidth, position.y + cardHeight - lift);

    // Frosted plate with an accent that wakes up on hover, plus a slow light sweep.
    AddGlass(drawList, min, max, 16.0f, kGlass, Mix(kGlassEdge, Primary(), state.hover * 0.85f), state.hover * 0.05f);
    if (state.hover > 0.01f)
    {
        const float sweep = std::fmod(ImGui::GetTime() * 0.55f, 1.0f);
        const float sweepX = min.x + sweep * cardWidth;
        drawList->PushClipRect(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, max.y - 2.0f), true);
        drawList->AddRectFilled(ImVec2(sweepX - 34.0f, min.y), ImVec2(sweepX + 34.0f, max.y),
                                Fade(IM_COL32_WHITE, 0.04f * state.hover), 16.0f);
        drawList->PopClipRect();
    }

    // Media: 16:10, cropped by the card's own rounding.
    const float mediaHeight = cardWidth / 1.6f;
    const ImVec2 mediaMin = ImVec2(min.x, min.y);
    const ImVec2 mediaMax = ImVec2(max.x, min.y + mediaHeight);
    drawList->PushClipRect(mediaMin, mediaMax, true);
    const ImU32 tint = Mix(kSurfaceSolid, IM_COL32(40, 32, 60, 255), 0.4f);
    drawList->AddRectFilled(mediaMin, mediaMax, tint, 14.0f, ImDrawFlags_RoundCornersTop);
    if (mod.thumbnail.view != nullptr)
    {
        const float scale = state.hover > 0.0f ? 1.0f + state.hover * 0.03f : 1.0f;
        const ImVec2 centre((mediaMin.x + mediaMax.x) * 0.5f, (mediaMin.y + mediaMax.y) * 0.5f);
        const ImVec2 half(cardWidth * 0.5f * scale, mediaHeight * 0.5f * scale);
        // The picture must stay inside its own media area (top of the card), never over
        // the title below it, so clamp the image rect to mediaMin..mediaMax.
        ImVec2 imageMin(centre.x - half.x, centre.y - half.y);
        ImVec2 imageMax(centre.x + half.x, centre.y + half.y);
        if (imageMin.x < mediaMin.x) imageMin.x = mediaMin.x;
        if (imageMin.y < mediaMin.y) imageMin.y = mediaMin.y;
        if (imageMax.x > mediaMax.x) imageMax.x = mediaMax.x;
        if (imageMax.y > mediaMax.y) imageMax.y = mediaMax.y;
        drawList->AddImage(reinterpret_cast<ImTextureID>(mod.thumbnail.view), imageMin, imageMax);
    }
    else
    {
        MissingPicture(mediaMin, mediaMax, PrettyName(mod.title).c_str());
    }
    // Without a downloaded preview, two hints of what the mod is.
    const std::string badgeText = LabelFor(mod.categoryId);
    const float badgeWidth = ImGui::CalcTextSize(badgeText.c_str()).x + 20.0f;
    AddGlass(drawList, ImVec2(mediaMin.x + 10.0f, mediaMin.y + 10.0f),
             ImVec2(mediaMin.x + 10.0f + badgeWidth, mediaMin.y + 32.0f), 11.0f,
             Mix(kDeep, AccentFor(mod.categoryId), 0.22f), AccentFor(mod.categoryId), 0.014f);
    drawList->AddText(ImVec2(mediaMin.x + 20.0f, mediaMin.y + 15.0f), kText, badgeText.c_str());

    if (IsFavorite(index))
    {
        const ImVec2 heart(max.x - 24.0f, mediaMin.y + 21.0f);
        drawList->AddCircleFilled(heart, 14.0f, IM_COL32(12, 8, 20, 200), 24);
        DrawHeart(heart, 8.0f, IM_COL32(255, 150, 190, 255));
    }
    drawList->AddRectFilledMultiColor(ImVec2(mediaMin.x, mediaMax.y - 48.0f), mediaMax, 0, 0,
                                      Fade(kDeep, 0.62f), Fade(kDeep, 0.62f));
    drawList->PopClipRect();
    drawList->AddLine(ImVec2(mediaMin.x, mediaMax.y), ImVec2(mediaMax.x, mediaMax.y), kBorder);

    // Title, one line, ellipsised by the card.
    const std::string title = PrettyName(mod.title);
    drawList->PushClipRect(ImVec2(min.x + 14.0f, mediaMax.y + 10.0f), ImVec2(max.x - 14.0f, mediaMax.y + 34.0f), true);
    drawList->AddText(ImVec2(min.x + 14.0f, mediaMax.y + 12.0f), kText, title.c_str());
    drawList->PopClipRect();

    const std::string meta = FormatSize(mod.size) + "  -  " + mod.modified;
    drawList->AddText(ImVec2(min.x + 14.0f, mediaMax.y + 36.0f), kTextFaint, meta.c_str());

    // Action: one pill, the whole width of the card's padding.
    const ImVec2 actionMin(min.x + 14.0f, max.y - 44.0f);
    const ImVec2 actionMax(max.x - 14.0f, max.y - 12.0f);
    const char* label = installed ? Tr("Installed") : (state.status == "fail" ? Tr("Retry") : Tr("Install"));
    const ImU32 fill = installed ? Fade(kSuccess, 0.16f) : (state.status == "fail" ? Fade(kDanger, 0.22f)
                                                                                : Mix(kSurfaceHover, PrimarySoft(), 0.3f));
    const ImVec2 actionCentre((actionMin.x + actionMax.x) * 0.5f, (actionMin.y + actionMax.y) * 0.5f);
    if (state.hover > 0.01f && !installed)
        AddGlow(drawList, actionCentre, 42.0f, Primary(), 6, 0.032f * state.hover);
    drawList->AddRectFilled(actionMin, actionMax, fill, 16.0f);
    drawList->AddRectFilled(actionMin, ImVec2(actionMax.x, actionCentre.y), Fade(IM_COL32_WHITE, 0.09f), 16.0f,
                            ImDrawFlags_RoundCornersTop);
    drawList->AddRect(actionMin, actionMax, installed ? Fade(kSuccess, 0.5f)
                                                      : Fade(Primary(), 0.18f + state.hover * 0.45f), 16.0f);
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    drawList->AddText(ImVec2((actionMin.x + actionMax.x - labelSize.x) * 0.5f, (actionMin.y + actionMax.y - labelSize.y) * 0.5f),
                      installed ? kSuccess : kText, label);

    if (ImGui::IsItemClicked())
    {
        detailsMod_ = static_cast<int>(index);
        detailsOpen_ = true;
    }
    ImGui::PopID();
}
void LauncherApp::DrawCards(float viewportHeight, float viewportWidth)
{
    ImGui::BeginChild("##rows", ImVec2(viewportWidth, viewportHeight), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
    const float width = viewportWidth - 26.0f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const std::vector<std::size_t> visible = VisibleMods();
    if (visible.empty())
    {
        DrawEmptyState(origin, width, viewportHeight);
    }
    else
    {
        const float rowHeight = 76.0f;
        for (std::size_t index = 0; index < visible.size(); ++index)
        {
            const ImVec2 position = ImGui::GetCursorScreenPos();
            const float entrance = Entrance(static_cast<float>(ImGui::GetTime()) + openAnim_ * 0.5f,
                                             static_cast<int>(index));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, entrance);
            DrawRow(mods_[visible[index]], visible[index], position, width, rowHeight);
            ImGui::PopStyleVar();
            ImGui::Dummy(ImVec2(width, 8.0f));
        }
    }
    ImGui::EndChild();
}

void LauncherApp::DrawRow(const ModEntry& mod, std::size_t index, const ImVec2& position, float width, float height)
{
    const std::size_t slotIndex = index < cards_.size() ? index : 0;
    CardState& state = cards_[slotIndex];

    ImGui::PushID(static_cast<int>(index) + 1000);
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton("##row", ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    state.hoverSpring.Update(hovered ? 1.0f : 0.0f, settings_.animations ? ImGui::GetIO().DeltaTime : 0.0f);
    state.hover = state.hoverSpring.value;

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 min(position.x + state.hover * 3.0f, position.y);
    const ImVec2 max(position.x + width - state.hover * 3.0f, position.y + height);
    AddGlass(drawList, min, max, 14.0f, kGlass, Mix(kGlassEdge, Primary(), state.hover * 0.9f), state.hover * 0.03f);

    const ImVec2 thumbMin(min.x + 8.0f, min.y + 8.0f);
    const ImVec2 thumbMax(min.x + 104.0f, max.y - 8.0f);
    if (mod.thumbnail.view != nullptr)
    {
        drawList->PushClipRect(thumbMin, thumbMax, true);
        drawList->AddImageRounded(reinterpret_cast<ImTextureID>(mod.thumbnail.view), thumbMin, thumbMax,
                                  ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 8.0f);
        drawList->PopClipRect();
    }
    else
    {
        drawList->AddRectFilled(thumbMin, thumbMax, kSurfaceSolid, 8.0f);
    }

    const std::string title = PrettyName(mod.title);
    drawList->PushClipRect(ImVec2(min.x + 120.0f, min.y), ImVec2(max.x - 300.0f, max.y), true);
    drawList->AddText(ImVec2(min.x + 120.0f, min.y + 18.0f), kText, title.c_str());
    drawList->PopClipRect();
    const std::string meta = std::string(LabelFor(mod.categoryId)) + "   -   " + FormatSize(mod.size) + "   -   " +
                             mod.modified + (mod.author.empty() ? "" : "   -   " + mod.author);
    drawList->AddText(ImVec2(min.x + 120.0f, min.y + 42.0f), kTextFaint, meta.c_str());

    // Actions right-aligned, same pills as the cards.
    const float pillHeight = 32.0f;
    const float pillY = min.y + (height - pillHeight) * 0.5f;
    const char* label = IsInstalled(mod) ? Tr("Installed") : Tr("Install");
    const float pillWidth = 118.0f;
    const ImVec2 pillMin(max.x - 20.0f - pillWidth, pillY);
    const ImVec2 pillMax(max.x - 20.0f, pillY + pillHeight);
    drawList->AddRectFilled(pillMin, pillMax,
                            IsInstalled(mod) ? Fade(kSuccess, 0.16f) : Mix(kSurfaceHover, PrimarySoft(), 0.3f), 16.0f);
    drawList->AddRect(pillMin, pillMax, IsInstalled(mod) ? Fade(kSuccess, 0.45f) : kBorder, 16.0f);
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    drawList->AddText(ImVec2((pillMin.x + pillMax.x - labelSize.x) * 0.5f,
                             (pillMin.y + pillMax.y - labelSize.y) * 0.5f),
                      IsInstalled(mod) ? kSuccess : kText, label);

    if (IsFavorite(index))
        DrawHeart(ImVec2(max.x - 160.0f, min.y + height * 0.5f), 8.0f, IM_COL32(255, 150, 190, 255));

    if (ImGui::IsItemClicked())
    {
        // The heart has its own hit box; anything else opens the mod.
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        if (IsFavorite(index) && std::fabs(mouse.x - (max.x - 160.0f)) < 18.0f)
            ToggleFavorite(index);
        else
        {
            detailsMod_ = static_cast<int>(index);
            detailsOpen_ = true;
        }
    }
    ImGui::PopID();
}
// ---- footer ----------------------------------------------------------------------

void LauncherApp::DrawFooter()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float top = io.DisplaySize.y - kFooterHeight;
    drawList->AddRectFilledMultiColor(ImVec2(0.0f, top), ImVec2(io.DisplaySize.x, io.DisplaySize.y),
                                      IM_COL32(22, 17, 36, 235), IM_COL32(22, 17, 36, 235), IM_COL32(16, 12, 26, 245),
                                      IM_COL32(16, 12, 26, 245));
    drawList->AddLine(ImVec2(0.0f, top), ImVec2(io.DisplaySize.x, top), kBorder);

    const std::string count = Format("%d %s %d %s", static_cast<int>(CountVisible()),
                                      Tr("of"), static_cast<int>(mods_.size()), Tr("mods"));
    drawList->AddText(ImVec2(24.0f, top + 20.0f), kTextFaint, count.c_str());
    const std::string installedText = Format("%d %s", static_cast<int>(installed_.size()), Tr("installed"));
    drawList->AddText(ImVec2(24.0f, top + 42.0f), kTextMuted, installedText.c_str());

    DrawIconButton("##trash", kIconTrash, ImVec2(200.0f, top + 22.0f), Tr("Remove all installed mods"));
    if (ImGui::IsItemClicked())
        RemoveAll();

    const std::string hint = std::string(Tr("Launched through Steam")) + ": " + settings_.launchOptions;
    const ImVec2 hintSize = ImGui::CalcTextSize(hint.c_str());
    drawList->AddText(ImVec2((io.DisplaySize.x - hintSize.x) * 0.5f, top + 30.0f), kTextFaint, hint.c_str());

    // PLAY: the one saturated control on the screen, with the pulse of the reference app.
    const float width = 216.0f;
    const float height = 48.0f;
    const ImVec2 min(io.DisplaySize.x - width - 24.0f, top + (kFooterHeight - height) * 0.5f);
    const ImVec2 max(min.x + width, min.y + height);
    ImGui::SetCursorScreenPos(min);
    ImGui::InvisibleButton("##play", ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const float time = static_cast<float>(ImGui::GetTime());
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(time * 2.2));
    static ui::Spring playSpring;
    playSpring.Update(hovered || held ? 1.0f : 0.0f, settings_.animations ? io.DeltaTime : 0.0f);
    const ImVec2 centre((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    const ImVec2 half(width * 0.5f * (1.0f + playSpring.value * 0.045f),
                      height * 0.5f * (1.0f + playSpring.value * 0.045f));
    const ImVec2 playMin(centre.x - half.x, centre.y - half.y);
    const ImVec2 playMax(centre.x + half.x, centre.y + half.y);
    const ImU32 fill = held ? kPlayHover : Mix(kPlay, IM_COL32(180, 255, 210, 255), 0.10f + pulse * 0.06f);

    if (!gameRunning_)
    {
        AddGlow(drawList, centre, 110.0f + pulse * 12.0f, kPlay, 9, 0.018f);
        for (int ring = 4; ring > 0; --ring)
            drawList->AddRectFilled(ImVec2(playMin.x - ring * 2.0f, playMin.y - ring * 2.0f),
                                    ImVec2(playMax.x + ring * 2.0f, playMax.y + ring * 2.0f),
                                    Fade(kPlay, 0.025f + pulse * 0.02f / static_cast<float>(ring)), height * 0.5f + 8.0f);
    }
    if (hovered)
        AddGlow(drawList, centre, 72.0f, kPlay, 7, 0.035f);
    drawList->AddRectFilled(ImVec2(playMin.x, playMin.y + 3.0f), ImVec2(playMax.x, playMax.y + 3.0f), IM_COL32(0, 0, 0, 100),
                            height * 0.5f);
    drawList->AddRectFilled(playMin, playMax, fill, height * 0.5f);
    drawList->AddRectFilled(playMin, ImVec2(playMax.x, centre.y), Fade(IM_COL32_WHITE, 0.18f), height * 0.5f,
                            ImDrawFlags_RoundCornersTop);

    const char* label = gameRunning_ ? Tr("Dota 2 is running") : Tr("PLAY");
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    // A drawn triangle, then the word.
    const ImVec2 tip(min.x + 46.0f + (hovered ? 2.0f : 0.0f), min.y + height * 0.5f);
    drawList->AddTriangleFilled(ImVec2(tip.x - 6.0f, tip.y - 8.0f), ImVec2(tip.x - 6.0f, tip.y + 8.0f),
                                ImVec2(tip.x + 8.0f, tip.y), IM_COL32(12, 22, 16, 235));
    drawList->AddText(ImVec2(tip.x + 22.0f, tip.y - labelSize.y * 0.5f), IM_COL32(12, 22, 16, 235), label);

    if (ImGui::IsItemClicked() && !gameRunning_)
        Play();
}

// ---- the mod window ---------------------------------------------------------------

void LauncherApp::DrawDetails()
{
    if (detailsMod_ < 0 || detailsMod_ >= static_cast<int>(mods_.size()))
        return;

    const ModEntry& mod = mods_[static_cast<std::size_t>(detailsMod_)];
    const ImGuiIO& io = ImGui::GetIO();
    const float t = EaseOutBack(Saturate(detailsAnim_));
    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    const ImVec2 mouse = io.MousePos;
    const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    // The sheet arrives from ninety-five percent behind a dimming, and is painted on the
    // foreground list, so it is always over the grid, never under it.
    drawList->AddRectFilled(ImVec2(0.0f, 0.0f), io.DisplaySize, IM_COL32(3, 3, 6, static_cast<int>(190.0f * t)));

    const ImVec2 size(std::min(840.0f, io.DisplaySize.x - 120.0f), std::min(620.0f, io.DisplaySize.y - 120.0f));
    const float scale = 0.94f + 0.06f * t;
    const ImVec2 centre(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    const ImVec2 paneMin(centre.x - size.x * 0.5f * scale, centre.y - size.y * 0.5f * scale);
    const ImVec2 paneMax(centre.x + size.x * 0.5f * scale, centre.y + size.y * 0.5f * scale);
    const float width = paneMax.x - paneMin.x;
    const float height = paneMax.y - paneMin.y;

    // A click on the dimming closes it, but only once the sheet has settled, so the click
    // that opened it cannot immediately close it again.
    const bool inside = mouse.x > paneMin.x && mouse.x < paneMax.x && mouse.y > paneMin.y && mouse.y < paneMax.y;
    if (detailsAnim_ > 0.5f && clicked && !inside)
    {
        detailsOpen_ = false;
        detailsMod_ = -1;
        return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        detailsOpen_ = false;
        detailsMod_ = -1;
        return;
    }

    AddGlow(drawList, ImVec2((paneMin.x + paneMax.x) * 0.5f, (paneMin.y + paneMax.y) * 0.5f),
            std::min(paneMax.x - paneMin.x, paneMax.y - paneMin.y) * 0.72f, Primary(), 12, 0.014f * t);
    drawList->AddRectFilled(ImVec2(paneMin.x + 4.0f, paneMin.y + 10.0f), ImVec2(paneMax.x + 4.0f, paneMax.y + 14.0f),
                            IM_COL32(0, 0, 0, 120), 24.0f);
    AddGlass(drawList, paneMin, paneMax, 22.0f, kGlassStrong, Primary(), 0.045f * t);

    // The picture takes the top half and is cropped to fill, never squeezed.
    const ImVec2 mediaMin(paneMin.x, paneMin.y);
    const ImVec2 mediaMax(paneMin.x + width, paneMin.y + height * 0.5f);
    drawList->PushClipRect(mediaMin, mediaMax, true);
    if (mod.thumbnail.view != nullptr)
        AddCoveredImage(drawList, reinterpret_cast<ImTextureID>(mod.thumbnail.view), mod.thumbnail, mediaMin, mediaMax,
                        20.0f);
    else
        MissingPicture(mediaMin, mediaMax, PrettyName(mod.title).c_str());
    drawList->AddRectFilledMultiColor(ImVec2(mediaMin.x, mediaMax.y - 210.0f), mediaMax, IM_COL32(12, 10, 20, 0),
                                      IM_COL32(12, 10, 20, 0), IM_COL32(12, 10, 20, 250), IM_COL32(12, 10, 20, 250));
    drawList->PopClipRect();


    // Title and facts sit on the sheet beneath the picture, where a bright screenshot can never
    // fight them for contrast; the picture keeps its own foot fade only for polish.
    const ImFont* titleFont = io.Fonts->Fonts.Size > 5 ? io.Fonts->Fonts[5] : ImGui::GetFont();
    ImGui::PushFont(const_cast<ImFont*>(titleFont));
    drawList->PushClipRect(ImVec2(paneMin.x + 28.0f, mediaMax.y), ImVec2(paneMax.x - 28.0f, paneMax.y), true);
    drawList->AddText(ImVec2(paneMin.x + 28.0f, mediaMax.y + 16.0f), kText, PrettyName(mod.title).c_str());
    drawList->PopClipRect();
    ImGui::PopFont();

    float rowY = mediaMax.y + 62.0f;
    drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), AccentFor(mod.categoryId), LabelFor(mod.categoryId));
    rowY += ImGui::GetFontSize() + 14.0f;

    drawList->PushClipRect(ImVec2(paneMin.x + 28.0f, rowY), ImVec2(paneMax.x - 28.0f, paneMax.y), true);
    drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kTextMuted,
                      Format("%s   -   %s   -   %s", mod.fileName.c_str(), FormatSize(mod.size).c_str(),
                             mod.modified.c_str())
                          .c_str());
    rowY += ImGui::GetFontSize() + 8.0f;
    if (IsInstalled(mod))
        drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kSuccess,
                          Format("%s: %s", Tr("Installed as"), SlotOf(mod).c_str()).c_str());
    else
        drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kTextFaint, Tr("Not installed yet"));
    rowY += ImGui::GetFontSize() + 10.0f;
    if (!mod.author.empty())
    {
        drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kTextFaint, mod.author.c_str());
        rowY += ImGui::GetFontSize() + 10.0f;
    }
    drawList->PopClipRect();

    drawList->AddLine(ImVec2(paneMin.x + 28.0f, rowY), ImVec2(paneMax.x - 28.0f, rowY), kBorder);
    rowY += 18.0f;

    // The description wraps by hand: the sheet is painted, so it cannot lean on ImGui text layout.
    {
        const std::string description = mod.description.empty()
                                            ? std::string(Tr("A cosmetic mod for Dota 2")) + ": " + PrettyName(mod.title)
                                            : mod.description;
        const float wrapWidth = paneMax.x - paneMin.x - 56.0f;
        const float descriptionBottom = paneMax.y - 96.0f;
        float lineY = rowY;
        std::string line;
        std::size_t start = 0;
        while (start < description.size() && lineY + ImGui::GetFontSize() < descriptionBottom)
        {
            const std::size_t space = description.find(' ', start);
            const std::string word = description.substr(start, space == std::string::npos ? std::string::npos : space - start);
            const std::string candidate = line.empty() ? word : line + " " + word;
            if (ImGui::CalcTextSize(candidate.c_str()).x > wrapWidth && !line.empty())
            {
                drawList->AddText(ImVec2(paneMin.x + 28.0f, lineY), kTextMuted, line.c_str());
                lineY += ImGui::GetFontSize() + 6.0f;
                line = word;
            }
            else
            {
                line = candidate;
            }
            if (space == std::string::npos)
                break;
            start = space + 1;
        }
        if (!line.empty() && lineY + ImGui::GetFontSize() < descriptionBottom)
            drawList->AddText(ImVec2(paneMin.x + 28.0f, lineY), kTextMuted, line.c_str());
    }

    drawList->AddRect(paneMin, paneMax, Fade(kBorderStrong, 0.6f + 0.4f * t), 20.0f);

    // Actions along the bottom edge, hit-tested by hand: the sheet is painted, not composed
    // from widgets, so it can never fall behind the grid it dims.
    auto pill = [&](const ImVec2& min, const ImVec2& pillSize, const char* label, ImU32 fill, ImU32 ink,
                    ImU32 border) {
        const ImVec2 max(min.x + pillSize.x, min.y + pillSize.y);
        const bool hovered = mouse.x >= min.x && mouse.x <= max.x && mouse.y >= min.y && mouse.y <= max.y;
        const float rounding = pillSize.y * 0.5f;
        drawList->AddRectFilled(min, max, hovered ? Mix(fill, IM_COL32(255, 255, 255, 255), 0.15f) : fill, rounding);
        if (border != 0)
            drawList->AddRect(min, max, border, rounding);
        const ImVec2 textSize = ImGui::CalcTextSize(label);
        drawList->AddText(ImVec2(min.x + (pillSize.x - textSize.x) * 0.5f, min.y + (pillSize.y - textSize.y) * 0.5f),
                          ink, label);
        return hovered && clicked;
    };

    const ImVec2 primarySize(210.0f, 38.0f);
    const ImVec2 primaryMin(paneMin.x + 28.0f, paneMax.y - 66.0f);
    const std::size_t index = static_cast<std::size_t>(detailsMod_);
    if (IsInstalled(mod))
    {
        if (pill(primaryMin, primarySize, Tr("Remove from the game"), IM_COL32(255, 255, 255, 12), kDanger,
                 Fade(kDanger, 0.6f)))
            ToggleInstalled(index);
    }
    else if (pill(primaryMin, primarySize, Tr("Install into the game"), Primary(), kOnPrimary, 0))
    {
        ToggleInstalled(index);
    }

    const ImVec2 favouriteMin(primaryMin.x + primarySize.x + 12.0f, primaryMin.y);
    if (pill(favouriteMin, ImVec2(170.0f, primarySize.y),
             IsFavorite(index) ? Tr("In favourites") : Tr("Add to favourites"), IM_COL32(255, 255, 255, 12), kTextMuted,
             kBorder))
        ToggleFavorite(index);

    const ImVec2 closeSize(96.0f, primarySize.y);
    const ImVec2 closeMin(paneMax.x - 28.0f - closeSize.x, primaryMin.y);
    if (pill(closeMin, closeSize, Tr("Close"), IM_COL32(255, 255, 255, 12), kTextMuted, kBorder))
    {
        detailsOpen_ = false;
        detailsMod_ = -1;
    }
}

struct CatalogChip
{
    std::string id;
    int count;
};

// ---- store -----------------------------------------------------------------------

void LauncherApp::DrawStore()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float left = kRailWidth;
    const float width = io.DisplaySize.x - left;
    const float top = kHeaderHeight;

    // Search and category chips on one line across the top, like the catalog site.
    const ImVec2 fieldPos(left + 22.0f, top + 16.0f);
    const float fieldWidth = std::min(300.0f, width * 0.26f);
    const float fieldHeight = 34.0f;
    AddGlass(drawList, fieldPos, ImVec2(fieldPos.x + fieldWidth, fieldPos.y + fieldHeight), fieldHeight * 0.5f,
             kGlass, Primary(), 0.012f);
    drawList->AddCircle(ImVec2(fieldPos.x + 16.0f, fieldPos.y + 16.0f), 5.0f, kTextFaint, 16, 1.5f);
    drawList->AddLine(ImVec2(fieldPos.x + 20.0f, fieldPos.y + 20.0f), ImVec2(fieldPos.x + 25.0f, fieldPos.y + 25.0f),
                      kTextFaint, 1.5f);
    ImGui::SetCursorScreenPos(ImVec2(fieldPos.x + 32.0f, fieldPos.y + 7.0f));
    ImGui::SetNextItemWidth(fieldWidth - 48.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 4.0f));
    ImGui::InputTextWithHint("##storesearch", Tr("Search the catalog"), storeSearch_, sizeof(storeSearch_));
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);

    // The first chip is the whole catalog; the rest are its categories in catalog order.
    std::vector<CatalogChip> chipsList;
    chipsList.push_back({std::string(), static_cast<int>(store_.Entries().size())});
    {
        for (const StoreEntry& entry : store_.Entries())
        {
            auto found = std::find_if(chipsList.begin() + 1, chipsList.end(),
                                      [&](const CatalogChip& chip) { return chip.id == entry.catalogCategory; });
            if (found == chipsList.end())
                chipsList.push_back({entry.catalogCategory, 1});
            else
                ++found->count;
        }
    }

    float chipX = fieldPos.x + fieldWidth + 12.0f;
    const float chipY = fieldPos.y;
    for (std::size_t index = 0; index < chipsList.size(); ++index)
    {
        const std::string label = index == 0 ? std::string(Tr("All")) : std::string(CatalogLabel(chipsList[index].id));
        const std::string text = Format("%s %d", label.c_str(), chipsList[index].count);
        const float chipWidth = ImGui::CalcTextSize(text.c_str()).x + 26.0f;
        if (chipX + chipWidth > io.DisplaySize.x - 180.0f)
            break;
        ImGui::PushID(static_cast<int>(index) + 2000);
        DrawPill(text.c_str(), ImVec2(chipX, chipY), ImVec2(chipWidth, fieldHeight),
                 storeCategory_ == static_cast<int>(index), false);
        if (ImGui::IsItemClicked())
        {
            storeCategory_ = static_cast<int>(index);
            storeScroll_ = 0.0f;
        }
        ImGui::PopID();
        chipX += chipWidth + 7.0f;
    }

    const std::string totalText = Format("%d %s", static_cast<int>(store_.Entries().size()), Tr("in the catalog"));
    const float totalWidth = ImGui::CalcTextSize(totalText.c_str()).x;
    drawList->AddText(ImVec2(io.DisplaySize.x - totalWidth - 26.0f, fieldPos.y + 10.0f), kTextFaint, totalText.c_str());

    // Cards, lazily: only the rows the viewport can show are visited.
    const float listTop = top + kToolbarHeight + 8.0f;
    const float listHeight = io.DisplaySize.y - listTop - kFooterHeight - 8.0f;
    ImGui::SetCursorScreenPos(ImVec2(left + 22.0f, listTop));
    ImGui::BeginChild("##store", ImVec2(width - 26.0f, listHeight), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
    const float contentWidth = width - 52.0f;

    std::vector<std::size_t> visible;
    {
        const std::string needle = Lowercase(storeSearch_);
        for (std::size_t index = 0; index < store_.Entries().size(); ++index)
        {
            const StoreEntry& entry = store_.Entries()[index];
            if (storeCategory_ > 0 && static_cast<std::size_t>(storeCategory_) < chipsList.size() &&
                entry.catalogCategory != chipsList[storeCategory_].id)
                continue;
            if (!needle.empty() && Lowercase(entry.title + " " + entry.catalogCategory).find(needle) == std::string::npos)
                continue;
            visible.push_back(index);
        }
    }

    if (!storeLoaded_)
    {
        DrawEmptyState(ImGui::GetCursorScreenPos(), contentWidth, listHeight);
    }
    else if (visible.empty())
    {
        DrawEmptyState(ImGui::GetCursorScreenPos(), contentWidth, listHeight);
    }
    else
    {
        // Cards are placed by hand: a same-line row inside a scrolled child does not keep its
        // columns, so every card knows its own origin.
        const int columns = std::max(1, static_cast<int>((contentWidth + kCardGap) / (kCardWidthMin + kCardGap)));
        const float cardWidth = (contentWidth - kCardGap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        const float cardHeight = cardWidth / 1.6f + 92.0f;
        const float rowHeight = cardHeight + kCardGap;
        const int rows = (static_cast<int>(visible.size()) + columns - 1) / columns;
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float scroll = ImGui::GetScrollY();
        const float viewHeight = ImGui::GetWindowHeight();
        const int firstRow = std::max(0, static_cast<int>(scroll / rowHeight) - 1);
        const int lastRow = std::min(rows - 1, firstRow + static_cast<int>(viewHeight / rowHeight) + 2);
        for (int row = firstRow; row <= lastRow; ++row)
        {
            for (int column = 0; column < columns; ++column)
            {
                const std::size_t index = static_cast<std::size_t>(row) * columns + column;
                if (index >= visible.size())
                    break;
                const ImVec2 position(origin.x + static_cast<float>(column) * (cardWidth + kCardGap),
                                      origin.y + static_cast<float>(row) * rowHeight);
                DrawStoreCard(store_.Entries()[visible[index]], visible[index], position, cardWidth, cardHeight);
            }
        }
        ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + static_cast<float>(rows) * rowHeight));
        ImGui::Dummy(ImVec2(contentWidth, 12.0f));
    }
    ImGui::EndChild();

    // The spinner in the corner while anything downloads.
    if (store_.Busy())
    {
        const float time = static_cast<float>(ImGui::GetTime());
        ImGui::PushFont(io.Fonts->Fonts[1]);
        drawList->AddText(ImVec2(left + 24.0f, io.DisplaySize.y - kFooterHeight + 24.0f), Primary(),
                          Format("%s...", Tr("Downloading")).c_str());
        ImGui::PopFont();
        const ImVec2 centre(io.DisplaySize.x - 260.0f, io.DisplaySize.y - kFooterHeight + 34.0f);
        for (int step = 0; step < 6; ++step)
        {
            const float angle = time * 3.0f + static_cast<float>(step) * 1.05f;
            drawList->AddCircleFilled(ImVec2(centre.x + std::cos(angle) * 12.0f, centre.y + std::sin(angle) * 12.0f),
                                      2.5f, Fade(Primary(), 0.35f + 0.65f * (1.0f - static_cast<float>(step) / 6.0f)));
        }
    }
}

void LauncherApp::DrawStoreCard(StoreEntry& entry, std::size_t index, const ImVec2& min, float width, float height)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 mouse = io.MousePos;
    const ImVec2 max(min.x + width, min.y + height);
    const bool hovered = mouse.x >= min.x && mouse.x <= max.x && mouse.y >= min.y && mouse.y <= max.y;
    AddGlass(drawList, min, max, 16.0f, hovered ? kGlassStrong : kGlass, hovered ? Primary() : kGlassEdge,
             hovered ? 0.035f : 0.008f);

    // Thumbnail, cropped to the sixteen-by-ten frame at the top of the card.
    const ImVec2 thumbMin(min.x + 10.0f, min.y + 10.0f);
    const ImVec2 thumbMax(max.x - 10.0f, thumbMin.y + (width - 20.0f) * 0.56f);
    drawList->AddRectFilled(thumbMin, thumbMax, kSurfaceLow, 10.0f);
    if (entry.thumbnail.view != nullptr)
    {
        drawList->PushClipRect(thumbMin, thumbMax, true);
        AddCoveredImage(drawList, reinterpret_cast<ImTextureID>(entry.thumbnail.view), entry.thumbnail, thumbMin,
                        thumbMax, 10.0f);
        drawList->PopClipRect();
    }
    else
    {
        MissingPicture(thumbMin, thumbMax, PrettyName(entry.title).c_str());
    }

    // Category badge over the picture's top-left corner.
    const char* category = ui::CatalogLabel(entry.catalogCategory);
    const ImVec2 badgeSize = ImGui::CalcTextSize(category);
    const ImVec2 badgeMin(thumbMin.x + 10.0f, thumbMin.y + 10.0f);
    drawList->AddRectFilled(badgeMin, ImVec2(badgeMin.x + badgeSize.x + 18.0f, badgeMin.y + badgeSize.y + 10.0f),
                            IM_COL32(10, 9, 16, 190), (badgeSize.y + 10.0f) * 0.5f);
    drawList->AddText(ImVec2(badgeMin.x + 9.0f, badgeMin.y + 5.0f), ui::AccentFor(entry.categoryId), category);

    // Title under the picture.
    ImGui::PushClipRect(thumbMin, ImVec2(thumbMax.x, thumbMax.y + 40.0f), false);
    drawList->AddText(ImVec2(min.x + 16.0f, thumbMax.y + 12.0f), kText, PrettyName(entry.title).c_str());
    ImGui::PopClipRect();

    // State button at the foot.
    const ImVec2 buttonMin(min.x + 16.0f, max.y - 46.0f);
    const ImVec2 buttonMax(max.x - 16.0f, max.y - 12.0f);
    const ImVec2 buttonCentre((buttonMin.x + buttonMax.x) * 0.5f, (buttonMin.y + buttonMax.y) * 0.5f);
    const ImU32 buttonFill = entry.state == 2 ? (hovered ? IM_COL32(38, 150, 100, 255) : IM_COL32(30, 120, 82, 255))
                                              : (hovered ? PrimaryHover() : kSurfaceSolid);
    if (hovered && entry.state != 2)
        AddGlow(drawList, buttonCentre, 46.0f, Primary(), 6, 0.03f);
    drawList->AddRectFilled(buttonMin, buttonMax, buttonFill, (buttonMax.y - buttonMin.y) * 0.5f);
    drawList->AddRectFilled(buttonMin, ImVec2(buttonMax.x, buttonCentre.y), Fade(IM_COL32_WHITE, 0.09f),
                            (buttonMax.y - buttonMin.y) * 0.5f, ImDrawFlags_RoundCornersTop);
    drawList->AddRect(buttonMin, buttonMax, Fade(entry.state == 2 ? kSuccess : Primary(), 0.22f),
                      (buttonMax.y - buttonMin.y) * 0.5f);

    const char* label = entry.state == 1   ? Tr("Downloading")
                        : entry.state == 2 ? Tr("Installed")
                        : entry.state == 3 ? Tr("Retry")
                                           : Tr("Download");
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    const float labelX = buttonCentre.x - labelSize.x * 0.5f;
    if (entry.state == 1)
    {
        const float radius = 7.0f;
        const float spin = static_cast<float>(ImGui::GetTime()) * 4.0f;
        for (int arc = 0; arc < 3; ++arc)
        {
            const float from = spin + arc * 2.094f;
            drawList->PathArcTo(ImVec2(buttonCentre.x - labelSize.x * 0.5f - 14.0f, buttonCentre.y), radius, from,
                                from + 0.7f, 12);
            drawList->PathStroke(Primary(), 0, 2.5f);
        }
    }
    drawList->AddText(ImVec2(labelX, buttonCentre.y - labelSize.y * 0.5f),
                      entry.state == 2 ? kText : (entry.state == 3 ? kDanger : kText), label);

    if (entry.state == 1)
    {
        const double progress = std::min(std::max(static_cast<double>(entry.progress) / 100.0, 0.0), 1.0);
        drawList->AddRectFilled(buttonMin, ImVec2(buttonMin.x + (buttonMax.x - buttonMin.x) * static_cast<float>(progress), buttonMax.y),
                                Fade(Primary(), 0.25f), (buttonMax.y - buttonMin.y) * 0.5f);
    }

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && (entry.state == 0 || entry.state == 3))
        DownloadCatalog(index);
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        Notification(PrettyName(entry.title).c_str());
}

void LauncherApp::DrawSettings()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float left = kRailWidth;
    const float top = kHeaderHeight;

    // A narrow, centred column: settings are read, not scanned.
    const float width = std::min(660.0f, io.DisplaySize.x - left - 140.0f);
    const float x = left + (io.DisplaySize.x - left - width) * 0.5f;
    const ImVec2 mouse = io.MousePos;
    const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    ImGui::SetCursorScreenPos(ImVec2(x, top + 24.0f));
    ImGui::BeginChild("##settings", ImVec2(width + 24.0f, io.DisplaySize.y - top - kFooterHeight - 20.0f), false,
                      ImGuiWindowFlags_NoBackground);

    float y = ImGui::GetCursorScreenPos().y;
    AddGlass(drawList, ImVec2(x - 22.0f, top + 8.0f),
             ImVec2(x + width + 22.0f, io.DisplaySize.y - kFooterHeight - 12.0f), 22.0f, kGlass, kGlassEdge, 0.006f);
    auto heading = [&](const char* label) {
        DrawSpacedText(drawList, ImVec2(x, y), label, kTextFaint, 1.35f);
        drawList->AddRectFilled(ImVec2(x, y + ImGui::GetFontSize() + 5.0f),
                                ImVec2(x + 36.0f, y + ImGui::GetFontSize() + 6.0f), Fade(Primary(), 0.6f), 1.0f);
        y += ImGui::GetFontSize() + 12.0f;
    };
    auto action = [&](const ImVec2& min, const ImVec2& size, const char* label, bool primary) {
        const ImVec2 max(min.x + size.x, min.y + size.y);
        const bool hovered = mouse.x >= min.x && mouse.x <= max.x && mouse.y >= min.y && mouse.y <= max.y;
        const ImU32 fill = primary ? (hovered ? PrimaryHover() : Primary())
                                   : (hovered ? kSurfaceHover : IM_COL32(255, 255, 255, 12));
        drawList->AddRectFilled(min, max, fill, size.y * 0.5f);
        if (!primary)
            drawList->AddRect(min, max, kBorder, size.y * 0.5f);
        const ImVec2 textSize = ImGui::CalcTextSize(label);
        drawList->AddText(ImVec2((min.x + max.x - textSize.x) * 0.5f, (min.y + max.y - textSize.y) * 0.5f),
                          primary ? kOnPrimary : kText, label);
        return hovered && clicked;
    };

    // ---- title
    ImGui::PushFont(io.Fonts->Fonts[4]);
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::TextUnformatted(Tr("Settings and language"));
    ImGui::PopFont();
    y = ImGui::GetItemRectMax().y + 4.0f;
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kTextFaint));
    ImGui::TextUnformatted(Tr("Saved to launcher.ini"));
    ImGui::PopStyleColor();
    y = ImGui::GetItemRectMax().y + 26.0f;

    // ---- language
    heading(Tr("Language"));
    float pillX = x;
    const Lang languages[] = {Lang::En, Lang::Ru, Lang::Zh};
    for (int index = 0; index < 3; ++index)
    {
        const Lang lang = languages[index];
        const bool active = settings_.language == LanguageCode(lang);
        const char* name = LanguageName(lang);
        const float pillWidth = ImGui::CalcTextSize(name).x + 48.0f;
        if (action(ImVec2(pillX, y), ImVec2(pillWidth, 38.0f), name, active))
        {
            settings_.language = LanguageCode(lang);
            SetLanguage(lang);
            SaveSettingsNow();
        }
        pillX += pillWidth + 10.0f;
    }
    y += 56.0f;

    // ---- appearance
    heading(Tr("Accent colour"));
    const char* accents[] = {"lavender", "mint", "sky", "rose", "amber"};
    for (int index = 0; index < 5; ++index)
    {
        const ImVec2 centre(x + 18.0f + static_cast<float>(index) * 44.0f, y + 16.0f);
        const bool hovered = std::fabs(mouse.x - centre.x) < 18.0f && std::fabs(mouse.y - centre.y) < 18.0f;
        const std::string previous = settings_.accent;
        ui::SetAccent(accents[index]);
        drawList->AddCircleFilled(centre, hovered ? 15.0f : 13.0f, ui::Primary(), 32);
        ui::SetAccent(previous);
        if (settings_.accent == accents[index])
            drawList->AddCircle(centre, 19.0f, kText, 32, 1.5f);
        if (hovered && clicked)
        {
            settings_.accent = accents[index];
            ui::SetAccent(settings_.accent);
            SaveSettingsNow();
        }
    }
    y += 44.0f;

    if (action(ImVec2(x, y), ImVec2(178.0f, 34.0f),
               settings_.animations ? Tr("Animations: on") : Tr("Animations: off"), settings_.animations))
    {
        settings_.animations = !settings_.animations;
        SaveSettingsNow();
    }
    if (action(ImVec2(x + 188.0f, y), ImVec2(150.0f, 34.0f), gridView_ ? Tr("Grid view") : Tr("List view"), gridView_))
    {
        gridView_ = !gridView_;
        settings_.gridView = gridView_;
        SaveSettingsNow();
    }
    y += 46.0f;

    // ---- launch options
    heading(Tr("Steam launch options"));
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::SetNextItemWidth(width);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 1.0f, 1.0f, 0.05f));
    if (ImGui::InputText("##launch", launchOptionsBuf_, sizeof(launchOptionsBuf_)))
        settings_.launchOptions = launchOptionsBuf_;
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    y = ImGui::GetItemRectMax().y + 6.0f;
    drawList->AddText(ImVec2(x, y), kTextFaint, Format("%s: -novid -console -high", Tr("Example")).c_str());
    y += ImGui::GetFontSize() + 20.0f;

    // ---- game folder
    heading(Tr("GAME FOLDER"));
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::SetNextItemWidth(width - 118.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 1.0f, 1.0f, 0.05f));
    ImGui::InputText("##gamefolder", gameFolderBuf_, sizeof(gameFolderBuf_));
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    // Typing a folder is as valid as browsing to it: commit on Enter or when the field
    // loses focus, then resolve the detected Dota folder again.
    if (ImGui::IsItemDeactivatedAfterEdit())
    {
        settings_.gameFolder = gameFolderBuf_;
        ResolveGameFolders();
        SaveSettingsNow();
    }
    if (action(ImVec2(x + width - 108.0f, y - 1.0f), ImVec2(108.0f, 32.0f), Tr("Browse"), false))
    {
        wchar_t picked[MAX_PATH]{};
        BROWSEINFOW info{};
        info.hwndOwner = window_;
        info.lpszTitle = L"Choose the Dota 2 folder";
        info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        LPITEMIDLIST id = SHBrowseForFolderW(&info);
        if (id != nullptr)
        {
            if (SHGetPathFromIDListW(id, picked))
            {
                const std::string chosen = ToUtf8(picked);
                strncpy_s(gameFolderBuf_, chosen.c_str(), _TRUNCATE);
                settings_.gameFolder = chosen;
                ResolveGameFolders();
                SaveSettingsNow();
            }
            CoTaskMemFree(id);
        }
    }
    y += 48.0f;

    // Where the launcher actually writes: Dota mounts the language layer in front of
    // game\dota, so this is the path that matters.
    ImGui::PushFont(io.Fonts->Fonts[1]);
    std::string modsFolderText = modFolder_.empty() ? std::string(Tr("not found")) : ToUtf8(modFolder_);
    if (modsFolderText.size() > 74)
        modsFolderText = "..." + modsFolderText.substr(modsFolderText.size() - 71);
    drawList->AddText(ImVec2(x, y), kTextMuted,
                      Format("%s: %s", Tr("Mods are installed to"), modsFolderText.c_str()).c_str());
    y += ImGui::GetFontSize() + 4.0f;
    if (modAudioSwitched_)
    {
        drawList->AddText(ImVec2(x, y), kTextFaint,
                          Format("%s %s %s", Tr("Voice language set to"), modSuffix_.c_str(),
                                 Tr("so the game mounts the mods folder."))
                              .c_str());
        y += ImGui::GetFontSize() + 4.0f;
    }
    if (modAudioBlocked_)
    {
        drawList->AddText(ImVec2(x, y), kWarning,
                          Tr("Remove -language from Steam launch options - it replaces the audio language."));
        y += ImGui::GetFontSize() + 4.0f;
    }
    if (modAudioWriteFailed_)
    {
        drawList->AddText(ImVec2(x, y), kWarning,
                          Tr("Could not update boot.vcfg - check write access to the game folder."));
        y += ImGui::GetFontSize() + 4.0f;
    }
    ImGui::PopFont();
    y += 12.0f;

    // ---- maintenance
    heading(Tr("Maintenance"));
    if (action(ImVec2(x, y), ImVec2(150.0f, 34.0f), Tr("Rescan mods"), false))
    {
        ReloadEverything();
        Notification(Tr("Mods rescanned"));
    }
    if (action(ImVec2(x + 160.0f, y), ImVec2(140.0f, 34.0f), Tr("Open folder"), false))
        OpenFolder(modFolder_);
    if (action(ImVec2(x + 310.0f, y), ImVec2(230.0f, 34.0f), Tr("Remove all installed mods"), false))
        RemoveAll();
    y += 52.0f;

    // ---- about
    heading(Tr("About"));
    drawList->AddText(ImVec2(x, y), kTextMuted,
                      Format("Dota 2 Mod Launcher %s  -  Dear ImGui + Direct3D 11", updater::kVersion).c_str());
    y += 22.0f;
    drawList->AddText(ImVec2(x, y), kTextFaint,
                      Format("%d %s  -  %d %s", static_cast<int>(mods_.size()),
                             ModsWord(static_cast<int>(mods_.size())), static_cast<int>(store_.Entries().size()),
                             Tr("in the catalog"))
                          .c_str());
    y += 34.0f;

    // ---- done / reset, at the foot of the column
    if (action(ImVec2(x, y), ImVec2(140.0f, 40.0f), Tr("Done"), true))
    {
        SaveSettingsNow();
        SetPage(Page::Library);
        Notification(Tr("Settings saved"));
    }
    if (action(ImVec2(x + 152.0f, y), ImVec2(160.0f, 40.0f), Tr("Reset settings"), false))
    {
        const std::string language = settings_.language;
        settings_ = AppSettings{};
        settings_.language = language;
        SetLanguage(LanguageFromCode(language));
        ui::SetAccent(settings_.accent);
        gridView_ = settings_.gridView;
        sortMode_ = settings_.sortMode;
        installedOnly_ = settings_.installedOnly;
        favoritesOnly_ = false;
        categoryFilter_ = 0;
        gameFolderBuf_[0] = '\0';
        strncpy_s(launchOptionsBuf_, settings_.launchOptions.c_str(), _TRUNCATE);
        ResolveGameFolders();
        SaveSettingsNow();
        Notification(Tr("Settings reset"));
    }

    ImGui::EndChild();
}

void LauncherApp::DrawToastIcon(const ImVec2& min, float size, bool error, float alpha)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 centre(min.x + size * 0.5f, min.y + size * 0.5f);
    drawList->AddCircleFilled(centre, size * 0.5f, Fade(error ? kDanger : kSuccess, 0.20f * alpha), 24);
    if (error)
    {
        drawList->AddLine(ImVec2(centre.x - 5.0f, centre.y - 5.0f), ImVec2(centre.x + 5.0f, centre.y + 5.0f),
                          Fade(kDanger, alpha), 2.0f);
        drawList->AddLine(ImVec2(centre.x + 5.0f, centre.y - 5.0f), ImVec2(centre.x - 5.0f, centre.y + 5.0f),
                          Fade(kDanger, alpha), 2.0f);
    }
    else
    {
        drawList->AddLine(ImVec2(centre.x - 5.0f, centre.y), ImVec2(centre.x - 1.0f, centre.y + 4.0f),
                          Fade(kSuccess, alpha), 2.0f);
        drawList->AddLine(ImVec2(centre.x - 1.0f, centre.y + 4.0f), ImVec2(centre.x + 6.0f, centre.y - 4.0f),
                          Fade(kSuccess, alpha), 2.0f);
    }
}

void LauncherApp::DrawUpdatePrompt()
{
    if (!updatePrompt_)
        return;

    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* list = ImGui::GetForegroundDrawList();
    updatePromptAnim_ = Approach(updatePromptAnim_, 1.0f, settings_.animations ? io.DeltaTime : 0.0f, kDurBase);
    const float t = EaseOutBack(Saturate(updatePromptAnim_));
    const ImVec2 size(470.0f * (0.94f + 0.06f * t), 222.0f * (0.94f + 0.06f * t));
    const ImVec2 centre(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    const ImVec2 min(centre.x - size.x * 0.5f, centre.y - size.y * 0.5f);
    const ImVec2 max(centre.x + size.x * 0.5f, centre.y + size.y * 0.5f);
    const ImVec2 mouse = io.MousePos;

    list->AddRectFilled(ImVec2(0.0f, 0.0f), io.DisplaySize, Fade(kDeep, 0.68f * t));
    AddGlow(list, centre, size.x * 0.85f, Primary(), 12, 0.020f * t);
    AddGlass(list, min, max, 20.0f, kGlassStrong, Primary(), 0.06f * t);

    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(list, ImVec2(min.x + 26.0f, min.y + 22.0f), Tr("UPDATE AVAILABLE"), Primary(), 1.8f);
    ImGui::PopFont();

    ImGui::PushFont(io.Fonts->Fonts[3]);
    list->AddText(ImVec2(min.x + 26.0f, min.y + 52.0f), kText,
                  Format(Tr("Version %s is ready"), updateVersion_.c_str()).c_str());
    ImGui::PopFont();
    list->AddText(ImVec2(min.x + 26.0f, min.y + 92.0f), kTextMuted,
                  Tr("The new build will replace this one automatically after restart."));

    if (updateDownloading_)
    {
        const float progress = std::clamp(static_cast<float>(updater_.Progress()) / 100.0f, 0.0f, 1.0f);
        list->AddRectFilled(ImVec2(min.x + 26.0f, min.y + 124.0f), ImVec2(max.x - 26.0f, min.y + 132.0f),
                            Fade(Primary(), 0.18f), 4.0f);
        list->AddRectFilled(ImVec2(min.x + 26.0f, min.y + 124.0f),
                            ImVec2(min.x + 26.0f + (max.x - min.x - 52.0f) * progress, min.y + 132.0f), Primary(), 4.0f);
    }

    const ImVec2 updateMin(min.x + 26.0f, max.y - 60.0f);
    const ImVec2 updateMax(min.x + (max.x - min.x) * 0.62f, max.y - 20.0f);
    const ImVec2 laterMin(ImVec2(updateMax.x + 12.0f, updateMin.y));
    const ImVec2 laterMax(max.x - 26.0f, updateMax.y);
    const bool hoverUpdate = mouse.x >= updateMin.x && mouse.x <= updateMax.x && mouse.y >= updateMin.y && mouse.y <= updateMax.y;
    const bool hoverLater = mouse.x >= laterMin.x && mouse.x <= laterMax.x && mouse.y >= laterMin.y && mouse.y <= laterMax.y;
    const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    if (hoverUpdate)
        AddGlow(list, ImVec2((updateMin.x + updateMax.x) * 0.5f, (updateMin.y + updateMax.y) * 0.5f), 60.0f, Primary(), 6, 0.03f);
    AddGlass(list, updateMin, updateMax, 18.0f, hoverUpdate ? PrimaryHover() : Primary(), Primary(), hoverUpdate ? 0.04f : 0.0f);
    AddGlass(list, laterMin, laterMax, 18.0f, kGlass, kGlassEdge, hoverLater ? 0.02f : 0.0f);

    const char* updateLabel = updateDownloading_ ? Tr("Downloading...") : Tr("Update now");
    const ImVec2 updateSize = ImGui::CalcTextSize(updateLabel);
    list->AddText(ImVec2((updateMin.x + updateMax.x - updateSize.x) * 0.5f,
                         (updateMin.y + updateMax.y - updateSize.y) * 0.5f), kOnPrimary, updateLabel);
    const ImVec2 laterSize = ImGui::CalcTextSize(Tr("Later"));
    list->AddText(ImVec2((laterMin.x + laterMax.x - laterSize.x) * 0.5f,
                         (laterMin.y + laterMax.y - laterSize.y) * 0.5f), kTextMuted, Tr("Later"));

    // Enter accepts the update, Escape postpones it. Keyboard parity keeps the
    // prompt usable when the mouse is busy or the window is unfocused.
    const bool acceptKey =
        ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
    const bool laterKey = ImGui::IsKeyPressed(ImGuiKey_Escape, false);

    if (!updateDownloading_ && (acceptKey || (clicked && hoverUpdate)))
    {
        updateDownloading_ = true;
        updater_.Download();
    }
    if (!updateDownloading_ && (laterKey || (clicked && hoverLater)))
        updatePrompt_ = false;
}

void LauncherApp::DrawToasts(float deltaTime)
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    float y = io.DisplaySize.y - kFooterHeight - 18.0f;
    for (int index = 3; index >= 0; --index)
    {
        if (toastTimer_[index] <= 0.0f)
            continue;
        toastTimer_[index] -= deltaTime;
        if (toastTimer_[index] <= 0.0f)
            continue;

        const float life = std::clamp(toastTimer_[index] / 3.6f, 0.0f, 1.0f);
        const float alpha = EaseOut(std::min(1.0f, (1.0f - life) * 6.0f));
        const std::string& text = toastText_[index];
        const float width = ImGui::CalcTextSize(text.c_str()).x + 84.0f;
        const float height = 46.0f;
        const ImVec2 slide((1.0f - alpha) * 26.0f, 0.0f);
        const ImVec2 min(io.DisplaySize.x - width - 26.0f + slide.x, y - height);
        const ImVec2 max(min.x + width, y);

        const ImU32 tone = toastError_[index] ? kDanger : kSuccess;
        AddGlass(drawList, min, max, 13.0f, Mix(kGlassStrong, kDeep, 0.25f), tone, 0.03f * alpha);
        drawList->AddRectFilled(min, ImVec2(min.x + 3.0f, max.y), Fade(tone, 0.85f * alpha), 2.0f);
        DrawToastIcon(ImVec2(min.x + 10.0f, min.y + 10.0f), 26.0f, toastError_[index], alpha);
        drawList->AddText(ImVec2(min.x + 48.0f, min.y + (height - ImGui::GetFontSize()) * 0.5f), Fade(kText, alpha),
                          text.c_str());

        // The timer bar drains as the toast fades, so it never vanishes unannounced.
        const float barWidth = (width - 24.0f) * life;
        drawList->AddRectFilled(ImVec2(min.x + 12.0f, max.y - 4.0f), ImVec2(min.x + 12.0f + barWidth, max.y - 2.0f),
                                Fade(toastError_[index] ? kDanger : kSuccess, 0.8f * alpha), 1.0f);
        y -= height + 10.0f;
    }
}

// ---- frame -----------------------------------------------------------------------

void LauncherApp::Draw()
{
    const ImGuiIO& io = ImGui::GetIO();
    const float deltaTime = io.DeltaTime;
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##root", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                     ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings);

    openAnim_ = Approach(openAnim_, 1.0f, deltaTime, kDurSlow);
    pageAnim_ = Approach(pageAnim_, page_ == Page::Library ? 1.0f : 0.0f, deltaTime, kDurBase);
    detailsAnim_ = Approach(detailsAnim_, detailsOpen_ ? 1.0f : 0.0f, deltaTime, settings_.animations ? kDurBase : 0.0f);

    DrawBackdrop();

    // The update prompt is modal: while it is up nothing underneath is drawn,
    // so a click on "Update now" can never also activate a card or a button.
    if (updatePrompt_)
    {
        DrawToasts(deltaTime);
        DrawUpdatePrompt();
        ImGui::End();
        ImGui::PopStyleVar();
        return;
    }

    const bool locked = detailsOpen_ && detailsAnim_ > 0.01f;
    if (locked)
    {
        ImGui::BeginDisabled();
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.7f);
    }

    DrawHeader();
    DrawRail();

    const float listTop = kHeaderHeight + kToolbarHeight + 16.0f;
    const float listX = kRailWidth + 22.0f;
    const float listWidth = io.DisplaySize.x - listX - 22.0f;
    const float listHeight = io.DisplaySize.y - listTop - kFooterHeight - 10.0f;

    if (page_ == Page::Library)
    {
        DrawToolbar();
        ImGui::SetCursorScreenPos(ImVec2(listX, listTop));
        if (gridView_)
            DrawGrid(listHeight, listWidth);
        else
            DrawCards(listHeight, listWidth);
    }
    else if (page_ == Page::Store)
    {
        DrawStore();
    }
    else
    {
        DrawSettings();
    }

    ImGui::SetCursorScreenPos(ImVec2(0.0f, io.DisplaySize.y - kFooterHeight));
    DrawFooter();

    if (locked)
    {
        ImGui::PopStyleVar();
        ImGui::EndDisabled();
    }

    if (detailsAnim_ > 0.001f && detailsMod_ >= 0)
        DrawDetails();

    DrawToasts(deltaTime);

    ImGui::End();
    ImGui::PopStyleVar();
}

```

## src\i18n.hpp

```cpp
// i18n.hpp - the three languages the window speaks, and the one lookup that
// turns an English source string into the current one.
#pragma once

#include <string>

enum class Lang
{
    En,
    Ru,
    Zh
};

Lang Language();
void SetLanguage(Lang language);
Lang LanguageFromCode(const std::string& code);
const char* LanguageCode(Lang language);
const char* LanguageName(Lang language);

// Returns the translation of an English source string, or the source itself when
// the table has no row for it: a missing line shows English, never an empty label.
const char* Tr(const char* english);

```

## src\i18n.cpp

```cpp
// i18n.cpp - the dictionary. English is the source text and the key; Russian and
// Simplified Chinese are carried beside it. A row that is missing falls back to
// English, so a half-finished translation never shows an empty label.
#include "i18n.hpp"

#include <cstring>

namespace
{
struct Row
{
    const char* en;
    const char* ru;
    const char* zh;
};

// The first three languages of the reference manager, in its order: English, Russian,
// Chinese. Every line the window can print lives here.
const Row kRows[] = {
    {"HUD", "HUD", "HUD"},
    {"Terrain", "Р›Р°РЅРґС€Р°С„С‚", "ењ°еЅў"},
    {"Menu", "РњРµРЅСЋ", "иЏњеЌ•"},
    {"Cursor", "РљСѓСЂСЃРѕСЂ", "е…‰ж ‡"},
    {"Font", "РЁСЂРёС„С‚С‹", "е­—дЅ“"},
    {"Optimization", "РћРїС‚РёРјРёР·Р°С†РёСЏ", "дјеЊ–"},
    {"Trees", "Р”РµСЂРµРІСЊСЏ", "ж ‘жњЁ"},
    {"River", "Р РµРєР°", "жІіжµЃ"},
    {"Effects", "Р­С„С„РµРєС‚С‹", "з‰№ж•€"},
    {"Mega-kill", "РњСѓР»СЊС‚РёРєРёР»Р»", "е¤љжќЂ"},
    {"Couriers", "РљСѓСЂСЊРµСЂС‹", "дїЎдЅї"},
    {"Wards", "Р’Р°СЂРґС‹", "е®€еЌ«"},
    {"Emblems", "Р­РјР±Р»РµРјС‹", "еѕЅз« "},
    {"Versus screens", "Р­РєСЂР°РЅС‹ Versus", "еЇ№ж€з”»йќў"},
    {"Pedestals", "РџСЊРµРґРµСЃС‚Р°Р»С‹", "еє•еє§"},
    {"Ranks", "Р Р°РЅРіРё", "ж®µдЅЌ"},
    {"Shaders", "РЁРµР№РґРµСЂС‹", "зќЂи‰Іе™Ё"},
    {"Announcers", "РђРЅРѕРЅСЃРµСЂС‹", "и§ЈиЇґ"},
    {"Music", "РњСѓР·С‹РєР°", "йџід№ђ"},
    {"Creeps", "РљСЂРёРїС‹", "е°Џе…µ"},
    {"Towers", "Р‘Р°С€РЅРё", "йІеѕЎеЎ”"},
    {"Roshan", "Р РѕС€Р°РЅ", "и‚‰е±±"},
    {"Other", "Р”СЂСѓРіРѕРµ", "е…¶д»–"},
    {"All mods", "Р’СЃРµ РјРѕРґС‹", "ж‰Ђжњ‰жЁЎз»„"},
    {"Installed", "РЈСЃС‚Р°РЅРѕРІР»РµРЅРѕ", "е·Іе®‰иЈ…"},
    {"Favourites", "РР·Р±СЂР°РЅРЅРѕРµ", "ж”¶и—Џ"},
    {"LIBRARY", "Р‘РР‘Р›РРћРўР•РљРђ", "еє“"},
    {"CATEGORIES", "РљРђРўР•Р“РћР РР", "е€†з±»"},
    {"GAME FOLDER", "РџРђРџРљРђ РР“Р Р«", "жёёж€Џз›®еЅ•"},
    {"not found", "РЅРµ РЅР°Р№РґРµРЅР°", "жњЄж‰ѕе€°"},
    {"Open game folder", "РћС‚РєСЂС‹С‚СЊ РїР°РїРєСѓ РёРіСЂС‹", "ж‰“ејЂжёёж€Џз›®еЅ•"},
    {"Open mods folder", "РћС‚РєСЂС‹С‚СЊ РїР°РїРєСѓ РјРѕРґРѕРІ", "ж‰“ејЂжЁЎз»„з›®еЅ•"},
    {"next slot", "СЃР»РµРґСѓСЋС‰РёР№ СЃР»РѕС‚", "дё‹дёЂдёЄж§ЅдЅЌ"},
    {"Search mods (Ctrl+F)", "РџРѕРёСЃРє РјРѕРґРѕРІ (Ctrl+F)", "жђњзґўжЁЎз»„ (Ctrl+F)"},
    {"Name A-Z", "РџРѕ РёРјРµРЅРё A-Z", "еђЌз§° A-Z"},
    {"Newest first", "РЎРЅР°С‡Р°Р»Р° РЅРѕРІС‹Рµ", "жњЂж–°дје…€"},
    {"Largest first", "РЎРЅР°С‡Р°Р»Р° Р±РѕР»СЊС€РёРµ", "жњЂе¤§дје…€"},
    {"Grid", "РЎРµС‚РєР°", "зЅ‘ж ј"},
    {"List", "РЎРїРёСЃРѕРє", "е€—иЎЁ"},
    {"Add files", "Р”РѕР±Р°РІРёС‚СЊ С„Р°Р№Р»С‹", "ж·»еЉ ж–‡д»¶"},
    {"Paste preview", "Р’СЃС‚Р°РІРёС‚СЊ РїСЂРµРІСЊСЋ", "зІиґґйў„и§€"},
    {"shown", "РїРѕРєР°Р·Р°РЅРѕ", "жѕз¤є"},
    {"Install", "РЈСЃС‚Р°РЅРѕРІРёС‚СЊ", "е®‰иЈ…"},
    {"Remove", "РЈРґР°Р»РёС‚СЊ", "з§»й™¤"},
    {"Not installed", "РќРµ СѓСЃС‚Р°РЅРѕРІР»РµРЅ", "жњЄе®‰иЈ…"},
    {"Installed as", "РЈСЃС‚Р°РЅРѕРІР»РµРЅ РєР°Рє", "е®‰иЈ…дёє"},
    {"Open preview", "РћС‚РєСЂС‹С‚СЊ РїСЂРµРІСЊСЋ", "ж‰“ејЂйў„и§€"},
    {"Close", "Р—Р°РєСЂС‹С‚СЊ", "е…ій—­"},
    {"PLAY", "РР“Р РђРўР¬", "ејЂе§‹жёёж€Џ"},
    {"Launches through Steam:", "Р—Р°РїСѓСЃРє С‡РµСЂРµР· Steam:", "йЂљиї‡ Steam еђЇеЉЁпјљ"},
    {"of", "РёР·", "/"},
    {"installed", "СѓСЃС‚Р°РЅРѕРІР»РµРЅРѕ", "е·Іе®‰иЈ…"},
    {"Dota 2 is running", "Dota 2 Р·Р°РїСѓС‰РµРЅР°", "Dota 2 ж­ЈењЁиїђиЎЊ"},
    {"Dota 2 is closed", "Dota 2 Р·Р°РєСЂС‹С‚Р°", "Dota 2 жњЄиїђиЎЊ"},
    {"Dota 2 not found", "Dota 2 РЅРµ РЅР°Р№РґРµРЅР°", "жњЄж‰ѕе€° Dota 2"},
    {"Ready", "Р“РѕС‚РѕРІР°", "е°±з»Є"},
    {"In game", "Р’ РёРіСЂРµ", "жёёж€Џиї›иЎЊдё­"},
    {"No game folder", "РќРµС‚ РїР°РїРєРё РёРіСЂС‹", "ж— жёёж€Џз›®еЅ•"},
    {"Store", "РњР°РіР°Р·РёРЅ", "е•†еє—"},
    {"Settings", "РќР°СЃС‚СЂРѕР№РєРё", "и®ѕзЅ®"},
    {"Store: browse and download mods", "РњР°РіР°Р·РёРЅ: РєР°С‚Р°Р»РѕРі Рё Р·Р°РіСЂСѓР·РєР° РјРѕРґРѕРІ", "е•†еє—пјљжµЏи§€е№¶дё‹иЅЅжЁЎз»„"},
        {"mods", "РјРѕРґРѕРІ", "дёЄжЁЎз»„"},
    {"Library", "Р‘РёР±Р»РёРѕС‚РµРєР°", "еє“"},
    {"Nothing here yet", "Р—РґРµСЃСЊ РїРѕРєР° РїСѓСЃС‚Рѕ", "иї™й‡ЊиїжЇз©єзљ„"},
    {"Install a mod and it lands here", "РЈСЃС‚Р°РЅРѕРІРёС‚Рµ РјРѕРґ, Рё РѕРЅ РїРѕСЏРІРёС‚СЃСЏ Р·РґРµСЃСЊ", "е®‰иЈ…дёЂдёЄжЁЎз»„пјЊе®ѓе°±дјље‡єзЋ°ењЁиї™й‡Њ"},
    {"Press the heart on a card to keep it", "РќР°Р¶РјРёС‚Рµ РЅР° СЃРµСЂРґРµС‡РєРѕ РЅР° РєР°СЂС‚РѕС‡РєРµ, С‡С‚РѕР±С‹ СЃРѕС…СЂР°РЅРёС‚СЊ", "з‚№е‡»еЌЎз‰‡дёЉзљ„з€±еїѓеЌіеЏЇж”¶и—Џ"},
    {"Drop .vpk files onto this window, or add them with the plus", "РџРµСЂРµС‚Р°С‰РёС‚Рµ .vpk С„Р°Р№Р»С‹ РІ РѕРєРЅРѕ РёР»Рё РґРѕР±Р°РІСЊС‚Рµ РёС… РєРЅРѕРїРєРѕР№ РїР»СЋСЃ", "жЉЉ .vpk ж–‡д»¶ж‹–иї›зЄ—еЏЈпјЊж€–з”ЁеЉ еЏ·жЊ‰й’®ж·»еЉ "},
    {"Launched through Steam", "Р—Р°РїСѓСЃРє С‡РµСЂРµР· Steam", "йЂљиї‡ Steam еђЇеЉЁ"},
    {"Not installed yet", "Р•С‰С‘ РЅРµ СѓСЃС‚Р°РЅРѕРІР»РµРЅ", "е°љжњЄе®‰иЈ…"},
    {"Remove from the game", "РЈРґР°Р»РёС‚СЊ РёР· РёРіСЂС‹", "д»Ћжёёж€Џз§»й™¤"},
    {"Install into the game", "РЈСЃС‚Р°РЅРѕРІРёС‚СЊ РІ РёРіСЂСѓ", "е®‰иЈ…е€°жёёж€Џ"},
    {"In favourites", "Р’ РёР·Р±СЂР°РЅРЅРѕРј", "е·ІењЁж”¶и—Џ"},
    {"Search the catalog", "РџРѕРёСЃРє РїРѕ РєР°С‚Р°Р»РѕРіСѓ", "жђњзґўз›®еЅ•"},
    {"All", "Р’СЃРµ", "е…ЁйѓЁ"},
    {"Saved to launcher.ini", "РЎРѕС…СЂР°РЅСЏРµС‚СЃСЏ РІ launcher.ini", "дїќе­е€° launcher.ini"},
    {"Animations: on", "РђРЅРёРјР°С†РёРё: РІРєР»", "еЉЁз”»пјљејЂ"},
    {"Animations: off", "РђРЅРёРјР°С†РёРё: РІС‹РєР»", "еЉЁз”»пјље…і"},
    {"Grid view", "РЎРµС‚РєР°", "зЅ‘ж ј"},
    {"List view", "РЎРїРёСЃРѕРє", "е€—иЎЁ"},
    {"Steam launch options", "РџР°СЂР°РјРµС‚СЂС‹ Р·Р°РїСѓСЃРєР° Steam", "Steam еђЇеЉЁеЏ‚ж•°"},
    {"Example", "РџСЂРёРјРµСЂ", "з¤єдѕ‹"},
    {"Browse", "РћР±Р·РѕСЂ", "жµЏи§€"},
    {"Mods rescanned", "РњРѕРґС‹ РїРµСЂРµСЃРєР°РЅРёСЂРѕРІР°РЅС‹", "жЁЎз»„е·Ій‡Ќж–°ж‰«жЏЏ"},
    {"Open folder", "РћС‚РєСЂС‹С‚СЊ РїР°РїРєСѓ", "ж‰“ејЂж–‡д»¶е¤№"},
    {"Settings reset", "РќР°СЃС‚СЂРѕР№РєРё СЃР±СЂРѕС€РµРЅС‹", "и®ѕзЅ®е·Ій‡ЌзЅ®"},
{"Settings and language", "РќР°СЃС‚СЂРѕР№РєРё Рё СЏР·С‹Рє", "и®ѕзЅ®дёЋиЇ­иЁЂ"},
    {"Bring the window to the front (Ctrl+Shift+S)", "Р’РµСЂРЅСѓС‚СЊ РѕРєРЅРѕ РЅР° РїРµСЂРµРґРЅРёР№ РїР»Р°РЅ (Ctrl+Shift+S)", "е°†зЄ—еЏЈзЅ®дєЋе‰ЌеЏ° (Ctrl+Shift+S)"},
    {"Nothing matches these filters", "РќРёС‡РµРіРѕ РЅРµ РЅР°Р№РґРµРЅРѕ", "жІЎжњ‰еЊ№й…Ќзљ„жЁЎз»„"},
    {"Clear the search, or pick another category.", "РћС‡РёСЃС‚РёС‚Рµ РїРѕРёСЃРє РёР»Рё РІС‹Р±РµСЂРёС‚Рµ РґСЂСѓРіСѓСЋ РєР°С‚РµРіРѕСЂРёСЋ.", "жё…й™¤жђњзґўж€–йЂ‰ж‹©е…¶д»–е€†з±»гЂ‚"},
    {"No mods yet", "РњРѕРґРѕРІ РїРѕРєР° РЅРµС‚", "иїжІЎжњ‰жЁЎз»„"},
    {"Drop .vpk files into the mods folder, or open the Store.", "РџРѕР»РѕР¶РёС‚Рµ .vpk РІ РїР°РїРєСѓ mods РёР»Рё РѕС‚РєСЂРѕР№С‚Рµ РјР°РіР°Р·РёРЅ.", "е°† .vpk ж”ѕе…Ґ mods ж–‡д»¶е¤№пјЊж€–ж‰“ејЂе•†еє—гЂ‚"},
    {"Add to favourites", "Р”РѕР±Р°РІРёС‚СЊ РІ РёР·Р±СЂР°РЅРЅРѕРµ", "еЉ е…Ґж”¶и—Џ"},
    {"Remove from favourites", "РЈР±СЂР°С‚СЊ РёР· РёР·Р±СЂР°РЅРЅРѕРіРѕ", "еЏ–ж¶€ж”¶и—Џ"},
    {"by", "РѕС‚", "дЅњиЂ…"},
    {"File", "Р¤Р°Р№Р»", "ж–‡д»¶"},
    {"Size", "Р Р°Р·РјРµСЂ", "е¤§е°Џ"},
    {"Added", "Р”РѕР±Р°РІР»РµРЅ", "ж·»еЉ ж—¶й—ґ"},
    {"Slot", "РЎР»РѕС‚", "ж§ЅдЅЌ"},
    {"Category", "РљР°С‚РµРіРѕСЂРёСЏ", "е€†з±»"},
    {"Browse the catalog", "РљР°С‚Р°Р»РѕРі РјРѕРґРѕРІ", "жЁЎз»„з›®еЅ•"},
    {"Search the catalog...", "РџРѕРёСЃРє РїРѕ РєР°С‚Р°Р»РѕРіСѓ...", "жђњзґўз›®еЅ•..."},
    {"Download", "РЎРєР°С‡Р°С‚СЊ", "дё‹иЅЅ"},
    {"Downloading", "РЎРєР°С‡РёРІР°РЅРёРµ", "дё‹иЅЅдё­"},
    {"Failed", "РћС€РёР±РєР°", "е¤±иґҐ"},
    {"Retry", "РџРѕРІС‚РѕСЂРёС‚СЊ", "й‡ЌиЇ•"},
    {"Back", "РќР°Р·Р°Рґ", "иї”е›ћ"},
    {"Language", "РЇР·С‹Рє", "иЇ­иЁЂ"},
    {"Appearance", "Р’РЅРµС€РЅРёР№ РІРёРґ", "е¤–и§‚"},
    {"Accent colour", "Р¦РІРµС‚ Р°РєС†РµРЅС‚Р°", "ејєи°ѓи‰І"},
    {"Animations", "РђРЅРёРјР°С†РёРё", "еЉЁз”»"},
    {"On", "Р’РєР»", "ејЂ"},
    {"Off", "Р’С‹РєР»", "е…і"},
    {"Default view", "Р’РёРґ РїРѕ СѓРјРѕР»С‡Р°РЅРёСЋ", "й»и®¤и§†е›ѕ"},
    {"Launch options", "РџР°СЂР°РјРµС‚СЂС‹ Р·Р°РїСѓСЃРєР°", "еђЇеЉЁеЏ‚ж•°"},
    {"Folders", "РџР°РїРєРё", "ж–‡д»¶е¤№"},
    {"Maintenance", "РћР±СЃР»СѓР¶РёРІР°РЅРёРµ", "з»ґжЉ¤"},
    {"Rescan mods", "РџРµСЂРµСЃРєР°РЅРёСЂРѕРІР°С‚СЊ", "й‡Ќж–°ж‰«жЏЏ"},
    {"Remove all installed mods", "РЈРґР°Р»РёС‚СЊ РІСЃРµ СѓСЃС‚Р°РЅРѕРІР»РµРЅРЅС‹Рµ", "з§»й™¤ж‰Ђжњ‰е·Іе®‰иЈ…"},
    {"About", "Рћ РїСЂРѕРіСЂР°РјРјРµ", "е…ідєЋ"},
    {"Done", "Р“РѕС‚РѕРІРѕ", "е®Њж€ђ"},
    {"Settings saved", "РќР°СЃС‚СЂРѕР№РєРё СЃРѕС…СЂР°РЅРµРЅС‹", "и®ѕзЅ®е·Ідїќе­"},
    {"Reset settings", "РЎР±СЂРѕСЃРёС‚СЊ РЅР°СЃС‚СЂРѕР№РєРё", "й‡ЌзЅ®и®ѕзЅ®"},
    {"Cosmetic client-side mods only. Nothing touches the game process.", "РўРѕР»СЊРєРѕ РєРѕСЃРјРµС‚РёС‡РµСЃРєРёРµ РєР»РёРµРЅС‚СЃРєРёРµ РјРѕРґС‹. РРіСЂР° Рё РїСЂРѕС†РµСЃСЃ РЅРµ Р·Р°С‚СЂР°РіРёРІР°СЋС‚СЃСЏ.", "д»…й™ђе®ўж€·з«Їе¤–и§‚жЁЎз»„пјЊдёЌдї®ж”№жёёж€Џиї›зЁ‹гЂ‚"},
    {"No preview", "РќРµС‚ РїСЂРµРІСЊСЋ", "ж— йў„и§€"},
    {"in the catalog", "РІ РєР°С‚Р°Р»РѕРіРµ", "дёЄжЁЎз»„"},
    {"Dota 2 is starting through Steam", "Dota 2 Р·Р°РїСѓСЃРєР°РµС‚СЃСЏ С‡РµСЂРµР· Steam", "Dota 2 ж­ЈењЁйЂљиї‡ Steam еђЇеЉЁ"},
    {"Steam did not accept the launch request", "Steam РЅРµ РїСЂРёРЅСЏР» Р·Р°РїСЂРѕСЃ РЅР° Р·Р°РїСѓСЃРє", "Steam жњЄжЋҐеЏ—еђЇеЉЁиЇ·ж±‚"},
    {"Dota 2 folder not found - start Steam once, then rescan.", "РџР°РїРєР° Dota 2 РЅРµ РЅР°Р№РґРµРЅР° вЂ” Р·Р°РїСѓСЃС‚РёС‚Рµ Steam Рё РїРѕРІС‚РѕСЂРёС‚Рµ СЃРєР°РЅ.", "жњЄж‰ѕе€° Dota 2 з›®еЅ• вЂ” иЇ·еђЇеЉЁ Steam еђЋй‡Ќж–°ж‰«жЏЏгЂ‚"},
    {"No free pak slot left in the game folder.", "Р’ РїР°РїРєРµ РёРіСЂС‹ РЅРµ РѕСЃС‚Р°Р»РѕСЃСЊ СЃРІРѕР±РѕРґРЅС‹С… СЃР»РѕС‚РѕРІ pak.", "жёёж€Џз›®еЅ•дё­жІЎжњ‰еЏЇз”Ёзљ„ pak ж§ЅдЅЌгЂ‚"},
    {"install failed", "РѕС€РёР±РєР° СѓСЃС‚Р°РЅРѕРІРєРё", "е®‰иЈ…е¤±иґҐ"},
    {"removed from the game folder", "СѓРґР°Р»С‘РЅ РёР· РїР°РїРєРё РёРіСЂС‹", "е·Ід»Ћжёёж€Џз›®еЅ•з§»й™¤"},
    {"Nothing was installed.", "РќРёС‡РµРіРѕ РЅРµ СѓСЃС‚Р°РЅРѕРІР»РµРЅРѕ.", "жІЎжњ‰е®‰иЈ…д»»дЅ•е†…е®№гЂ‚"},
    {"Every installed mod was removed.", "Р’СЃРµ СѓСЃС‚Р°РЅРѕРІР»РµРЅРЅС‹Рµ РјРѕРґС‹ СѓРґР°Р»РµРЅС‹.", "ж‰Ђжњ‰е·Іе®‰иЈ…жЁЎз»„е·Із§»й™¤гЂ‚"},
    {"The mods folder was rescanned", "РџР°РїРєР° mods РїРµСЂРµСЃРєР°РЅРёСЂРѕРІР°РЅР°", "жЁЎз»„з›®еЅ•е·Ій‡Ќж–°ж‰«жЏЏ"},
    {"is not installed", "РЅРµ СѓСЃС‚Р°РЅРѕРІР»РµРЅ", "жњЄе®‰иЈ…"},
    {"added to favourites", "РґРѕР±Р°РІР»РµРЅ РІ РёР·Р±СЂР°РЅРЅРѕРµ", "е·ІеЉ е…Ґж”¶и—Џ"},
    {"removed from favourites", "СѓР±СЂР°РЅ РёР· РёР·Р±СЂР°РЅРЅРѕРіРѕ", "е·ІеЏ–ж¶€ж”¶и—Џ"},
    {"The clipboard has no picture. Win+Shift+S, then paste.", "Р’ Р±СѓС„РµСЂРµ РЅРµС‚ РєР°СЂС‚РёРЅРєРё. РќР°Р¶РјРёС‚Рµ Win+Shift+S Рё РІСЃС‚Р°РІСЊС‚Рµ.", "е‰Єиґґжќїдё­жІЎжњ‰е›ѕз‰‡гЂ‚жЊ‰ Win+Shift+S ж€Єе›ѕеђЋзІиґґгЂ‚"},
    {"Preview.png saved into mods - rename it to the .vpk name if needed.", "preview.png СЃРѕС…СЂР°РЅС‘РЅ РІ mods вЂ” РїСЂРё РЅРµРѕР±С…РѕРґРёРјРѕСЃС‚Рё РїРµСЂРµРёРјРµРЅСѓР№С‚Рµ РїРѕРґ .vpk.", "preview.png е·Ідїќе­е€° modsпјЊйњЂи¦Ѓж—¶иЇ·ж”№ж€ђ .vpk еђЊеђЌгЂ‚"},
    {"Could not start the download", "РќРµ СѓРґР°Р»РѕСЃСЊ РЅР°С‡Р°С‚СЊ Р·Р°РіСЂСѓР·РєСѓ", "ж— жі•ејЂе§‹дё‹иЅЅ"},
    {"Download failed", "РћС€РёР±РєР° Р·Р°РіСЂСѓР·РєРё", "дё‹иЅЅе¤±иґҐ"},
    {"was added to the library", "РґРѕР±Р°РІР»РµРЅ РІ Р±РёР±Р»РёРѕС‚РµРєСѓ", "е·ІеЉ е…Ґеє“"},
    {"is already in the library", "СѓР¶Рµ РµСЃС‚СЊ РІ Р±РёР±Р»РёРѕС‚РµРєРµ", "е·ІењЁеє“дё­"},
    {"The catalog is empty.", "РљР°С‚Р°Р»РѕРі РїСѓСЃС‚.", "з›®еЅ•дёєз©єгЂ‚"},
    {"Downloading...", "Р—Р°РіСЂСѓР·РєР°...", "дё‹иЅЅдё­..."},
    {"Waiting for the archive...", "РћР¶РёРґР°РЅРёРµ Р°СЂС…РёРІР°...", "ж­ЈењЁз­‰еѕ…еЋ‹зј©еЊ…..."},
    {"Mods are loose .vpk files that Dota loads on start.", "РњРѕРґС‹ вЂ” СЌС‚Рѕ .vpk С„Р°Р№Р»С‹, РєРѕС‚РѕСЂС‹Рµ Dota РїРѕРґС…РІР°С‚С‹РІР°РµС‚ РїСЂРё Р·Р°РїСѓСЃРєРµ.", "жЁЎз»„жЇ Dota еђЇеЉЁж—¶еЉ иЅЅзљ„ .vpk ж–‡д»¶гЂ‚"},
    {"Version", "Р’РµСЂСЃРёСЏ", "з‰€жњ¬"},
    {"UPDATE AVAILABLE", "Р”РћРЎРўРЈРџРќРћ РћР‘РќРћР’Р›Р•РќРР•", "жњ‰еЏЇз”Ёж›ґж–°"},
    {"Version %s is ready", "Р’РµСЂСЃРёСЏ %s РіРѕС‚РѕРІР°", "з‰€жњ¬ %s е·Іе°±з»Є"},
    {"The new build will replace this one automatically after restart.", "РќРѕРІР°СЏ СЃР±РѕСЂРєР° Р·Р°РјРµРЅРёС‚ СЌС‚Сѓ Р°РІС‚РѕРјР°С‚РёС‡РµСЃРєРё РїРѕСЃР»Рµ РїРµСЂРµР·Р°РїСѓСЃРєР°.", "ж–°з‰€жњ¬е°†ењЁй‡ЌеђЇеђЋи‡ЄеЉЁж›їжЌўеЅ“е‰Ќз‰€жњ¬гЂ‚"},
    {"Update now", "РћР±РЅРѕРІРёС‚СЊ СЃРµР№С‡Р°СЃ", "з«‹еЌіж›ґж–°"},
    {"Later", "РџРѕР·Р¶Рµ", "зЁЌеђЋ"},
    {"Update available: v%s", "Р”РѕСЃС‚СѓРїРЅРѕ РѕР±РЅРѕРІР»РµРЅРёРµ: v%s", "жњ‰еЏЇз”Ёж›ґж–°пјљv%s"},
    {"Update failed: %s", "РћС€РёР±РєР° РѕР±РЅРѕРІР»РµРЅРёСЏ: %s", "ж›ґж–°е¤±иґҐпјљ%s"},
    {"Could not replace the launcher - try running from a folder you can write to.", "РќРµ СѓРґР°Р»РѕСЃСЊ Р·Р°РјРµРЅРёС‚СЊ Р»Р°СѓРЅС‡РµСЂ вЂ” Р·Р°РїСѓСЃС‚РёС‚Рµ РµРіРѕ РёР· РїР°РїРєРё СЃ РїСЂР°РІР°РјРё Р·Р°РїРёСЃРё.", "ж— жі•ж›їжЌўеђЇеЉЁе™Ё вЂ” иЇ·д»ЋеЏЇе†™е…Ґзљ„з›®еЅ•иїђиЎЊгЂ‚"},
    {"Open", "РћС‚РєСЂС‹С‚СЊ", "ж‰“ејЂ"},
    {"Search", "РџРѕРёСЃРє", "жђњзґў"},
    {"MODS FOLDER", "РџРђРџРљРђ РњРћР”РћР’", "жЁЎз»„з›®еЅ•"},
    {"Mods are installed to", "РњРѕРґС‹ СѓСЃС‚Р°РЅР°РІР»РёРІР°СЋС‚СЃСЏ РІ", "жЁЎз»„е®‰иЈ…е€°"},
    {"Voice language set to", "РЇР·С‹Рє РѕР·РІСѓС‡РєРё РїРµСЂРµРєР»СЋС‡С‘РЅ РЅР°", "иЇ­йџіиЇ­иЁЂе·Іе€‡жЌўдёє"},
    {"so the game mounts the mods folder.", "С‡С‚РѕР±С‹ РёРіСЂР° РїРѕРґРєР»СЋС‡РёР»Р° РїР°РїРєСѓ РјРѕРґРѕРІ.", "д»Ґдѕїжёёж€ЏжЊ‚иЅЅжЁЎз»„з›®еЅ•гЂ‚"},
    {"Remove -language from Steam launch options - it replaces the audio language.", "РЈР±РµСЂРёС‚Рµ -language РёР· РїР°СЂР°РјРµС‚СЂРѕРІ Р·Р°РїСѓСЃРєР° Steam вЂ” РѕРЅ Р·Р°РјРµРЅСЏРµС‚ СЏР·С‹Рє РѕР·РІСѓС‡РєРё.", "иЇ·д»Ћ Steam еђЇеЉЁйЂ‰йЎ№з§»й™¤ -language вЂ” е®ѓдјљи¦†з›–иЇ­йџіиЇ­иЁЂгЂ‚"},
    {"Could not update boot.vcfg - check write access to the game folder.", "РќРµ СѓРґР°Р»РѕСЃСЊ РёР·РјРµРЅРёС‚СЊ boot.vcfg вЂ” РїСЂРѕРІРµСЂСЊС‚Рµ РїСЂР°РІР° РЅР° Р·Р°РїРёСЃСЊ РІ РїР°РїРєСѓ РёРіСЂС‹.", "ж— жі•е†™е…Ґ boot.vcfg вЂ” иЇ·жЈЂжџҐжёёж€Џз›®еЅ•зљ„е†™е…Ґжќѓй™ђгЂ‚"},
    {"Installed mods moved into the game's language folder.", "РЈСЃС‚Р°РЅРѕРІР»РµРЅРЅС‹Рµ РјРѕРґС‹ РїРµСЂРµРЅРµСЃРµРЅС‹ РІ СЏР·С‹РєРѕРІСѓСЋ РїР°РїРєСѓ РёРіСЂС‹.", "е·Іе®‰иЈ…зљ„жЁЎз»„е·Із§»еЉЁе€°жёёж€Џзљ„иЇ­иЁЂз›®еЅ•гЂ‚"},
};

Lang gLanguage = Lang::En;
} // namespace

Lang Language()
{
    return gLanguage;
}

void SetLanguage(Lang language)
{
    gLanguage = language;
}

Lang LanguageFromCode(const std::string& code)
{
    if (code == "ru")
        return Lang::Ru;
    if (code == "zh")
        return Lang::Zh;
    return Lang::En;
}

const char* LanguageCode(Lang language)
{
    switch (language)
    {
    case Lang::Ru:
        return "ru";
    case Lang::Zh:
        return "zh";
    default:
        return "en";
    }
}

const char* LanguageName(Lang language)
{
    switch (language)
    {
    case Lang::Ru:
        return "Р СѓСЃСЃРєРёР№";
    case Lang::Zh:
        return "дё­ж–‡";
    default:
        return "English";
    }
}

const char* Tr(const char* english)
{
    if (english == nullptr || *english == '\0')
        return "";
    if (gLanguage == Lang::En)
        return english;
    for (const Row& row : kRows)
    {
        if (std::strcmp(row.en, english) == 0)
            return gLanguage == Lang::Ru ? row.ru : row.zh;
    }
    return english;
}

```

## src\catalog.hpp

```cpp
// catalog.hpp - the published Dota 2 mod catalog: the list that ships beside the
// exe, its preview pictures, and the one download that runs at a time.
#pragma once

#include <windows.h>
#include <d3d11.h>

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "texture.hpp"

struct StoreEntry
{
    std::string id;
    std::string catalogCategory; // the catalog's own name, used to build the URL
    std::string categoryId;      // the shorter id the window filters by
    std::string title;
    std::string file;
    std::string preview;
    Texture thumbnail;
    bool thumbnailTried = false;
    int state = 0; // 0 available, 1 downloading, 2 in the library, 3 failed
    int progress = 0;
    std::string message;
};

class Store
{
public:
    ~Store();

    // Reads catalog/catalog.txt, which ships next to the exe. Returns false when the
    // file is missing or empty: the store then explains itself instead of crashing.
    bool Load(const std::filesystem::path& exeDir);
    void LoadThumbnails(ID3D11Device* device, int budget);

    std::vector<StoreEntry>& Entries() { return entries_; }
    const std::filesystem::path& Folder() const { return folder_; }

    bool Busy() const { return busy_.load(); }
    int Progress() const { return progress_.load(); }
    std::size_t Current() const { return current_; }

    // Downloads, unpacks and files one catalog mod into the mods folder on a worker
    // thread. False when a download is already running.
    bool Start(std::size_t index, const std::filesystem::path& modsFolder);

    // Called every frame. Returns the title of a mod that just landed in the mods
    // folder, and sets failed when that download did not make it.
    std::string Poll(bool& failed);

    void Shutdown();

    // Marks the entries whose titles are already in the library.
    void MarkInstalled(const std::vector<std::string>& titles);

private:
    void Run(std::size_t index, std::filesystem::path modsFolder, StoreEntry job);
    void ParseCatalogLine(const std::string& line);

    std::vector<StoreEntry> entries_;
    std::filesystem::path folder_;
    std::thread worker_;
    std::atomic<bool> busy_{false};
    std::atomic<bool> cancel_{false};
    std::atomic<int> progress_{0};
    std::atomic<int> result_{0}; // 0 running, 1 done, 2 failed
    std::mutex mutex_;
    std::string message_;
    std::string finished_;
    std::size_t current_ = 0;
};

```

## src\catalog.cpp

```cpp
// catalog.cpp - one WinHTTP download, one tar unpack, one copy into mods/, all on a
// worker thread so the window keeps animating while a 40 MB archive arrives.
#include "catalog.hpp"
#include "embedded_previews.hpp"
#include "embedded_resources.hpp"

#include "i18n.hpp"
#include "theme.hpp"

#include <winhttp.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

namespace
{
constexpr wchar_t kRawBase[] = L"https://raw.githubusercontent.com/h6rd/Dota2PornFxWeb/main/assets/files/";
constexpr wchar_t kCdnBase[] = L"https://cdn.dota2modmanager.com/assets/files/";
// Nothing in the catalog is close to this; the cap only exists so a bad server or a
// rewritten URL cannot fill the disk while the launcher waits.
constexpr std::uint64_t kMaxArchiveBytes = 512ull * 1024ull * 1024ull;

std::wstring QuoteSegment(const std::string& text)
{
    static const char* hex = "0123456789ABCDEF";
    std::wstring out;
    for (unsigned char c : text)
    {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
            c == '_' || c == '.' || c == '~')
        {
            out.push_back(static_cast<wchar_t>(c));
        }
        else
        {
            out.push_back(L'%');
            out.push_back(static_cast<wchar_t>(hex[c >> 4]));
            out.push_back(static_cast<wchar_t>(hex[c & 0x0F]));
        }
    }
    return out;
}

std::wstring BuildUrl(const wchar_t* base, const std::string& category, const std::string& file)
{
    return std::wstring(base) + QuoteSegment(category) + L"/" + QuoteSegment(file);
}

// Saves one URL to disk. Returns false and leaves the partial file removed on failure.
bool Download(const std::wstring& url, const std::filesystem::path& destination, std::atomic<int>& progress,
              std::atomic<bool>& cancel)
{
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = static_cast<DWORD>(-1);
    parts.dwHostNameLength = static_cast<DWORD>(-1);
    parts.dwUrlPathLength = static_cast<DWORD>(-1);
    parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &parts))
        return false;

    const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
    if (parts.dwExtraInfoLength > 0)
        path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);

    HINTERNET session = WinHttpOpen(L"Dota2ModLauncher/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == nullptr)
        session = WinHttpOpen(L"Dota2ModLauncher/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == nullptr)
        return false;

    WinHttpSetTimeouts(session, 15000, 15000, 30000, 60000);

    const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;
    HINTERNET connect = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
    if (connect == nullptr)
    {
        WinHttpCloseHandle(session);
        return false;
    }

    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
    if (request == nullptr)
    {
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy));
    DWORD decompress = WINHTTP_DECOMPRESSION_FLAG_ALL;
    WinHttpSetOption(request, WINHTTP_OPTION_DECOMPRESSION, &decompress, sizeof(decompress));

    bool ok = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) != FALSE;
    if (ok)
        ok = WinHttpReceiveResponse(request, nullptr) != FALSE;

    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    if (ok)
        ok = WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX) != FALSE;
    if (!ok || status != 200)
    {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    std::uint64_t total = 0;
    wchar_t lengthText[32]{};
    DWORD lengthSize = sizeof(lengthText);
    DWORD lengthIndex = 0;
    if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, lengthText,
                            &lengthSize, &lengthIndex))
        total = _wcstoui64(lengthText, nullptr, 10);
    if (total > kMaxArchiveBytes)
    {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    std::ofstream output(destination, std::ios::binary | std::ios::trunc);
    if (!output)
    {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    std::uint64_t received = 0;
    char buffer[65536];
    bool complete = true;
    while (!cancel.load())
    {
        DWORD read = 0;
        if (!WinHttpReadData(request, buffer, sizeof(buffer), &read))
        {
            complete = false;
            break;
        }
        if (read == 0)
            break;
        output.write(buffer, read);
        received += read;
        if (received > kMaxArchiveBytes)
        {
            complete = false;
            break;
        }
        if (total > 0)
            progress.store(static_cast<int>(std::min<std::uint64_t>(99, received * 100 / total)));
    }
    output.close();

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);

    if (!complete || cancel.load())
    {
        std::error_code error;
        std::filesystem::remove(destination, error);
        return false;
    }
    if (total > 0 && received < total)
    {
        std::error_code error;
        std::filesystem::remove(destination, error);
        return false;
    }
    progress.store(100);
    return true;
}

// bsdtar has shipped in Windows since 10 1803 and reads zips; using it keeps the
// launcher free of a second unzip library.
bool Extract(const std::filesystem::path& archive, const std::filesystem::path& folder)
{
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    std::filesystem::create_directories(folder, error);

    std::wstring command = L"\"C:\\Windows\\System32\\tar.exe\" -xf \"" + archive.wstring() + L"\" -C \"" +
                            folder.wstring() + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    std::wstring mutableCommand = command;
    if (!CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr,
                        &startup, &process))
        return false;
    const DWORD wait = WaitForSingleObject(process.hProcess, 180000);
    if (wait != WAIT_OBJECT_0)
        TerminateProcess(process.hProcess, 1);
    DWORD code = 1;
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    return wait == WAIT_OBJECT_0 && code == 0;
}

std::string SafeFileName(const std::string& title)
{
    std::string safe = title;
    for (char& c : safe)
    {
        if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' || c == '*')
            c = ' ';
    }
    safe.erase(std::unique(safe.begin(), safe.end(), [](char a, char b) { return a == ' ' && b == ' '; }), safe.end());
    while (!safe.empty() && safe.back() == ' ')
        safe.pop_back();
    while (!safe.empty() && safe.front() == ' ')
        safe.erase(safe.begin());
    if (safe.size() > 70)
        safe.resize(70);
    if (safe.empty())
        safe = "catalog mod";
    return safe;
}

// A single exe has no catalog\previews folder: decode the embedded picture into a
// temp folder so the store still shows thumbnails.
std::filesystem::path StorePreviewPath(const std::filesystem::path& folder, const std::string& preview)
{
    namespace fs = std::filesystem;
    std::error_code error;
    const fs::path source = folder / L"previews" / ui::ToWide(preview);
    if (fs::is_regular_file(source, error))
        return source;

    std::vector<unsigned char> bytes;
    if (!GetEmbeddedStorePreview(preview, bytes))
        return {};

    const fs::path cache = fs::temp_directory_path() / L"Dota2ModLauncher-previews" / L"catalog";
    fs::create_directories(cache, error);
    const fs::path target = cache / ui::ToWide(preview);
    std::ofstream output(target, std::ios::binary | std::ios::trunc);
    if (output)
    {
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        output.close();
        if (!output.fail())
            return target;
    }
    return {};
}
} // namespace

Store::~Store()
{
    Shutdown();
}

bool Store::Load(const std::filesystem::path& exeDir)
{
    folder_ = exeDir / L"catalog";
    std::ifstream input(folder_ / L"catalog.txt");
    if (input)
    {
        std::string line;
        while (std::getline(input, line))
            ParseCatalogLine(line);
    }
    else
    {
        // No catalog next to the exe: use the one embedded in the build.
        std::istringstream input(kEmbeddedCatalogTxt);
        std::string line;
        while (std::getline(input, line))
            ParseCatalogLine(line);
    }
    return !entries_.empty();
}

void Store::ParseCatalogLine(const std::string& line)
{
    if (line.empty())
        return;
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, '|'))
        fields.push_back(field);
    if (fields.size() < 5)
        return;
    StoreEntry entry;
    entry.id = fields[0];
    entry.catalogCategory = fields[1];
    entry.categoryId = ui::CategoryFromCatalog(fields[1]);
    entry.title = fields[2];
    entry.file = fields[3];
    entry.preview = fields[4];
    entries_.push_back(std::move(entry));
}

void Store::LoadThumbnails(ID3D11Device* device, int budget)
{
    if (device == nullptr)
        return;
    for (StoreEntry& entry : entries_)
    {
        if (budget <= 0)
            break;
        if (entry.thumbnailTried)
            continue;
        entry.thumbnailTried = true;
        --budget;
        const std::filesystem::path preview = StorePreviewPath(folder_, entry.preview);
        entry.thumbnail = LoadTexture(device, preview.wstring());
    }
}

void Store::MarkInstalled(const std::vector<std::string>& titles)
{
    std::set<std::string> known(titles.begin(), titles.end());
    for (StoreEntry& entry : entries_)
    {
        if (entry.state == 1 || entry.state == 3)
            continue;
        // Both directions: a mod removed from the library is downloadable again.
        entry.state = known.count(entry.title) != 0 ? 2 : 0;
    }
}

bool Store::Start(std::size_t index, const std::filesystem::path& modsFolder)
{
    if (busy_.load() || index >= entries_.size())
        return false;
    if (worker_.joinable())
        worker_.join();

    busy_.store(true);
    cancel_.store(false);
    progress_.store(0);
    result_.store(0);
    current_ = index;
    entries_[index].state = 1;
    entries_[index].progress = 0;
    entries_[index].message.clear();

    StoreEntry job = entries_[index];
    const std::filesystem::path mods = modsFolder;
    worker_ = std::thread([this, index, mods, job]() { Run(index, mods, job); });
    return true;
}

void Store::Run(std::size_t index, std::filesystem::path modsFolder, StoreEntry job)
{
    std::error_code error;
    const std::filesystem::path cache = folder_ / L"cache";
    std::filesystem::create_directories(cache, error);
    std::filesystem::create_directories(modsFolder, error);

    const std::filesystem::path archive = cache / (job.id + ".zip");
    const std::filesystem::path unpack = cache / job.id;

    std::wstring url = BuildUrl(kRawBase, job.catalogCategory, job.file);
    bool downloaded = Download(url, archive, progress_, cancel_);
    if (!downloaded && !cancel_.load())
    {
        url = BuildUrl(kCdnBase, job.catalogCategory, job.file);
        downloaded = Download(url, archive, progress_, cancel_);
    }

    if (!downloaded)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = ui::Format("%s (%s)", Tr("Download failed"), job.file.c_str());
        result_.store(2);
        busy_.store(false);
        return;
    }

    progress_.store(100);

    if (!Extract(archive, unpack))
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = std::string(Tr("Download failed")) + ": " + Tr("The archive could not be unpacked.");
        result_.store(2);
        busy_.store(false);
        return;
    }

    std::filesystem::path vpk;
    int found = 0;
    for (const std::filesystem::directory_entry& item :
         std::filesystem::recursive_directory_iterator(unpack, std::filesystem::directory_options::skip_permission_denied, error))
    {
        if (error)
            break;
        if (!item.is_regular_file())
            continue;
        if (item.path().extension() != L".vpk")
            continue;
        const std::string name = ui::Lowercase(item.path().filename().string());
        if (name.size() > 8 && name.compare(name.size() - 8, 8, "_dir.vpk") == 0)
        {
            vpk = item.path();
            ++found;
        }
    }

    if (found != 1)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = std::string(Tr("Download failed")) + ": " + Tr("The archive does not hold one installable .vpk.");
        result_.store(2);
        busy_.store(false);
        return;
    }

    const std::string safe = SafeFileName(job.title);
    const std::filesystem::path target = modsFolder / (safe + ".vpk");
    std::filesystem::copy_file(vpk, target, std::filesystem::copy_options::overwrite_existing, error);
    if (error)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = std::string(Tr("Download failed")) + ": " + error.message();
        result_.store(2);
        busy_.store(false);
        return;
    }

    const std::filesystem::path previewSource = StorePreviewPath(folder_, job.preview);
    if (std::filesystem::is_regular_file(previewSource, error))
        std::filesystem::copy_file(previewSource, modsFolder / (safe + ".jpg"),
                                   std::filesystem::copy_options::overwrite_existing, error);

    std::ofstream meta(modsFolder / (safe + ".meta"), std::ios::trunc);
    meta << job.categoryId << '\n';
    meta.close();

    std::filesystem::remove(archive, error);
    std::filesystem::remove_all(unpack, error);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        finished_ = safe;
    }
    result_.store(1);
    busy_.store(false);
}

std::string Store::Poll(bool& failed)
{
    failed = false;
    const int result = result_.exchange(0);
    if (result == 0)
        return {};
    if (worker_.joinable())
        worker_.join();

    std::lock_guard<std::mutex> lock(mutex_);
    if (result == 2)
    {
        failed = true;
        return message_;
    }
    return finished_;
}

void Store::Shutdown()
{
    cancel_.store(true);
    if (worker_.joinable())
        worker_.join();
}

```

## src\steam.hpp

```cpp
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

```

## src\steam.cpp

```cpp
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

```

## src\texture.hpp

```cpp
// texture.hpp - image loading through Windows Imaging Component.
#pragma once

#include <windows.h>
#include <d3d11.h>

#include <string>

struct Texture
{
    ID3D11ShaderResourceView* view = nullptr;
    int width = 0;
    int height = 0;
};

// Decodes any WIC supported format (PNG, JPEG, BMP, GIF, TIFF, ICO) into a
// GPU texture owned by the caller. Release it with Texture::view->Release().
Texture LoadTexture(ID3D11Device* device, const std::wstring& file);

void ReleaseTexture(Texture& texture);

// Loads an image from the clipboard (Win+Shift+S and PrtSc both land there).
bool LoadClipboardImage(const std::wstring& targetFile);

```

## src\texture.cpp

```cpp
#include "texture.hpp"

#include <wincodec.h>

#include <vector>

namespace
{
template <typename T>
void SafeRelease(T*& pointer)
{
    if (pointer != nullptr)
    {
        pointer->Release();
        pointer = nullptr;
    }
}
} // namespace

Texture LoadTexture(ID3D11Device* device, const std::wstring& file)
{
    Texture texture;
    if (device == nullptr)
        return texture;

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool uninitialise = SUCCEEDED(comResult);

    IWICImagingFactory* factory = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;

    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ,
                                                     WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                        WICBitmapPaletteTypeCustom)))
    {
        UINT width = 0;
        UINT height = 0;
        if (SUCCEEDED(converter->GetSize(&width, &height)) && width > 0 && height > 0)
        {
            std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
            if (SUCCEEDED(converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data())))
            {
                D3D11_TEXTURE2D_DESC description{};
                description.Width = width;
                description.Height = height;
                description.MipLevels = 1;
                description.ArraySize = 1;
                description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                description.SampleDesc.Count = 1;
                description.Usage = D3D11_USAGE_DEFAULT;
                description.BindFlags = D3D11_BIND_SHADER_RESOURCE;

                D3D11_SUBRESOURCE_DATA data{};
                data.pSysMem = pixels.data();
                data.SysMemPitch = width * 4;

                ID3D11Texture2D* image = nullptr;
                if (SUCCEEDED(device->CreateTexture2D(&description, &data, &image)))
                {
                    D3D11_SHADER_RESOURCE_VIEW_DESC viewDescription{};
                    viewDescription.Format = description.Format;
                    viewDescription.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                    viewDescription.Texture2D.MipLevels = 1;
                    if (SUCCEEDED(device->CreateShaderResourceView(image, &viewDescription, &texture.view)))
                    {
                        texture.width = static_cast<int>(width);
                        texture.height = static_cast<int>(height);
                    }
                    image->Release();
                }
            }
        }
    }

    SafeRelease(converter);
    SafeRelease(frame);
    SafeRelease(decoder);
    SafeRelease(factory);
    if (uninitialise)
        CoUninitialize();
    return texture;
}

void ReleaseTexture(Texture& texture)
{
    SafeRelease(texture.view);
    texture.width = 0;
    texture.height = 0;
}

bool LoadClipboardImage(const std::wstring& targetFile)
{
    if (!OpenClipboard(nullptr))
        return false;

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool saved = false;

    IWICImagingFactory* factory = nullptr;
    IWICBitmap* bitmap = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frameEncoder = nullptr;
    IPropertyBag2* properties = nullptr;

    if (IsClipboardFormatAvailable(CF_BITMAP) || IsClipboardFormatAvailable(CF_DIBV5))
    {
        if (IsClipboardFormatAvailable(CF_BITMAP))
        {
            HBITMAP handle = static_cast<HBITMAP>(GetClipboardData(CF_BITMAP));
            if (handle != nullptr && SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                                                IID_PPV_ARGS(&factory))) &&
                SUCCEEDED(factory->CreateBitmapFromHBITMAP(handle, nullptr, WICBitmapIgnoreAlpha, &bitmap)) &&
                SUCCEEDED(factory->CreateStream(&stream)) &&
                SUCCEEDED(stream->InitializeFromFilename(targetFile.c_str(), GENERIC_WRITE)) &&
                SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
                SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
                SUCCEEDED(encoder->CreateNewFrame(&frameEncoder, &properties)) &&
                SUCCEEDED(frameEncoder->Initialize(properties)))
            {
                UINT width = 0;
                UINT height = 0;
                bitmap->GetSize(&width, &height);
                if (SUCCEEDED(frameEncoder->SetSize(width, height)))
                {
                    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
                    frameEncoder->SetPixelFormat(&format);
                    if (SUCCEEDED(frameEncoder->WriteSource(bitmap, nullptr)) && SUCCEEDED(frameEncoder->Commit()) &&
                        SUCCEEDED(encoder->Commit()))
                    {
                        saved = true;
                    }
                }
            }
        }
    }

    SafeRelease(properties);
    SafeRelease(frameEncoder);
    SafeRelease(encoder);
    SafeRelease(stream);
    SafeRelease(bitmap);
    SafeRelease(factory);
    if (SUCCEEDED(comResult))
        CoUninitialize();

    CloseClipboard();
    return saved;
}

```

## src\settings.hpp

```cpp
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

```

## src\update.hpp

```cpp
// update.hpp - self-update: check a small manifest over HTTPS, offer the new
// version, download it to a temp file and swap it in on exit.
#pragma once

#include <windows.h>

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace updater
{
// Bump this when building a release. The manifest is compared against it.
constexpr const char* kVersion = "1.3.0";

// Override with the DOTA2_LAUNCHER_UPDATE_URL environment variable when
// publishing your own build, or pass --update-url=<url> to the exe.
constexpr const char* kDefaultManifestUrl =
    "https://raw.githubusercontent.com/poluspupsik-a11y/Dota2ModLauncher/main/update.txt";

enum class Event
{
    None,
    Available,
    Downloaded,
    Error,
};

class Updater
{
public:
    ~Updater();

    void SetManifestUrl(const std::string& url) { manifestUrl_ = url; }

    // Starts a background check. Safe to call repeatedly while idle.
    void Check();

    // Downloads the announced build. Called after the user accepts.
    void Download();

    // Drains worker results. Returns Available once when a newer version is
    // found, Downloaded once the replacement file is ready, Error on failures.
    Event Poll();

    int Progress() const { return progress_.load(); }
    const std::string& AvailableVersion() const { return availableVersion_; }
    const std::string& ErrorMessage() const { return message_; }

    // Writes a tiny script that replaces the running exe after this process
    // exits, then starts the new build. Returns false if it could not be staged.
    bool Apply(const std::filesystem::path& exePath, DWORD processId);

    void Shutdown();

private:
    void RunCheck();
    void RunDownload();

    std::string manifestUrl_ = kDefaultManifestUrl;
    std::string downloadUrl_;
    std::string availableVersion_;
    std::string message_;
    std::atomic<int> progress_{0};
    std::atomic<int> result_{0}; // 0 none, 1 available, 2 downloaded, 3 error
    std::atomic<bool> busy_{false};
    std::atomic<bool> cancel_{false};
    std::thread worker_;
    std::mutex mutex_;
};
} // namespace updater

```

## src\update.cpp

```cpp
// update.cpp - HTTPS manifest check and the swap-on-exit installer.
#include "update.hpp"

#include <winhttp.h>

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace
{
namespace fs = std::filesystem;

std::vector<int> ParseVersion(const std::string& text)
{
    std::vector<int> parts;
    std::stringstream stream(text);
    std::string part;
    while (std::getline(stream, part, '.'))
    {
        parts.push_back(std::atoi(part.c_str()));
        if (parts.size() == 4) break;
    }
    while (parts.size() < 3) parts.push_back(0);
    return parts;
}

bool IsNewer(const std::string& candidate, const std::string& current)
{
    const std::vector<int> a = ParseVersion(candidate);
    const std::vector<int> b = ParseVersion(current);
    for (std::size_t i = 0; i < 3; ++i)
        if (a[i] != b[i]) return a[i] > b[i];
    return false;
}

bool HttpGet(const std::string& url, std::vector<unsigned char>& out, std::string& error)
{
    URL_COMPONENTSW parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t scheme[32]{};
    wchar_t host[256]{};
    wchar_t path[2048]{};
    parts.lpszScheme = scheme;
    parts.dwSchemeLength = 32;
    parts.lpszHostName = host;
    parts.dwHostNameLength = 256;
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = 2048;
    std::wstring wide(url.begin(), url.end());
    if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts))
    {
        error = "Invalid update URL";
        return false;
    }

    HINTERNET session = WinHttpOpen(L"Dota2ModLauncher-Updater/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == nullptr)
    {
        error = "Could not open HTTP session";
        return false;
    }
    WinHttpSetTimeouts(session, 5000, 5000, 15000, 60000);

    HINTERNET connection = WinHttpConnect(session, host, parts.nPort, 0);
    if (connection == nullptr)
    {
        error = "Could not reach update host";
        WinHttpCloseHandle(session);
        return false;
    }

    const DWORD flags = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(connection, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (request != nullptr)
    {
        // GitHub and most CDNs answer with a redirect; follow it the same way the
        // catalog downloader does, and accept a compressed body.
        DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
        WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
        DWORD decompress = WINHTTP_DECOMPRESSION_FLAG_ALL;
        WinHttpSetOption(request, WINHTTP_OPTION_DECOMPRESSION, &decompress, sizeof(decompress));
    }
    if (request == nullptr || !WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, nullptr))
    {
        error = "Update request failed";
        if (request != nullptr) WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return false;
    }

    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
    if (status != 200)
    {
        error = "Update server returned " + std::to_string(status);
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return false;
    }

    out.clear();
    DWORD available = 0;
    do
    {
        available = 0;
        if (!WinHttpQueryDataAvailable(request, &available)) break;
        if (available == 0) break;
        std::vector<unsigned char> chunk(available);
        DWORD read = 0;
        if (!WinHttpReadData(request, chunk.data(), available, &read) || read == 0) break;
        out.insert(out.end(), chunk.begin(), chunk.begin() + read);
    } while (available > 0);

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (out.empty())
    {
        error = "Update response was empty";
        return false;
    }
    return true;
}

fs::path TempExecutable()
{
    return fs::temp_directory_path() / L"Dota2ModLauncher-Update.exe";
}

// A downloaded update must be a real Windows program before it can replace the
// launcher: a captive portal or an error page can answer 200 with HTML, and that
// must never be copied over the exe.
bool LooksLikeExecutable(const std::vector<unsigned char>& bytes)
{
    if (bytes.size() < 64 * 1024) return false;
    if (bytes[0] != 'M' || bytes[1] != 'Z') return false;
    const std::size_t header = static_cast<std::size_t>(bytes[0x3C]) | (static_cast<std::size_t>(bytes[0x3D]) << 8) |
                               (static_cast<std::size_t>(bytes[0x3E]) << 16) |
                               (static_cast<std::size_t>(bytes[0x3F]) << 24);
    if (header + 4 > bytes.size()) return false;
    return bytes[header] == 'P' && bytes[header + 1] == 'E' && bytes[header + 2] == 0 && bytes[header + 3] == 0;
}
} // namespace

updater::Updater::~Updater()
{
    Shutdown();
}

void updater::Updater::Shutdown()
{
    cancel_.store(true);
    if (worker_.joinable()) worker_.join();
}

void updater::Updater::Check()
{
    if (busy_.load()) return;
    busy_.store(true);
    result_.store(0);
    progress_.store(0);
    worker_ = std::thread([this] { RunCheck(); });
}

void updater::Updater::RunCheck()
{
    std::vector<unsigned char> bytes;
    std::string error;
    const bool ok = HttpGet(manifestUrl_, bytes, error);
    if (cancel_.load())
    {
        busy_.store(false);
        return;
    }
    if (!ok)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = error;
        result_.store(3);
        busy_.store(false);
        return;
    }

    const std::string text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    std::string version;
    std::string download;
    std::stringstream stream(text);
    std::string line;
    while (std::getline(stream, line))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::size_t separator = line.find('|');
        if (separator == std::string::npos) continue;
        const std::string key = line.substr(0, separator);
        const std::string value = line.substr(separator + 1);
        if (key == "version") version = value;
        else if (key == "url") download = value;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (version.empty() || download.empty())
    {
        message_ = "Update manifest is malformed";
        result_.store(3);
    }
    else if (!IsNewer(version, kVersion))
    {
        result_.store(0);
    }
    else
    {
        availableVersion_ = version;
        downloadUrl_ = download;
        result_.store(1);
    }
    busy_.store(false);
}

void updater::Updater::Download()
{
    if (busy_.load() || downloadUrl_.empty()) return;
    busy_.store(true);
    result_.store(0);
    progress_.store(0);
    worker_ = std::thread([this] { RunDownload(); });
}

void updater::Updater::RunDownload()
{
    std::vector<unsigned char> bytes;
    std::string error;
    const bool ok = HttpGet(downloadUrl_, bytes, error);
    progress_.store(100);
    if (!ok || bytes.empty())
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = error;
        result_.store(3);
        busy_.store(false);
        return;
    }
    if (!LooksLikeExecutable(bytes))
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = "The update is not a valid executable";
        result_.store(3);
        busy_.store(false);
        return;
    }

    const fs::path target = TempExecutable();
    {
        std::ofstream output(target, std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    std::error_code fileError;
    if (!fs::is_regular_file(target, fileError))
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = "Could not save the update";
        result_.store(3);
        busy_.store(false);
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    result_.store(2);
    busy_.store(false);
}

updater::Event updater::Updater::Poll()
{
    const int result = result_.exchange(0);
    if (result == 0) return Event::None;
    if (worker_.joinable()) worker_.join();
    if (result == 1) return Event::Available;
    if (result == 2) return Event::Downloaded;
    return Event::Error;
}

bool updater::Updater::Apply(const fs::path& exePath, DWORD processId)
{
    const fs::path source = TempExecutable();
    if (!fs::is_regular_file(source)) return false;

    // A running image cannot be overwritten, but it can be renamed: Windows keeps
    // the executable mapped from the old name. Stage the new build next to it, move
    // the live exe aside, then move the new one into place. Every step is a rename
    // on the same volume, so a failure leaves a working launcher behind.
    std::error_code error;
    const fs::path staged = exePath.parent_path() / (exePath.filename().wstring() + L".new");
    const fs::path previous = exePath.parent_path() / (exePath.filename().wstring() + L".old");
    fs::remove(staged, error);
    fs::remove(previous, error);
    fs::copy_file(source, staged, fs::copy_options::overwrite_existing, error);
    if (error) return false;

    fs::rename(exePath, previous, error);
    if (error)
    {
        fs::remove(staged, error);
        return false;
    }
    fs::rename(staged, exePath, error);
    if (error)
    {
        std::error_code ignored;
        fs::rename(previous, exePath, ignored);
        return false;
    }

    fs::remove(source, error);

    // The replacement starts with --wait-pid so it never opens a second window
    // while this process is still saving settings and closing its handles.
    std::wstring command =
        L"\"" + exePath.wstring() + L"\" --wait-pid=" + std::to_wstring(static_cast<unsigned long>(processId));
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, exePath.parent_path().c_str(),
                        &startup, &process))
        return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

```

## src\embedded_resources.hpp

```cpp
#pragma once

// Contents of launcher.ini and catalog/catalog.txt, embedded in the exe so the
// launcher works from a single file without the next-to-exe data files.
extern const char kEmbeddedLauncherIni[];
extern const char kEmbeddedCatalogTxt[];

```

## src\embedded_resources.cpp

```cpp
#include "embedded_resources.hpp"
const char kEmbeddedLauncherIni[] = "language=ru\naccent=lavender\nanimations=1\ngridView=0\nsortMode=0\ninstalledOnly=0\nlaunchOptions=-novid -console -high\ngameFolder=\n";
const char kEmbeddedCatalogTxt[] = "huds-black-hud|huds|Black Hud|Black Hud.zip|huds-black-hud.jpg\nhuds-blue-web-hud|huds|Blue Web Hud|Blue Web Hud.zip|huds-blue-web-hud.jpg\nhuds-green-hud|huds|Green Hud|Green Hud.zip|huds-green-hud.jpg\nhuds-white-sora-hud|huds|White Sora Hud|White Sora Hud.zip|huds-white-sora-hud.jpg\nhuds-purple-hud|huds|Purple Hud|Purple Hud.zip|huds-purple-hud.jpg\nhuds-twilight-hud|huds|Twilight Hud|Twilight Hud.zip|huds-twilight-hud.jpg\nhuds-crimson-hud|huds|Crimson Hud|Crimson Hud.zip|huds-crimson-hud.jpg\nhuds-kawaii-hud|huds|Kawaii Hud|Kawaii Hud.zip|huds-kawaii-hud.jpg\nhuds-anime-hud|huds|Anime Hud|Anime Hud.zip|huds-anime-hud.jpg\nhuds-ken-kaneki-hud|huds|Ken Kaneki Hud|Ken Kaneki Hud.zip|huds-ken-kaneki-hud.jpg\nhuds-total-black-hud|huds|Total Black Hud|Total Black Hud.zip|huds-total-black-hud.jpg\nhuds-void-hud|huds|Void Hud|Void Hud.zip|huds-void-hud.jpg\nhuds-gotohouse-hud|huds|Gotohouse Hud|Gotohouse Hud.zip|huds-gotohouse-hud.jpg\nhuds-horror-black-hud|huds|Horror Black Hud|Horror Black Hud.zip|huds-horror-black-hud.jpg\nhuds-default-lite-hud|huds|Default Lite Hud|Default Lite Hud.zip|huds-default-lite-hud.jpg\nhuds-one-piece-hud|huds|One Piece Hud|One Piece Hud.zip|huds-one-piece-hud.jpg\nterrains-darkpoly-trees|terrains|DarkPoly & Trees|DarkPoly & Trees.zip|terrains-darkpoly-trees.jpg\nterrains-darkpoly|terrains|DarkPoly|DarkPoly.zip|terrains-darkpoly.jpg\nterrains-mossy-cobblestone|terrains|Mossy Cobblestone|Mossy Cobblestone.zip|terrains-mossy-cobblestone.jpg\nterrains-bedrock|terrains|Bedrock|Bedrock.zip|terrains-bedrock.jpg\nterrains-dark-terrain-minify|terrains|Dark Terrain Minify|Dark Terrain Minify.zip|terrains-dark-terrain-minify.jpg\nterrains-lowpoly-trees|terrains|LowPoly & Trees|LowPoly & Trees.zip|terrains-lowpoly-trees.jpg\nterrains-lowpoly|terrains|LowPoly|LowPoly.zip|terrains-lowpoly.jpg\nterrains-ti5-desert-terrain|terrains|TI5 Desert Terrain|TI5 Desert Terrain.zip|terrains-ti5-desert-terrain.jpg\nterrains-ti6-immortal-gardens|terrains|TI6 Immortal Gardens|TI6 Immortal Gardens.zip|terrains-ti6-immortal-gardens.jpg\nterrains-ti7-reefs-edge|terrains|TI7 Reefs Edge|TI7 Reefs Edge.zip|terrains-ti7-reefs-edge.jpg\nterrains-ti8-emerald-abyss|terrains|TI8 Emerald Abyss|TI8 Emerald Abyss.zip|terrains-ti8-emerald-abyss.jpg\nterrains-ti9-overgrown-empire|terrains|TI9 Overgrown Empire|TI9 Overgrown Empire.zip|terrains-ti9-overgrown-empire.jpg\nterrains-ti10-sanctum-of-the-divine|terrains|TI10 Sanctum of the Divine|TI10 Sanctum of the Divine.zip|terrains-ti10-sanctum-of-the-divine.jpg\nterrains-the-kings-new-journey|terrains|The Kings New Journey|The Kings New Journey.zip|terrains-the-kings-new-journey.jpg\nterrains-crownfall|terrains|Crownfall|Crownfall.zip|terrains-crownfall.jpg\ntrees-pumpkin-trees|trees|Pumpkin Trees|Pumpkin Trees.zip|trees-pumpkin-trees.jpg\ntrees-small-trees-minify|trees|Small Trees Minify|Small Trees Minify.zip|trees-small-trees-minify.jpg\ntrees-crystals-trees|trees|Crystals Trees|Crystals Trees.zip|trees-crystals-trees.jpg\ntrees-wooden-trees|trees|Wooden Trees|Wooden Trees.zip|trees-wooden-trees.jpg\ntrees-stone-trees|trees|Stone Trees|Stone Trees.zip|trees-stone-trees.jpg\ntrees-lowpoly-trees-v1|trees|LowPoly Trees v1|LowPoly Trees v1.zip|trees-lowpoly-trees-v1.jpg\ntrees-cartoon-trees|trees|Cartoon Trees|Cartoon Trees.zip|trees-cartoon-trees.jpg\ntrees-pine-cone-trees|trees|Pine Cone Trees|Pine Cone Trees.zip|trees-pine-cone-trees.jpg\ntrees-cone-trees|trees|Cone Trees|Cone Trees.zip|trees-cone-trees.jpg\ntrees-lowpoly-shrub-trees|trees|LowPoly Shrub Trees|LowPoly Shrub Trees.zip|trees-lowpoly-shrub-trees.jpg\ntrees-lowpoly-trees|trees|LowPoly Trees|LowPoly Trees.zip|trees-lowpoly-trees.jpg\ntrees-lowpoly-barrel-trees|trees|LowPoly Barrel Trees|LowPoly Barrel Trees.zip|trees-lowpoly-barrel-trees.jpg\ntrees-catbuns-trees|trees|Catbuns Trees|Catbuns Trees.zip|trees-catbuns-trees.jpg\ntrees-logs-trees|trees|Logs Trees|Logs Trees.zip|trees-logs-trees.jpg\ntrees-lowpoly-stumps-trees|trees|LowPoly Stumps Trees|LowPoly Stumps Trees.zip|trees-lowpoly-stumps-trees.jpg\ntrees-gravestones-trees|trees|Gravestones Trees|Gravestones Trees.zip|trees-gravestones-trees.jpg\nriver-black-river|river|Black River|Black River.zip|river-black-river.jpg\nriver-blood-river|river|Blood River|Blood River.zip|river-blood-river.jpg\nriver-blue-river|river|Blue River|Blue River.zip|river-blue-river.jpg\nriver-boiling-blood-river|river|Boiling Blood River|Boiling Blood River.zip|river-boiling-blood-river.jpg\nriver-boiling-river|river|Boiling River|Boiling River.zip|river-boiling-river.jpg\nriver-chrome-river|river|Chrome River|Chrome River.zip|river-chrome-river.jpg\nriver-cola-river|river|Cola River|Cola River.zip|river-cola-river.jpg\nriver-dry-river|river|Dry River|Dry River.zip|river-dry-river.jpg\nriver-electric-river|river|Electric River|Electric River.zip|river-electric-river.jpg\nriver-frozen-river|river|Frozen River|Frozen River.zip|river-frozen-river.jpg\nriver-gold-river|river|Gold River|Gold River.zip|river-gold-river.jpg\nriver-green-river|river|Green River|Green River.zip|river-green-river.jpg\nriver-oil-river|river|Oil River|Oil River.zip|river-oil-river.jpg\nriver-orange-river|river|Orange River|Orange River.zip|river-orange-river.jpg\nriver-pink-river|river|Pink River|Pink River.zip|river-pink-river.jpg\nriver-potion-river|river|Potion River|Potion River.zip|river-potion-river.jpg\nbackgrounds-last-match|backgrounds|Last Match|Last Match.zip|backgrounds-last-match.jpg\nbackgrounds-ulquiorra-purple|backgrounds|Ulquiorra Purple|Ulquiorra Purple.zip|backgrounds-ulquiorra-purple.jpg\nbackgrounds-brewmaster|backgrounds|Brewmaster|Brewmaster.zip|backgrounds-brewmaster.jpg\nbackgrounds-moonflower-field|backgrounds|Moonflower Field|Moonflower Field.zip|backgrounds-moonflower-field.jpg\nbackgrounds-forgotten-sword|backgrounds|Forgotten Sword|Forgotten Sword.zip|backgrounds-forgotten-sword.jpg\nbackgrounds-depressed-spongebob|backgrounds|Depressed SpongeBob|Depressed SpongeBob.zip|backgrounds-depressed-spongebob.jpg\nbackgrounds-lonely-quay|backgrounds|Lonely Quay|Lonely Quay.zip|backgrounds-lonely-quay.jpg\nbackgrounds-code-geass|backgrounds|Code Geass|Code Geass.zip|backgrounds-code-geass.jpg\nbackgrounds-winter-solitude|backgrounds|Winter Solitude|Winter Solitude.zip|backgrounds-winter-solitude.jpg\nbackgrounds-cloudy-tree|backgrounds|Cloudy Tree|Cloudy Tree.zip|backgrounds-cloudy-tree.jpg\nbackgrounds-zenitsu-white|backgrounds|Zenitsu White|Zenitsu White.zip|backgrounds-zenitsu-white.jpg\nbackgrounds-nier-automata|backgrounds|Nier Automata|Nier Automata.zip|backgrounds-nier-automata.jpg\nbackgrounds-kurumi-tokisaki|backgrounds|Kurumi Tokisaki|Kurumi Tokisaki.zip|backgrounds-kurumi-tokisaki.jpg\nbackgrounds-sad-maomao|backgrounds|Sad Maomao|Sad Maomao.zip|backgrounds-sad-maomao.jpg\nbackgrounds-dead-eyes|backgrounds|Dead Eyes|Dead Eyes.zip|backgrounds-dead-eyes.jpg\nbackgrounds-katana-in-forest|backgrounds|Katana In Forest|Katana In Forest.zip|backgrounds-katana-in-forest.jpg\nitem-effects-purple-dagon|item-effects|Purple Dagon|Purple Dagon.zip|item-effects-purple-dagon.jpg\nitem-effects-blue-dagon|item-effects|Blue Dagon|Blue Dagon.zip|item-effects-blue-dagon.jpg\nitem-effects-snow-dagon|item-effects|Snow Dagon|Snow Dagon.zip|item-effects-snow-dagon.jpg\nitem-effects-green-dagon|item-effects|Green Dagon|Green Dagon.zip|item-effects-green-dagon.jpg\nitem-effects-white-dagon|item-effects|White Dagon|White Dagon.zip|item-effects-white-dagon.jpg\nitem-effects-black-dagon|item-effects|Black Dagon|Black Dagon.zip|item-effects-black-dagon.jpg\nitem-effects-gg-iron-branch|item-effects|GG Iron Branch|GG Iron Branch.zip|item-effects-gg-iron-branch.jpg\nitem-effects-christmas-iron-branch|item-effects|Christmas Iron Branch|Christmas Iron Branch.zip|item-effects-christmas-iron-branch.jpg\nitem-effects-pink-meteor-hammer|item-effects|Pink Meteor Hammer|Pink Meteor Hammer.zip|item-effects-pink-meteor-hammer.jpg\nitem-effects-meteor-white|item-effects|Meteor White|Meteor White.zip|item-effects-meteor-white.jpg\nitem-effects-white-ethereal|item-effects|White Ethereal|White Ethereal.zip|item-effects-white-ethereal.jpg\nitem-effects-purple-hex|item-effects|Purple Hex|Purple Hex.zip|item-effects-purple-hex.jpg\nitem-effects-winter-hex|item-effects|Winter Hex|Winter Hex.zip|item-effects-winter-hex.jpg\nitem-effects-hex-is-fucking-sick|item-effects|Hex Is Fucking Sick|Hex Is Fucking Sick.zip|item-effects-hex-is-fucking-sick.jpg\nitem-effects-aegis-hearts|item-effects|Aegis Hearts|Aegis Hearts.zip|item-effects-aegis-hearts.jpg\nitem-effects-dark-bounty-rune|item-effects|Dark Bounty Rune|Dark Bounty Rune.zip|item-effects-dark-bounty-rune.jpg\nmega-kill-nedotrax-mega-kill|mega-kill|Nedotrax Mega-Kill|Nedotrax Mega-Kill.zip|mega-kill-nedotrax-mega-kill.jpg\nmega-kill-siega-mega-kill|mega-kill|Siega Mega-Kill|Siega Mega-Kill.zip|mega-kill-siega-mega-kill.jpg\nmega-kill-stray228-mega-kill|mega-kill|Stray228 Mega-Kill|Stray228 Mega-Kill.zip|mega-kill-stray228-mega-kill.jpg\nmega-kill-kunkka-tidehunter|mega-kill|Kunkka & Tidehunter|Kunkka & Tidehunter.zip|mega-kill-kunkka-tidehunter.jpg\nmega-kill-rick-morty|mega-kill|Rick & Morty|Rick & Morty.zip|mega-kill-rick-morty.jpg\nmega-kill-axe|mega-kill|Axe|Axe.zip|mega-kill-axe.jpg\nmega-kill-bristleback|mega-kill|Bristleback|Bristleback.zip|mega-kill-bristleback.jpg\nmega-kill-clockwerk|mega-kill|Clockwerk|Clockwerk.zip|mega-kill-clockwerk.jpg\nmega-kill-crystal-maiden|mega-kill|Crystal Maiden|Crystal Maiden.zip|mega-kill-crystal-maiden.jpg\nmega-kill-dark-willow|mega-kill|Dark Willow|Dark Willow.zip|mega-kill-dark-willow.jpg\nmega-kill-meepo|mega-kill|Meepo|Meepo.zip|mega-kill-meepo.jpg\nmega-kill-monkey-king|mega-kill|Monkey King|Monkey King.zip|mega-kill-monkey-king.jpg\nmega-kill-natures-prophet|mega-kill|Natures Prophet|Natures Prophet.zip|mega-kill-natures-prophet.jpg\nmega-kill-juggernaut|mega-kill|Juggernaut|Juggernaut.zip|mega-kill-juggernaut.jpg\nmega-kill-lina|mega-kill|Lina|Lina.zip|mega-kill-lina.jpg\nmega-kill-techies|mega-kill|Techies|Techies.zip|mega-kill-techies.jpg\nranged-attack-nemestice-ranged-attack|ranged-attack|Nemestice Ranged Attack|Nemestice Ranged Attack.zip|ranged-attack-nemestice-ranged-attack.jpg\nranged-attack-aghanim-ranged-attack|ranged-attack|Aghanim Ranged Attack|Aghanim Ranged Attack.zip|ranged-attack-aghanim-ranged-attack.jpg\nranged-attack-green-diretide-ranged-attack|ranged-attack|Green Diretide Ranged Attack|Green Diretide Ranged Attack.zip|ranged-attack-green-diretide-ranged-attack.jpg\nranged-attack-blue-diretide-ranged-attack|ranged-attack|Blue Diretide Ranged Attack|Blue Diretide Ranged Attack.zip|ranged-attack-blue-diretide-ranged-attack.jpg\nranged-attack-red-diretide-ranged-attack|ranged-attack|Red Diretide Ranged Attack|Red Diretide Ranged Attack.zip|ranged-attack-red-diretide-ranged-attack.jpg\nranged-attack-yellow-diretide-ranged-attack|ranged-attack|Yellow Diretide Ranged Attack|Yellow Diretide Ranged Attack.zip|ranged-attack-yellow-diretide-ranged-attack.jpg\nranged-attack-ti12-ranged-attack|ranged-attack|TI12 Ranged Attack|TI12 Ranged Attack.zip|ranged-attack-ti12-ranged-attack.jpg\nranged-attack-ti10-ranged-attack|ranged-attack|TI10 Ranged Attack|TI10 Ranged Attack.zip|ranged-attack-ti10-ranged-attack.jpg\nranged-attack-ti9-ranged-attack|ranged-attack|TI9 Ranged Attack|TI9 Ranged Attack.zip|ranged-attack-ti9-ranged-attack.jpg\nranged-attack-black-diretide-ranged-attack|ranged-attack|Black Diretide Ranged Attack|Black Diretide Ranged Attack.zip|ranged-attack-black-diretide-ranged-attack.jpg\nranged-attack-white-diretide-ranged-attack|ranged-attack|White Diretide Ranged Attack|White Diretide Ranged Attack.zip|ranged-attack-white-diretide-ranged-attack.jpg\nranged-attack-pink-diretide-ranged-attack|ranged-attack|Pink Diretide Ranged Attack|Pink Diretide Ranged Attack.zip|ranged-attack-pink-diretide-ranged-attack.jpg\ncouriers-waldi-the-faithful|couriers|Waldi the Faithful|Waldi the Faithful.zip|couriers-waldi-the-faithful.jpg\ncouriers-baby-roshan-crownfall|couriers|Baby Roshan Crownfall|Baby Roshan Crownfall.zip|couriers-baby-roshan-crownfall.jpg\ncouriers-billy-bounceback|couriers|Billy Bounceback|Billy Bounceback.zip|couriers-billy-bounceback.jpg\ncouriers-palico-odogaron|couriers|Palico Odogaron|Palico Odogaron.zip|couriers-palico-odogaron.jpg\ncouriers-ice-baby-roshan|couriers|Ice Baby Roshan|Ice Baby Roshan.zip|couriers-ice-baby-roshan.jpg\ncouriers-baby-roshan|couriers|Baby Roshan|Baby Roshan.zip|couriers-baby-roshan.jpg\ncouriers-dark-moon-baby-roshan|couriers|Dark Moon Baby Roshan|Dark Moon Baby Roshan.zip|couriers-dark-moon-baby-roshan.jpg\ncouriers-gingerbread-baby-roshan|couriers|Gingerbread Baby Roshan|Gingerbread Baby Roshan.zip|couriers-gingerbread-baby-roshan.jpg\ncouriers-baby-roshan-2018|couriers|Baby Roshan 2018|Baby Roshan 2018.zip|couriers-baby-roshan-2018.jpg\ncouriers-jade-baby-roshan|couriers|Jade Baby Roshan|Jade Baby Roshan.zip|couriers-jade-baby-roshan.jpg\ncouriers-aghanim-baby-roshan-radiant|couriers|Aghanim Baby Roshan Radiant|Aghanim Baby Roshan Radiant.zip|couriers-aghanim-baby-roshan-radiant.jpg\ncouriers-aghanim-baby-roshan-dire|couriers|Aghanim Baby Roshan Dire|Aghanim Baby Roshan Dire.zip|couriers-aghanim-baby-roshan-dire.jpg\ncouriers-baby-roshan-2017|couriers|Baby Roshan 2017|Baby Roshan 2017.zip|couriers-baby-roshan-2017.jpg\ncouriers-desert-sands-baby-roshan|couriers|Desert Sands Baby Roshan|Desert Sands Baby Roshan.zip|couriers-desert-sands-baby-roshan.jpg\ncouriers-golden-doomling|couriers|Golden Doomling|Golden Doomling.zip|couriers-golden-doomling.jpg\ncouriers-golden-seekling|couriers|Golden Seekling|Golden Seekling.zip|couriers-golden-seekling.jpg\nwards-curious-snaptrap|wards|Curious Snaptrap|Curious Snaptrap.zip|wards-curious-snaptrap.jpg\nwards-floes-tower|wards|Floes Tower|Floes Tower.zip|wards-floes-tower.jpg\nwards-trailgazer|wards|Trailgazer|Trailgazer.zip|wards-trailgazer.jpg\nwards-monty|wards|Monty|Monty.zip|wards-monty.jpg\nwards-portal|wards|Portal|Portal.zip|wards-portal.jpg\nwards-slobbering-strongbox|wards|Slobbering Strongbox|Slobbering Strongbox.zip|wards-slobbering-strongbox.jpg\nwards-trail-of-burning-doom-frozen|wards|Trail Of Burning Doom Frozen|Trail Of Burning Doom Frozen.zip|wards-trail-of-burning-doom-frozen.jpg\nwards-frostivus-frost-trailgazer|wards|Frostivus Frost Trailgazer|Frostivus Frost Trailgazer.zip|wards-frostivus-frost-trailgazer.jpg\nwards-felicitys-blessing-class-zero|wards|Felicitys Blessing Class Zero|Felicitys Blessing Class Zero.zip|wards-felicitys-blessing-class-zero.jpg\nwards-champions-aura-2014-nightmare|wards|Champions Aura 2014 Nightmare|Champions Aura 2014 Nightmare.zip|wards-champions-aura-2014-nightmare.jpg\nwards-yatoro-electric|wards|Yatoro Electric|Yatoro Electric.zip|wards-yatoro-electric.jpg\nwards-corruption-knight-statue|wards|Corruption Knight Statue|Corruption Knight Statue.zip|wards-corruption-knight-statue.jpg\nwards-frostbloom-black-pool-watcher|wards|Frostbloom Black Pool Watcher|Frostbloom Black Pool Watcher.zip|wards-frostbloom-black-pool-watcher.jpg\nwards-smoke-celestial-observatory|wards|Smoke Celestial Observatory|Smoke Celestial Observatory.zip|wards-smoke-celestial-observatory.jpg\nwards-aura-2012-neokin-faierie|wards|Aura 2012 Neokin Faierie|Aura 2012 Neokin Faierie.zip|wards-aura-2012-neokin-faierie.jpg\noptimization-default-wards|optimization|Default Wards|Default Wards.zip|optimization-default-wards.jpg\noptimization-tinker-lite-machines|optimization|Tinker Lite Machines|Tinker Lite Machines.zip|optimization-tinker-lite-machines.jpg\noptimization-no-unnecessary-map-effects|optimization|No Unnecessary Map Effects|No Unnecessary Map Effects.zip|optimization-no-unnecessary-map-effects.jpg\noptimization-no-unnecessary-models|optimization|No Unnecessary Models|No Unnecessary Models.zip|optimization-no-unnecessary-models.jpg\nversus-screens-winter-versus-screen|versus-screens|Winter Versus Screen|Winter Versus Screen.zip|versus-screens-winter-versus-screen.jpg\nversus-screens-ti9-versus-screen-i|versus-screens|TI9 Versus Screen I|TI9 Versus Screen I.zip|versus-screens-ti9-versus-screen-i.jpg\nversus-screens-ti9-versus-screen-ii|versus-screens|TI9 Versus Screen II|TI9 Versus Screen II.zip|versus-screens-ti9-versus-screen-ii.jpg\nversus-screens-nemestice-versus-screen|versus-screens|Nemestice Versus Screen|Nemestice Versus Screen.zip|versus-screens-nemestice-versus-screen.jpg\nversus-screens-ti-2024-versus-screen|versus-screens|TI 2024 Versus Screen|TI 2024 Versus Screen.zip|versus-screens-ti-2024-versus-screen.jpg\nversus-screens-muerta-versus-screen|versus-screens|Muerta Versus Screen|Muerta Versus Screen.zip|versus-screens-muerta-versus-screen.jpg\nversus-screens-diretide-versus-screen|versus-screens|Diretide Versus Screen|Diretide Versus Screen.zip|versus-screens-diretide-versus-screen.jpg\nemblems-emblem-of-the-diretide-green|emblems|Emblem of the Diretide Green|Emblem of the Diretide Green.zip|emblems-emblem-of-the-diretide-green.jpg\nemblems-emblem-of-the-diretide-blue|emblems|Emblem of the Diretide Blue|Emblem of the Diretide Blue.zip|emblems-emblem-of-the-diretide-blue.jpg\nemblems-emblem-of-the-diretide-yellow|emblems|Emblem of the Diretide Yellow|Emblem of the Diretide Yellow.zip|emblems-emblem-of-the-diretide-yellow.jpg\nemblems-emblem-of-the-diretide-red|emblems|Emblem of the Diretide Red|Emblem of the Diretide Red.zip|emblems-emblem-of-the-diretide-red.jpg\nemblems-battle-pass-2022-emblem|emblems|Battle Pass 2022 Emblem|Battle Pass 2022 Emblem.zip|emblems-battle-pass-2022-emblem.jpg\nemblems-emblem-of-the-crystal-echelon|emblems|Emblem of the Crystal Echelon|Emblem of the Crystal Echelon.zip|emblems-emblem-of-the-crystal-echelon.jpg\nemblems-emblem-of-divinity|emblems|Emblem of Divinity|Emblem of Divinity.zip|emblems-emblem-of-divinity.jpg\nemblems-nemestice-emblem|emblems|Nemestice Emblem|Nemestice Emblem.zip|emblems-nemestice-emblem.jpg\nemblems-overgrown-emblem|emblems|Overgrown Emblem|Overgrown Emblem.zip|emblems-overgrown-emblem.jpg\nemblems-aghanims-emblem|emblems|Aghanims Emblem|Aghanims Emblem.zip|emblems-aghanims-emblem.jpg\nemblems-sunken-emblem|emblems|Sunken Emblem|Sunken Emblem.zip|emblems-sunken-emblem.jpg\nemblems-bard-frog-emblem|emblems|Bard Frog Emblem|Bard Frog Emblem.zip|emblems-bard-frog-emblem.jpg\nemblems-bard-frog-emblem-v2|emblems|Bard Frog Emblem v2|Bard Frog Emblem v2.zip|emblems-bard-frog-emblem-v2.jpg\nemblems-crimson-chains-emblem|emblems|Crimson Chains Emblem|Crimson Chains Emblem.zip|emblems-crimson-chains-emblem.jpg\nemblems-emblem-of-the-diretide-black|emblems|Emblem Of The Diretide Black|Emblem Of The Diretide Black.zip|emblems-emblem-of-the-diretide-black.jpg\nemblems-emblem-of-the-diretide-white|emblems|Emblem Of The Diretide White|Emblem Of The Diretide White.zip|emblems-emblem-of-the-diretide-white.jpg\npedestal-drow-ranger-pedestal|pedestal|Drow Ranger Pedestal|Drow Ranger Pedestal.zip|pedestal-drow-ranger-pedestal.jpg\npedestal-earthshaker-pedestal|pedestal|Earthshaker Pedestal|Earthshaker Pedestal.zip|pedestal-earthshaker-pedestal.jpg\npedestal-windranger-pedestal|pedestal|Windranger Pedestal|Windranger Pedestal.zip|pedestal-windranger-pedestal.jpg\npedestal-snow-pedestal|pedestal|Snow Pedestal|Snow Pedestal.zip|pedestal-snow-pedestal.jpg\npedestal-earthshaker-burning-pedestal|pedestal|Earthshaker Burning Pedestal|Earthshaker Burning Pedestal.zip|pedestal-earthshaker-burning-pedestal.jpg\npedestal-pedestal-grand-abscession|pedestal|Pedestal Grand Abscession|Pedestal Grand Abscession.zip|pedestal-pedestal-grand-abscession.jpg\npedestal-pedestal-feast-abscession|pedestal|Pedestal Feast Abscession|Pedestal Feast Abscession.zip|pedestal-pedestal-feast-abscession.jpg\npedestal-dark-carnaval-pedestal|pedestal|Dark Carnaval Pedestal|Dark Carnaval Pedestal.zip|pedestal-dark-carnaval-pedestal.jpg\npedestal-pedestal-shadow-fiend|pedestal|Pedestal Shadow Fiend|Pedestal Shadow Fiend.zip|pedestal-pedestal-shadow-fiend.jpg\npedestal-tidehunter-arcana-pedestal|pedestal|Tidehunter Arcana Pedestal|Tidehunter Arcana Pedestal.zip|pedestal-tidehunter-arcana-pedestal.jpg\npedestal-claszian-apostasy-pedestal|pedestal|Claszian Apostasy Pedestal|Claszian Apostasy Pedestal.zip|pedestal-claszian-apostasy-pedestal.jpg\npedestal-pedestal-v1|pedestal|Pedestal V1|Pedestal V1.zip|pedestal-pedestal-v1.jpg\npedestal-arcana-vengeful-spirit-pedest|pedestal|Arcana Vengeful Spirit Pedest|Arcana Vengeful Spirit Pedest.zip|pedestal-arcana-vengeful-spirit-pedest.jpg\npedestal-queen-of-pain-arcane-pedestal|pedestal|Queen Of Pain Arcane Pedestal|Queen Of Pain Arcane Pedestal.zip|pedestal-queen-of-pain-arcane-pedestal.jpg\nranks-imperial-medals|ranks|Imperial Medals|Imperial Medals.zip|ranks-imperial-medals.jpg\nranks-flaming-medals|ranks|Flaming Medals|Flaming Medals.zip|ranks-flaming-medals.jpg\nranks-void-medals|ranks|Void Medals|Void Medals.zip|ranks-void-medals.jpg\nranks-bear-medals|ranks|Bear Medals|Bear Medals.zip|ranks-bear-medals.jpg\nranks-azur-lane-medals|ranks|Azur Lane Medals|Azur Lane Medals.zip|ranks-azur-lane-medals.jpg\nranks-slates-of-the-damned|ranks|Slates of the Damned|Slates of the Damned.zip|ranks-slates-of-the-damned.jpg\nranks-umbrella-medals|ranks|Umbrella Medals|Umbrella Medals.zip|ranks-umbrella-medals.jpg\nranks-normis-rank-icons|ranks|Normis Rank Icons|Normis Rank Icons.zip|ranks-normis-rank-icons.jpg\nranks-immortal-ranks|ranks|Immortal Ranks|Immortal Ranks.zip|ranks-immortal-ranks.jpg\nranks-battle-icons|ranks|Battle Icons|Battle Icons.zip|ranks-battle-icons.jpg\nranks-chess-ranks|ranks|Chess Ranks|Chess Ranks.zip|ranks-chess-ranks.jpg\nranks-rose-chinese-medals|ranks|Rose Chinese Medals|Rose Chinese Medals.zip|ranks-rose-chinese-medals.jpg\nranks-immortal-ranks-ii|ranks|Immortal Ranks Ii|Immortal Ranks Ii.zip|ranks-immortal-ranks-ii.jpg\nshaders-aghanim-labyrinth|shaders|Aghanim Labyrinth|Aghanim Labyrinth.zip|shaders-aghanim-labyrinth.jpg\nshaders-aghanim-purple|shaders|Aghanim Purple|Aghanim Purple.zip|shaders-aghanim-purple.jpg\nshaders-aghanim-peach|shaders|Aghanim Peach|Aghanim Peach.zip|shaders-aghanim-peach.jpg\nshaders-aghanim-white|shaders|Aghanim White|Aghanim White.zip|shaders-aghanim-white.jpg\nshaders-aghanim-green|shaders|Aghanim Green|Aghanim Green.zip|shaders-aghanim-green.jpg\nshaders-aghanim-red|shaders|Aghanim Red|Aghanim Red.zip|shaders-aghanim-red.jpg\nshaders-wave-purple|shaders|Wave Purple|Wave Purple.zip|shaders-wave-purple.jpg\nshaders-wave-peach|shaders|Wave Peach|Wave Peach.zip|shaders-wave-peach.jpg\nshaders-wave-white|shaders|Wave White|Wave White.zip|shaders-wave-white.jpg\nshaders-wave-green|shaders|Wave Green|Wave Green.zip|shaders-wave-green.jpg\nshaders-wave-red|shaders|Wave Red|Wave Red.zip|shaders-wave-red.jpg\nshaders-diretide-outline|shaders|Diretide (outline)|Diretide (outline).zip|shaders-diretide-outline.jpg\nshaders-purple-outline|shaders|Purple Outline|Purple Outline.zip|shaders-purple-outline.jpg\nshaders-wave-lite-blue|shaders|Wave Lite Blue|Wave Lite Blue.zip|shaders-wave-lite-blue.jpg\nshaders-wave-lite-aqua|shaders|Wave Lite Aqua|Wave Lite Aqua.zip|shaders-wave-lite-aqua.jpg\nshaders-wave-lite-pink|shaders|Wave Lite Pink|Wave Lite Pink.zip|shaders-wave-lite-pink.jpg\nannouncers-kunkka-tidehunter|announcers|Kunkka & Tidehunter|Kunkka & Tidehunter.zip|announcers-kunkka-tidehunter.jpg\nannouncers-meepo|announcers|Meepo|Meepo.zip|announcers-meepo.jpg\nannouncers-lina|announcers|Lina|Lina.zip|announcers-lina.jpg\nannouncers-dark-willow|announcers|Dark Willow|Dark Willow.zip|announcers-dark-willow.jpg\nannouncers-darkest-dungeon|announcers|Darkest Dungeon|Darkest Dungeon.zip|announcers-darkest-dungeon.jpg\nannouncers-voice-of-the-international|announcers|Voice of The International|Voice of The International.zip|announcers-voice-of-the-international.jpg\nannouncers-tusk|announcers|Tusk|Tusk.zip|announcers-tusk.jpg\nannouncers-viperr-announcer|announcers|Viperr Announcer|Viperr Announcer.zip|announcers-viperr-announcer.jpg\nmusic-thefatrat-warrior|music|TheFatRat Warrior|TheFatRat Warrior.zip|music-thefatrat-warrior.jpg\nmusic-jj-lin-timekeeper|music|JJ Lin Timekeeper|JJ Lin Timekeeper.zip|music-jj-lin-timekeeper.jpg\nmusic-deadmau5-dieback|music|deadmau5 dieback|deadmau5 dieback.zip|music-deadmau5-dieback.jpg\nmusic-elemental-fury|music|Elemental Fury|Elemental Fury.zip|music-elemental-fury.jpg\nmusic-heroes-within|music|Heroes Within|Heroes Within.zip|music-heroes-within.jpg\nmusic-humanity-last-breath|music|Humanity Last Breath|Humanity Last Breath.zip|music-humanity-last-breath.jpg\nmusic-dire-shred|music|Dire Shred|Dire Shred.zip|music-dire-shred.jpg\nmusic-the-international-2019|music|The International 2019|The International 2019.zip|music-the-international-2019.jpg\nmusic-the-international-2014|music|The International 2014|The International 2014.zip|music-the-international-2014.jpg\nmusic-the-international-2015|music|The International 2015|The International 2015.zip|music-the-international-2015.jpg\nmusic-the-international-2016|music|The International 2016|The International 2016.zip|music-the-international-2016.jpg\nmusic-the-international-2017|music|The International 2017|The International 2017.zip|music-the-international-2017.jpg\nmusic-the-international-10|music|The International 10|The International 10.zip|music-the-international-10.jpg\nmusic-northern-winds|music|Northern Winds|Northern Winds.zip|music-northern-winds.jpg\nmusic-magic-sticks-of-dynamite|music|Magic Sticks of Dynamite|Magic Sticks of Dynamite.zip|music-magic-sticks-of-dynamite.jpg\nmusic-terraria-music|music|Terraria Music|Terraria Music.zip|music-terraria-music.jpg\ncreeps-nemestice-radiant-creeps|creeps|Nemestice Radiant Creeps|Nemestice Radiant Creeps.zip|creeps-nemestice-radiant-creeps.jpg\ncreeps-woodland-radiant-creeps|creeps|Woodland Radiant Creeps|Woodland Radiant Creeps.zip|creeps-woodland-radiant-creeps.jpg\ncreeps-crownfall-radiant-creeps|creeps|Crownfall Radiant Creeps|Crownfall Radiant Creeps.zip|creeps-crownfall-radiant-creeps.jpg\ncreeps-diretide-radiant-creeps|creeps|Diretide Radiant Creeps|Diretide Radiant Creeps.zip|creeps-diretide-radiant-creeps.jpg\ncreeps-pine-radiant-creeps|creeps|Pine Radiant Creeps|Pine Radiant Creeps.zip|creeps-pine-radiant-creeps.jpg\ncreeps-ussr-radiant-creeps|creeps|USSR Radiant Creeps|USSR Radiant Creeps.zip|creeps-ussr-radiant-creeps.jpg\ncreeps-dark-carnival-radiant-creeps|creeps|Dark Carnival Radiant Creeps|Dark Carnival Radiant Creeps.zip|creeps-dark-carnival-radiant-creeps.jpg\ncreeps-warcraft-iii-radiant|creeps|Warcraft III Radiant|Warcraft III Radiant.zip|creeps-warcraft-iii-radiant.jpg\ncreeps-nemestice-dire-creeps|creeps|Nemestice Dire Creeps|Nemestice Dire Creeps.zip|creeps-nemestice-dire-creeps.jpg\ncreeps-woodland-dire-creeps|creeps|Woodland Dire Creeps|Woodland Dire Creeps.zip|creeps-woodland-dire-creeps.jpg\ncreeps-crownfall-dire-creeps|creeps|Crownfall Dire Creeps|Crownfall Dire Creeps.zip|creeps-crownfall-dire-creeps.jpg\ncreeps-diretide-dire-creeps|creeps|Diretide Dire Creeps|Diretide Dire Creeps.zip|creeps-diretide-dire-creeps.jpg\ncreeps-pine-dire-creeps|creeps|Pine Dire Creeps|Pine Dire Creeps.zip|creeps-pine-dire-creeps.jpg\ncreeps-dark-carnival-dire-creeps|creeps|Dark Carnival Dire Creeps|Dark Carnival Dire Creeps.zip|creeps-dark-carnival-dire-creeps.jpg\ntowers-holiday-radiant-tower|towers|Holiday Radiant Tower|Holiday Radiant Tower.zip|towers-holiday-radiant-tower.jpg\ntowers-warcraft-iii-radiant|towers|Warcraft III Radiant|Warcraft III Radiant.zip|towers-warcraft-iii-radiant.jpg\ntowers-declaration-of-the-divine-light|towers|Declaration of the Divine Light|Declaration of the Divine Light.zip|towers-declaration-of-the-divine-light.jpg\ntowers-grasp-of-the-elder-gods-radiant|towers|Grasp of the Elder Gods Radiant|Grasp of the Elder Gods Radiant.zip|towers-grasp-of-the-elder-gods-radiant.jpg\ntowers-guardians-of-the-lost-path-radiant|towers|Guardians of the Lost Path Radiant|Guardians of the Lost Path Radiant.zip|towers-guardians-of-the-lost-path-radiant.jpg\ntowers-stoneclaw-scavengers-radiant|towers|Stoneclaw Scavengers Radiant|Stoneclaw Scavengers Radiant.zip|towers-stoneclaw-scavengers-radiant.jpg\ntowers-crownfall-radiant|towers|Crownfall Radiant|Crownfall Radiant.zip|towers-crownfall-radiant.jpg\ntowers-warcraft-iii-dire|towers|Warcraft III Dire|Warcraft III Dire.zip|towers-warcraft-iii-dire.jpg\ntowers-declaration-of-the-divine-shadow|towers|Declaration of the Divine Shadow|Declaration of the Divine Shadow.zip|towers-declaration-of-the-divine-shadow.jpg\ntowers-grasp-of-the-elder-gods-dire|towers|Grasp of the Elder Gods Dire|Grasp of the Elder Gods Dire.zip|towers-grasp-of-the-elder-gods-dire.jpg\ntowers-guardians-of-the-lost-path-dire|towers|Guardians of the Lost Path Dire|Guardians of the Lost Path Dire.zip|towers-guardians-of-the-lost-path-dire.jpg\ntowers-stoneclaw-scavengers-dire|towers|Stoneclaw Scavengers Dire|Stoneclaw Scavengers Dire.zip|towers-stoneclaw-scavengers-dire.jpg\ntowers-crownfall-dire|towers|Crownfall Dire|Crownfall Dire.zip|towers-crownfall-dire.jpg\ntowers-declaration-of-the-divine-cyan|towers|Declaration of the Divine Cyan|Declaration of the Divine Cyan.zip|towers-declaration-of-the-divine-cyan.jpg\nroshan-aghanims-roshan|roshan|Aghanims Roshan|Aghanims Roshan.zip|roshan-aghanims-roshan.jpg\nroshan-greevil-grief-roshan|roshan|Greevil Grief Roshan|Greevil Grief Roshan.zip|roshan-greevil-grief-roshan.jpg\nroshan-winter-roshan|roshan|Winter Roshan|Winter Roshan.zip|roshan-winter-roshan.jpg\nroshan-desert-roshan|roshan|Desert Roshan|Desert Roshan.zip|roshan-desert-roshan.jpg\nroshan-gardens-roshan|roshan|Gardens Roshan|Gardens Roshan.zip|roshan-gardens-roshan.jpg\nroshan-golden-roshan|roshan|Golden Roshan|Golden Roshan.zip|roshan-golden-roshan.jpg\nroshan-journey-roshan|roshan|Journey Roshan|Journey Roshan.zip|roshan-journey-roshan.jpg\nroshan-reef-roshan|roshan|Reef Roshan|Reef Roshan.zip|roshan-reef-roshan.jpg\nroshan-santa-hat-roshan|roshan|Santa Hat Roshan|Santa Hat Roshan.zip|roshan-santa-hat-roshan.jpg\nroshan-cosmic-roshan|roshan|Cosmic Roshan|Cosmic Roshan.zip|roshan-cosmic-roshan.jpg\nroshan-eternal-roshan|roshan|Eternal Roshan|Eternal Roshan.zip|roshan-eternal-roshan.jpg\nroshan-warcraft-iii-roshan|roshan|Warcraft III Roshan|Warcraft III Roshan.zip|roshan-warcraft-iii-roshan.jpg\nroshan-kaban-roshan-wow|roshan|Kaban Roshan Wow|Kaban Roshan Wow.zip|roshan-kaban-roshan-wow.jpg\nroshan-aghanims-roshan-hat|roshan|Aghanims Roshan Hat|Aghanims Roshan Hat.zip|roshan-aghanims-roshan-hat.jpg\nroshan-cosmic-roshan-hat|roshan|Cosmic Roshan Hat|Cosmic Roshan Hat.zip|roshan-cosmic-roshan-hat.jpg\nroshan-eternal-roshan-hat|roshan|Eternal Roshan Hat|Eternal Roshan Hat.zip|roshan-eternal-roshan-hat.jpg\nherofx-sniper-ardalan-interdictor|herofx|Sniper Ardalan Interdictor|Sniper Ardalan Interdictor.zip|herofx-sniper-ardalan-interdictor.jpg\nherofx-enigma-world-chasm-artifact|herofx|Enigma World Chasm Artifact|Enigma World Chasm Artifact.zip|herofx-enigma-world-chasm-artifact.jpg\nherofx-huskar-white-screen-effect|herofx|Huskar White Screen Effect|Huskar White Screen Effect.zip|herofx-huskar-white-screen-effect.jpg\nherofx-lifestealer-golden-effects|herofx|Lifestealer Golden Effects|Lifestealer Golden Effects.zip|herofx-lifestealer-golden-effects.jpg\nherofx-keeper-of-the-light-northlight-illuminance|herofx|Keeper of the Light Northlight Illuminance|Keeper of the Light Northlight Illuminance.zip|herofx-keeper-of-the-light-northlight-illuminance.jpg\nherofx-ancient-apparition-shatterblast|herofx|Ancient Apparition Shatterblast|Ancient Apparition Shatterblast.zip|herofx-ancient-apparition-shatterblast.jpg\nherofx-grimstroke-old-effects|herofx|Grimstroke Old Effects|Grimstroke Old Effects.zip|herofx-grimstroke-old-effects.jpg\nherofx-broodmother-bee-swarm|herofx|Broodmother Bee Swarm|Broodmother Bee Swarm.zip|herofx-broodmother-bee-swarm.jpg\n";
```

## src\embedded_previews.hpp

```cpp
#pragma once

#include <string>
#include <vector>

// Looks up a preview embedded in the exe by the mod file name (without .vpk).
bool GetEmbeddedPreview(const std::string& name, std::vector<unsigned char>& out);

// Looks up a store preview embedded in the exe by its file name (with .jpg).
bool GetEmbeddedStorePreview(const std::string& name, std::vector<unsigned char>& out);

```

## src\theme.hpp

```cpp
// theme.hpp - the palette, the motion, and the small formatting helpers every
// screen shares. Nothing here knows about LauncherApp; ui.cpp and app.cpp both
// include it, so a colour can never be invented twice.
#pragma once

#include <windows.h>
#include <tlhelp32.h>

#include <imgui.h>

#include "i18n.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include <string>

#include "texture.hpp"

namespace ui
{
// ---- palette -----------------------------------------------------------------
// The window is built from these four greys and one accent; every other colour is
// derived, so a different accent choice in settings repaints the whole app.
constexpr ImU32 kOnPrimary = IM_COL32(23, 16, 43, 255);
constexpr ImU32 kDeep = IM_COL32(9, 7, 15, 255);
constexpr ImU32 kBase = IM_COL32(18, 15, 29, 255);
constexpr ImU32 kSurface = IM_COL32(31, 27, 45, 255);
constexpr ImU32 kSurfaceHover = IM_COL32(40, 35, 56, 255);
constexpr ImU32 kSurfaceSolid = IM_COL32(25, 21, 38, 255);
constexpr ImU32 kSurfaceLow = IM_COL32(22, 18, 33, 255);
constexpr ImU32 kBorder = IM_COL32(255, 255, 255, 26);
constexpr ImU32 kBorderStrong = IM_COL32(255, 255, 255, 51);
constexpr ImU32 kText = IM_COL32(231, 224, 249, 255);
constexpr ImU32 kTextMuted = IM_COL32(202, 194, 220, 255);
constexpr ImU32 kTextFaint = IM_COL32(148, 141, 170, 255);
constexpr ImU32 kSuccess = IM_COL32(43, 255, 163, 255);
constexpr ImU32 kSuccessDim = IM_COL32(43, 255, 163, 36);
constexpr ImU32 kDanger = IM_COL32(255, 180, 171, 255);
constexpr ImU32 kWarning = IM_COL32(252, 211, 77, 255);
constexpr ImU32 kPlay = IM_COL32(78, 207, 124, 255);
constexpr ImU32 kPlayHover = IM_COL32(95, 226, 141, 255);

// Glass layer: the same translucent plate is used for every panel, pill and card.
constexpr ImU32 kGlass = IM_COL32(28, 23, 43, 176);
constexpr ImU32 kGlassStrong = IM_COL32(34, 28, 52, 224);
constexpr ImU32 kGlassEdge = IM_COL32(255, 255, 255, 38);
constexpr ImU32 kNeonCyan = IM_COL32(120, 244, 255, 255);
constexpr ImU32 kNeonPink = IM_COL32(255, 138, 214, 255);

// ---- colour maths --------------------------------------------------------------
inline ImU32 Fade(ImU32 colour, float alpha)
{
    const float clamped = std::clamp(alpha, 0.0f, 1.0f);
    return (colour & 0x00FFFFFFu) |
           (static_cast<ImU32>(((colour >> 24) & 0xFF) * clamped) << 24);
}

inline ImU32 Mix(ImU32 a, ImU32 b, float t)
{
    const float clamped = std::clamp(t, 0.0f, 1.0f);
    auto channel = [clamped](ImU32 x, ImU32 y, int shift) {
        const float first = static_cast<float>((x >> shift) & 0xFF);
        const float second = static_cast<float>((y >> shift) & 0xFF);
        return static_cast<ImU32>(first + (second - first) * clamped) << shift;
    };
    return channel(a, b, 0) | channel(a, b, 8) | channel(a, b, 16) | channel(a, b, 24);
}

inline ImVec4 ToVec4(ImU32 colour)
{
    return ImVec4(((colour >> 0) & 0xFF) / 255.0f, ((colour >> 8) & 0xFF) / 255.0f,
                  ((colour >> 16) & 0xFF) / 255.0f, ((colour >> 24) & 0xFF) / 255.0f);
}

inline ImU32 Accent = IM_COL32(211, 194, 255, 255);

inline ImU32 Primary() { return Accent; }
inline ImU32 PrimaryHover() { return Mix(Accent, IM_COL32(255, 255, 255, 255), 0.30f); }
inline ImU32 PrimarySoft() { return Mix(Accent, IM_COL32(255, 255, 255, 255), 0.16f); }
inline ImU32 PrimaryDim() { return Fade(Accent, 0.12f); }

inline void SetAccent(const std::string& id)
{
    if (id == "mint") Accent = IM_COL32(120, 245, 200, 255);
    else if (id == "sky") Accent = IM_COL32(140, 200, 255, 255);
    else if (id == "rose") Accent = IM_COL32(255, 170, 210, 255);
    else if (id == "amber") Accent = IM_COL32(252, 211, 130, 255);
    else Accent = IM_COL32(211, 194, 255, 255);
}

// ---- motion --------------------------------------------------------------------
// Entering is ease-out, leaving is shorter: dismissing feels immediate while
// appearing feels placed.
constexpr float kDurFast = 0.12f;
constexpr float kDurBase = 0.22f;
constexpr float kDurSlow = 0.40f;

inline float EaseOut(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    const float inverse = 1.0f - t;
    return 1.0f - inverse * inverse * inverse;
}

inline float Approach(float current, float target, float deltaTime, float duration)
{
    if (duration <= 0.0f)
        return target;
    const float step = deltaTime / duration;
    if (current < target)
        return std::min(target, current + step);
    return std::max(target, current - step);
}

// Overshoot on the way in: the small bounce is what makes a panel feel placed
// rather than merely shown.
inline float EaseOutBack(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    constexpr float c1 = 1.70158f;
    constexpr float c3 = c1 + 1.0f;
    const float p = t - 1.0f;
    return 1.0f + c3 * p * p * p + c1 * p * p;
}

// A critically-ish damped spring. Substepped so a slow frame cannot explode it.
struct Spring
{
    float value = 0.0f;
    float velocity = 0.0f;

    void Update(float target, float deltaTime, float stiffness = 175.0f, float damping = 23.0f)
    {
        if (deltaTime <= 0.0f)
        {
            value = target;
            velocity = 0.0f;
            return;
        }
        const int steps = std::clamp(static_cast<int>(deltaTime / 0.008f) + 1, 1, 8);
        const float step = deltaTime / static_cast<float>(steps);
        for (int i = 0; i < steps; ++i)
        {
            velocity += ((target - value) * stiffness - velocity * damping) * step;
            value += velocity * step;
        }
        if (std::fabs(value - target) < 0.001f && std::fabs(velocity) < 0.001f)
        {
            value = target;
            velocity = 0.0f;
        }
    }
};

// Soft radial light, built from nested discs because ImGui has no gradient brush.
inline void AddGlow(ImDrawList* list, const ImVec2& centre, float radius, ImU32 colour, int layers = 9,
                    float strength = 0.045f)
{
    for (int layer = layers; layer > 0; --layer)
    {
        const float t = static_cast<float>(layer) / static_cast<float>(layers);
        list->AddCircleFilled(centre, radius * t, Fade(colour, strength * (1.0f - t * 0.28f)), 40);
    }
}

// The frosted plate used across the whole interface: shadow, translucent body,
// a top light catch and a hairline that picks up the current accent.
inline void AddGlass(ImDrawList* list, const ImVec2& min, const ImVec2& max, float rounding, ImU32 fill,
                     ImU32 accent, float glow = 0.0f)
{
    if (glow > 0.0f)
    {
        for (int ring = 5; ring > 0; --ring)
        {
            const float spread = static_cast<float>(ring) * 2.5f;
            list->AddRect(ImVec2(min.x - spread, min.y - spread), ImVec2(max.x + spread, max.y + spread),
                          Fade(accent, glow / static_cast<float>(ring)), rounding + spread);
        }
    }
    list->AddRectFilled(min, max, fill, rounding);
    list->AddRectFilled(min, ImVec2(max.x, min.y + std::max(1.0f, rounding * 0.55f)), Fade(IM_COL32_WHITE, 0.055f),
                        rounding, ImDrawFlags_RoundCornersTop);
    list->AddRect(min, max, kGlassEdge, rounding);
    list->AddRect(min, max, Fade(accent, 0.20f), rounding);
}

// Letter-spaced small caps: cheap, but it changes the feel of every label.
inline float DrawSpacedText(ImDrawList* list, ImVec2 position, const char* text, ImU32 colour, float spacing)
{
    const ImVec2 start = position;
    // Step by UTF-8 code point, not by byte: Cyrillic and Chinese labels must stay
    // readable instead of turning into a row of replacement marks.
    const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
    while (*cursor != 0)
    {
        int length = 1;
        if (*cursor >= 0xF0) length = 4;
        else if (*cursor >= 0xE0) length = 3;
        else if (*cursor >= 0xC0) length = 2;
        char glyph[5] = {};
        std::memcpy(glyph, cursor, static_cast<std::size_t>(length));
        list->AddText(position, colour, glyph);
        position.x += ImGui::CalcTextSize(glyph).x + spacing;
        cursor += length;
    }
    return position.x - start.x;
}

// ---- text ----------------------------------------------------------------------
// ImDrawList::AddText takes a finished string only (its printf overload is off in
// this build), so anything with a format is formatted here first.
inline std::string Format(const char* text, ...)
{
    char buffer[1024]{};
    va_list arguments;
    va_start(arguments, text);
    vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, text, arguments);
    va_end(arguments);
    return std::string(buffer);
}

inline std::string Lowercase(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(::tolower(c)); });
    return text;
}

inline std::string ToUtf8(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, result.data(), length, nullptr, nullptr);
    result.resize(static_cast<std::size_t>(length) - 1);
    return result;
}

inline std::wstring ToWide(const std::string& text)
{
    if (text.empty())
        return {};
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, result.data(), length);
    result.resize(static_cast<std::size_t>(length) - 1);
    return result;
}

inline std::string FormatSize(std::uint64_t bytes)
{
    char buffer[64]{};
    if (bytes >= 1024ull * 1024ull * 1024ull)
        sprintf_s(buffer, "%.2f GB", static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
    else if (bytes >= 1024ull * 1024ull)
        sprintf_s(buffer, "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    else
        sprintf_s(buffer, "%.0f KB", static_cast<double>(bytes) / 1024.0);
    return buffer;
}

inline std::string PrettyName(const std::string& raw)
{
    std::string name = raw;
    std::replace(name.begin(), name.end(), '.', ' ');
    std::replace(name.begin(), name.end(), '_', ' ');
    bool upper = true;
    for (char& c : name)
    {
        if (upper && c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 32);
        upper = (c == ' ');
    }
    return name;
}

// ---- categories ----------------------------------------------------------------
// One list of categories for the rail, the chips and the store, with one accent hue
// each: the reference catalog tints a card's chip by the section it came from.
struct CategoryDef
{
    const char* id;
    const char* label;
    ImU32 accent;
};

inline const CategoryDef kCategories[] = {
    {"hud", "HUD", IM_COL32(140, 200, 255, 255)},
    {"terrain", "Terrain", IM_COL32(150, 235, 170, 255)},
    {"menu", "Menu", IM_COL32(255, 190, 140, 255)},
    {"cursor", "Cursor", IM_COL32(255, 170, 210, 255)},
    {"font", "Font", IM_COL32(190, 175, 255, 255)},
    {"optimization", "Optimization", IM_COL32(252, 211, 77, 255)},
    {"trees", "Trees", IM_COL32(150, 235, 170, 255)},
    {"river", "River", IM_COL32(120, 210, 255, 255)},
    {"effects", "Effects", IM_COL32(255, 160, 160, 255)},
    {"megakill", "Mega-kill", IM_COL32(255, 140, 200, 255)},
    {"courier", "Couriers", IM_COL32(255, 210, 140, 255)},
    {"ward", "Wards", IM_COL32(170, 255, 190, 255)},
    {"emblem", "Emblems", IM_COL32(200, 175, 255, 255)},
    {"versus", "Versus screens", IM_COL32(160, 200, 255, 255)},
    {"pedestal", "Pedestals", IM_COL32(255, 190, 160, 255)},
    {"ranks", "Ranks", IM_COL32(255, 230, 150, 255)},
    {"shaders", "Shaders", IM_COL32(180, 220, 255, 255)},
    {"announcer", "Announcers", IM_COL32(255, 170, 170, 255)},
    {"music", "Music", IM_COL32(190, 190, 255, 255)},
    {"creeps", "Creeps", IM_COL32(180, 225, 160, 255)},
    {"towers", "Towers", IM_COL32(210, 210, 230, 255)},
    {"roshan", "Roshan", IM_COL32(240, 160, 160, 255)},
    {"other", "Other", IM_COL32(200, 200, 220, 255)},
};

inline const std::size_t kCategoryCount = sizeof(kCategories) / sizeof(kCategories[0]);

inline ImU32 AccentFor(const std::string& categoryId)
{
    for (const CategoryDef& def : kCategories)
        if (categoryId == def.id)
            return def.accent;
    return IM_COL32(200, 200, 220, 255);
}

// The label the screen shows: the table above, translated when the app is in Russian or
// Chinese. The English label stays the key, so a category never loses its identity.
inline const char* LabelFor(const std::string& categoryId)
{
    for (const CategoryDef& def : kCategories)
        if (categoryId == def.id)
            return ::Tr(def.label);
    return ::Tr("Other");
}

// The catalog's own category names, folded into the shorter set above.
inline std::string CategoryFromCatalog(const std::string& catalogCategory)
{
    if (catalogCategory == "huds") return "hud";
    if (catalogCategory == "terrains") return "terrain";
    if (catalogCategory == "backgrounds") return "menu";
    if (catalogCategory == "cursors") return "cursor";
    if (catalogCategory == "fonts") return "font";
    if (catalogCategory == "trees") return "trees";
    if (catalogCategory == "river") return "river";
    if (catalogCategory == "item-effects" || catalogCategory == "herofx") return "effects";
    if (catalogCategory == "optimization") return "optimization";
    if (catalogCategory == "mega-kill") return "megakill";
    if (catalogCategory == "couriers") return "courier";
    if (catalogCategory == "wards") return "ward";
    if (catalogCategory == "emblems") return "emblem";
    if (catalogCategory == "versus-screens") return "versus";
    if (catalogCategory == "pedestal") return "pedestal";
    if (catalogCategory == "ranks") return "ranks";
    if (catalogCategory == "shaders") return "shaders";
    if (catalogCategory == "announcers") return "announcer";
    if (catalogCategory == "music") return "music";
    if (catalogCategory == "creeps") return "creeps";
    if (catalogCategory == "towers") return "towers";
    if (catalogCategory == "roshan") return "roshan";
    if (catalogCategory == "ranged-attack") return "effects";
    return "other";
}

// The catalog's own names spelled for the reader: the store prints one under every card,
// and "huds" beside a big HUD chip reads like a database dumping a column.
inline const char* CatalogLabel(const std::string& catalogCategory)
{
    return LabelFor(CategoryFromCatalog(catalogCategory));
}

// A category guessed from a file name when the sidecar is missing.
inline std::string CategoryFromName(const std::string& name)
{
    const std::string lower = Lowercase(name);
    if (lower.find("terrain") != std::string::npos || lower.find("map") != std::string::npos)
        return "Terrain";
    if (lower.find("hud") != std::string::npos)
        return "HUD";
    if (lower.find("background") != std::string::npos || lower.find("menu") != std::string::npos)
        return "Menu";
    if (lower.find("cursor") != std::string::npos)
        return "Cursor";
    if (lower.find("font") != std::string::npos)
        return "Font";
    if (lower.find("tree") != std::string::npos)
        return "Trees";
    if (lower.find("river") != std::string::npos)
        return "River";
    if (lower.find("optimization") != std::string::npos || lower.find("effects") != std::string::npos)
        return "Optimization";
    if (lower.find("dagon") != std::string::npos || lower.find("ranged") != std::string::npos)
        return "Effects";
    if (lower.find("mega") != std::string::npos || lower.find("kill") != std::string::npos)
        return "Mega-kill";
    if (lower.find("ward") != std::string::npos)
        return "Wards";
    if (lower.find("courier") != std::string::npos)
        return "Couriers";
    if (lower.find("emblem") != std::string::npos)
        return "Emblems";
    if (lower.find("rank") != std::string::npos || lower.find("medal") != std::string::npos)
        return "Ranks";
    if (lower.find("announcer") != std::string::npos)
        return "Announcers";
    if (lower.find("music") != std::string::npos)
        return "Music";
    if (lower.find("creep") != std::string::npos)
        return "Creeps";
    if (lower.find("tower") != std::string::npos)
        return "Towers";
    if (lower.find("roshan") != std::string::npos)
        return "Roshan";
    if (lower.find("versus") != std::string::npos)
        return "Versus screens";
    if (lower.find("pedestal") != std::string::npos)
        return "Pedestals";
    return "Other";
}

inline std::string CategoryIdOf(const std::string& label)
{
    const std::string lower = Lowercase(label);
    for (const CategoryDef& def : kCategories)
        if (lower == Lowercase(def.label))
            return def.id;
    // sidecars written by hand may hold an id already
    for (const CategoryDef& def : kCategories)
        if (lower == def.id)
            return def.id;
    // Older sidecars (and the catalog's own category names) keep the plural or
    // dashed spelling: "huds", "backgrounds", "item-effects", "mega-kill",
    // "ranged-attack", "terrains". Fold those through the same table the store uses.
    const std::string mapped = CategoryFromCatalog(lower);
    if (mapped != "other")
        return mapped;
    return "other";
}

// ---- drawing -------------------------------------------------------------------
// A heading in the shape the reference app uses for a section: a rule running to the
// right edge, and the count on its far end.
inline void SectionHeading(const char* label, ImU32 colour)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    drawList->AddText(pos, colour, label);
    const float textWidth = ImGui::CalcTextSize(label).x;
    const float lineY = pos.y + ImGui::GetFontSize() * 0.5f;
    drawList->AddLine(ImVec2(pos.x + textWidth + 10.0f, lineY), ImVec2(pos.x + width, lineY), kBorder);
    ImGui::Dummy(ImVec2(width, ImGui::GetFontSize() + 6.0f));
}

// The stand-in for a missing picture: a soft glow with a glyph, never an empty box.
inline void MissingPicture(const ImVec2& min, const ImVec2& max, const char* glyph)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 centre((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    const float radius = std::min(max.x - min.x, max.y - min.y) * 0.5f;
    drawList->AddCircleFilled(centre, radius * 0.95f, Fade(Primary(), 0.08f), 48);
    const ImVec2 size = ImGui::CalcTextSize(glyph);
    drawList->AddText(ImVec2(centre.x - size.x * 0.5f, centre.y - size.y * 0.5f), kTextFaint, glyph);
}

// The picture, fitted inside the slot rather than stretched.
inline void AddCoveredImage(ImDrawList* drawList, ImTextureID texture, const Texture& source, const ImVec2& min,
                            const ImVec2& max, float rounding)
{
    if (texture == 0 || source.width <= 0 || source.height <= 0)
        return;
    const float textureWidth = static_cast<float>(source.width);
    const float textureHeight = static_cast<float>(source.height);
    const float boxWidth = max.x - min.x;
    const float boxHeight = max.y - min.y;
    const float scale = std::max(boxWidth / textureWidth, boxHeight / textureHeight);
    const ImVec2 uvSize(boxWidth / (textureWidth * scale), boxHeight / (textureHeight * scale));
    const ImVec2 uv0((1.0f - uvSize.x) * 0.5f, (1.0f - uvSize.y) * 0.5f);
    if (rounding > 0.0f)
        drawList->AddImageRounded(texture, min, max, uv0, ImVec2(uv0.x + uvSize.x, uv0.y + uvSize.y),
                                  IM_COL32_WHITE, rounding);
    else
        drawList->AddImage(texture, min, max, uv0, ImVec2(uv0.x + uvSize.x, uv0.y + uvSize.y));
}

// True while the named executable (without ".exe"; "dota2" when empty) runs.
inline bool IsProcessRunning(const std::wstring& processName)
{
    const std::wstring wanted = (processName.empty() ? std::wstring(L"dota2") : processName) + L".exe";
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool running = false;
    if (Process32FirstW(snapshot, &entry))
    {
        do
        {
            if (_wcsicmp(entry.szExeFile, wanted.c_str()) == 0)
            {
                running = true;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return running;
}
} // namespace ui
```

