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
