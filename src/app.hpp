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
